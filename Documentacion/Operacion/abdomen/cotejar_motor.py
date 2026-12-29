"""Cruza la pauta F7, el reloj de voz, el artículo y la cabecera C++ sin iniciar la aplicación."""
from __future__ import annotations

import argparse
import ast
import bisect
import hashlib
import json
import math
import os
import re
import shutil
import subprocess
import sys
import tempfile
import wave
from pathlib import Path

sys.dont_write_bytecode = True
from verificar import AQUI, SALIDA, XML_LOCAL, exigir, revisar, serializar

RELOJ = AQUI / "relojes.json"
PLANOS = (0,0,1,1,2,2,3,3,2,2,2,3,3,3,3,3,2,2,2,2,3,3,3,3,3,3,3,4,4,4,4,4)
RAMPAS = {4:(.025,.665),5:(.08,.75),7:(.64,.98),10:(.03,.58),15:(0.,.24),17:(.075,.72),19:(.05,.74),
          20:(.075,.72),27:(.03,.475),31:(.05,.62)}
CAMBIOS = {10:.6,27:.5}
PERIODO = 4.5
FPS = 24
FRECUENCIA = 24000
PCM = 22050


def ubicaciones(raiz=None):
    """Admite la preparación y el árbol de publicación del proyecto."""
    if raiz is None:
        opciones = list(AQUI.parents)[:4]
        if len(AQUI.parents)>2:
            opciones.append(AQUI.parents[2]/"Puente24")
        raiz = next((p for p in opciones if (p/"abdomen.py").is_file() or
                     (p/"Documentacion/Operacion/abdomen.py").is_file()), None)
    exigir(raiz is not None, "Indicá la raíz del proyecto con --raiz")
    raiz = Path(raiz).resolve()
    if raiz.name.casefold()=="operacion" and raiz.parent.name.casefold()=="documentacion":
        raiz=raiz.parent.parent
    publicado = (raiz/"Documentacion/Operacion/abdomen.py").is_file()
    docs = raiz/"Documentacion/Operacion" if publicado else raiz
    contenido = raiz/"Content/Datos/Astra" if publicado else raiz/"activos"
    motor = raiz/"Source/BodyDesign" if publicado else raiz/"motor"
    return docs, contenido, motor/"AstraPresionAbdominal.h"


def leer(ruta):
    return json.loads(ruta.read_text("utf-8-sig"))


def sha(ruta):
    h=hashlib.sha256()
    with ruta.open("rb") as f:
        for bloque in iter(lambda:f.read(65536), b""):
            h.update(bloque)
    return h.hexdigest()


def pauta(archivo):
    """Lee solo literales por AST. No importa voz, clase ni abdomen."""
    arbol = ast.parse(archivo.read_text("utf-8-sig"))
    valores = {v.targets[0].id:v.value for v in arbol.body if isinstance(v,ast.Assign) and
               len(v.targets)==1 and isinstance(v.targets[0],ast.Name)}
    filas = ast.literal_eval(valores["datos"])
    clase = valores["leccion"]
    exigir(isinstance(clase, ast.Call) and isinstance(clase.func,ast.Name) and clase.func.id=="Clase" and
           len(clase.args)==3 and isinstance(clase.args[2],ast.Name) and clase.args[2].id=="datos",
           "Cambió el enlace entre la clase y la pauta")
    ident, titulo = map(ast.literal_eval, clase.args[:2])
    exigir((ident,titulo)==("abdomen","Del estómago al pulmón"), "Cambió la identidad de la lección")
    exigir(len(filas)==32 and all(len(f)==4 and all(f[1:]) for f in filas), "Se esperaban 32 fichas completas")
    exigir(tuple(f[0] for f in filas)==PLANOS, "Cambió un plano del guion de F7")
    return dict(id=ident,titulo=titulo,fichas=[list(z[1:3]) for z in filas],frases=[z[3] for z in filas],
                focos=[z[0] for z in filas])


