"""Control de encuadre por CPU. Evalúa el mismo .bin de Unreal.

No es una captura de pantalla del motor. Las luces, fuentes, cajas y fondo se
aproximan para revisar posiciones, oclusiones y orden a resolución moderada.
"""
from __future__ import annotations

import argparse
from pathlib import Path

from estructura import BIN, RAIZ, margen, pico_memoria, requiere, unit
margen(155)
from camara import Proyeccion, ROTULOS, muestra
from formato import abrir
import numpy as np


def acotar(esc,pr,escala):
    xy=pr.proyectar(esc.v["p"]).astype(np.float32)
    xy[:,:2]*=escala
    width,height=round(pr.pw*escala),round(pr.ph*escala)
    F=esc.f
    x,y=xy[:,0],xy[:,1]
    # Orientación exterior antes de invertir el orden para el índice de Unreal.
    a,b,c=F.T
    cross=(x[b]-x[a])*(y[c]-y[a])-(y[b]-y[a])*(x[c]-x[a])
    xmin=np.ceil(x[F].min(1)).astype(np.int32).clip(0)
    xmax=np.floor(x[F].max(1)).astype(np.int32).clip(None,width-1)
    ymin=np.ceil(y[F].min(1)).astype(np.int32).clip(0)
    ymax=np.floor(y[F].max(1)).astype(np.int32).clip(None,height-1)
    usar=(xmin<=xmax)&(ymin<=ymax)&(cross>1.e-5)
    return xy,np.flatnonzero(usar).astype(np.int32),xmin,xmax,ymin,ymax,cross,width,height

def pesos(xy,F,cross,t,x,y):
    a,b,c=F[t].T
    xa,ya,z=xy[a].T
    xb,yb,w=xy[b].T
    xc,yc,h=xy[c].T
    dx=x-xa
    dy=y-ya
    v=((yc-ya)*dx-(xc-xa)*dy)/cross[t]
    r=((xb-xa)*dy-(yb-ya)*dx)/cross[t]
    return (1.-v-r)/z,v/w,r/h

def raster(esc,pr,escala):
    margen(102)
    xy,caras,xmin,xmax,ymin,ymax,cross,w,h=acotar(esc,pr,escala)
    inv=np.zeros(w*h,np.float32)
    ids=np.full(w*h,-1,np.int32)
    nx=xmax-xmin+1
    count=nx[caras]*(ymax[caras]-ymin[caras]+1)
    cum=np.cumsum(count,dtype=np.int64)
    inicio=0
    tope=0
    while inicio<len(caras):
        fin=max(inicio+1,np.searchsorted(cum,tope+100_000,side="right"))
        rep=count[inicio:fin]
        t=np.repeat(caras[inicio:fin],rep)
        ind=np.arange(len(t),dtype=np.int32)-np.repeat((cum[inicio:fin]-rep-tope).astype(np.int32),rep)
        x=xmin[t]+ind%nx[t]
        y=ymin[t]+ind//nx[t]
        A,B,C=pesos(xy,esc.f,cross,t,x.astype(np.float32),y.astype(np.float32))
        dentro=(A>=-1e-7)&(B>=-1e-7)&(C>=-1e-7)
        direccion=(x+y*w)[dentro]
        idt=t[dentro]
        zi=(A+B+C)[dentro]
        np.maximum.at(inv,direccion,zi)
        gano=inv[direccion]==zi
        ids[direccion[gano]]=idt[gano]
        inicio=fin
        tope=cum[fin-1]
    return xy,inv.reshape(h,w),ids.reshape(h,w),cross

