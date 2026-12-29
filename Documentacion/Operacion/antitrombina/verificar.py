"""Control reproducible de procedencia, geometría y formato de antitrombina.bin."""
from __future__ import annotations

import json
import re
import struct

from estructura import (BIN, RAIZ, HUELLAS, comprobar_distancias, huella, leer,
                        local, margen, marco, pico_memoria, requiere, unit)
margen(208)

import numpy as np
from camara import inclinacion, trayectoria, ROTULOS
from formato import abrir, CAB, INICIO, suma
from mallas import PASO, NIVEL, RADIO, campos_separados, muestrear, resolver_ambiguedad

def fallos(data):
    """Un fallo de validación debe impedir usar un archivo errado o truncado."""
    def rechazar(b):
        try:
            abrir(b)
        except ValueError:
            return True
        raise ValueError("El validador aceptó una copia dañada")
    pruebas=["truncado","longitud sobrante"]
    rechazar(memoryview(data)[:-44])
    rechazar(data+b" ")
    n=CAB.unpack_from(data)[2]
    for nombre,off,valor in (("magia",0,b"?"),("versión",8,b"\x04"),("integridad",36,b"\0\0\0\0"),
                             ("cantidad",12,b"\0\0\0\0"),("ancla",40,b"\xff"*4),
                             ("coordenada",INICIO,struct.pack("<f",float("nan"))),
                             ("normal",INICIO+12,b"\0"*6),("origen",INICIO+22,b"\0\0"),
                             ("índice",INICIO+24*n,b"\xff"*4),
                             ("cámara",len(data)-12,struct.pack("<f",float("inf")))):
        b=bytearray(data)
        b[off:off+len(valor)]=valor
        if off!=36:
            struct.pack_into("<I",b,36,suma(b))
        rechazar(b)
        pruebas.append(nombre)
    return pruebas

