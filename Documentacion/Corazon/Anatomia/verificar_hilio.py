"""Reconstruye y compara las 140 mallas a partir de los GLB de la solución."""
from pathlib import Path
import json,struct,hashlib,tempfile,os
for t in ('OPENBLAS_NUM_THREADS','OMP_NUM_THREADS','MKL_NUM_THREADS'):
    os.environ[t]='1'
import numpy as np
fuente=Path(__file__).resolve().parent
raiz=fuente.parents[2]
inv=json.loads((raiz/'Content/Datos/Astra/inventario.json').read_text('utf-8-sig'))['piezas']
bloques={'musculo':(0,432),'hueso':(432,722),'arteria':(722,1356),'vena':(1356,1759),'nervio':(1759,1903),'viscera':(1903,2182),'union':(2182,2224),'fascia':(2224,2230),'reconstruido':(2230,2247)}
def mesh(path):
 blob=path.read_bytes()
 assert blob[:4]==b'glTF' and struct.unpack_from('<II',blob,4)==(2,len(blob))
 length=struct.unpack_from('<I',blob,12)[0]
 info=json.loads(blob[20:20+length])
 assert len(info['nodes'])==len(info['meshes'])==1 and not set(info['nodes'][0]).intersection(['matrix','rotation','scale','translation'])
 p=info['meshes'][0]['primitives'][0]
 assert p.get("mode",4)==4
 def attr(key):
  acc=info['accessors'][p['indices'] if key=='indices' else p['attributes'][key]]
  view=info['bufferViews'][acc['bufferView']]
  dtype={5126:'<f4',5125:'<u4',5123:'<u2'}[acc['componentType']]
  width={'SCALAR':1,'VEC2':2,'VEC3':3}[acc['type']]
  assert not acc.get('normalized') and 'byteStride' not in view and view['buffer']==0
  off=28+length+view.get('byteOffset',0)+acc.get('byteOffset',0)
  return np.frombuffer(blob,dtype,count=acc['count']*width,offset=off).reshape(-1,width)
 v=attr('POSITION').astype('f8')[:,[0,2,1]]*100
 n=attr('NORMAL').astype('f8')[:,[0,2,1]]
 f=attr('indices').astype('i4').reshape(-1,3)[:,[0,2,1]]
 u=attr('TEXCOORD_0')[:,0]
 return v,n,f,u




def extraer(ids):
 piezas={};hashes={}
 for n,(a,b)in bloques.items():
    filtro=sorted(i for i in ids if a<=i<b)
    if not filtro:continue
    ruta=fuente/(n+'.glb')
    hashes[ruta.name]=hashlib.sha256(ruta.read_bytes()).hexdigest()
    v0,N0,f,u=mesh(ruta)
    assert u.min()==a and u.max()==b-1 and np.all(u[f]==u[f[:,0],None])
    for i in filtro:
        rec=inv[i]
        sel=f[u[f[:,0]]==i]
        pos,ind=np.unique(sel.ravel(),return_inverse=True)
        verts,normal=v0[pos],N0[pos]
        box=np.ptp(verts,axis=0)
        centro=verts.min(axis=0)+box*.5
        e1=np.max(np.abs(centro-rec['centro']));e2=np.max(np.abs(box-rec['tam']))
        assert e1<.002 and e2<.002 and len(sel)==rec['tri'],(i,e1,e2,len(sel))
        assert np.all(np.isfinite(verts)) and np.all(np.isfinite(normal))
        piezas[i]=(verts,normal,ind.reshape(-1,3))
        assert len(verts)<65000
 return piezas,hashes


