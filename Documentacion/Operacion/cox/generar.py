"""Datos de visualización de COX-1 para Anatomy Astra. Python 3.10+ y NumPy.
Las coordenadas no se interpolan entre experimentos. Longitudes internas en Å.
"""
from __future__ import annotations
import os
for env in ('OPENBLAS_NUM_THREADS','OMP_NUM_THREADS','MKL_NUM_THREADS'):
    os.environ[env]='1'
from pathlib import Path
import argparse, hashlib, json, math, struct
import numpy as np

AQUI = Path(__file__).resolve().parent
VERSION = {
    '6Y3C': 'bfe15eeee0a3f4e964528bf595c51b2c2260b0f90c436ceea245814d73d225cc',
    '1PTH': 'ade4fadcfcdf0ea43a74f8f82d821f546b406bed938163c3862def1135f27a28',
}

def normal(x):
    return x / np.maximum(1.e-12, np.linalg.norm(x, axis=-1, keepdims=True))

def leer(codigo, descargar=False):
    p = AQUI / (codigo+'.pdb')
    if descargar and not p.exists():
        from urllib.request import urlopen
        with urlopen('https://files.rcsb.org/download/'+p.name, timeout=20) as resp:
            data = resp.read()
        if hashlib.sha256(data).hexdigest()!=VERSION[codigo]:
            raise ValueError(f'{p.name} cambió en RCSB. Revisar la versión antes de regenerar.')
        p.write_bytes(data)
    if hashlib.sha256(p.read_bytes()).hexdigest()!=VERSION[codigo]:
        raise ValueError(f'{p.name} no corresponde a la versión revisada.')
    cat, xyz, enlaces, residuos, helices, hojas, bio = {}, {}, set(), {}, set(), set(), []
    for l in p.read_text('ascii').splitlines():
        if l.startswith(('ATOM  ','HETATM')) and l[21]=='A':
            assert l[16]==' ' and l[26]==' '
            n, at, res, i = int(l[22:26]), l[12:16].strip(), l[17:20], int(l[6:11])
            k = (n,at)
            assert k not in xyz and float(l[54:60])>0
            cat[i] = k
            xyz[k] = np.array([float(l[j:j+8]) for j in (30,38,46)])
            residuos[k] = (res,l[76:78].strip(),l.startswith('ATOM  '))
        if l.startswith('CONECT'):
            ab = [int(j) for j in l.split()[1:]]
            if ab[0] in cat:
                for b in ab[1:]:
                    if ab[0]<b and b in cat:
                        enlaces.add((cat[ab[0]],cat[b]))
        if l.startswith('HELIX ') and l[19]=='A':
            helices.update(range(int(l[21:25]), int(l[33:37])+1))
        if l.startswith('SHEET ') and l[21]=='A':
            hojas.update(range(int(l[22:26]), int(l[33:37])+1))
        if l.startswith('REMARK 350   BIOMT') and l.split()[3]=='2':
            bio.append([float(x) for x in l.split()[4:]])
    return xyz, residuos, sorted(enlaces), helices, hojas, np.array(bio)

def alinear(hum, ov):
    """Ajuste de mínimos cuadrados solo para la cámara. No se acomodan cadenas laterales."""
    ori = hum[530,'OG']
    comun = sorted(k for k,x in hum.items() if k[1]=='CA' and k in ov and
                   k[0]!=530 and np.linalg.norm(x-ori)<=15)
    assert len(comun)>=40
    ref, mov = (np.array([d[k] for k in comun]) for d in (hum,ov))
    a, b = mov.mean(0), ref.mean(0)
    u, _, vt = np.linalg.svd((mov-a).T @ (ref-b))
    if np.linalg.det(u @ vt)<0:
        u[:,-1]*=-1
    r = u @ vt
    error = np.linalg.norm((mov-a)@r+b-ref,axis=1)
    assert np.linalg.det(r)>.9999 and np.max(error)<4.
    normalizado = {k:(x-a)@r+b-ori for k,x in ov.items()}
    return {k:x-ori for k,x in hum.items()}, normalizado, {
        'atomos_CA':len(comun),'auth_seq_id':[k[0] for k in comun],
        'RMSD_A':float(np.sqrt(np.mean(error**2))),
        'ovino_a_humano_R':r.tolist(),'ovino_a_humano_t_A':(b-a@r).tolist()}