def aristas(sub):
    """Cada arista de cada superficie cerrada aparece en sentidos opuestos."""
    arr=sub[:,[0,1,1,2,2,0]].reshape(-1,2).astype(np.int64)
    ida=(arr[:,0]<<32)+arr[:,1]
    vuelta=(arr[:,1]<<32)+arr[:,0]
    ida.sort()
    vuelta.sort()
    requiere(np.array_equal(ida,vuelta) and (np.diff(ida)>0).all(),"Aristas sin pareja o duplicadas")
    return int(len(ida)//2)

def topologia(esc):
    V=esc.v["p"].astype(np.float64)
    N=esc.v["n"].astype(np.float64)/32767.
    ids=esc.v["grupo"]
    F=esc.f
    grupos=ids[F]
    requiere((grupos==grupos[:,:1]).all(),"Mezcla de superficies en una cara")
    totales=[]
    for k in range(4):
        f=F[grupos[:,0]==k]
        nv=int((ids==k).sum())
        ne=aristas(f)
        requiere(len(np.unique(f.ravel()))==nv,"Vértice sin usar")
        caras=np.cross(V[f[:,1]]-V[f[:,0]],V[f[:,2]]-V[f[:,0]])
        area=np.linalg.norm(caras,axis=1)*.5
        coseno=(unit(caras)*unit(N[f].sum(1))).sum(1)
        requiere(area.min()>1.e-5 and coseno.min()>0.,"Cara degenerada o invertida")
        unidades=np.unique(esc.v["fuente"][ids==k])
        if k>=2:
            n=278 if k==2 else 293
            requiere(len(unidades)==n and nv-ne+len(f)==2*n,"Átomo o varilla no recuperada")
            origen=esc.v["fuente"][f]
            requiere((origen==origen[:,:1]).all(),"Mezcla de átomos o enlaces")
        totales.append({"grupo":["antitrombina","trombina","bolas","varillas"][k],
                        "vertices":nv,"caras":len(f),"aristas":ne,
                        "coseno_normal_minimo":round(float(coseno.min()),5),
                        "area_minima_dibujo_A2":round(float(area.min()),6)})
    return totales

def geometria(A,T,B,E,esc):
    from scipy.spatial import cKDTree
    R=inclinacion()
    requiere(np.allclose(R.T@R,np.eye(3)) and abs(np.linalg.det(R)-1.)<1.e-10,"Rotación de exposición")
    V=esc.v["p"].astype(np.float64)@R
    indice=esc.v["grupo"]
    fuente=esc.v["fuente"].astype(np.int32)-1
    info={}
    for k,((g,lo),ms) in enumerate(zip(campos_separados(A,T),(A,T))):
        _,cambios,huecos=resolver_ambiguedad(g,NIVEL)
        ajenos=muestrear(g,V[indice!=k],lo,PASO)
        propios=muestrear(g,local(ms),lo,PASO)
        requiere(ajenos.max()<NIVEL and propios.min()>NIVEL,"Revisar intersección de envolventes")
        cerca=cKDTree(local(ms)).query(V[indice==k],workers=1)[0]
        asignada=np.linalg.norm(V[indice==k]-local(ms)[fuente[indice==k]],axis=1)
        requiere(np.max(asignada-cerca)<1.e-5,"Referencias de proteínas")
        info[["antitrombina","trombina"][k]]={"centros_dentro":len(propios),
            "vertices_ajenos_dentro":int((ajenos>=NIVEL).sum()),
            "correcciones_ambiguedad":cambios,"voxeles_internos_cerrados":huecos}
    maxe=0.
    for i,atomo in enumerate(B):
        v=V[(indice==2)&(fuente==i)]
        radio=RADIO[atomo.elemento]
        maxe=max(maxe,float(np.linalg.norm(v.mean(0)-local(B)[i])))
        requiere(np.max(abs(np.linalg.norm(v-local(B)[i],axis=1)-radio))<1.e-5,"Bola sin centro experimental")
    requiere(maxe<1.e-5,"Centro fuera de tolerancia")
    x=local(B)
    for i,(a,b) in enumerate(E):
        v=V[(indice==3)&(fuente==i)]
        # El eje de cada barra debe penetrar en las dos bolas que enlaza.
        for at in (a,b):
            requiere(np.linalg.norm(v-x[at],axis=1).min()<.09,"Barra separada del átomo")
        eje=unit(x[b]-x[a])
        d=(v-x[a])@eje
        requiere(d.min()>0 and d.max()<np.linalg.norm(x[b]-x[a]),"Barra fuera del enlace")
    info["maximo_error_centro_bolas_A"]=maxe
    return info

def etiquetas(esc,atomos):
    cpp=(RAIZ/"../../../Source/BodyDesign/AstraAntitrombina.cpp").read_text("utf-8-sig")
    orden=re.findall(r'E\.Rotulo\(V\[Cristal\.Ancla\[(\d)\]\],TEXT\("([^"]+)"\),([+-]1),([+.-]+\d+)\*AltoCM,0x([A-F\d]+)\);',cpp)
    en_cpp=[(int(i),s,int(d),float(y),int(c,16)) for i,s,d,y,c in orden]
    require=[(i,s,d,y,c) for i,_,d,y,s,c in ROTULOS]
    requiere(en_cpp==require,"Divergencia entre rótulos y vista de prueba")
    resultados=[]
    for (grupo,objetivo,_,_,titulo,tinte),idx,A in zip(ROTULOS,esc.anclas,atomos):
        v=esc.v[idx]
        requiere(int(v["grupo"])==grupo,"Ancla de otra estructura")
        d=np.linalg.norm(v["p"]@inclinacion()-objetivo)
        requiere(d<.18,"Revisar punto de referencia")
        atom=A[int(v["fuente"])-1]
        resultados.append({"rotulo":titulo,"vertice":int(idx),"fuente":atom.etiqueta(),
                            "color_sRGB":f"#{tinte:06X}"})
    return resultados

def main():
    data=BIN.read_bytes()
    esc=abrir(data)
    requiere(np.array_equal(esc.p,trayectoria()),"Trayectorias distintas")
    A,T,B,E=leer()
    info={"pdb":"1TB6","metodo":"Difracción de rayos X","resolucion_A":2.5,
          "sha256":{**{f.name:h for f,h in HUELLAS.items()},BIN.name:huella(BIN)},
          "bytes":len(data),"suma_adler32":f"{suma(data):08x}",
          "atomos":dict(zip(("I","H_y_L","B"),map(len,(A,T,B)))),
          "distancias":comprobar_distancias(A,T,B,E),
          "topologia":topologia(esc),"geometria":geometria(A,T,B,E,esc),
          "anclas":etiquetas(esc,(A,T,B)),
          "rechazos":fallos(data),"camara_muestras":len(esc.p),
          "origen_PDB_A":marco()[0].tolist(),
          "matriz_de_PDB_a_Unreal":(inclinacion()@marco()[1]).tolist()}
    out=RAIZ/"verificacion.json"
    assert json.loads(out.read_text("utf-8"))==info
    print("Verificada la geometría de",len(esc.v),"vértices y",len(esc.f),"caras")
    print("Controles de archivo dañado",len(info["rechazos"]),"/",len(info["rechazos"]))
    print("Pico del proceso",round(pico_memoria(),1),"MiB")
    print(out.name)

if __name__=="__main__":
    main()
