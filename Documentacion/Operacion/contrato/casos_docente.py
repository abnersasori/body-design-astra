"""Vistas de evidencia de Operación. Solo utiliza archivos locales, sin mostrar imágenes."""
from __future__ import annotations

import hashlib
import json
import math
import re
import struct
import zlib

FUENTES = "casos/fuentes.json"
LECTOR = "motor/AstraOperacionCaso.cpp"
ESCALA = "motor/AstraLecturaCaso.h"
ACT = "motor/AstraSensorACT.h"
HEP = "operacion/anticoagulacion.json"
TRAZO = "operacion/ttfm_lectura.json"
FOTO = "operacion/caso_gong.json"
PDB = "operacion/antitrombina.bin"
CONFIG = ("motor/AstraOperacion.cpp", "motor/AstraOperacionVista.cpp", "motor/AstraOperacionClinica.cpp")
ENTRADAS = (FUENTES, LECTOR, ESCALA, ACT, HEP, TRAZO, FOTO, PDB, "operacion/gong_02.png",
            "motor/AstraAntitrombina.cpp", "motor/AstraLecturaACT.cpp", "motor/AstraSensorACT.cpp")
LECTURAS = ("inversion", "relectura", "espasmo", "capa_media", "moleculas", "distension",
            "nitrato", "reevaluacion")
ORDEN_TRAZAS = (0, 2, 1, 3)
MATERIALES = {
    "pdb_1tb6": "antitrombina.bin", "act_magnetico": "anticoagulacion.json",
    "gong_2026_fig1": "gong_01.png", "gong_2026_trazo": "ttfm_lectura.json",
    "gong_2026_fig2": "gong_02.png", "gong_2026_fig4": "gong_04.png",
    "vyas_fig2": "Vyas2.jpg", "vyas_fig3": "Vyas3.jpg", "vyas_fig4": "Vyas4.jpg",
}


def exigir(ok, mensaje):
    if not ok:
        raise ValueError("Casos. " + mensaje)


def huella(p):
    h = hashlib.sha256()
    with p.open("rb") as f:
        for b in iter(lambda: f.read(65536), b""):
            h.update(b)
    return h.hexdigest()


def leer(archivo, clave):
    return json.loads(archivo(clave).read_text("utf-8-sig"))


def comprobar_codigo(archivo):
    verificaciones = {
        LECTOR: ('cmd!=TEXT("op.estudio.abrir")||!HabilitaCaso()||a.Grabador.IsValid()',
                 'Enlace<0&&Panel.IsEmpty()&&!Portada()&&MomentoVuelta<0.',
                 'if(cmd==TEXT("op.estudio.foto")&&visor.Gong&&visor.Resultado())',
                 'visor.Foto=!visor.Foto', 'visor.Pared=N().Modelo==TEXT("tono")',
                 'Es(TEXT("inversion"))?(Frase==4?1:0):2',
                 'Es(TEXT("reevaluacion"))?(Frase<2?0:3):Es(TEXT("nitrato"))||Es(TEXT("distension"))?2:1',
                 'AntesDeLeer=Guardar(a)', 'Restaurar(a,anterior)', 'Seleccionar(a,vaso?1:5)',
                 'constdoublepublicado[]={-15.,49.,107.,72.}', 'serie.Num()!=757',
                 'z.Px100!=46.4', 'z.MediaGrafica-z.Publicada)>5.', 'visor.Curso=FMath::Clamp(posicion,0.,1.)'),
        ESCALA: ("Paso==1?2:Paso==2?1:Paso", "returnPaso>=2", "Gong&&!Foto",
                 "FMath::RoundToInt(756.*u)", "Foto=false;TiempoAtras=false;Pausa=false",
                 "Seleccionar(0);Pausa=true;Reloj=0.", "Seleccionar(1);TiempoAtras=Fase<1.",
                 "Lupa=0.;Detallar=false", "Paso==1||Paso==2"),
        ACT: ("frase<2.?0:frase<4.?1:frase<7.?2:0",),
        CONFIG[0]: ('if(k==EKeys::C&&o.HabilitaCaso())returnc(TEXT("op.estudio.abrir"))',
                    'EKeys::F5)returnc(TEXT("op.estudio.red"))', 'TEXT("operacion/anticoagulacion.json")',
                    'if(r.Num()==2&&!t.Urls.Contains(r[1]->AsString()))'),
        CONFIG[1]: ("Lector.Resultado()?9:8", "AstraInjerto::Calibre(e,Lector.Tono()",
                    "AstraAntitrombina::Construir(e,Local", "AstraSensorACT::Construir(e,Local"),
        CONFIG[2]: ('constboolanatomia=despues?Frase<4:Frase>=6', 'if(anatomia){constautor=Cuadro(p,TEXT("gong_04.png")',
                    'constboolotro=!despues&&Frase==4', 'if(!cine&&HabilitaCaso())'),
    }
    for alias, terminos in verificaciones.items():
        texto = "".join(archivo(alias).read_text("utf-8-sig").split())
        for t in terminos:
            exigir(t in texto, "Revisar " + alias + " en " + t)
    for alias in (CONFIG[1],CONFIG[2]):
        exigir("gong_02.png" not in archivo(alias).read_text("utf-8-sig"), "Revisar la restricción de fotografía")