def numeros_guion(doc):
    """Relaciona el dato escrito y el hablado con los momentos sin inferir cifras del texto libre."""
    fichas = {7:["60","30"],8:["diez minutos"],10:["diez minutos"],11:["4,1"],
              15:["26,2","22,5","3,7"],17:["4,1","22,5"],18:["3,7","7,8"],
              20:["4,1","3,7"],21:["30,3","22,5","26,6"],22:["26,1"],23:["4,1","3,6","0,5"],
              26:["40,8","44,6","mmHg"],27:["cinco minutos"],28:["24,5","21,3"],
              29:["quince minutos","25,0","21,8"]}
    voz = {7:["sesenta","treinta"],9:["veintiséis coma dos"],10:["diez minutos"],
           11:["treinta coma tres","cuatro coma uno"],15:["tres coma siete"],
           18:["siete coma ocho"],21:["veintiséis coma seis"],22:["veintiséis coma uno"],
           27:["cinco minutos"],28:["quince minutos"]}
    for serie, conjunto in (([z[1] for z in doc["fichas"]],fichas), (doc["frases"],voz)):
        for i, numeros in conjunto.items():
            exigir(all(s.casefold() in serie[i].casefold() for s in numeros),
                   f"Revisar los valores narrados o escritos en el índice {i}")


def tiempos(doc, guion):
    exigir(doc["provisional"] is False, "Aún falta el reloj de voz definitivo")
    for k in guion:
        exigir(doc[k]==guion[k], "La voz y la pauta difieren en " + k)
    exigir(len(doc["inicio"])==len(doc["huellas"])==32, "Cantidad de frases incorrecta")
    exigir(all(re.fullmatch("[a-f0-9]{64}",x or "") for x in (*doc["huellas"],doc["voz"],doc["aplicacion"])),
           "Falta alguna de las huellas de voz")
    exigir(type(doc["frames"]) is int and doc["frames"]>0 and doc["frames"]/FPS==doc["duracion"],
           "Duración incompatible con la cadencia documental")
    t=(*doc["inicio"],doc["duracion"])
    exigir(t[0]==0. and all(math.isfinite(x) for x in t) and all(a<b for a,b in zip(t,t[1:])),
           "Las marcas deben avanzar desde cero")
    exigir(all(abs(round(x*FRECUENCIA)/FRECUENCIA-x)<1.e-12 for x in t),"Marca fuera de una muestra entera")
    return t


def audios(docs, contenido, doc, t):
    """Las pistas son opcionales al publicar. Si están disponibles, se verifican todas sin reproducirlas."""
    vistos=[]
    for archivo, clave, hz in ((docs/"pistas/abdomen.s16le","voz",FRECUENCIA),
                               (contenido/"by_abdomen.pcm","aplicacion",PCM)):
        if archivo.is_file():
            exigir(sha(archivo)==doc[clave], "Huella incorrecta en " + archivo.name)
            n=(doc["frames"]*hz + FPS-1)//FPS
            exigir(archivo.stat().st_size==2*n, "Tamaño de pista incorrecto en " + archivo.name)
            vistos.append(archivo.name)
    carpeta=docs/"locucion"
    if carpeta.is_dir() and any(carpeta.glob("abdomen-*.wav")):
        for i,h in enumerate(doc["huellas"]):
            pista=next((q for q in carpeta.glob(f"abdomen-{i:02d}-*.wav") if sha(q)==h),None)
            exigir(pista is not None, f"No se verificó la toma de voz {i}")
            with wave.open(str(pista),"rb") as onda:
                exigir((onda.getframerate(),onda.getsampwidth(),onda.getnchannels())==(FRECUENCIA,2,1),
                       f"Frecuencia o formato imprevisto en la frase {i}")
                largo=onda.getnframes()
            ajuste=round(t[i+1]*FRECUENCIA)-round(t[i]*FRECUENCIA)-largo
            exigir(ajuste==0 or (i==31 and 0<=ajuste<1000), f"Desfase entre la toma y las marcas en {i}")
            meta=pista.with_suffix(".json")
            if meta.is_file():
                info=leer(meta)
                exigir(info["sha256_wav"]==h and info["muestras"]==largo and
                       info["sha256_texto"]==hashlib.sha256(doc["frases"][i].encode("utf8")).hexdigest(),
                       f"Identidad de voz incorrecta en la frase {i}")
        vistos.append("32 frases individuales")
    return vistos


