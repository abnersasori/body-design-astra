"""Fuentes de Anatomy Astra. Lectura estricta, sin escribir en el proyecto."""
from pathlib import Path
import csv, ctypes, hashlib, json, os, struct, sys

for name in ('OMP_NUM_THREADS','MKL_NUM_THREADS','BLIS_NUM_THREADS','OPENBLAS_NUM_THREADS',
             'TBB_NUM_THREADS','VECLIB_MAXIMUM_THREADS','NUMEXPR_NUM_THREADS'):
    os.environ[name] = '1'
if not __debug__:
    raise RuntimeError('Se requieren las aserciones de Python. No usar -O.')
if os.name == 'nt':
    k = ctypes.WinDLL('kernel32', use_last_error=True)
    k.GetCurrentProcess.restype = ctypes.c_void_p
    process = ctypes.c_void_p(k.GetCurrentProcess())
    proc, syst = ctypes.c_size_t(), ctypes.c_size_t()
    if not k.GetProcessAffinityMask(process, ctypes.byref(proc), ctypes.byref(syst)):
        raise ctypes.WinError(ctypes.get_last_error())
    if not k.SetProcessAffinityMask(process, ctypes.c_size_t(proc.value & -proc.value)):
        raise ctypes.WinError(ctypes.get_last_error())
elif hasattr(os,'sched_setaffinity'):
    os.sched_setaffinity(0, {min(os.sched_getaffinity(0))})

import numpy as np

HERE = Path(__file__).resolve().parent
ROOT = Path(os.environ.get('ASTRA_PROYECTO',Path.home()/'Documents'/'Anatomy Astra'))
TCDIR = Path(os.environ.get('ASTRA_TC_DATOS',ROOT/'Content'/'Datos'/'Astra'/'TC'))
LOBE_IDS = (2242,2243,2244,2245,2246)
KIDNEY_IDS = (2172,2174)
MAIN = LOBE_IDS + KIDNEY_IDS
STEP = np.array([-1.5,1.5,1.5])

def sha(path):
    with path.open('rb') as f:
        return hashlib.file_digest(f,'sha256').hexdigest()

def rows(path):
    with path.open(encoding='utf-8-sig',newline='') as f:
        return list(csv.DictReader(f))

def save_csv(path,data):
    assert data and all(set(r)==set(data[0]) for r in data)
    with path.open('w',encoding='utf-8-sig',newline='') as f:
        w = csv.DictWriter(f,fieldnames=list(data[0]))
        w.writeheader()
        w.writerows(data)

def read(path):
    return json.loads(path.read_text(encoding='utf-8'))

def save(path,data):
    path.write_text(json.dumps(data,ensure_ascii=False,indent=2,allow_nan=False)+'\n',encoding='utf-8')

def dataset(only_tc=False):
    for e in rows(HERE/'origenes.csv'):
        file=Path(e['ruta'])
        if file.parent.name=='TC':
            file=TCDIR/file.name
        elif only_tc:
            continue
        else:
            file=ROOT/file
        assert sha(file)==e['sha256'], e['ruta']
    n=read(TCDIR/'volumen.json')
    tc={s['indice']:s for s in n['piezas']}
    pairs={int(s['id_atlas']):s for s in rows(HERE/'seleccion.csv')}
    assert set(tc)==set(range(1,111))
    assert len(pairs)==len({s['id_tc'] for s in pairs.values()})==82
    assert sum(int(s['al_borde']) for s in pairs.values())==9
    assert n['malla_sha256']==sha(TCDIR/'volumen.bin')
    assert n['mascaras_sha256']==sha(TCDIR/'mascaras.bin')
    assert n['formato_mascaras']=='xyz_C_lsb0_v1'
    dims={}
    for case in n['casos']:
        assert case['espaciado_mm']==1.5
        assert np.array_equal(np.array(case['afine'])[:3,:3],1.5*np.eye(3))
        dims[case['id']]=np.array(case['dim'],dtype='i8')
    for i,r in pairs.items():
        t=tc[int(r['id_tc'])]
        assert t['caso']=='s0667' and t['id']==r['rotulo_tc'] and t['parcial']==bool(int(r['al_borde']))
        side='Izquierda' if 'left' in t['id'] else 'Derecha' if 'right' in t['id'] else ''
        assert side==r['lado'], (i,t['id'],side,r['lado'])
    return pairs,tc,dims