def opciones(archivo, nombre):
    cpp = archivo(LECTOR).read_text("utf-8-sig")
    m = re.search(r"const TCHAR\*\s+"+nombre+r"\[\]\s*=\s*\{(.*?)\};", cpp, re.S)
    exigir(m, "Falta la tabla " + nombre)
    filas = re.findall(r'TEXT\("([^"]+)"\)', m[1])
    exigir(len(filas) == 4, "Faltan alternativas de " + nombre)
    return filas


def registros(archivo):
    t = leer(archivo, TRAZO)
    exigir(t["huella"] == huella(archivo("operacion/gong_01.png")), "La figura 1 cambió")
    exigir(t["unidad"] == "mL/min" and len(t["series"]) == 4, "Lectura incompleta")
    nombres = opciones(archivo, "serieFlujo")
    preguntas = opciones(archivo, "qFlujo")
    filas = []
    for i, origen in enumerate(ORDEN_TRAZAS):
        r = t["series"][origen]
        publicada, media = r["leido_mL_min"], r["media_grafica"]
        exigir(publicada == (-15, 49, 107, 72)[origen], "Comprobar la cifra publicada")
        exigir(r["vertical_px_por_100"] == 46.4 and r["x0"] == (1070 if origen%2 else 121)
               and r["y_cero"] == (478.5 if origen<2 else 954.) and r["x1"]-r["x0"] == 756,
               "La escala de la figura ha cambiado")
        muestras = r["muestras"]
        exigir(len(muestras)==757 and all(math.isfinite(v) and -100<=v<=700 for v in muestras),
               "Muestras fuera del intervalo del lector")
        exigir(abs(sum(muestras)/len(muestras)-media) <= .02 and abs(media-publicada)<=5
               and math.isclose(r["delta"],media-publicada,abs_tol=.00001), "Media del trazo incompatible")
        previo, faltan = -1, 0
        for a,b in r["columnas_sin_azul"]:
            exigir(type(a) is int and type(b) is int and previo < a <= b < 757, "Columnas interpoladas sin ordenar")
            previo, faltan = b, faltan+b-a+1
        filas.append(dict(paso=i, boton=i+1, abrir=f"op.estudio.paso.{i}", titulo=nombres[i],
                          pregunta=preguntas[i], conducto=r["titulo"], serie=origen, despues=i>=2,
                          media_publicada=publicada, media_del_dibujo=media, diferencia=r["delta"],
                          columnas=len(muestras), sin_tinta=faltan, px_por_100=r["vertical_px_por_100"],
                          x0=r["x0"], y_cero=r["y_cero"], datos=f"{TRAZO}#/series/{origen}"))
    return dict(
        archivo="gong_01.png", unidad=t["unidad"], metodo=t["metodo"], eje_x=t["eje_x"],
        lector=filas,
        limite="Cada media publicada pertenece al conducto y al punto de medida. La media del dibujo aproxima la línea impresa. La abscisa carece de escala temporal. El latido del atlas es independiente. En la unión en Y se puede contar dos veces el mismo flujo si se suman las ramas sin ubicar la sonda.",
        esquema="La figura 4 se recorta y se señala con un círculo. El panel A ubica el flujo invertido y el B, la configuración posterior. La figura 1 aporta las mediciones.",
        figura4_desde_inversion=6, figura4_hasta_relectura_excluida=4,
        rebobinar="R cierra la foto y recorre la traza en sentido inverso hasta dejar la primera lectura en pausa.",
    )


def columna(archivo, paso, k):
    exigir(type(paso) is int and 0<=paso<4 and type(k) is int and 0<=k<757, "Se requieren paso 0 a 3 y columna 0 a 756")
    fila = registros(archivo)["lector"][paso]
    datos = leer(archivo,TRAZO)["series"][fila["serie"]]
    hueco = any(a <= k <= b for a,b in datos["columnas_sin_azul"])
    return dict(registro=fila, columna=k, x_px=fila["x0"]+k, valor_mL_min=datos["muestras"][k],
                origen="estimación sin tinta suficiente" if hueco else "centro de la tinta visible",
                interpolada=hueco, tiempo_s=None,
                limite="Estimación por columna de la figura 1, sin asignarle tiempo, pulso ni velocidad.")