def verificar_bronquios(repo):
    nombres=[i for i in range(1954,2054) if i!=1963 and inv[i]["centro"][0]>0.]
    m,firma=extraer(nombres)
    vertices=[];caras=[];objetos=[];resumen=[]
    for i in nombres:
        x,n,f=m[i]
        y=np.rint((x-[0.,0.,46.])*1000.).astype(np.int32)
        assert abs(y).max()<32767
        err=np.linalg.norm(x-y/1000.-[0.,0.,46.],axis=1).max()
        assert err<=.00087
        w=np.rint(127*n/np.linalg.norm(n,axis=1,keepdims=True)).astype(int)
        ff=f[np.any(np.cross(y[f[:,1]]-y[f[:,0]],y[f[:,2]]-y[f[:,0]])!=0,axis=1)]
        objetos.append([i,len(vertices),len(y),len(caras),len(ff),-1])
        vertices.extend(np.column_stack((y,w)).tolist())
        caras.extend(ff.tolist())
        resumen.append(dict(pieza=i,nombre=inv[i]['en'],vertices=len(x),caras=len(ff),omitidas=len(f)-len(ff),error_um=round(float(err)*1e4,3)))
    r=['// Árbol bronquial izquierdo. Cuantización de 10 µm. Fuente, conversión y control en bronquios.py.']
    for tipo,n,datos,k in [('FObjeto','Bronquios',objetos,4),('FVertice','BVert',vertices,6),('FCara','BCara',caras,10)]:
        r.append('static constexpr '+tipo+' '+n+'[]={')
        for j in range(0,len(datos),k):
            r.append('    '+','.join('{'+','.join(str(c)for c in fila)+'}'for fila in datos[j:j+k])+',')
        r.append('};')
    g=repo/'AstraBronquiosDatos.inl'
    g.write_bytes(('\n'.join(r)+'\n').encode('utf8'))
    doc={'fuente':firma,'sha256':hashlib.sha256(g.read_bytes()).hexdigest(),'mallas':len(objetos),'vertices':len(vertices),'caras':len(caras),'piezas':resumen}
    (repo/'bronquios.json').write_bytes((json.dumps(doc,ensure_ascii=False,indent=1)+'\n').encode('utf8'))
    print(g.name,len(objetos),len(vertices),len(caras),max(d['error_um'] for d in resumen))
def verificar_arterias_hilio(repo):
    nombres=[*range(1140,1183),*range(1184,1236)]
    m,firma=extraer(nombres)
    vertices=[];caras=[];objetos=[];resumen=[]
    for i in nombres:
        x,n,f=m[i]
        y=np.rint((x-[0.,0.,46.])*1000.).astype(np.int32)
        assert abs(y).max()<32767
        err=np.linalg.norm(x-y/1000.-[0.,0.,46.],axis=1).max()
        assert err<=.00087
        w=np.rint(127*n/np.linalg.norm(n,axis=1,keepdims=True)).astype(int)
        ff=f[np.any(np.cross(y[f[:,1]]-y[f[:,0]],y[f[:,2]]-y[f[:,0]])!=0,axis=1)]
        objetos.append([i,len(vertices),len(y),len(caras),len(ff),-1])
        vertices.extend(np.column_stack((y,w)).tolist())
        caras.extend(ff.tolist())
        resumen.append(dict(pieza=i,nombre=inv[i]['en'],vertices=len(x),caras=len(ff),omitidas=len(f)-len(ff),error_um=round(float(err)*1e4,3)))
    r=['// Ramas arteriales de ambos pulmones. Cuantización de 10 µm. Fuente, conversión y control en arterias_hilio.py.']
    for tipo,n,datos,k in [('FObjeto','ArteriasHilio',objetos,4),('FVertice','AHPuntos',vertices,6),('FCara','AHCara',caras,10)]:
        r.append('static constexpr '+tipo+' '+n+'[]={')
        for j in range(0,len(datos),k):
            r.append('    '+','.join('{'+','.join(str(c)for c in fila)+'}'for fila in datos[j:j+k])+',')
        r.append('};')
    g=repo/'AstraArteriasHilioDatos.inl'
    g.write_bytes(('\n'.join(r)+'\n').encode('utf8'))
    doc={'fuente':firma,'sha256':hashlib.sha256(g.read_bytes()).hexdigest(),'mallas':len(objetos),'vertices':len(vertices),'caras':len(caras),'piezas':resumen}
    (repo/'arterias_hilio.json').write_bytes((json.dumps(doc,ensure_ascii=False,indent=1)+'\n').encode('utf8'))
    print(g.name,len(objetos),len(vertices),len(caras),max(d['error_um'] for d in resumen))

if __name__=='__main__':
    with tempfile.TemporaryDirectory()as t:
        salida=Path(t)
        verificar_bronquios(salida)
        verificar_arterias_hilio(salida)
        for tipo,modelo,cantidad in [('bronquios','AstraBronquiosDatos.inl',45),('arterias_hilio','AstraArteriasHilioDatos.inl',95)]:
            a=json.loads((salida/(tipo+'.json')).read_text('utf8'))
            b=json.loads((fuente/(tipo+'.json')).read_text('utf8'))
            assert a==b and a['mallas']==cantidad
            assert (raiz/'Source/BodyDesign'/modelo).read_bytes()==(salida/modelo).read_bytes()
            print(tipo,cantidad,'mallas coincidentes y fuente verificada.')