def ct_mesh(piece):
    v=np.fromfile(TCDIR/'volumen.bin',offset=piece['inicio'],dtype='<f4',count=piece['nv']*3)
    f=np.fromfile(TCDIR/'volumen.bin',offset=piece['inicio']+piece['nv']*12,dtype='<i4',count=piece['nt']*3)
    assert len(v)==piece['nv']*3 and len(f)==piece['nt']*3
    assert f.min()==0 and f.max()==piece['nv']-1 and np.isfinite(v).all()
    return v.reshape(-1,3).astype('f8'),f.reshape(-1,3)

def mask(piece,dim):
    start=np.array(piece['mascara_origen'])
    span=np.array(piece['mascara_dim'])
    assert np.all(start>=0) and np.all(start+span<=dim)
    assert bool(np.any(start==0) or np.any(start+span==dim))==piece['parcial']
    raw=np.fromfile(TCDIR/'mascaras.bin',dtype='u1',count=piece['mascara_bytes'],offset=piece['mascara_inicio'])
    assert hashlib.sha256(raw).hexdigest()==piece['mascara_sha256']
    n=int(span.prod())
    x=np.unpackbits(raw,count=n,bitorder='little').reshape(span)
    assert np.array_equal(np.packbits(x,bitorder='little'),raw)
    assert int(x.sum())==piece['voxeles']
    assert np.allclose((start+(span-1)*.5-(dim-1)*.5)*STEP,piece['centro'])
    assert np.allclose(span*1.5,piece['tam'])
    return x

def glb_data(file):
    blob=file.read_bytes()
    assert blob[:4]==b'glTF' and struct.unpack_from('<II',blob,4)==(2,len(blob))
    length=struct.unpack_from('<I',blob,12)[0]
    meta=json.loads(blob[20:20+length])
    offset=28+length
    assert len(meta['meshes'])==1 and len(meta['meshes'][0]['primitives'])==1
    assert all(not {'translation','scale','rotation','matrix'}.intersection(e) for e in meta['nodes'])
    pri=meta['meshes'][0]['primitives'][0]
    assert pri.get('mode',4)==4
    def accessor(key):
        m=pri['indices'] if key=='indices' else pri['attributes'][key]
        g=meta['accessors'][m]
        b=meta['bufferViews'][g['bufferView']]
        width={'SCALAR':1,'VEC2':2,'VEC3':3}[g['type']]
        typ={5125:'<u4',5126:'<f4',5123:'<u2'}[g['componentType']]
        stride=np.dtype(typ).itemsize*width
        assert not g.get('normalized',False) and b.get('byteStride',stride)==stride
        start=offset+b.get('byteOffset',0)+g.get('byteOffset',0)
        return np.frombuffer(blob,typ,count=g['count']*width,offset=start).reshape(-1,width)
    v=accessor('POSITION')
    ind=accessor('indices').reshape(-1,3)
    uv=accessor('TEXCOORD_0')[:,0]
    lab=np.rint(uv).astype('i4')
    assert np.isfinite(v).all() and np.isfinite(uv).all() and np.max(abs(uv-lab))<1.e-5
    assert int(ind.max())<len(v)==len(uv)
    row=lab[ind[:,0]]
    assert np.array_equal(row,lab[ind[:,1]]) and np.array_equal(row,lab[ind[:,2]])
    return v,ind,row

