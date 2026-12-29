"""Cámara en Å y grados. Las seis columnas se muestrean en antitrombina.bin."""
from __future__ import annotations

from estructura import requiere
import numpy as np

# Frase local y posición física orientativa respecto de la cadena SR123781.
# El anfitrión aplica el giro y el zoom manual después de esta propuesta.
#    frase   x      y      z      alto   giro   elevación
CLAVES=(
    (2.000,   0.0,  -3.2,   -0.9,  122.,   16.1,   8.0),
    (2.460,  -7.0,  -3.5,   -0.8,  113.,   14.8,   6.2),
    (2.970, -16.0,  -1.4,   -1.0,   77.,    9.8,   1.0),
    (3.155, -20.0, -10.5,   -6.3,   57.,    7.5,  -6.7),
    (3.295, -21.0, -15.6,  -11.4,   48.,    7.2, -13.8),
    (3.388, -21.0, -15.5,  -11.3,   47.,    9.0, -15.1),
    (3.547, -21.0,  -1.7,   -1.8,   69.,   13.6,  -0.7),
    (3.721, -19.0,  17.5,    7.2,   44.,   20.3,  14.4),
    (3.790, -18.0,  17.6,    7.2,   44.,   20.5,  15.4),
    (3.950, -13.0,   1.1,    0.6,   81.,   12.5,   4.6),
    (4.000, -11.0,  -0.1,    0.3,   85.,   11.3,   3.8),
)
DURACIONES=(4.260667,9.945250)
NUM_PLANOS=401

# Los tres rótulos conservan índice y ancla a lo largo de la reproducción.
# Índice de malla, posición buscada (x,y,z) SOBRE la malla, lado, desfase,
# título e identificador sRGB. La posición final es un vértice real del .bin.
ROTULOS=(
    (0,(-26.382,-23.120,-6.294),-1,+.130,"Antitrombina",0x72E9D1),
    (1,(-22.982, 28.120, 2.119),+1,+.065,"Trombina",0xFFB574),
    (2,(-20.565,  3.518,-6.333),+1,-.145,"Mimético SR123781",0xD0BDFF),
)

def inclinacion():
    # Giro común de presentación. No modifica distancias ni contactos.
    seno,coseno=np.sin(np.deg2rad(10.)),np.cos(np.deg2rad(10.))
    return np.array([[1.,0.,0.],[0.,coseno,-seno],[0.,seno,coseno]])

def trayectoria():
    """Hermite monótono por coordenada en tiempo de clase, sin sobrepaso."""
    claves=np.array(CLAVES,dtype=np.float64)
    requiere(np.all(np.diff(claves[:,0])>0),"Orden de cámara")
    reloj=lambda x:np.interp(x,[2.,3.,4.],np.cumsum([0.,*DURACIONES]))
    t=reloj(claves[:,0])
    V=claves[:,1:]
    a=np.diff(V,axis=0)/np.diff(t)[:,None]
    deriv=np.zeros_like(V)
    for i in range(1,len(t)-1):
        cambia=a[i-1]*a[i]>0
        ant,sig=t[i]-t[i-1],t[i+1]-t[i]
        w1=2*sig+ant
        w2=sig+2*ant
        deriv[i,cambia]=(w1+w2)/(w1/a[i-1,cambia]+w2/a[i,cambia])
    resultado=[]
    for s in reloj(np.linspace(2.,4.,NUM_PLANOS)):
        j=int(np.clip(np.searchsorted(t,s)-1,0,len(t)-2))
        dt=t[j+1]-t[j]
        u=(s-t[j])/dt
        interp=V[j]+u*u*(3.-2.*u)*(V[j+1]-V[j])
        interp+=dt*u*(1-u)*((1-u)*deriv[j]-u*deriv[j+1])
        resultado.append(interp)
    return np.asarray(resultado,dtype="<f4")

def muestra(planos,frase):
    n=len(planos)-1
    s=np.clip((float(frase)-2.)*.5,0.,1.)*n
    i=min(n-1,int(s))
    return planos[i].astype(float)+(s-i)*(planos[i+1].astype(float)-planos[i])

def anclas(mallas):
    offset=0
    resultado=[]
    for m,(j,pos,_,_,_,_) in zip(mallas,ROTULOS):
        requiere(j==len(resultado),"Rótulos en otro orden")
        dist=((m.xyz-np.array(pos))**2).sum(1)
        resultado.append(offset+int(np.argmin(dist)))
        offset+=len(m.xyz)
    return resultado

class Proyeccion:
    """Reproduce la matriz descentrada de AstraOperacionVista.cpp."""
    def __init__(self,plano,w=1920,h=1080,cine=True):
        escala=min(w/1480.,h/900.)
        self.ancho=w/escala
        self.alto=h/escala
        self.pw=.546*self.ancho
        self.ph=self.alto-(157. if cine else 251.)
        self.top=69. if cine else 92.
        self.px=self.pw*.5
        self.py=self.top+self.ph*.5
        self.cine=cine
        self.focal=.5*self.ancho/np.tan(np.deg2rad(21.))
        self.c=np.asarray(plano[:3],dtype=float)
        self.h=plano[3]*max(1.,self.ph*1.04/self.pw)
        g,e=np.deg2rad(plano[4:])
        cg,sg,ce,se=np.cos(g),np.sin(g),np.cos(e),np.sin(e)
        self.base=np.array([[ce*cg,ce*sg,-se],[-sg,cg,0.],[se*cg,se*sg,ce]])
        v=np.array([1.,(self.px-.5*self.ancho)/self.focal,(.5*self.alto-self.py)/self.focal])
        self.ojo=self.c-v@self.base*(self.focal*self.h/self.ph)

    def proyectar(self,V):
        y=(V-self.ojo)@self.base.T
        d=y[:,0]
        requiere(d.min()>0,"Cruce de plano cercano")
        # x,y en el panel izquierdo, con origen en la esquina superior del panel.
        x=.5*self.ancho +self.focal*y[:,1]/d
        z=.5*self.alto-self.focal*y[:,2]/d-self.top
        return np.column_stack((x,z,d))