def luz(base,n,V):
    """Aproximación de los tres faros del visor sobre una malla neutra."""
    def dot(x,y):
        return (x*y).sum(1,keepdims=True)
    X=unit(np.stack((V[:,1],-V[:,0],np.zeros(len(V))),axis=1))
    Y=unit(np.cross(X,V))
    base=base*np.array([[.81,.787,.775]],np.float32)
    out=base*np.array([[.148,.131,.13]],np.float32)
    nv=np.maximum(.02,dot(n,V))
    for a,b,c,p,rug,tinte in ((.94,.74,-.72,1.1,.33,[1.02,.974,.917]),
                               (.15,.32,1.,.4,.42,[.68,.83,1.]),
                               (-.51,.96,.32,.84,.355,[1.,.83,.74])):
        L=unit(a*V+b*Y+c*X)
        H=unit(L+V)
        nl=dot(n,L)
        dl=nl.clip(0.,1.)
        nh=dot(n,H).clip(0.,1.)
        hv=dot(H,V).clip(0.,1.)
        a2=rug**4
        d=a2/np.maximum(1.e-6,np.pi*(nh*nh*(a2-1.)+1.)**2)
        k=(rug+1.)**2/8.
        vis=.25/np.maximum(.015,(nv*(1.-k)+k)*(dl*(1.-k)+k))
        spec=np.minimum(d*vis*(.026+.974*(1-hv)**5),1.)
        matiz=np.array([[.36,.21,.17]],np.float32)
        dif=((nl+matiz)/(1.+matiz)).clip(0.,1.)
        out+=np.asarray(tinte,np.float32)*p*(base*dif*.78+dl*spec)
    out+=base*np.array([[.2,.05,.026]],np.float32)*(1.-nv).clip(0.,1.)**3
    iluminado=out*np.array([[.98,1.05,1.095]],np.float32)*1.22
    return np.rint(np.power(iluminado.clip(0,1),1./2.2)*255.).astype(np.uint8)

