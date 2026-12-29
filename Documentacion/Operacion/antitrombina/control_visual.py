"""Comprueba la lectura de las dos tomas sin abrir el motor ni usar la GPU."""
from __future__ import annotations

import argparse
import json
from estructura import BIN, RAIZ, leer, local, margen, pico_memoria, requiere
margen(155)

from camara import Proyeccion, inclinacion, muestra, ROTULOS
from formato import abrir
from proyeccion import placas, raster
import numpy as np

CONFIGURACIONES=((1080,True),(1200,True),(1080,False),(1200,False))
INSTANTES=(2.,2.83,3.,3.30,3.38,3.55,3.72,3.78,3.95)

def tipo(h,cine):
    return ("cine" if cine else "app")+(" 16:9" if h==1080 else " 16:10")

def seleccion(f,num):
    # Se requiere ver los dos extremos durante la presentación y los contactos
    # del extremo nombrado en el detalle correspondiente.
    if f<=3.00 or f>=3.94 or 3.54<=f<=3.555:
        return [0,1,2],np.ones(len(num),bool)
    if 3.295<=f<=3.39:
        return [0,2],num<=5
    if 3.72<=f<=3.79:
        return [1,2],num>=14
    return [2],np.zeros(len(num),bool)

def pantalla(esc,h,cine,B):
    P=esc.v["p"]
    ids=list(esc.anclas)
    pos=local(B)@inclinacion().T
    num=np.array([b.numero for b in B])
    margenes=[]
    ancho=[]
    puntos=[]
    encuadres=[]
    for f in np.linspace(2.,4.,401):
        pr=Proyeccion(muestra(esc.p,f),w=1920,h=h,cine=cine)
        pt=pr.proyectar(P[ids])
        labels,sel=seleccion(f,num)
        for i in labels:
            x,y,_=pt[i]
            d=min(x-8.,pr.pw-7.-x,y-9.,pr.ph-51.-y)
            requiere(d>=0.,f"Ancla {i} fuera del panel en {f}, {tipo(h,cine)}")
            margenes.append(d)
        cuerpo=pr.proyectar(pos)
        if sel.any():
            x,y,_=cuerpo[sel].T
            k=min(x.min(),pr.pw-x.max(),y.min(),pr.ph-48.-y.max())
            puntos.append(k)
            requiere(k>=4.,f"Centro de un átomo bajo el pie o recortado en {f}, {tipo(h,cine)}, margen {k:.2f}")
        if f in (2.,2.15,2.25):
            xp,yp,_=pr.proyectar(P).T
            m=min(xp.min(),pr.pw-xp.max(),yp.min(),pr.ph-48.-yp.max())
            requiere(m>=0.,f"Silueta inicial recortada en {f}, {tipo(h,cine)}, margen {m:.2f}")
            ancho.append(float(np.ptp(xp)/pr.pw))
            encuadres.append(m)
    return {"formato":tipo(h,cine),"muestras":401,
            "margen_minimo_anclas_requeridas":round(float(min(margenes)),2),
            "margen_minimo_centros_requeridos":round(float(min(puntos)),2),
            "margen_inicial_cuerpos":round(float(min(encuadres)),2),
            "fraccion_ancho_inicial":round(ancho[0],4)}

def oclusion(esc,h,cine,f,B,escala):
    pr=Proyeccion(muestra(esc.p,f),w=1920,h=h,cine=cine)
    num=np.array([b.numero for b in B])
    requeridos,objetivo=seleccion(f,num)
    xy,inv,ids,_=raster(esc,pr,escala)
    grupo=esc.v["grupo"][esc.f[np.maximum(ids,0),0]]
    grupo[ids<0]=255
    señales=[]
    cuadros=placas(esc,pr)
    puntos=pr.proyectar(local(B)@inclinacion().T)
    for i,x,y,z,b,w,yt,texto,tinte,lado in cuadros:
        sx,sy=round(x*escala),round(y*escala)
        zona=np.s_[sy-1:sy+2,sx-1:sx+2]
        visible=np.isin(grupo[zona],[i] if i<2 else [2,3])
        error=np.min(np.abs(z-1./np.maximum(inv[zona],1.e-7))[visible],initial=1.e6)
        requiere(error<.70,f"Ancla {texto} oculta en {f}, {tipo(h,cine)}, delta {error:.2f} Å")
        señales.append(i)
        px,py=puntos[objetivo,:2].T
        cubierto=(px>b-1.)&(px<b+w+1.)&(abs(py-yt)<18.)
        requiere(not np.any(cubierto),f"El rótulo {texto} cubre el detalle en {f} de {tipo(h,cine)}")
    requiere(set(requeridos)<=set(señales),"Rótulo necesario ausente")
    ref=esc.v["fuente"][esc.f[ids[grupo==2],0]]
    ta=np.bincount(ref,minlength=len(B)+1)[1:][objetivo]
    report={"frase":f,"rotulos":sorted(señales),"centros_en_foco":len(ta),
            "bolas_con_pixeles_visibles":int((ta>0).sum())}
    if len(ta):
        require=0.9 if f<=3. or f>=3.94 else 0.94
        requiere((ta>0).mean()>=require,f"Revisar visibilidad de la cadena en {f}")
    return report

def main():
    parser=argparse.ArgumentParser()
    parser.add_argument("--rapido",action="store_true",help="Revisar solo los límites de encuadre")
    args=parser.parse_args()
    esc=abrir(BIN.read_bytes())
    _,_,B,_=leer()
    info=[]
    for h,cine in CONFIGURACIONES:
        registro=pantalla(esc,h,cine,B)
        print(registro,flush=True)
        if not args.rapido:
            registro["pruebas_z"]=[oclusion(esc,h,cine,f,B,.62) for f in INSTANTES]
        info.append(registro)
    if not args.rapido:
        destino=RAIZ/"control"
        destino.mkdir(exist_ok=True)
        (destino/"cobertura.json").write_text(json.dumps(info,indent=2,ensure_ascii=False)+"\n","utf-8")
    print("Pico del proceso",round(pico_memoria(),1),"MiB")

if __name__=="__main__":
    main()
