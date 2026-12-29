"""Envolventes de proteínas y mimético de bolas y varillas para 1TB6.

Una sola escala en Å. La nube gaussiana y los radios de representación
son recursos de dibujo. No calculan densidad electrónica ni afinidad.
"""
from __future__ import annotations

from typing import NamedTuple

from estructura import local, margen, requiere, unit

margen(208)

import numpy as np
from scipy import ndimage as ndi
from scipy.spatial import cKDTree


class Malla(NamedTuple):
    xyz: np.ndarray
    normales: np.ndarray
    srgb: np.ndarray
    caras: np.ndarray


# Parámetros de dibujo exclusivamente, en Å salvo indicación.
PASO=0.84
NIVEL=0.40
CIERRE=1.80
SIGMA={"C":1.03,"N":0.97,"O":0.945,"S":1.095}
RADIO={"C":0.55,"O":0.506,"S":0.673}
RADIO_BARRA=0.231

def unir(mallas):
    offsets=np.cumsum([0]+[len(m.xyz) for m in mallas])
    xyz,n,col=(np.concatenate([m[k] for m in mallas]) for k in range(3))
    f=np.concatenate([m.caras+int(o) for m,o in zip(mallas,offsets)])
    return Malla(xyz,n,col,f.astype(np.int32))

def campo(A,paso=PASO):
    """Suma radial local en tres dimensiones. Sin completar tramos ausentes."""
    pos=local(A)
    margen(110)
    h=5
    lo=np.floor(pos.min(0)/paso).astype(int)-h-2
    hi=np.ceil(pos.max(0)/paso).astype(int)+h+2
    tam=np.prod(hi-lo+1)
    requiere(1000<tam<2_000_000,"Volumen del campo inesperado")
    g=np.zeros(hi-lo+1,np.float32)
    ventana=np.arange(-h,h+1)
    for a,x in zip(A,pos/paso-lo):
        k=np.rint(x).astype(int)
        escala=-0.5*(paso/SIGMA[a.elemento])**2
        u,v,w=np.exp(escala*((k-x)[:,None]+ventana)**2)
        region=tuple(slice(c-h,c+h+1) for c in k)
        g[region]+=u[:,None,None]*v[None,:,None]*w[None,None,:]
    # Cierre geométrico de orificios subvisuales en la envolvente. Al tomar
    # el máximo, la superficie sigue el relieve expuesto de los átomos.
    r=int(np.ceil(CIERRE/paso))
    k=np.indices((2*r+1,)*3)-r
    esfera=(k*k).sum(0)<=(CIERRE/paso)**2
    cerrado=ndi.binary_closing(g>NIVEL,structure=esfera)
    suave=ndi.gaussian_filter(cerrado.astype(np.float32),.72)
    np.maximum(g,NIVEL+(suave-.5),out=g)
    return g,lo*paso

def resolver_ambiguedad(g,nivel):
    """Resuelve patrones de esquina ambiguos sin cambiar los átomos."""
    dentro=g>nivel
    corregidas=0
    for _ in range(15):
        cambio=False
        for k in range(3):
            cara=np.moveaxis(dentro,k,0)
            a=(((cara[:,1:,1:]==cara[:,:-1,:-1])&
                (cara[:,1:,:-1]==cara[:,:-1,1:]))&
                (cara[:,1:,1:]!=cara[:,1:,:-1]))
            if not a.any():
                continue
            cambio=True
            vals=np.moveaxis(g,k,0)
            for i,j,p in zip(*np.nonzero(a)):
                c=vals[i,j:j+2,p:p+2]
                m=c>nivel
                if m[0,0]==m[1,1] and m[0,1]==m[1,0] and m[0,0]!=m[0,1]:
                    # Añadir solo el vértice exterior de mayor contribución.
                    s,t=np.unravel_index(np.where(m,-1,c).argmax(),(2,2))
                    c[s,t]=nivel+.028
                    cara[i,j+s,p+t]=True
                    corregidas+=1
        if not cambio:
            break
    else:
        raise ValueError("Ambigüedad superficial sin resolver")
    solo=ndi.binary_fill_holes(dentro)
    # Suprime las cavidades internas cerradas. Las hendiduras abiertas permanecen.
    g[solo&~dentro]=nivel+.028
    num=int(ndi.label(solo)[1])
    requiere(num==1,"La envolvente se fragmenta, revisar umbral")
    return solo,corregidas,int((solo&~dentro).sum())