def datos_nativos(header, registro):
    texto=header.read_text("utf-8-sig")
    exigir(re.search(r"\bTotal\s*=\s*32\s*;",texto), "Cantidad de frases incorrecta en C++")
    cuerpo=re.search(r"\bDatos\s*\[\s*4\s*\]\s*=\s*\{(.*?)\};",texto,re.S)
    exigir(cuerpo, "No se reconocen las tomas de la cabecera")
    publicado=registro["estudio"]["datos_publicados"]
    nativo=[float(n) for n in re.findall(r"\d+(?:\.\d*)?",cuerpo[1])]
    esperados=[float(r[k][m]) for r in publicado for k in ("PIP","Pplateau","PaCO2") for m in ("media","DE")]
    exigir(nativo==esperados,"Las 24 cifras de la cabecera difieren del estudio y la tabla transcrita")
    return [(float(z["PIP"]["media"]),float(z["Pplateau"]["media"])) for z in publicado]


def panel(ruta,registro):
    """Comprueba que el panel conserve la secuencia temporal y la distinción de unidades."""
    texto=ruta.read_text("utf-8-sig")
    rotulos=re.search(r"\bMomento\s*\[\s*\]\s*=\s*\{(.*?)\};",texto,re.S)
    exigir(rotulos,"No se encontraron las cuatro referencias del panel")
    lineas=re.findall(r'TEXT\("([^"]+)"\)',rotulos[1])
    exigir(len(lineas)==4,"Faltan referencias temporales en el panel")
    for z,s,evento in zip(registro["estudio"]["datos_publicados"],lineas,
                          ("inducción","neumoperitoneo","retirar","retirar")):
        n=re.search(r"\b(\d+)\s+min",s)
        exigir(n and int(n[1])==z["min_desde_evento"] and evento in s,
               "El rótulo del panel difiere en "+z["momento"])
    for clave in ("mecanica","gasometria"):
        exigir(registro["fuentes"][clave] in texto,"El enlace no corresponde a "+clave)
    for unidad in ("cm H₂O", "mmHg"):
        exigir(unidad in texto,"Falta una unidad del panel")


def limitar(x):
    return min(1.,max(0.,x))


def rampa(x,a,b):
    k=limitar((x-a)/(b-a))
    return k*k*(3.-2.*k)


def respiracion(reloj):
    fraccion=reloj/PERIODO-math.floor(reloj/PERIODO)
    expansion=min(fraccion/.42,1.) if fraccion<.59 else 1.-rampa(fraccion,.59,.986)
    return fraccion,expansion


def presion(pico,meseta,fase):
    """Curva didáctica del visor. La ordenada de base pertenece al dibujo."""
    base=8.
    if fase<.42:
        return base+(pico-meseta)*rampa(fase,0.,.018)+(meseta-base)*(fase/.42)
    if fase<.59:
        return pico-(pico-meseta)*rampa(fase,.42,.452)
    return base+(meseta-base)*(1.-rampa(fase,.59,.681))


def grupo_vista(i):
    for a,b in ((0,2),(2,4),(4,6),(6,8),(8,11),(11,16),(16,20),(20,27),(27,32)):
        if a<=i<b:
            return a,b
    raise ValueError("Índice fuera de la pauta")


