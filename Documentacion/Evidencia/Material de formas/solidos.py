"""Auditoría suplementaria. Las intersecciones se prueban dentro de cada cuerpo."""
from atlas import (HERE, ROOT, TCDIR, LOBE_IDS, KIDNEY_IDS, np, dataset, atlas_meshes,
                   ct_mesh, geometry, save_csv, rows, mask)
from controles import raster_set, summarize_overlap
from itertools import combinations
import argparse
from pathlib import Path
import manifold3d as mf

def solid(v,f):
    s=mf.Manifold(mf.Mesh64(v.copy(order='C'),f.astype('u8',order='C')))
    assert s.status()==mf.Error.NoError
    assert s.num_tri()==len(f) and s.num_vert()==len(v)
    assert abs(s.volume()/1000.-geometry(v,f)['signed_ml'])<1.e-6
    return s

def shared_masks(u,v,dims):
    assert u['caso']==v['caso']=='s0667'
    dim=dims['s0667']
    au,av=np.array(u['mascara_origen']),np.array(v['mascara_origen'])
    lo=np.maximum(au,av)
    hi=np.minimum(au+u['mascara_dim'],av+v['mascara_dim'])
    if np.any(lo>=hi):return 0
    def box(p,a):
        return mask(p,dim)[tuple(slice(i,j) for i,j in zip(lo-a,hi-a))]
    return int(np.sum(box(u,au)&box(v,av)))

def intersection(m,n):
    cross=m^n
    assert cross.status()==mf.Error.NoError
    val=float(cross.volume()/1000.)
    assert -1.e-9<val<=min(m.volume(),n.volume())/1000.+1.e-7
    return max(val,0.)

def combine(group,body,shapes):
    whole=shapes[group[0]]
    for i in group[1:]:whole=whole+shapes[i]
    assert whole.status()==mf.Error.NoError
    parts=sum(shapes[i].volume() for i in group)/1000.
    union=whole.volume()/1000.
    assert parts>=union-1.e-6 and union>0
    return dict(origen=body,ids_atlas=' | '.join(str(i) for i in group),
                suma_ml=round(parts,9),union_ml=round(union,9),
                exceso_ml=round(parts-union,9),
                exceso_pct=round(100.*(parts/union-1.),8))

def run(folder):
    folder=folder.resolve()
    if any(folder.is_relative_to(p.resolve()) for p in (ROOT,TCDIR)):
        raise ValueError('No escribir en la aplicación.')
    pairs,tc,dims=dataset()
    use=sorted(int(p['id_atlas']) for p in rows(folder/'Comparacion.csv'))
    assert len(use)==57 and len(set(use))==57
    extra=dict(archivo='viscera.glb',huella_triangular=
        '6b6340c68023327a9877637711c01ecce7764bb4e06c09bdd70e67f9a35ff604')
    meshes=atlas_meshes({**pairs,2122:extra})
    lookup={i:tc[int(pairs[i]['id_tc'])] for i in use}
    sets=[('atlas',{i:meshes[i] for i in use}),('tc',{i:ct_mesh(lookup[i]) for i in use})]
    contacts=[]
    sums=[]
    vox=[]
    for origin,body in sets:
        shapes={i:solid(*mesh) for i,mesh in body.items()}
        boxes={i:(v.min(axis=0),v.max(axis=0)) for i,(v,f) in body.items()}
        for i,j in combinations(use,2):
            # Una separación de cajas excluye volumen compartido.
            if np.any(boxes[i][0]>=boxes[j][1]) or np.any(boxes[j][0]>=boxes[i][1]):continue
            a,b=shapes[i],shapes[j]
            v=intersection(a,b)
            w=intersection(b,a)
            assert abs(v-w)<1.e-6,(i,j,v,w)
            voxels=shared_masks(lookup[i],lookup[j],dims) if origin=='tc' else ''
            contacts.append(dict(origen=origin,id_atlas_a=i,id_atlas_b=j,estructura_a=pairs[i]['nombre'],
                          estructura_b=pairs[j]['nombre'],interseccion_ml=round(v,9),
                          pct_del_menor=round(100000.*v/min(a.volume(),b.volume()),8),
                          voxeles_compartidos_mascaras=voxels))
            if origin=='atlas' and v>1.:
                for step in ((1.5,1.) if i==83 else (.75,.5)):
                    scene=raster_set([body[i],body[j]],step,np.zeros(3))
                    vox.extend(summarize_overlap(scene,(i,j),origin,step,0.))
                    del scene
        for group in (LOBE_IDS,KIDNEY_IDS,(2172,2157),(2174,2158),(2055,2157),(83,615)):
            sums.append(combine(group,origin,shapes))
        if origin=='atlas':
            shapes[2122]=solid(*meshes[2122])
            sums.append(combine((1930,2122),origin,shapes))
    save_csv(folder/'Contactos.csv',contacts)
    save_csv(folder/'Uniones.csv',sums)
    save_csv(folder/'Contactos_reticula.csv',vox)
    print('Pares con cajas solapadas',len(contacts),'uniones',len(sums),'rejillas',len(vox))
    for r in sums[:3]+sums[6:8]:print(r)

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--salida',type=Path,default=HERE/'calculo')
    run(p.parse_args().salida)