def ejes(h, o, giro=0, eleva=0):
    """Arg120 y Tyr355 en boca inferior, Tyr385 arriba. La vista mira hacia -Y."""
    z = normal(h[385,'OH'] - (h[120,'CZ']+h[355,'OH'])/2)
    y = normal(np.cross(z, o[530,'CA']-o[530,'BR2']))
    x = np.cross(y,z)
    s,c = math.sin(math.radians(giro)),math.cos(math.radians(giro))
    x,y = c*x-s*y,c*y+s*x
    s,c = math.sin(math.radians(eleva)),math.cos(math.radians(eleva))
    y,z = c*y+s*z,c*z-s*y
    r = np.column_stack((x,y,z))
    assert np.linalg.det(r)>.99999
    return r

def rotar(tabla, r):
    return {k:x@r for k,x in tabla.items()}


# Las representaciones tienen colores de lectura, no escalas de densidad o actividad.
RADIOS = {'C':1.70,'N':1.55,'O':1.52,'S':1.80,'BR':1.85}
PLANO = -.55
GIRO, ELEV = -12.,-15.

def rgb(v):
    return np.array([(v>>s)&255 for s in (16,8,0)],float)

def mezcla(x, y, t):
    return x + (y-x)*np.clip(t,0,1)[...,None]

class Pieza:
    def __init__(self):
        self.n = 0
        self.p, self.t = [],[]
    def parte(self, pos, norm, col, tri):
        pos, norm = pos.reshape(-1,3), norm.reshape(-1,3)
        tc = np.broadcast_to(col, pos.shape)
        self.p.append(np.hstack((pos,norm,tc)).astype('f4'))
        self.t.append(tri.reshape(-1,3).astype('i4') + self.n)
        self.n += len(pos)
    def fin(self):
        return np.vstack(self.p),np.vstack(self.t)

def bandas(j,n):
    """Anillos de n vértices, en avance y con cierre periódico circunferencial."""
    a = np.arange((j-1)*n)
    b = a + np.where(a%n==n-1,1-n,1)
    return np.column_stack((a,b,b+n,a,b+n,a+n)).reshape(-1,3)

def elipse(g,x,t,e1,ancho,grosor,col,n=10):
    eje1 = normal(e1 - (e1*t).sum(axis=-1)[:,None]*t)
    eje2 = np.cross(t,eje1)
    ang = (np.arange(n)*2*np.pi/n)[None,:,None]
    a,b = np.cos(ang)*eje1[:,None,:],np.sin(ang)*eje2[:,None,:]
    l,h = ancho[:,None,None], grosor[:,None,None]
    pos = x[:,None,:]+a*l+b*h
    nor = normal(a/l+b/h)
    g.parte(pos,nor,np.repeat(col,n,axis=0),bandas(len(x),n))