def color(esc,pr,buffers):
    xy,inv,ids,cross=buffers
    w=ids.shape[1]
    destino=np.zeros((ids.size,3),np.uint8)
    fondo=np.linspace(.01,.69,w)
    fondo=np.column_stack([fondo*14+1,fondo*18+3,fondo*24+5]).astype(np.uint8)
    destino[:]=np.tile(fondo,(ids.shape[0],1))
    valido=np.flatnonzero(ids.ravel()>=0)
    ns=esc.v["n"].astype(np.float32)/32767.
    c=esc.v["c"].astype(np.float32)/255.
    linear=np.where(c<.04045,c/12.92,((c+.055)/1.055)**2.4)
    cs=np.rint(linear*255.)/255.
    direccion=pr.ojo.astype(np.float32)
    for inicio in range(0,len(valido),32000):
        k=valido[inicio:inicio+32000]
        t=ids.ravel()[k]
        p=pesos(xy,esc.f,cross,t,(k%w).astype(np.float32),(k//w).astype(np.float32))
        q=np.column_stack(p)/inv.ravel()[k,None]
        f=esc.f[t]
        def promedio(v):
            return (v[f]*q[:,:,None]).sum(1)
        normal=unit(promedio(ns))
        ojo=unit(direccion-promedio(esc.v["p"]))
        destino[k]=luz(promedio(cs),normal,ojo)
    return destino.reshape(ids.shape+(3,))

def tipografia(px):
    from PIL import ImageFont
    for f in ("arialbd.ttf","DejaVuSans-Bold.ttf"):
        try:
            return ImageFont.truetype(f,px)
        except OSError:
            pass
    return ImageFont.load_default(size=px)

def placas(esc,pr):
    anclas=pr.proyectar(esc.v["p"][list(esc.anclas)])
    medidor=tipografia(49 if pr.cine else 48)
    cajas=[]
    for lado in (-1,1):
        tmp=[]
        for (i,_,d,alto,titulo,tinte),(x,y,z) in zip(ROTULOS,anclas):
            if d!=lado or x<8. or x>pr.pw-7 or y<9. or y>pr.ph-51.:
                continue
            ancho=np.clip(medidor.getlength(titulo)/3+24.,58.,pr.pw*.304)
            izquierda=16. if lado<0 else pr.pw-ancho-16.
            tmp.append((i,x,y,z,izquierda,ancho,y-alto*pr.ph,titulo,tinte,lado))
        tmp.sort(key=lambda dato:dato[2])
        bajo=pr.ph-73.
        sep=min(48.,(bajo-31.)/max(1,len(tmp)-1))
        anterior=31.-sep
        for j,(i,x,y,z,b,w,yt,titulo,tinte,d) in enumerate(tmp):
            anterior=np.clip(yt,anterior+sep,bajo-(len(tmp)-1-j)*sep)
            cajas.append((i,x,y,z,b,w,anterior,titulo,tinte,d))
    return cajas

def rotular(im,esc,pr,escala):
    from PIL import ImageDraw
    d=ImageDraw.Draw(im)
    font=tipografia(round((16.4 if pr.cine else 16.)*escala))
    def p(x,y):
        return round(x*escala),round(y*escala)
    for i,x,y,z,b,w,yt,titulo,tinte,lado in placas(esc,pr):
        rgb=tuple((tinte>>r)&255 for r in (16,8,0))
        punta=b+w if lado<0 else b
        d.line([p(x,y),p(punta,yt)],(4,8,13),width=max(1,round(3.*escala)))
        d.line([p(x,y),p(punta,yt)],rgb,width=max(1,round(1.15*escala)))
        d.ellipse([p(x-3.4,y-3.4),p(x+3.4,y+3.4)],rgb,outline=(4,8,13),width=1)
        d.rectangle([p(b,yt-17),p(b+w,yt+17)],(7,20,32))
        banda=b if lado<0 else b+w-3
        d.rectangle([p(banda,yt-17),p(banda+3.,yt+17)],rgb)
        d.text(p(b+10.,yt),titulo,fill=(238,248,251),font=font,anchor="lm")
    font=tipografia(max(8,round(14.*escala)))
    d.text(p(17.,pr.ph-23.),"1TB6   ·   Proyección de control",fill=(175,204,214),font=font,anchor="lm")
    # El tamaño de referencia corresponde al plano del centro de cámara.
    x=pr.pw-156.
    y=pr.ph-23.
    ancho=10.*pr.ph/pr.h
    if ancho>141.:
        ancho/=2.
        titulo="0,5 nm"
    else:
        titulo="1 nm"
    x=pr.pw-ancho-30.
    d.line([p(x,y),p(x+ancho,y)],fill=(195,226,232),width=2)
    for xx in (x,x+ancho):
        d.line([p(xx,y-4),p(xx,y+4)],fill=(195,226,232),width=2)
    d.text(p(x-12.,y),titulo,fill=(195,226,232),font=font,anchor="rm")

def proyectar(esc,f,escala,cine=True,ratio16_10=False):
    from PIL import Image
    plano=muestra(esc.p,f)
    pr=Proyeccion(plano,h=1200 if ratio16_10 else 1080,cine=cine)
    buffers=raster(esc,pr,escala)
    im=Image.fromarray(color(esc,pr,buffers))
    rotular(im,esc,pr,escala)
    return im

def main():
    parser=argparse.ArgumentParser(description="Proyecciones geométricas de 1TB6")
    parser.add_argument("frases",nargs="*",type=float,default=[2.,2.65,3.0,3.30,3.53,3.72,3.98])
    parser.add_argument("--app",action="store_true")
    parser.add_argument("--alto",action="store_true",help="Relación 16:10")
    parser.add_argument("--escala",type=float,default=1.)
    args=parser.parse_args()
    requiere(.25<=args.escala<=1.2,"Escala de revisión")
    esc=abrir(BIN.read_bytes())
    salida=RAIZ/"control"
    salida.mkdir(exist_ok=True)
    for f in args.frases:
        requiere(2.<=f<=4.,"Frase local entre 2 y 4")
        im=proyectar(esc,f,args.escala,not args.app,args.alto)
        ruta=salida/(("app_" if args.app else "cine_")+("16x10_" if args.alto else "")+f"{f:.3f}.png")
        im.save(ruta,compress_level=4)
        print(ruta.name," · ",round(pico_memoria(),1),"MiB",flush=True)
        im.close()

if __name__=="__main__":
    main()
