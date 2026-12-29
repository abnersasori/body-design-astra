"""Escoge anclas con visibilidad de superficie en la cámara real del corte."""
from verificar_hilio import extraer,inv,raiz
import numpy as np
import math
def preparar():
 ids=[*range(1140,1237),*[k for k in range(1954,2054) if inv[k]["centro"][0]>0.],2052,2054,2140]
 m,_=extraer(ids)
 ff=np.concatenate([v[0][v[2]] for v in m.values()])
 ns=np.concatenate([np.full(len(v[2]),k,dtype=int)for k,v in m.items()])
 return ff,ns
def perfil(a,b,f):
 s=max(0,min(1,(f-a)/(b-a)));return s*s*(3-2*s)
def camara(f):
 a=perfil(7.46,8.33,f);b=perfil(8.19,8.91,f)
 p=np.array([.46,-1.6,48.5]);h=22.92
 for t,q,l in [(a,(6.12,-2.62,46.65),12.43),(b,(9.52,-1.34,42.05),4.83)]:
    k=h*(l/h)**t
    p=np.array(q)+(p-q)*(k-l)/(h-l);h=k
 y=np.radians(90-6.7*a-15.8*b);v=np.radians(4.2+1.6*a-2.5*b)
 E=np.array([np.cos(y)*np.cos(v),np.sin(y)*np.cos(v),-np.sin(v)])
 R=np.array([-np.sin(y),np.cos(y),0.])
 U=np.cross(E,R)
 escala=451/(h*1.09*.958);focal=483/np.tan(np.radians(21))
 o=p-E*focal/escala
 return np.array([R,U,E]).T,p,o,focal,escala
def proyectar(x,f):
 e,p,o,c,s=camara(f)
 q=(x-o)@e;u=q[...,:2]/q[...,2:3]*np.array([c,-c])+[483.,262.]
 return u,q[...,2]
def rayo(u,prof,pt):
 a,b,c=u.transpose(1,0,2)
 v=pt-a;d=b-a;g=c-a
 cruz=lambda l,r:l[:,0]*r[:,1]-l[:,1]*r[:,0]
 den=cruz(d,g)
 den[np.abs(den)<1.e-7]=np.nan
 m=cruz(v,g)/den;n=cruz(d,v)/den
 ok=(m>=0)&(n>=0)&(m+n<=1)&(prof.min(axis=1)>0)
 ix=np.where(ok)[0]
 if not len(ix):return []
 bary=np.vstack([1-m[ix]-n[ix],m[ix],n[ix]]).T
 pesos=bary/prof[ix];z=1/pesos.sum(axis=1)
 return [(ix[j],pesos[j]*z[j])for j in np.argsort(z)]

def comprobar():
 import re
 import hashlib
 archivo=raiz/'Source/BodyDesign/AstraEntradaVenas.inl'
 bloque=archivo.read_text('utf-8-sig').split('void AcompanamientoArterial(')[1].split('void Guiar(')[0]
 assert hashlib.sha256(bloque.encode('utf8')).hexdigest()=='56aa061b4037be062e7f61d1e21528c9106ec6dbba2b932bba2748167a8bf729','Cambió la toma. Revisá las anclas, el movimiento y la proyección.'
 lista=re.findall(r'E\.Rotulo\(V\(([-\d.,]+)\),TEXT\("([^"]+)"\)',bloque)
 ids=[1236,2052,1183,1963,1140,1959]
 assert len(lista)==len(ids)
 puntos=np.array([list(map(float,a.split(','))) for a,_ in lista])
 m,ns=preparar()
 cuenta=np.zeros(len(lista),dtype=int)
 for f in np.r_[np.arange(7,9,.02),7.9899,7.99,8.3499,8.35,8.999]:
    u,z=proyectar(m,f)
    for j,v in enumerate(proyectar(puntos,f)[0]):
        if not ((j<2 and f<7.99)or(2<=j<4 and f<8.35)or(4<=j and f>=8.35)):continue
        assert 25<v[0]<941 and 42<v[1]<464,(f,v)
        cortes=rayo(u,z,v)
        assert cortes and ns[cortes[0][0]]==ids[j],(float(f),lista[j],ids[j])
        cuenta[j]+=1
 assert min(cuenta)>30
 for i,(_,titulo),n in zip(ids,lista,cuenta):print(i,titulo,n,'posiciones comprobadas')
 print('Total',int(sum(cuenta)),'intersecciones de referencia.')
if __name__=='__main__':comprobar()