def cinta(g,tabla,helices,hojas,segunda):
    """Cinta centrada en los Cα observados. Se interrumpe en discontinuidades."""
    seq = sorted(i for i,a in tabla if a=='CA' and i<=600 and (i,'O') in tabla and (i,'C') in tabla)
    bloque = []
    for i in seq:
        if not bloque or bloque[-1][-1]+1!=i or np.linalg.norm(tabla[i,'CA']-tabla[bloque[-1][-1],'CA'])>4.5:
            bloque.append([])
        bloque[-1].append(i)
    for ids in bloque:
        if len(ids)<3:
            continue
        ca,c,o = (np.array([tabla[i,at] for i in ids]) for at in ['CA','C','O'])
        hel = np.array([i in helices for i in ids],float)
        hoja = np.array([i in hojas for i in ids],float)
        # Proyectar la dirección del enlace C=O y conservar su continuidad de signo.
        v = normal(o-c)
        t = normal(np.gradient(ca,axis=0))
        v = normal(v - np.sum(v*t,axis=1)[:,None]*t)
        for i in range(1,len(v)):
            if v[i-1]@v[i]<0:
                v[i]*=-1
        a = 0x646DAD if segunda else 0x288A98
        b = 0xABA4DD if segunda else 0x64DBD2
        col = mezcla(rgb(a),rgb(b),.18+hel*.75+hoja*.58)
        col = mezcla(col, rgb(0xD6C1FF if segunda else 0xAFECE2), np.clip(t[:,2]*.2,0,.2))
        # Los segmentos y sus anchos son una convención gráfica, no estructura añadida.
        if not segunda:
            d = np.linalg.norm(ca,axis=1)
            col = mezcla(col, rgb(0xFAB659), (7.-d)*.36)
        radio = np.column_stack((.34+hel*.90+hoja*.70,.32-.09*hel-.11*hoja))
        vtx = np.column_stack((ca,v,radio,col))
        k = np.arange(4*(len(ids)-1)+1)/4
        j = np.minimum(k.astype(int),len(ids)-2)
        u = (k-j)[:,None]
        p,q,r,s = (vtx[np.clip(j+off,0,len(ids)-1)] for off in (-1,0,1,2))
        spline = q+.5*u*((r-p)+u*(2*p-5*q+4*r-s+u*(-p+3*q-3*r+s)))
        x,y = spline[:,:3],spline[:,3:6]
        elipse(g,x,normal(np.gradient(x,axis=0)),y,spline[:,6],spline[:,7],spline[:,8:],8)
    return [len(l) for l in bloque]