def comparar_imagenes(archivo):
    nombres, preguntas = opciones(archivo, "serieAngio"), opciones(archivo, "qAngio")
    filas = []
    for i, imagen in enumerate(("Vyas2.jpg", "Vyas3.jpg", "Vyas4.jpg", "Vyas2.jpg")):
        filas.append(dict(paso=i, boton=i+1, abrir=f"op.estudio.paso.{i}", titulo=nombres[i],
                          pregunta=preguntas[i], archivo=imagen, admite_pared=i in (1,2),
                          fuente_visual=("ECG de las primeras dos horas", "Angiografía inicial",
                                         "Angiografía de respuesta", "ECG inicial con evolución posterior relatada")[i]))
    return dict(lector=filas,
                rebobinar="R vuelve a la primera angiografía. Solo el modelo de pared interpola el cambio de calibre.",
                limite="El ECG del día siguiente no se muestra. Los recuadros, el círculo y las ampliaciones orientan la lectura. La geometría, el calibre y el reloj del atlas carecen de ajuste individual.")


def entradas(nodos):
    lista = []
    for n in nodos:
        k = n["id"]
        if not (n["panel"].startswith(("gong","vyas")) or n["modelo"]=="tono"):
            continue
        def paso(i):
            if k == "inversion":
                return 1 if i==4 else 0
            if k == "relectura":
                return 2
            if k == "reevaluacion":
                return 0 if i<2 else 3
            return 2 if k in ("nitrato","distension") else 1
        lista.append(dict(id=k, comando=n["comando"], lector="gong" if n["panel"].startswith("gong") else "vyas",
                          paso_por_frase=[paso(i) for i in range(len(n["frases"]))], pared=n["modelo"]=="tono"))
    exigir({r["id"] for r in lista}==set(LECTURAS), "Revisar etapas disponibles con C")
    return lista


def catalogo(archivo, nodos):
    origen = leer(archivo, FUENTES)
    por = {n["comando"]: n for n in nodos}
    exigir(len(origen)==9 and set(MATERIALES)=={r["id"] for r in origen}, "Fuentes del lector")
    materiales, fragmentos = [], []
    for i, r in enumerate(origen):
        nombre = MATERIALES[r["id"]]
        exigir(r["ruta"] == f"Content/Datos/Astra/operacion/{nombre}", "Ruta de la fuente " + nombre)
        exigir(r["sha256"] == huella(archivo("operacion/"+nombre)), "Difiere la huella de " + nombre)
        materiales.append(dict(id=r["id"], titulo=r["titulo"], referencia=r["referencia"], url=r["url"],
                               archivo="operacion/"+nombre, sha256=r["sha256"], indice=i))
        for j, f in enumerate(r["fragmentos"]):
            paso = por.get(f["destino"])
            frase = f["frase_operacion"]
            exigir(paso and 0<=frase<len(paso["frases"]) and f["tipo"]=="epigrafe_propio" and f["texto"].strip(),
                   "Epígrafe sin frase o sin destino")
            fragmentos.append(dict(id=f["id"], material=r["id"], paso=paso["id"], comando=f["destino"],
                                   frase=frase, localizador=f"{FUENTES}#/{i}/fragmentos/{j}"))
    exigir(len(fragmentos) == len(set(f["id"] for f in fragmentos)) == 27, "Faltan epígrafes únicos")
    return materiales, fragmentos


def ficha_foto(archivo):
    c = leer(archivo, FOTO)
    exigir(c["imagen"]=="gong_02.png" and c["figura"]=="Figura 2" and
           c["sha256"]==huella(archivo("operacion/gong_02.png")), "Foto opcional distinta de la ficha")
    return dict(archivo=c["imagen"], ficha=FOTO, figura=c["figura"], autor=c["autor"],
                licencia=c["licencia"], condiciones=c["condiciones"], fuente=c["url"],
                conversion=c["cambio"], comando="op.estudio.foto", pasos_permitidos=[2,3],
                al_entrar=False, en_pelicula=False, exige_eleccion=True,
                limite="Solo dentro de la comparación posterior de Gong. Se cierra al elegir otro paso, rebobinar o salir. La fotografía y el atlas representan geometrías distintas.")