def atlas_meshes(pairs):
    orig=read(ROOT/'Fuente'/'piezas.json')
    data=read(ROOT/'Guiones'/'datos.json')
    assert len(orig)==len(data['nom'])==2248
    assert [p[2] for p in orig]==data['nom']
    out={}
    for group in sorted(set(r['archivo'] for r in pairs.values())):
        v,ind,row=glb_data(ROOT/'Fuente'/group)
        for i,r in pairs.items():
            if r['archivo']!=group:
                continue
            assert orig[i][1]==i and orig[i][0]+'.glb'==group
            rows=ind[row==i]
            assert len(rows)
            # Se conservan las posiciones de origen sin redondear ni cerrar huecos.
            a,b=np.unique(v[rows.ravel()],axis=0,return_inverse=True)
            a[a==0]=0.
            ff=b.reshape(-1,3).astype('i4')
            canon=np.sort(ff,axis=1)
            canon=canon[np.lexsort(canon.T[::-1])]
            h=hashlib.sha256(a.astype('<f4').tobytes()+canon.astype('<u4').tobytes()).hexdigest()
            assert h==r['huella_triangular'],i
            pos=a[:,[0,2,1]].astype('f8')*1000.
            center=(pos.min(0)+pos.max(0))*.5
            assert max(abs(center-np.array(data['cen'][i])*10.))<.00525
            assert max(abs(np.ptp(pos,axis=0)-np.array(data['tam'][i])*10.))<.00525
            # La permutación de dos ejes invierte el orden. Revertir el recorrido
            # de la cara restituye el signo original del volumen orientado.
            out[i]=(np.ascontiguousarray(pos),np.ascontiguousarray(ff[:,[0,2,1]]))
        del v,ind,row
    assert set(out)==set(pairs)
    return out

def geometry(v,f):
    t=v[f]
    n=np.cross(t[:,1]-t[:,0],t[:,2]-t[:,0])
    w=.5*np.linalg.norm(n,axis=1)
    area=w.sum()
    assert np.isfinite(area) and area>0
    c=np.einsum('i,ij->j',w,t.mean(axis=1))/area
    p=t-c
    # Segundo momento central integrado exactamente en cada triángulo.
    r2=np.einsum('i,i->',w,((p*p).sum((1,2))+(p.sum(1)**2).sum(1)))/(12.*area)
    # Tres integrales de flujo equivalentes en un sólido cerrado orientado.
    vol_xyz=(p.mean(axis=1)*n).sum(axis=0)/2000.
    return dict(weights=w,center=c,area=float(area),radius=float(np.sqrt(r2)),
                signed_ml=float(vol_xyz.mean()),spread_ml=float(np.ptp(vol_xyz)))

def inspect_mesh(v,f):
    import pymeshlab as pm
    g=geometry(v,f)
    a=np.column_stack((f.ravel(),f[:,[1,2,0]].ravel())).astype('i8')
    key=np.minimum(a[:,0],a[:,1])*len(v)+np.maximum(a[:,0],a[:,1])
    _,inv,num=np.unique(key,return_counts=True,return_inverse=True)
    sums=np.bincount(inv.ravel(),weights=(a[:,0]>a[:,1]))
    mesh=pm.MeshSet()
    mesh.add_mesh(pm.Mesh(v.astype('f8'),f.astype('i4')))
    top=mesh.get_topological_measures()
    assert top['faces_number']==len(f) and top['vertices_number']==len(v)
    mesh.compute_selection_by_self_intersections_per_face()
    issues=dict(aristas_abiertas=int(np.sum(num==1)),aristas_multiples=int(np.sum(num>2)),
                aristas_invertidas=int(np.sum((num==2)&(sums!=1))),
                vertices_no_variedad=int(top['non_two_manifold_vertices']),
                caras_cruzadas=int(mesh.current_mesh().face_selection_array().sum()),
                caras_casi_nulas=int(np.sum(g['weights']<1.e-7)))
    closed=not any(issues.values())
    if closed:
        assert g['spread_ml']<1.e-6
        alt=mesh.get_geometric_measures()
        assert abs(alt['mesh_volume']/1000.-g['signed_ml'])<max(1.e-6,abs(g['signed_ml'])*1.e-6)
    return dict(vertices=len(v),caras=len(f),componentes=int(top['connected_components_number']),
                genero=int(top['genus']) if closed else '',**issues,topologia_ok=int(closed),
                signo=int(np.sign(g['signed_ml'])) if closed else '',
                volumen_ml=round(abs(g['signed_ml']),6) if closed else '',
                area_mm2=round(g['area'],5),radio_mm=round(g['radius'],5),
                **{f'centro_{l}_mm':round(float(x),5) for l,x in zip('xyz',g['center'])})