def red(g,dentro,paso,lo,nivel):
    """Surface nets con una celda por vértice y una cara por cruce de arista."""
    st=np.array(dentro.strides,np.int32)//dentro.itemsize
    puntos=[]
    quads=[]
    for i in range(3):
        j,k=(i+1)%3,(i+2)%3
        antes=[slice(None)]*3
        despues=antes.copy()
        antes[i]=slice(None,-1)
        despues[i]=slice(1,None)
        cruce=dentro[tuple(antes)]!=dentro[tuple(despues)]
        ix=np.nonzero(cruce)
        p=np.column_stack(ix).astype(np.int32)
        origen=p@st
        a=g[tuple(antes)][ix]
        b=g[tuple(despues)][ix]
        r=p.astype(np.float64)
        r[:,i]+=(nivel-a)/(b-a)
        puntos.append(r)
        q=origen[:,None]+np.array([-st[j]-st[k],-st[k],0,-st[j]],np.int32)
        q[a<nivel]=q[a<nivel,::-1]
        quads.append(q)
    grupos=np.concatenate(quads)
    P=np.concatenate(puntos)
    keys,indices=np.unique(grupos.ravel(),return_inverse=True)
    q=indices.astype(np.int32).reshape(-1,4)
    C=np.column_stack(np.unravel_index(keys,dentro.shape))+.5
    count=np.bincount(q.ravel())
    cent=np.column_stack([np.bincount(q.ravel(),weights=np.repeat(k,4)) for k in P.T])/count[:,None]
    V=.88*cent+.12*C
    # Un filtrado tangencial leve reduce el dibujo de la rejilla.
    vec=np.roll(q,-1,axis=1).ravel()
    for peso in (.29,.19):
        prom=np.column_stack([np.bincount(q.ravel(),weights=k[vec]) for k in V.T])/count[:,None]
        V+=peso*(prom-V)
    # La diagonal corta evita triángulos alargados y concavidades falsas.
    diag1=((V[q[:,0]]-V[q[:,2]])**2).sum(1)
    diag2=((V[q[:,1]]-V[q[:,3]])**2).sum(1)
    q[diag1>diag2]=np.roll(q[diag1>diag2],-1,axis=1)
    F=q[:,[0,1,2,0,2,3]].reshape(-1,3)
    V=lo+V*paso
    normal=np.cross(V[F[:,1]]-V[F[:,0]],V[F[:,2]]-V[F[:,0]])
    normales=unit(np.column_stack([np.bincount(F.ravel(),weights=np.repeat(k,3)) for k in normal.T]))
    return V,normales,F

def muestrear(campo,xyz,lo,paso):
    return ndi.map_coordinates(campo,((xyz-lo)/paso).T,order=1,mode="constant",cval=0)

def color_piel(dentro,lo,paso,V,N,A,B,AT):
    """Oclusión suave y un matiz distinto para los sitios próximos al mimético."""
    prom=ndi.gaussian_filter(dentro.astype(np.float32),1.98/paso,mode="constant")
    # Oclusión estimada en los bordes de la propia superficie.
    ambiente=muestrear(prom,V+N*1.15,lo,paso)
    fondo=np.clip((ambiente-.075)/.52,0.,1.)
    # La variación suave de tono sigue la forma, sin color por carga o potencial.
    color_ext=np.array([74.,204.,178.] if AT else [241.,154.,78.])
    color_int=np.array([17.,86.,103.] if AT else [132.,48.,39.])
    tono=color_ext+(color_int-color_ext)*fondo[:,None]**0.78
    # Solo zonas de proteína con pares de átomos observados a <=3.5 Å.
    sonda=cKDTree(local(B))
    dist=sonda.query(local(A),workers=1)[0]
    sitios=local(A)[dist<=3.5]
    cerca=cKDTree(sitios).query(V,workers=1)[0]
    factor=np.exp(-.5*(cerca/2.1)**2)*.78
    resalte=np.array([154.,252.,214.] if AT else [255.,207.,96.])
    tono+=(resalte-tono)*factor[:,None]
    # La sombra de proximidad se ancla a la estructura, no al visor.
    d=sonda.query(V+.45*N,workers=1)[0]
    sombra=np.exp(-.5*(d/1.17)**2)
    tono*=1.-.288*sombra[:,None]
    return np.rint(np.clip(tono,0,255)).astype(np.uint8)

