"""python -B generar.py [--descargar] [--comparar]"""
from __future__ import annotations

import argparse
import hashlib

from estructura import (BIN, RAIZ, comprobar_distancias, leer, local, margen,
                        pico_memoria, provision, requiere)

def procedencia(mallas,A,T,B,E):
    import numpy as np
    from scipy.spatial import cKDTree
    from mallas import esfera_base
    ids=[]
    for i,x in enumerate((A,T)):
        # En las envolventes, el átomo más cercano da una referencia reproducible.
        atom=cKDTree(local(x)).query(mallas[i].xyz,workers=1)[1]
        ids.append((np.full(len(atom),i,np.uint8),atom+1))
    n=len(esfera_base()[0])
    k=(len(mallas[2].xyz)-n*len(B))//len(E)
    grupos=np.repeat(np.array([2,3],np.uint8),[n*len(B),k*len(E)])
    refs=np.concatenate((np.repeat(np.arange(1,len(B)+1),n),np.repeat(np.arange(1,len(E)+1),k)))
    ids.append((grupos,refs))
    return ids

def generar():
    from mallas import datos
    from camara import anclas,inclinacion,trayectoria
    from formato import abrir,codificar
    A,T,B,E=leer()
    comprobar_distancias(A,T,B,E)
    mallas,info=datos(A,T,B,E)
    ids=procedencia(mallas,A,T,B,E)
    camino=trayectoria()
    puntos=anclas(mallas)
    R=inclinacion()
    orientadas=[m._replace(xyz=m.xyz@R.T,normales=m.normales@R.T) for m in mallas]
    data=codificar(orientadas,ids,camino,puntos)
    obj=abrir(data)
    for n,ms in zip(("Antitrombina","Trombina","SR123781"),mallas):
        print(n,len(ms.xyz),"vértices y",len(ms.caras),"triángulos")
    for i,a in enumerate(obj.anclas):
        v=obj.v[a]
        m=(A,T,B)[i][int(v["fuente"])-1]
        print("Ancla",i,a,m.etiqueta(),v["p"].round(3))
    print("SHA-256",hashlib.sha256(data).hexdigest(),len(data),"bytes")
    return data

def main():
    parser=argparse.ArgumentParser(description="Geometría de 1TB6 para Anatomy Astra")
    parser.add_argument("--descargar",action="store_true",help="Reponer originales ausentes desde RCSB")
    parser.add_argument("--comparar",action="store_true",help="Comprobar la copia existente sin editarla")
    args=parser.parse_args()
    margen(210)
    provision(args.descargar)
    data=generar()
    if args.comparar:
        requiere(BIN.read_bytes()==data,"La copia de distribución difiere")
        print("Mismos bytes en la copia existente")
    else:
        tmp=BIN.with_suffix(".bin.nuevo")
        tmp.write_bytes(data)
        tmp.replace(BIN)
        print("Generado",BIN.name)
    print("Pico de memoria del proceso",round(pico_memoria(),1),"MiB")

if __name__=="__main__":
    main()