def estado(t,tiempo,tomas):
    """Referencia independiente basada en los tramos del relato y los cuatro momentos del artículo."""
    exigir(0.<=tiempo<=t[-1],"Posición fuera de la lección de abdomen")
    i=min(31,bisect.bisect_right(t,tiempo)-1)
    u=limitar((tiempo-t[i])/(t[i+1]-t[i]))
    a,b=grupo_vista(i)
    vista=limitar((tiempo-t[a])/(t[b]-t[a]))
    cambio=rampa(u,*RAMPAS[i]) if i in RAMPAS else 0.
    if i<10 or (i==10 and u<.6) or i==15:
        toma=0
    elif i<27 or (i==27 and u<.5) or i==31:
        toma=1
    elif i<29:
        toma=2
    else:
        toma=3
    modelo=16<=i<=21
    mezcla=aumento=0.
    reloj=tiempo-t[20] if i>=20 else tiempo
    if modelo:
        mezcla=float(i>=20)
        aumento={16:0.,17:cambio,18:1.,19:1.-cambio,20:cambio,21:1.}[i]
        carga=mezcla*aumento
        reloj=tiempo-t[20 if i>=20 else 16]
        if i==19:
            fase=math.fmod(t[19]-t[16],PERIODO)
            reloj=(fase if fase>=1. else fase+PERIODO)*aumento
        incremento=(tomas[1][0]-tomas[0][0])*aumento
        pico=tomas[0][0]+incremento
        meseta=tomas[0][1]+mezcla*incremento
    else:
        pico,meseta=tomas[toma]
        carga={4:.52*cambio,5:.52+.48*cambio,6:1.,7:1.-cambio,10:cambio,15:1.-cambio,27:1.-cambio,31:cambio}.get(i,float(toma==1))
    fase,expansion=respiracion(reloj)
    return dict(indice=i,plano=PLANOS[i],toma=toma,progreso=u,vista=vista,carga=carga,reloj=reloj,
                modelo=modelo,regreso=i==19 and 0.<aumento<1.,mezcla=mezcla,aumento=aumento,
                pico=pico,meseta=meseta,salto=pico-meseta,fase=fase,expansion=expansion,
                curva=presion(pico,meseta,fase))


def instantes(doc,t):
    """Todos los fotogramas, límites por ambos lados, interiores y extremos de cada rampa."""
    puntos={f/FPS for f in range(doc["frames"])}
    puntos.update(t)
    for i,(x,y) in enumerate(zip(t,t[1:])):
        puntos.update((math.nextafter(y,-math.inf),.5*(x+y)))
        umbrales=list(RAMPAS.get(i,()))
        if i in CAMBIOS:
            umbrales.append(CAMBIOS[i])
        for u in umbrales:
            s=x+u*(y-x)
            puntos.update((s-1.e-7,s,s+1.e-7))
    return sorted(puntos)


def lectura(z):
    caso="simulacion" if z["modelo"] else "media"
    return dict(origen=caso,toma=None if z["modelo"] else "T"+str(z["toma"]+1),
                pico_cmH2O=round(z["pico"],9),meseta_cmH2O=round(z["meseta"],9),
                separacion_cmH2O=round(z["salto"],9),reloj_visual_s=round(z["reloj"],9),
                fase_visual=round(z["fase"],9),carga_ilustrativa=round(z["carga"],9))


