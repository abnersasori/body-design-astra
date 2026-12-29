"""Cotejo de identificadores, tamaño, lateralidad y coincidencias de superficies de Body Design."""
from pathlib import Path
from collections import defaultdict,Counter
import argparse,json,hashlib,struct,re,unicodedata
import numpy as np
def leer(p):return json.loads(p.read_text(encoding='utf-8'))
def firma(p):
    with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def norma(t):
    t=''.join(s for s in unicodedata.normalize('NFKD',t.lower()) if not unicodedata.combining(s))
    return re.sub(r'\s+',' ',t).strip()
def lado(n):
    s=norma(n).replace('_',' ')
    iz=bool(re.search(r'\b(?:izquierd[oa]s?|left)\b',s))
    de=bool(re.search(r'\b(?:derech[oa]s?|right)\b',s))
    return 'Ambos' if iz and de else 'Izquierda' if iz else 'Derecha' if de else ''
def validar(p):
    d=leer(p/'Guiones/datos.json')
    q=leer(p/'Fuente/piezas.json')
    assert len(q)==2248
    assert [x[1] for x in q]==list(range(len(q)))
    assert [x[2] for x in q]==d['nom']
    assert [x[0] for x in q]==[d['sis'][i] for i in d['tej']]
    info=[]
    for archivo,indice,es,en,sistemas,bloque in q:
        info.append(dict(id=indice,nombre=es,origen=en,glb=archivo,sistemas=sistemas,
                         referencia_original=bloque,lado=lado(es) or lado(en)))
    fuentes=[p/'Fuente/piezas.json',p/'Guiones/datos.json',p/'Content/Datos/Astra/TC/volumen.json']
    for sistema,inicio,n in zip(d['sis'],d['s0'],d['sn']):
        file=p/'Fuente'/f'{sistema}.glb'
        fuentes.append(file)
        blob=file.read_bytes()
        assert blob[:4]==b'glTF'
        longitud=struct.unpack_from('<I',blob,12)[0]
        meta=json.loads(blob[20:20+longitud])
        data_offset=28+longitud
        assert len(meta['meshes'])==1 and len(meta['meshes'][0]['primitives'])==1
        assert all(not {'translation','scale','rotation','matrix'}.intersection(nodo) for nodo in meta['nodes'])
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
        assert np.isfinite(v).all() and np.isfinite(uv).all()
        labels=np.rint(uv).astype('i4')
        assert np.all(np.abs(uv-labels)<1.e-5)
        assert int(ind.max())<len(v)
        assert np.array_equal(labels[ind[:,0]],labels[ind[:,1]]) and np.array_equal(labels[ind[:,0]],labels[ind[:,2]])
        tri=labels[ind[:,0]]
        assert list(np.unique(tri))==list(range(inicio,inicio+n))
        order=np.argsort(tri)
        limites=np.insert(np.cumsum(np.bincount(tri-inicio,minlength=n)),0,0)
        # Coordenadas originales almacenadas en metros. Se pasan a mm y a los ejes de la aplicación.
        pts=v[:,[0,2,1]].astype('f8')*1000.
        def lex(x):return x[np.lexsort(x.T[::-1])]
        for j in range(n):
            indice=inicio+j
            filas=ind[order[limites[j]:limites[j+1]]]
            puntos=pts[np.unique(filas)]
            mn=puntos.min(0);mx=puntos.max(0)
            centro=.5*(mn+mx);tam=mx-mn
            assert max(abs(centro-np.array(d['cen'][indice])*10.))<.00525
            assert max(abs(tam-np.array(d['tam'][indice])*10.))<.00525
            # Firma de triángulos sin depender del orden de vértices, caras o índices.
            # Cada coordenada binaria de origen se conserva, sin cuantizar.
            vrt,indices=np.unique(v[filas.ravel()],axis=0,return_inverse=True)
            vrt[vrt==0.]=0.
            ff=lex(np.sort(indices.reshape(-1,3),axis=1))
            geo=hashlib.sha256(vrt.astype('<f4').tobytes()+ff.astype('<u4').tobytes()).hexdigest()
            a,b,c=(pts[filas]).transpose(1,0,2)
            area=np.linalg.norm(np.cross(b-a,c-a),axis=1)*.5
            assert np.any(area>0.)
            info[indice].update(centro=centro.round(6).tolist(),tam=tam.round(6).tolist(),
                mediana_x=round(float(np.median(puntos[:,0])),6),xmin=round(float(mn[0]),6),xmax=round(float(mx[0]),6),
                vertices=len(vrt),caras=len(ff),huella_triangular=geo)
        print(sistema,n,'piezas y',len(ind),'caras',flush=True)
    grupos=defaultdict(list)
    for reg in info:grupos[reg['huella_triangular']].append(reg['id'])
    for reg in info:reg['mismos_triangulos']=[i for i in grupos[reg['huella_triangular']] if i!=reg['id']]
    print('Geometrías idénticas',sum(len(ids)>1 for ids in grupos.values()),'grupos',flush=True)
    return dict(archivos={str(f.relative_to(p).as_posix()):firma(f) for f in fuentes},piezas=info)
if __name__=='__main__':
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('proyecto',type=Path)
    ap.add_argument('--salida',type=Path,default=Path('inventario.json'))
    args=ap.parse_args()
    args.salida.write_text(json.dumps(validar(args.proyecto),ensure_ascii=False),encoding='utf8')