def anticoagulacion(archivo):
    datos = leer(archivo, HEP)
    exigir([v["frases"] for v in datos["vistas"]] == [[2,4],[4,7]], "Intervalos de estructura e instrumento")
    with archivo(PDB).open("rb") as f:
        cabecera = f.read(52)
        exigir(cabecera[:8]==b"AST1TB6\x00", "Identificador de 1TB6")
        version,nv,nf,ni,nt,nb,np,suma,u,v,w = struct.unpack("<11I",cabecera[8:])
        exigir(version==1 and 3<=nv<=250000 and 1<=nf<=500000 and 2<=np<=1201 and
               ni+nt+nb<nv and u<ni<=v<ni+nt<=w<ni+nt+nb, "Tablas de geometría 1TB6")
        control = zlib.adler32(cabecera[40:], zlib.adler32(cabecera[:36]))
        for bloque in iter(lambda: f.read(65536), b""):
            control = zlib.adler32(bloque, control)
        exigir(f.tell()==52+24*nv+12*nf+24*np and control==suma, "Integridad de la geometría 1TB6")
    return dict(
        id="heparina", fuente=HEP, intervalos=datos["origen"], vistas=[
            dict(desde=v["frases"][0], hasta_excluida=v["frases"][1], tipo=v["tipo"], descripcion=v["material"],
                 referencia=v["fuente"], material=k) for k,v in zip(("pdb_1tb6","act_magnetico"), datos["vistas"], strict=True)],
        estructura=dict(id="1TB6", archivo=PDB, resolucion_A=2.5, estatica=True,
                        limite="Mimético SR123781 y trombina S195A inactiva. La estructura no muestra el factor Xa ni una secuencia química."),
        muestra=dict(magnitud="Tiempo de coagulación activado", unidad="s", resultado=None,
                     limite="Esquema del detector magnético. La animación no permite inferir un tiempo individual, una dosis o un umbral."),
    )


def fuentes_adicionales(archivo, presentes):
    urls = {f["url"] for f in presentes}
    lista = list(presentes)
    for clave,(titulo,url) in zip(("pdb_1tb6","act_magnetico"),leer(archivo,HEP)["fuentes"],strict=True):
        if url not in urls:
            lista.append(dict(id=clave,titulo=titulo,url=url,copiar=f"op.fuente.{len(lista)}"))
            urls.add(url)
    return lista


def contrato(archivo, recorrido):
    comprobar_codigo(archivo)
    nodos = recorrido["nodos"]
    materiales, fragmentos = catalogo(archivo, nodos)
    return dict(
        revision=1,
        proposito="La lectura de caso conserva el estudio original y el modelo docente por separado. No añade etapas a la película. Los epígrafes remiten a frases del relato sin abrir por sí solos imágenes opcionales.",
        indices="Los índices de frase, serie, paso y columna empiezan en cero. El botón visible empieza en uno.",
        accesos=entradas(nodos), registros=registros(archivo), fotografia=ficha_foto(archivo),
        imagenes_vyas=comparar_imagenes(archivo), anticoagulacion=anticoagulacion(archivo),
        navegacion=dict(abrir="op.estudio.abrir", salir="op.estudio.salir", siguiente="op.estudio.siguiente",
                        anterior="op.estudio.anterior", pausa="op.estudio.pausa", volver="op.estudio.volver",
                        fuente="op.estudio.copiar", ampliar="op.estudio.detalle", pared="op.estudio.pared",
                        cursor="op.var.secuencia", laboratorio="op.estudio.red",
                        entrada="C en una de las ocho etapas, fuera del laboratorio, la portada, los paneles, la vuelta y la grabación. Guarda la vista y pausa la voz.",
                        retorno="C o Esc restaura la referencia. Las flechas recorren cuatro vistas en círculo. R recorre la lectura. El cursor de 0 a 1 recorre columnas y pone el gráfico en pausa.",
                        transferencia="F5 abre un circuito independiente. Comienza en calibre desde las dos angiografías y en sensor desde las demás vistas. No transfiere medidas del caso."),
        catalogo=FUENTES, materiales=materiales, epigrafes=fragmentos,
        respaldo=[dict(ruta=p, sha256=huella(archivo(p))) for p in (FUENTES, FOTO, HEP, TRAZO, PDB)],
    )


def epigrafe(archivo, casos, identificador):
    e = next((x for x in casos["epigrafes"] if x["id"]==identificador), None)
    exigir(e, "No existe ese epígrafe")
    origen = next(m for m in casos["materiales"] if m["id"]==e["material"])
    fila = leer(archivo, FUENTES)[origen["indice"]]
    texto = next(f["texto"] for f in fila["fragmentos"] if f["id"]==identificador)
    return dict(epigrafe=e, texto=texto, material=origen, acceso_automatico_foto=False)


def consultar(casos, id_):
    """Una etapa, el acceso posible y los epígrafes que apuntan a ella."""
    res = dict(id=id_, indices=casos["indices"], proposito=casos["proposito"],
               epigrafes=[f for f in casos["epigrafes"] if f["paso"] == id_])
    if id_ == "heparina":
        return dict(res, evidencia=casos["anticoagulacion"], acceso=None)
    acceso = next((a for a in casos["accesos"] if a["id"] == id_), None)
    exigir(acceso, "Sin entrada directa de caso para " + id_)
    gong = acceso["lector"] == "gong"
    return dict(res, acceso=acceso, mandos=casos["navegacion"],
                evidencia=casos["registros" if gong else "imagenes_vyas"],
                foto_opcional=casos["fotografia"] if gong else None)