def informe(doc,t,tomas):
    filas=[]
    for i,(a,b) in enumerate(zip(t,t[1:])):
        m0,m1=round(a*FRECUENCIA),round(b*FRECUENCIA)
        marcas=dict(inicio=a,mitad=(a+b)*.5,limite=math.nextafter(b,-math.inf))
        fila=dict(indice=i,numero=i+1,titulo=doc["fichas"][i][0],plano=PLANOS[i],
                  inicio_s=a,fin_s=b,muestra_inicio=m0,muestra_fin=m1,
                  cuadro_inicio=(m0+999)//1000,cuadro_fin=(m1+999)//1000,
                  huella=doc["huellas"][i],puntos={k:lectura(estado(t,x,tomas)) for k,x in marcas.items()})
        if i in RAMPAS:
            fila["rampa_s"]=[a+(b-a)*f for f in RAMPAS[i]]
        if i in CAMBIOS:
            fila["cambio_de_toma_s"]=a+(b-a)*CAMBIOS[i]
        filas.append(fila)
    exigir(sum(f["cuadro_fin"]-f["cuadro_inicio"] for f in filas)==doc["frames"],"Pérdida de cuadros")
    return {
        "id":"abdomen","capitulo":"by_abdomen","modo":"F7","titulo":doc["titulo"],
        "origen":"AstraPresionAbdominal.h, abdomen.py, abdomen.json y contraste.json",
        "reloj":{"cuadros":doc["frames"],"fps":FPS,"duracion_s":doc["duracion"],
                 "muestras_s_original":FRECUENCIA,"muestras_s_aplicacion":PCM,
                 "huella_original":doc["voz"],"huella_aplicacion":doc["aplicacion"],
                 "regla":"Cada frase incluye su inicio. El fin de cuadro y muestra es exclusivo. El punto limite se lee por la izquierda antes de entrar en la frase siguiente."},
        "lectura":"Los minutos de T1 a T4 pertenecen al estudio. Los segundos de la lección ubican frases. La fase, la carga abdominal y la curva de cada respiración son ilustrativas. El ciclo visual dura 4,5 segundos.",
        "experimento":"Los índices 16 a 21 son simulaciones. En 19 se vuelve a la referencia. La lectura publicada de T2 se recupera en 22. En las simulaciones solo se comparan dos presiones de la vía aérea y su diferencia.",
        "frases":filas
    }