def campos_separados(A,T):
    """Separa las dos envolventes en la interfaz común, sin mover los centros."""
    g,lo=campo(A)
    q,li=campo(T)
    a,b=(np.rint(k/PASO).astype(int) for k in (lo,li))
    inicio=np.maximum(a,b)
    fin=np.minimum(a+g.shape,b+q.shape)
    def recorte(matriz,o):
        return matriz[tuple(slice(i,j) for i,j in zip(inicio-o,fin-o))]
    p,r=recorte(g,a),recorte(q,b)
    separa=.5*(p-r)
    # Una pequeña holgura de dibujo evita que se mezclen los colores.
    np.minimum(p,NIVEL+separa-.109,out=p)
    np.minimum(r,NIVEL-separa-.109,out=r)
    return [(g,lo),(q,li)]

def proteina(A,B,AT,campo_dividido):
    g,lo=campo_dividido
    dentro,cambios,huecos=resolver_ambiguedad(g,NIVEL)
    V,N,F=red(g,dentro,PASO,lo,NIVEL)
    C=color_piel(dentro,lo,PASO,V,N,A,B,AT)
    return Malla(V,N,C,F),{"celdas_ambiguas":cambios,"voxeles_interiores":huecos}


def esfera_base(n=12,lat=8):
    """Esfera indexada, un solo vértice por polo."""
    p=[(0.,0.,-1.)]
    f=[]
    for j in range(1,lat):
        a=np.pi*(j/lat-.5)
        for i in range(n):
            b=2.*np.pi*i/n
            p.append((np.cos(a)*np.cos(b),np.cos(a)*np.sin(b),np.sin(a)))
    p.append((0.,0.,1.))
    for i in range(n):
        a=1+i
        b=1+(i+1)%n
        f.append((0,b,a))
        for j in range(lat-2):
            f.extend(((a,b,b+n),(a,b+n,a+n)))
            a+=n
            b+=n
        f.append((a,b,len(p)-1))
    return np.array(p),np.array(f,np.int32)

def atomos(B):
    D,F=esfera_base()
    m=len(D)
    rgb={"C":[171,129,255],"O":[247,200,255],"S":[255,243,155]}
    color=np.repeat(np.array([rgb[a.elemento] for a in B],np.uint8),m,axis=0)
    radio=np.array([RADIO[a.elemento] for a in B])
    V=local(B)[:,None,:]+D[None,:,:]*radio[:,None,None]
    f=(F[None,:,:]+m*np.arange(len(B),dtype=np.int32)[:,None,None]).reshape(-1,3)
    V=V.reshape(-1,3)
    normales=np.tile(D,(len(B),1))
    # Modelado de luz ambiente al encontrarse dos átomos vecinos.
    dist=cKDTree(local(B)).query(V+.21*normales,k=3,workers=1)[0]
    sombra=np.exp(-.5*((dist[:,1:]-.56)/.57)**2).sum(axis=1)
    color=np.rint(color*(1.-.102*sombra[:,None])).astype(np.uint8)
    return Malla(V,normales,color,f)

def varillas(B,enlaces,n=10):
    """Únicamente enlaces de CONECT. Las tapas quedan dentro de los átomos."""
    index=np.asarray(enlaces,np.int32)
    p,q=local(B)[index].transpose(1,0,2)
    eje=unit(q-p)
    x=np.eye(3)[np.argmin(abs(eje),axis=1)]
    a=unit(np.cross(eje,x))
    b=np.cross(eje,a)
    ang=2.*np.pi*np.arange(n)/n
    D=np.cos(ang)[None,:,None]*a[:,None,:]+np.sin(ang)[None,:,None]*b[:,None,:]
    inicio=p[:,None,:]+eje[:,None,:]*.085
    fin=q[:,None,:]-eje[:,None,:]*.085
    v=np.concatenate((inicio+RADIO_BARRA*D,fin+RADIO_BARRA*D,inicio,fin),axis=1)
    normal=np.concatenate((D,D,-eje[:,None,:],eje[:,None,:]),axis=1)
    f=[]
    for i in range(n):
        j=(i+1)%n
        f.extend(((i,j,j+n),(i,j+n,i+n),(2*n,j,i),(i+n,j+n,2*n+1)))
    m=2*n+2
    F=np.array(f,np.int32)[None,:,:]+m*np.arange(len(p),dtype=np.int32)[:,None,None]
    color=np.tile(np.array([188,145,255],np.uint8),(m*len(p),1))
    return Malla(v.reshape(-1,3),normal.reshape(-1,3),color,F.reshape(-1,3))

def mimetico(B,enlaces):
    return unir([atomos(B),varillas(B,enlaces)])

def datos(A,T,B,E):
    gi,gt=campos_separados(A,T)
    mi,ai=proteina(A,B,True,gi)
    mt,at=proteina(T,B,False,gt)
    mb=mimetico(B,E)
    return [mi,mt,mb], [ai,at]
