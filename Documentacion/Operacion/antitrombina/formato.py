"""Contenedor binario little-endian de la escena 1TB6, sin ABI de Unreal."""
from __future__ import annotations

import struct
import zlib
from typing import NamedTuple

from estructura import requiere
import numpy as np

MAGIA=b"AST1TB6\x00"
VERSION=1
CAB=struct.Struct("<8s8I")
REFERENCIAS=struct.Struct("<3I")
INICIO=CAB.size+REFERENCIAS.size
VERTICE=np.dtype([("p","<f4",(3,)),("n","<i2",(3,)),("c","u1",(3,)),
                  ("grupo","u1"),("fuente","<u2")],align=False)
requiere(VERTICE.itemsize==24 and INICIO==52,"Tamaño de registro")

class Escena(NamedTuple):
    v: np.ndarray
    f: np.ndarray
    p: np.ndarray
    anclas: tuple
    counts: tuple

def suma(data):
    b=memoryview(data)
    return zlib.adler32(b[CAB.size:],zlib.adler32(b[:CAB.size-4]))

def codificar(mallas,identidad,planos,anclas):
    nv=sum(len(m.xyz) for m in mallas)
    nf=sum(len(m.caras) for m in mallas)
    nI,nT=len(mallas[0].xyz),len(mallas[1].xyz)
    nb=int((identidad[2][0]==2).sum())
    data=bytearray(INICIO+nv*24+nf*12+len(planos)*24)
    CAB.pack_into(data,0,MAGIA,VERSION,nv,nf,nI,nT,nb,len(planos),0)
    REFERENCIAS.pack_into(data,CAB.size,*anclas)
    verts=np.frombuffer(data,VERTICE,nv,INICIO)
    faces=np.frombuffer(data,"<u4",nf*3,INICIO+nv*24).reshape(-1,3)
    v0=f0=0
    for m,(grupos,ids) in zip(mallas,identidad):
        v1=v0+len(m.xyz)
        sub=verts[v0:v1]
        sub["p"]=m.xyz
        sub["n"]=np.rint(m.normales*32767).astype("<i2")
        sub["c"]=m.srgb
        sub["grupo"]=grupos
        sub["fuente"]=ids
        faces[f0:f0+len(m.caras)]=m.caras+v0
        f0+=len(m.caras)
        v0=v1
    tabla=np.frombuffer(data,"<f4",len(planos)*6,INICIO+nv*24+nf*12).reshape(-1,6)
    tabla[:]=planos
    struct.pack_into("<I",data,CAB.size-4,suma(data))
    return data

def abrir(data):
    requiere(INICIO<len(data)<=20_000_000,"Longitud del archivo")
    magia,version,nv,nf,na,nt,nb,npasos,control=CAB.unpack_from(data,0)
    requiere(magia==MAGIA and version==VERSION,"Versión de datos")
    requiere(3<=nv<=250000 and 1<=nf<=500000 and 2<=npasos<=1201,"Tamaño no previsto")
    requiere(0<na and 0<nt and 0<nb and na+nt+nb<nv,"Límites de las tres mallas")
    requiere(INICIO+nv*24+nf*12+npasos*24==len(data),"Tamaño incorrecto")
    requiere(control==suma(data),"Adler-32 del modelo")
    idx=REFERENCIAS.unpack_from(data,CAB.size)
    requiere(idx[0]<na<=idx[1]<na+nt<=idx[2]<na+nt+nb,"Índices de los rótulos")
    V=np.frombuffer(data,VERTICE,nv,INICIO)
    F=np.frombuffer(data,"<u4",nf*3,INICIO+nv*24).reshape(-1,3)
    P=np.frombuffer(data,"<f4",npasos*6,INICIO+nv*24+nf*12).reshape(-1,6)
    requiere(abs(V["p"]).max()<120 and np.isfinite(V["p"]).all(),"Coordenada inválida")
    ns=np.linalg.norm(V["n"].astype(np.float32)/32767.,axis=1)
    requiere(np.max(np.abs(ns-1.))<.001,"Normal no unitaria")
    inicio=0
    for grupo,(fin,n) in enumerate(((na,3271),(na+nt,2413),(na+nt+nb,278),(nv,293))):
        parte=V[inicio:fin]
        requiere((parte["grupo"]==grupo).all() and parte["fuente"].min()>=1
                 and parte["fuente"].max()<=n,"Referencia de procedencia inválida")
        inicio=fin
    requiere(F.max()<nv and (F[:,0]!=F[:,1]).all() and (F[:,1]!=F[:,2]).all()
             and (F[:,2]!=F[:,0]).all(),"Triángulo inválido")
    requiere(np.isfinite(P).all() and abs(P[:,:3]).max()<120 and 14<P[:,3].min()
             and P[:,3].max()<200 and abs(P[:,4:]).max()<85,"Cámara fuera de intervalo")
    return Escena(V,F,P,idx,(na,nt,nb))