# Los objetos vacíos sustituyen la interfaz de la aplicación. La física y el
# manejo de comandos se leen de los fuentes sin ejecutar el motor de la app.
AUXILIAR = r"""
#include "AstraPresionAbdominal.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <string>
#define TEXT(x) x
using int32=int;
namespace AP=AstraPresionAbdominal;
struct FString:std::string{
    using std::string::string;
    bool StartsWith(const char* s)const{return rfind(s,0)==0;}
    FString Mid(int i)const{return FString(substr(i).c_str());}
    const char* operator*()const{return c_str();}
};
struct FCString{static int Atoi(const char* c){return std::atoi(c);}};
struct FPlatformApplicationMisc{static void ClipboardCopy(const char*){}};
namespace SalaAbdominal{constexpr const char* Referencia[4]{"0","1","2","3"};}
struct A{
    bool Pausa=false;
    struct Capitulo{double Duracion=@DURACION@;} c;
    Capitulo& Cap(){return c;}
    double Tiempo=0.;
    void MoverTiempo(double f){Tiempo=f;}
    void CambiarPausa(){Pausa=!Pausa;}
    void PararVoz(){}
    void IniciarVoz(){}
};
struct OP{
    AP::Mesa Abdomen;
    int Frase=0;
    void Seleccionar(A&,int){}
    void SalirRed(A&){std::abort();}
    bool MandoPractica(A&,const FString&,double){std::abort();}
    bool MandoAbdomen(A& a,const FString& c,double f);
};
@MANDO@
constexpr double marcas[]={@INICIO@};
constexpr int vistas[]={@PLANOS@};
bool cerca(double a,double b){return std::abs(a-b)<1.e-10;}
AP::Estado estado(double t){return AP::Clase(t,marcas,vistas,@DURACION@);}
void probar(){
    static_assert(AP::Total==32);
    assert(cerca(AP::Cambio,4.1)&&cerca(AP::Parte,3.6/4.1));
    assert(cerca(AP::Hipotesis(AP::Parte).Meseta,AP::Registro(1).Meseta));
    for(int j=0;j<=100;j++)for(int k=0;k<=100;k++){
        const auto p=AP::Hipotesis(j/100.,k/100.);
        assert(cerca(p.Pico,26.2+4.1*k/100.));
        assert(cerca(p.Meseta,22.5+4.1*j*k/10000.));
        assert(cerca(p.Salto(),3.7+4.1*(100-j)*k/10000.));
        assert(cerca(AP::Curva(p,.42),p.Pico));
        assert(cerca(AP::Curva(p,.46),p.Meseta));
        assert(cerca(AP::Curva(p,.585),p.Meseta));
        assert(cerca(AP::Curva(p,1.),AP::Inicial));
    }
    for(int i=0;i<32;i++)for(bool pausa:{true,false}){
        OP o;A a;a.Pausa=pausa;
        auto& m=o.Abdomen;
        const double fin=i==31?@DURACION@:marcas[i+1];
        a.Tiempo=marcas[i]+(fin-marcas[i])*.365;
        m.Vista=estado(a.Tiempo);o.Frase=i;
        const auto antes=m.Vista;
        auto orden=[&](const char* id,double f=0.){assert(o.MandoAbdomen(a,id,f));};
        orden("op.red.tomar");assert(m.Libre&&m.Pausa&&a.Pausa);
        m.Avanzar(.01);
        assert(cerca(m.Vista.Tiempo,antes.Tiempo)&&cerca(m.Vista.Valores().Pico,antes.Valores().Pico));
        if(i!=31)assert(cerca(m.Vista.Carga,antes.Carga)&&cerca(m.Vista.Valores().Meseta,antes.Valores().Meseta));
        else assert(m.Vista.Modelo&&cerca(m.Vista.Valores().Meseta,26.1));
        orden("op.gas.fuentes");assert(m.Fuentes);
        orden("op.gas.fuentes");assert(!m.Fuentes&&m.VozPrevia==!pausa);
        orden("op.red.tomar");assert(!m.Libre&&a.Pausa==pausa);
        orden("op.gas.fuentes");assert(m.Fuentes&&a.Pausa);
        orden("op.gas.fuentes");assert(!m.Fuentes&&a.Pausa==pausa);
        orden("op.gas.aire");assert(m.Vista.Modelo&&cerca(m.Vista.Valores().Salto(),7.8));
        orden("op.gas.carga");assert(cerca(m.Vista.Valores().Meseta,26.6));
        orden("op.var.mezcla",.5);assert(cerca(m.Vista.Valores().Meseta,24.55));
        orden("op.gas.comparar");assert(cerca(m.Vista.Valores().Meseta,26.1));
        orden("op.red.volver");m.Avanzar(1.);assert(m.Vista.Regreso&&cerca(m.Vista.Valores().Pico,28.25));
        m.Avanzar(1.);assert(!m.Vista.Regreso&&m.Pausa&&cerca(m.Vista.Valores().Pico,26.2));
        for(int j=0;j<4;j++){
            std::string k="op.gas.toma."+std::to_string(j);
            orden(k.c_str());m.Avanzar(.72);
            assert(m.Vista.TomaReal==j&&!m.Vista.Modelo&&m.Vista.Carga==(j==1?1.:0.));
            assert(cerca(m.Vista.Valores().Pico,AP::Datos[j].Pico.Media));
        }
        orden("op.red.siguiente");assert(m.Vista.TomaReal==0);
        orden("op.red.anterior");assert(m.Vista.TomaReal==3);
        orden("op.var.guia",.5);assert(!m.Libre&&cerca(a.Tiempo,.5*@DURACION@));
    }
}
int main(){
    probar();
    double s;
    while(std::scanf("%lf",&s)==1){
        const auto v=estado(s);
        const auto q=v.Valores();
        const auto r=v.Fase();
        for(double x:{double(v.Frase),double(v.Plano),double(v.TomaReal),v.Progreso,v.Vista,v.Carga,
                      v.Tiempo,double(v.Modelo),double(v.Regreso),v.Mezcla,v.Aumento,q.Pico,q.Meseta,
                      q.Salto(),r.Fase,r.Expansion,AP::Curva(q,r.Fase)})std::printf("%.17g ",x);
        std::printf("\n");
    }
}
"""


