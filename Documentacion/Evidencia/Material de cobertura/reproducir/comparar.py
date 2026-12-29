"""Búsqueda auxiliar de pares próximos. No calcula distancias entre sujetos ni diagnostica duplicados."""
import argparse,struct,json,csv
from pathlib import Path
import numpy as np
from inventario import leer
def posiciones(file):
    blob=file.read_bytes()
    longitud=struct.unpack_from('<I',blob,12)[0]
    meta=json.loads(blob[20:20+longitud])
    data_offset=28+longitud
    pri=meta['meshes'][0]['primitives'][0]
    def obtener(key):
        ix=pri['indices'] if key=='indices' else pri['attributes'][key]
        g=meta['accessors'][ix]
        v=meta['bufferViews'][g['bufferView']]
        size={'SCALAR':1,'VEC2':2,'VEC3':3}[g['type']]
        tipo={5125:'<u4',5126:'<f4',5123:'<u2'}[g['componentType']]
        assert v.get('byteStride',np.dtype(tipo).itemsize*size)==np.dtype(tipo).itemsize*size
        offset=data_offset+v.get('byteOffset',0)+g.get('byteOffset',0)
        return np.frombuffer(blob,tipo,count=g['count']*size,offset=offset).reshape(-1,size)
    v=obtener('POSITION')
    ind=obtener('indices').reshape(-1,3)
    uv=obtener('TEXCOORD_0')[:,0]
    labels=np.rint(uv).astype('i4')
    tri=labels[ind[:,0]]
    def puntos(i):
        ids=ind[tri==i].ravel()
        return np.unique(v[ids],axis=0).astype('f8')*1000.
    return puntos
def distancia(x,y):
    """Distancias a vértices. Ni precisión de contorno ni prueba de anatomía."""
    m=np.concatenate([np.sqrt(np.min(((v[:,None,:]-y[None,:,:])**2).sum(2),axis=1)) for v in np.array_split(x,1+len(x)//64)])
    return m
def estudiar(p,datos):
    series={t['id']:t for t in datos}
    pares=[]
    c,d=map(np.array,([i['centro'] for i in datos],[i['tam'] for i in datos]))
    cajas=np.hstack((c-.5*d,c+.5*d))
    for j,row in enumerate(cajas):
        for k in np.flatnonzero(np.abs(cajas[:j]-row).max(axis=1)<1.0):
            if k not in datos[j]['mismos_triangulos']:
                pares.append((int(k),j))
    posibles=set(j for pp in pares for j in pp)
    pts={}
    for glb in sorted({series[n]['glb'] for n in posibles}):
        leer_puntos=posiciones(p/'Fuente'/f'{glb}.glb')
        for i in posibles:
            if series[i]['glb']==glb:pts[i]=leer_puntos(i)
    for n,m in pares:
        a=distancia(pts[n],pts[m]);b=distancia(pts[m],pts[n])
        yield [n,m,series[n]['nombre'],series[m]['nombre'],round(max(abs(cajas[n]-cajas[m])),4),
               round(float(np.median(a)),3),round(float(np.median(b)),3),
               round(float(np.percentile(a,95)),3),round(float(np.percentile(b,95)),3)]
if __name__=='__main__':
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('proyecto',type=Path)
    args=ap.parse_args()
    with Path('Pares_cercanos.csv').open('w',encoding='utf-8-sig',newline='') as st:
        w=csv.writer(st)
        w.writerow(['ID A','ID B','Rótulo original A','Rótulo original B','Diferencia máxima entre extremos de cajas (mm)','Mediana A hacia B (mm)','Mediana B hacia A (mm)','P95 A hacia B (mm)','P95 B hacia A (mm)'])
        w.writerows(estudiar(args.proyecto,leer(Path('inventario.json'))['piezas']))