def esfera(g, pos, radio, col, n=24):
    phi = np.linspace(-np.pi/2,np.pi/2,n//2+1)[1:-1,None]
    a = np.arange(n)*2*np.pi/n
    normal0 = np.stack((np.cos(phi)*np.cos(a),np.cos(phi)*np.sin(a),np.sin(phi)*np.ones(n)),axis=-1).reshape(-1,3)
    i = np.arange(n)
    m = len(normal0)
    tope = np.column_stack((np.full(n,m+1),i+m-n,(i+1)%n+m-n))
    base = np.column_stack((np.full(n,m),(i+1)%n,i))
    normal0 = np.vstack((normal0,[0.,0.,-1.],[0.,0.,1.]))
    g.parte(pos+normal0*radio,normal0,col,np.vstack((bandas(len(phi),n),tope,base)))

def barra(g,x,y,radio,col1,col2):
    t = normal(y-x)
    eje = np.eye(3)[np.argmin(abs(t))]
    direccion = normal(np.cross(t,eje))
    w = np.array([0.,.40,.60,1.])[:,None]
    elipse(g,x+(y-x)*w,np.tile(t,(4,1)),np.tile(direccion,(4,1)),np.full(4,radio),
            np.full(4,radio),np.stack([col1,col1,col2,col2]),16)

def detalle(xyz,cat,enlaces,humana=True,sal=False):
    g = Pieza()
    n = 710 if sal else 530
    keys = [k for k in xyz if k[0]==n]
    assert cat[keys[0]][0]==('SAL' if sal else ('SER' if humana else '0AH'))
    def color(k):
        e = cat[k][1]
        if sal:
            return rgb(0xB0C9FF if e=='C' else 0xF2D6FF)
        if e=='BR':
            return rgb(0xFF7198)
        if k[1] in ('C1','C2','O1'):
            return rgb(0xFF7542 if e=='C' else 0xFFBC90)
        return rgb(0xF9B74A if e=='C' else (0xFFE4AC if e=='O' else 0xDFA866))
    if humana:
        aristas = [((530,a),(530,b)) for a,b in (('N','CA'),('CA','C'),('C','O'),('CA','CB'),('CB','OG'))]
    else:
        aristas = [(a,b) for a,b in enlaces if a[0]==b[0]==n]
    assert len(aristas)==(10 if sal else (5 if humana else 9))
    for k in keys:
        # Radios de representación de bolas y barras. No se usan para la envolvente.
        esfera(g,xyz[k],.297 if sal else (.75 if k[1]=='BR2' else (.475 if k[1] in ('OG','O2') else .419)),color(k))
    for a,b in aristas:
        barra(g,xyz[a],xyz[b],.112 if sal else .17,color(a),color(b))
    if not sal:
        for a,b in (((529,'C'),(530,'N')),((531,'N'),(530,'C'))):
            assert np.linalg.norm(xyz[a]-xyz[b])<1.6
            barra(g,xyz[a],xyz[b],.117,rgb(0x5A9DAB),color(b))
            esfera(g,xyz[a],.252,rgb(0x7DB4C0),16)
    return g.fin()


def superficie(f,origen,paso):
    """Red de superficie. Una posición por celda de cambio de signo.
    Promediamos sus cruces lineales. Los contornos no se alisan a posteriori."""
    sx,sy,_ = (np.array(f.strides)//f.itemsize).tolist()
    saltos = (sx,sy,1)
    dentro = f<0
    activo = np.zeros(np.array(f.shape)-1,dtype=bool)
    aristas = []
    for i in range(3):
        c = np.diff(dentro,axis=i)
        for j in range(2):
            for k in range(2):
                sl = [slice(None)]*3
                sl[(i+1)%3] = slice(j,j+activo.shape[(i+1)%3])
                sl[(i+2)%3] = slice(k,k+activo.shape[(i+2)%3])
                activo |= c[tuple(sl)]
        sl = [slice(1,-1)]*3
        sl[i] = slice(None)
        pts = np.array(np.nonzero(c[tuple(sl)])).T
        pts[:,(i+1)%3]+=1
        pts[:,(i+2)%3]+=1
        aristas.append(np.ravel_multi_index(pts.T,f.shape))
    celda = np.array(np.nonzero(activo)).T
    indices = np.ravel_multi_index(celda.T,f.shape)
    mapa = np.full(f.size,-1,dtype='i4')
    mapa[indices] = np.arange(len(indices),dtype='i4')
    val = f.ravel()
    pos = np.zeros_like(celda,dtype='f4')
    cont = np.zeros(len(pos),dtype='i4')
    caras=[]
    for i in range(3):
        b,a,d = saltos[i],saltos[(i+1)%3],saltos[(i+2)%3]
        for j in range(2):
            for k in range(2):
                q = indices + j*a+k*d
                p0,p1 = val[q],val[q+b]
                cruce = (p0<0)!=(p1<0)
                t = p0[cruce]/(p0[cruce]-p1[cruce])
                cont += cruce
                pos[cruce,i] += t
                pos[cruce,(i+1)%3] += j
                pos[cruce,(i+2)%3] += k
        q = aristas[i]
        cuad = np.column_stack([mapa[q+o] for o in (0,-a,-a-d,-d)])
        inv = val[q]>=0
        cuad[inv] = cuad[inv,::-1]
        assert cuad.min()>=0
        caras.extend([cuad[:,[0,1,2]],cuad[:,[0,2,3]]])
    assert cont.min()>0
    pos = ((celda + pos/cont[:,None])*paso + origen).astype('f4')
    tri = np.vstack(caras)
    # Normales con peso por área. Guardar discontinuidades de iluminación evita
    # que las caras planas de la sección parezcan tejido por delante de la luz.
    nor = np.zeros_like(pos)
    for start in range(0,len(tri),12000):
        ia,ib,ic = tri[start:start+12000].T
        cr = np.cross(pos[ib]-pos[ia],pos[ic]-pos[ia])
        for it in (ia,ib,ic):
            np.add.at(nor,it,cr)
    # La retícula queda abierta fuera de cámara. Eliminar sus vértices sin caras.
    usados = np.linalg.norm(nor,axis=1)>1.e-9
    if not usados.all():
        tri = tri[usados[tri].all(axis=1)]
        mapa = np.cumsum(usados,dtype='i4')-1
        pos,nor,tri = pos[usados],nor[usados],mapa[tri]
    return pos,normal(nor),tri

def atomos_pared(xyz,cat,plano):
    # Mantener completas las esferas fuera del marco. El único corte dentro
    # del campo es el plano indicado, común a los dos depósitos.
    return [(k,p,RADIOS[cat[k][1]]) for k,p in xyz.items()
            if k[0]!=530 and cat[k][2] and abs(p[0])<14.2 and -15.<p[2]<12.
            and -8.4<p[1]<plano+RADIOS[cat[k][1]]]

def pared(xyz,cat,plano=PLANO):
    """Unión de esferas recortadas con intersección analítica.

    La pared opaca se forma en el búfer de profundidad de la aplicación. Se
    descartan las caras completamente enterradas en el interior de otra esfera.
    Los círculos del corte se conservan enteros y comparten normal y color.
    """
    atoms=atomos_pared(xyz,cat,plano)
    centros=np.stack([p for _,p,r in atoms])
    radios=np.array([r for _,p,r in atoms])
    g=Pieza()
    for key,p,r in atoms:
        centro=p[1]
        d=plano-centro
        corte=d<r
        alpha=math.asin(np.clip(d/r,-1.,1.)) if corte else math.pi/2
        abertura=math.sqrt(max(0.,r*r-d*d)) if corte else 0.
        # Los átomos en la vecindad del canal tienen más segmentos. En la
        # parte posterior baja el detalle y predomina la sombra.
        central=abs(p[0])<8.6 and -10.8<p[2]<6.5
        n=(32 if central else 26) if centro>-3.2 else (22 if centro>-5.3 else 16)
        anillos=max(2,math.ceil(n*(alpha+math.pi/2)/(2*math.pi)))
        n=max(18,math.ceil(n*abertura/r)) if d<0 else n
        u=np.linspace(-math.pi/2,alpha,anillos+1)[1:,None]
        if not corte:
            u=u[:-1]
        t=np.arange(n)*2*math.pi/n
        nor=np.stack((np.cos(u)*np.cos(t),np.sin(u)*np.ones(n),-np.cos(u)*np.sin(t)),axis=-1).reshape(-1,3)
        m=len(nor)
        i=np.arange(n)
        base=np.column_stack((np.full(n,m),(i+1)%n,i))
        tri=[bandas(len(u),n),base]
        if corte:
            nor=np.vstack([nor,[0.,-1.,0.]])
        else:
            nor=np.vstack([nor,[0.,-1.,0.],[0.,1.,0.]])
            tri.append(np.column_stack((np.full(n,m+1),i+m-n,(i+1)%n+m-n)))
        pos=p+r*nor
        if corte:
            pos[m-n:m,1]=plano
        tri=np.vstack(tri)
        # Si otra esfera contiene los tres vértices, contiene todo el
        # triángulo. El margen conserva también las pequeñas zonas próximas
        # a las cuerdas de la discretización de la esfera vecina.
        dist=np.linalg.norm(centros-p,axis=1)
        cerca=(dist>.0001)&(dist<(radios+r-.115))
        enteros=np.ones(len(tri),dtype=bool)
        for vecino,radio in zip(centros[cerca],radios[cerca]):
            dif=pos-vecino
            dentro=(dif*dif).sum(axis=1)<(radio-.115)**2
            enteros &= ~(dentro[tri[:,0]] & dentro[tri[:,1]] & dentro[tri[:,2]])
        tri=tri[enteros]
        if len(tri):
            usados=np.zeros(len(pos),dtype=bool)
            usados[tri.ravel()]=True
            mapa=np.cumsum(usados)-1
            pos,nor=pos[usados],nor[usados]
            prof=plano-pos[:,1]
            tono=np.exp(-prof/3.7)
            col=mezcla(rgb(0x294562),rgb(0x59B7B9),tono)
            col=mezcla(col,rgb(0x8BE0D4),.37*np.exp(-prof/.48))
            col*=np.clip(1.-.11*np.maximum(abs(pos[:,0])-9.,0)-.12*np.maximum(abs(pos[:,2]+2.)-9.,0),.43,1.)[:,None]
            g.parte(pos,nor,col,mapa[tri])
        if corte:
            # Todos los discos coplanares comparten el mismo color y la
            # misma normal. No hay parches de color por celdas de una grilla.
            aro=p+np.column_stack((abertura*np.cos(t),np.full(n,d),-abertura*np.sin(t)))
            aro=np.vstack((aro,p+[0.,d,0.]))
            aro[:,1]=plano
            caras=np.column_stack((np.full(n,n),i,(i+1)%n))
            g.parte(aro,np.tile([0.,1.,0.],(n+1,1)),rgb(0x488591),caras)
    return g.fin()


def envolvente(tabla, cat, humana):
    """Envolvente gráfica de la cadena lateral 530. Sin hidrógenos ni solvente.
    La malla visible por transparencia muestra el espacio ocupado en este modelo."""
    nombres = ['CB','OG'] if humana else ['CB','O2','C1','O1','C2','BR2']
    puntos=np.stack([tabla[530,s] for s in nombres])
    radios=np.array([RADIOS[cat[530,s][1]] for s in nombres])
    paso=.145
    minimo=puntos.min(0)-2.42
    maximo=puntos.max(0)+2.42
    ejes=[np.arange(a,b,paso,dtype='f4') for a,b in zip(minimo,maximo)]
    campo=np.full(tuple(len(axis) for axis in ejes),4.,dtype='f4')
    for c,r in zip(puntos,radios):
        x,y,z=[(axis-u)**2 for axis,u in zip(ejes,c)]
        dist=np.sqrt(x[:,None,None]+y[None,:,None]+z[None,None,:])-r
        np.minimum(campo,dist,out=campo)
    pos,nor,tri=superficie(campo,minimo,paso)
    col=np.tile(rgb(0xFFC461),(len(pos),1))
    if not humana:
        ids=np.argmin(np.stack([np.linalg.norm(pos-c,axis=1)-r for c,r in zip(puntos,radios)]),axis=0)
        col[ids>=2]=rgb(0xFFA171)
        col[ids==5]=rgb(0xFF8FA2)
    return np.column_stack((pos,nor,col)).astype('f4'),tri

def datos(descargar=False):
    hs, rh, eh, he, ho, bio = leer('6Y3C',descargar)
    os_, ro, eo, *_ = leer('1PTH',descargar)
    h0,o0,info=alinear(hs,os_)
    vista=ejes(h0,o0,GIRO,ELEV)
    h,o=rotar(h0,vista),rotar(o0,vista)
    assert bio.shape==(3,4)
    hm = {k:(x@bio[:,:3].T+bio[:,3]-hs[530,'OG'])@vista for k,x in hs.items()}
    assert rh[530,'OG'][0]=='SER' and ro[530,'BR2'][0]=='0AH' and ro[710,"C1'"][0]=='SAL'
    assert len([k for k in h if k[0]==530])==6
    assert len([k for k in o if k[0]==530])==10
    g=Pieza()
    tramos=cinta(g,h,he,ho,False)
    assert tramos==cinta(g,hm,he,ho,True)
    piezas=dict(
        dimero=g.fin(),
        humana=detalle(h,rh,eh),
        pared_h=pared(h,rh),
        ovina=detalle(o,ro,eo,False),
        pared_o=pared(o,ro),
        salicilato=detalle(o,ro,eo,False,True),
        ocupa_h=envolvente(h,rh,True),
        ocupa_o=envolvente(o,ro,False),
    )
    # Extremo inferior del disco seccionado en el OH de Tyr385. El punto
    # queda dentro del círculo y conserva un margen para el rótulo superior.
    oh=h[385,'OH']
    radio_oh=math.sqrt(RADIOS['O']**2-(PLANO-oh[1])**2)
    anclas = dict(
        A=h[170,'CA'], B=hm[307,'CA'],
        serina_529=h[530,'OG'], pared=np.array([oh[0],PLANO-.04,oh[2]-.82*radio_oh]),
        serina_530=o[530,'CB'], bromoacetilo=o[530,'C2'], bromo=o[530,'BR2'],
        salicilato=o[710,'C4'])
    info.update(dict(
        sha256_PDB=VERSION,
        tramos_CA_por_subunidad=tramos,
        origen_humano_A=hs[530,'OG'].tolist(),rotacion_de_vista=vista.tolist(),
        transformacion_BIOMT2=bio.tolist(),plano_Y_A=PLANO, radios_A=RADIOS,
        humano_A530_A={a:x.tolist() for (i,a),x in h.items() if i==530},
        ovino_A530_A={a:x.tolist() for (i,a),x in o.items() if i==530},
        ovino_A710_A={a:x.tolist() for (i,a),x in o.items() if i==710},
        anclas_A={k:x.tolist() for k,x in anclas.items()}))
    return piezas,anclas,info

def binario(piezas,anclas,info):
    # Bloques con posiciones en Å y normales independientes. Sin multiplicar
    # por 10^-8 hasta el momento de emitir la geometría en la escena de Unreal.
    partes=[struct.pack('<8sII',b'ASTCOX01',len(anclas),len(piezas)),
            np.stack(list(anclas.values())).astype('<f4').tobytes()]
    info['piezas']={}
    for clave,(v,t) in piezas.items():
        assert np.isfinite(v).all() and np.max(np.abs(v[:,:3]))<100.
        assert np.max(np.abs(np.linalg.norm(v[:,3:6],axis=1)-1.))<.0001
        assert t.min()>=0 and t.max()<len(v) and len(v)<100000 and len(t)<200000
        vb=np.zeros(len(v),[('xyz','<f4',(3,)),('normal','i1',(3,)),('rgb','u1',(3,))])
        vb['xyz']=v[:,:3]
        vb['normal']=np.rint(127*v[:,3:6]).clip(-127,127)
        vb['rgb']=np.rint(v[:,6:]).clip(0,255)
        partes += [struct.pack('<II',len(v),len(t)),vb.tobytes(),t.astype('<u4').tobytes()]
        info['piezas'][clave]={'vertices':len(v),'caras':len(t)}
    raw=b''.join(partes)
    info['sha256_bin']=hashlib.sha256(raw).hexdigest()
    info['bytes']=len(raw)
    return raw

def principal():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--descargar',action='store_true',help='Descargar solo los PDB ausentes comprobando su SHA-256.')
    ap.add_argument('--cotejar',action='store_true',help='Comparar el binario sin sobrescribirlo.')
    opt=ap.parse_args()
    piezas,anclas,info=datos(opt.descargar)
    raw=binario(piezas,anclas,info)
    archivo=AQUI/'canal_cox.bin'
    if opt.cotejar:
        if archivo.read_bytes()!=raw:
            raise SystemExit('El binario local no coincide con la reconstrucción.')
    else:
        archivo.write_bytes(raw)
        (AQUI/'control.json').write_text(json.dumps(info,indent=2,ensure_ascii=False)+'\n','utf-8')
    print('Mallas comprobadas',info['piezas'])
    print('Cα comunes',info['atomos_CA'],'RMSD %.4f Å' % info['RMSD_A'])
    print('canal_cox.bin',len(raw),info['sha256_bin'])

if __name__=='__main__':
    principal()