def nativo(cabecera,doc,t,tomas,lista):
    compilador=shutil.which("g++") or shutil.which("clang++")
    exigir(compilador, "El cotejo nativo necesita un compilador compatible con C++17")
    codigo=(cabecera.parent/"AstraOperacionAbdomen.cpp").read_text("utf-8-sig")
    inicio=codigo.index("bool OP::MandoAbdomen(")
    mando=codigo[inicio:codigo.index("\n}",inicio)+2]
    programa=(AUXILIAR.replace("@MANDO@",mando).replace("@DURACION@",repr(doc["duracion"]))
              .replace("@INICIO@",",".join(map(repr,t[:-1]))).replace("@PLANOS@",",".join(map(str,doc["focos"]))))
    with tempfile.TemporaryDirectory(prefix="nativo_",dir=AQUI) as sitio:
        carpeta=Path(sitio).resolve()
        exigir(carpeta.parent==AQUI,"Directorio temporal fuera de la carpeta de contraste")
        entorno=dict(os.environ,TMP=sitio,TEMP=sitio,TMPDIR=sitio)
        binario=carpeta/("cotejo.exe" if os.name=="nt" else "cotejo")
        opciones=[compilador,"-std=c++17","-O1","-ffp-contract=off","-I"+str(cabecera.parent),"-o",str(binario)]
        subprocess.run(opciones+["-x","c++","-"], input=programa.encode("utf8"), cwd=carpeta,
                       check=True, timeout=45, env=entorno)
        consulta="".join(repr(x)+"\n" for x in lista).encode("ascii")
        p=subprocess.run([str(binario)],input=consulta,cwd=carpeta,capture_output=True,timeout=30,env=entorno)
        exigir(p.returncode==0,"Falló el control de estados del motor. "+p.stderr.decode("utf8","replace")[:500])
        filas=p.stdout.decode("ascii").splitlines()
    exigir(len(filas)==len(lista),"Faltan muestras del control nativo")
    error=0.
    for s,linea in zip(lista,filas):
        esperado=estado(t,s,tomas)
        valores=list(map(float,linea.split()))
        exigir(len(valores)==len(esperado),"Cantidad de columnas inesperada")
        for (k,v),dato in zip(esperado.items(),valores):
            exigir(math.isclose(dato,v,rel_tol=0.,abs_tol=1.e-9),f"Diferencia en {k} a {s!r} s. C++ {dato}, referencia {v}.")
            error=max(error,abs(dato-v))
    return error


def controlar(doc,t,tomas,tabla,lista):
    """Condiciones observables del modelo, sin asumir que una traza es de una persona."""
    def cercano(x,y):
        return math.isclose(x,y,rel_tol=0.,abs_tol=1.e-8)

    def instante(i,u=.98):
        return estado(t,t[i]+(t[i+1]-t[i])*u,tomas)

    for s in lista:
        v=estado(t,s,tomas)
        exigir(all(0.<=v[k]<=1. for k in ("progreso","vista","carga","fase","expansion","mezcla","aumento")),
               f"Valor fuera de intervalo en {s}")
        exigir(cercano(v["pico"],v["meseta"]+v["salto"]),"No cierra el reparto de presión")
        exigir(8.-1.e-8<=v["curva"]<=v["pico"]+1.e-8,"Curva fuera de las referencias")
        if not v["modelo"]:
            exigir((v["pico"],v["meseta"])==tomas[v["toma"]],"Se interpoló una media del estudio")
    for i,numero in ((8,0),(9,0),(10,1),(11,1),(14,1),(15,0),(22,1),(26,1),(27,2),(28,2),(29,3),(30,3),(31,1)):
        exigir(instante(i)["toma"]==numero,f"Momento erróneo en el índice {i}")
    for i,u in CAMBIOS.items():
        s=t[i]+(t[i+1]-t[i])*u
        exigir(estado(t,s-1.e-7,tomas)["toma"]=={10:0,27:1}[i] and
               estado(t,s+1.e-7,tomas)["toma"]=={10:1,27:2}[i],"Cambio de medición equivocado")
    for i in range(1,32):
        a=estado(t,math.nextafter(t[i],-math.inf),tomas)
        b=estado(t,t[i],tomas)
        exigir(cercano(a["carga"],b["carga"]),f"Salto de carga visual en {i}")
        if i!=16:
            exigir(cercano(a["expansion"],b["expansion"]),f"Salto de expansión visual en {i}")
            exigir(cercano(math.remainder(a["fase"]-b["fase"],1.),0.),f"Salto de fase en {i}")
    e=tabla["ejemplo_idealizado"]
    for i,meta in ((16,e["inicio_desde_T1"]),(17,e["extremos_simulados"][0]),
                   (18,e["extremos_simulados"][0]),(19,e["inicio_desde_T1"]),
                   (20,e["extremos_simulados"][1]),(21,e["extremos_simulados"][1])):
        v=instante(i)
        exigir(v["modelo"],"Falta la etiqueta de simulación")
        for k,nombre in (("pico","pico"),("meseta","meseta"),("salto","componente_bajo_flujo")):
            exigir(cercano(v[k],meta[nombre]),f"El ensayo del índice {i} difiere en {k}")
    exigir(instante(19,.4)["regreso"] and instante(19)["reloj"]==0.,"Revisar el retorno del ensayo")
    exigir(cercano(instante(22)["salto"],e["contraste_T2"]["pico_menos_meseta"]),"Contraste T2 incorrecto")
    exigir(len(lista)>=doc["frames"],"Faltan cuadros en el cotejo")


def comprobar(raiz=None, usar_nativo=False):
    docs,contenido,cabecera=ubicaciones(raiz)
    doc=leer(contenido/"operacion/abdomen.json")
    guion=pauta(docs/"abdomen.py")
    numeros_guion(guion)
    t=tiempos(doc,guion)
    pistas=audios(docs,contenido,doc,t)
    tabla=leer(SALIDA)
    exigir(serializar(revisar(XML_LOCAL if XML_LOCAL.is_file() else None))==SALIDA.read_text("utf8"),
           "El JSON del estudio no corresponde a la transcripción")
    tomas=datos_nativos(cabecera,tabla)
    panel(cabecera.parent/"AstraOperacionAbdomen.cpp",tabla)
    lista=instantes(doc,t)
    controlar(doc,t,tomas,tabla,lista)
    error=nativo(cabecera,doc,t,tomas,lista) if usar_nativo else None
    return informe(doc,t,tomas),pistas,len(lista),error


def main():
    if hasattr(sys.stdout,"reconfigure"):
        sys.stdout.reconfigure(encoding="utf8")
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--raiz",type=Path,help="Raíz de las entradas de trabajo o de la publicación")
    parser.add_argument("--nativo",action="store_true",help="Contrasta cada cuadro con el C++17 de la aplicación")
    parser.add_argument("--guardar",action="store_true",help="Renueva relojes.json después del cotejo nativo")
    args=parser.parse_args()
    try:
        r,pistas,n,error=comprobar(args.raiz,args.nativo or args.guardar)
        if args.guardar:
            exigir(not RELOJ.is_symlink(),"No se escribe sobre un enlace")
            RELOJ.write_text(serializar(r),encoding="utf8",newline="\n")
        else:
            exigir(RELOJ.read_text("utf8")==serializar(r),"El informe de relojes cambió")
        print("F7 · 32 frases ·",r["reloj"]["cuadros"],"cuadros ·",r["reloj"]["duracion_s"],"s")
        print("Controles de audio disponibles ·",", ".join(pistas) or "únicamente metadatos")
        print("Se verificaron 4 mediciones y las dos hipótesis en",n,"instantes.")
        if error is not None:
            print(f"Contraste nativo · error máximo {error:.3g} · 10 201 repartos · 64 tomas de control y vueltas.")
    except (ValueError,KeyError,OSError,subprocess.SubprocessError, SyntaxError, wave.Error) as error:
        parser.exit(1,f"No se completó el cotejo de F7. {error}\n")


if __name__=="__main__":
    main()
