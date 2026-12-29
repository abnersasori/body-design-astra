"""Auditoría independiente de los activos TC ya serializados.
python verificar_tc.py CARPETA_DE_ACTIVOS --fuentes CARPETA_DE_CASOS [--informe ARCHIVO]
No vuelve a crear máscaras ni superficies. Compara sus bytes con sus referencias.
"""
from pathlib import Path
import hashlib,json,argparse
from collections import Counter
import numpy as np
import nibabel as ni
from scipy import ndimage as nd
import manifold3d as mf

def firma(file):
    with file.open('rb') as f:
        return hashlib.file_digest(f,'sha256').hexdigest()

def validar_malla(buffer,p):
    nv=p['nv']; nt=p['nt']
    inicio=p['inicio']
    v=np.frombuffer(buffer,dtype='<f4',count=nv*3,offset=inicio).reshape(nv,3).astype('f8')
    t=np.frombuffer(buffer,dtype='<i4',count=nt*3,offset=inicio+12*nv).reshape(nt,3)
    assert np.all(np.isfinite(v)) and t.min()==0 and t.max()==nv-1
    assert np.unique(t).size==nv
    assert np.unique(v,axis=0).shape[0]==nv, (p['id'],'Vértices geométricos coincidentes')
    # Motor de comprobación de variedades orientadas distinto del simplificador.
    solido=mf.Manifold(mf.Mesh64(v,t.astype('u8')))
    assert solido.num_tri()==nt and solido.num_vert()==nv
    vol=float(solido.volume()/1000.)
    assert vol>0 and abs(vol-p['ml_malla'])<.00051, (p['id'],vol,p['ml_malla'])
    # Cada semiarista dirigida existe una vez y tiene su opuesta una vez.
    e=np.column_stack((t.ravel(),t[:,[1,2,0]].ravel())).astype('i8')
    fwd=np.sort(e[:,0]*nv+e[:,1])
    rev=np.sort(e[:,1]*nv+e[:,0])
    assert np.all(fwd==rev) and np.all(np.diff(fwd)>0)
    # Convención de signos de semiarista y volumen en el espacio almacenado.
    assert abs(100.*(vol*1000./(3.375*p['voxeles'])-1)-p['diferencia_pct'])<.00051
    assert p['componentes']==p['componentes_mc'] and p['genero']==p['genero_mc']
    assert all(p[k]==0 for k in ['vertices_libres','caras_nulas','aristas_abiertas','aristas_multiples',
        'pares_mal_orientados','vertices_no_manifold','caras_intersecadas'])
    assert p['falsos_positivos']-p['falsos_negativos']==p['voxeles_malla']-p['voxeles']
    assert abs(p['dice']-2*(p['voxeles']-p['falsos_negativos'])/(p['voxeles_malla']+p['voxeles']))<.000000051
    return vol

def auditoria(base,fuentes):
    doc=json.loads((base/'volumen.json').read_text(encoding='utf8'))
    casos=doc['casos'];piezas=doc['piezas']
    datos=(base/'volumen.bin').read_bytes()
    masks=(base/'mascaras.bin').read_bytes()
    assert hashlib.sha256(datos).hexdigest()==doc['malla_sha256']
    assert hashlib.sha256(masks).hexdigest()==doc['mascaras_sha256']
    assert doc['formato_mascaras']=='xyz_C_lsb0_v1'
    assert len(piezas)==110 and len(set(p['id'] for p in piezas))==110
    registros=[];n_bytes=0;n_bits=0
    for i,p in enumerate(piezas,1):
        assert p['indice']==i and p['inicio']==n_bytes and p['mascara_inicio']==n_bits
        n_bytes+=12*(p['nv']+p['nt'])
        n_bits+=p['mascara_bytes']
        vol=validar_malla(datos,p)
        if i%10==0: print('Geometría válida',i,p['id'],round(vol,3),flush=True)
    assert n_bytes==len(datos) and n_bits==len(masks)
    for c in casos:
        case=c['id']
        xyz=tuple(c['dim'])
        n=int(np.prod(xyz))
        archivo=base/(case+'.vox')
        assert archivo.stat().st_size==3*n and firma(archivo)==c['vox_sha256']
        orig=fuentes/case
        tc=orig/'ct.nii.gz'
        assert firma(tc)==c['sha256']
        ref=ni.load(tc)
        assert ref.shape==xyz and np.allclose(ref.affine,c['afine'])
        etiquetas=np.memmap(archivo,dtype='u1',mode='r',offset=2*n,shape=xyz)
        original=np.memmap(archivo,dtype='<i2',mode='r',shape=xyz)
        hu=np.asanyarray(ref.dataobj).astype('<i2',copy=False)
        if case=='s0187':
            hu=np.where(nd.binary_dilation(etiquetas>0,iterations=2),hu,-1024)
        assert np.array_equal(hu,original)
        del hu,ref,original
        num=np.zeros(xyz,dtype='u1')
        lab=np.zeros(xyz,dtype='u1')
        perdida={}
        for p in piezas:
            if p['caso']!=case: continue
            path=orig/(p['id']+'.nii.gz')
            if not path.exists():path=orig/'segmentations'/path.name
            assert firma(path)==p['sha256'],path
            ref=ni.load(path);mask=np.asanyarray(ref.dataobj)
            assert mask.shape==xyz and np.allclose(ref.affine,c['afine'])
            a=np.array(p['mascara_origen'],dtype=int)
            tam=np.array(p['mascara_dim'],dtype=int)
            assert np.all((a>=0)&(tam>0)&(a+tam<=xyz))
            assert p['parcial']==bool(np.any(a==0) or np.any(a+tam==xyz))
            assert np.allclose(tam*1.5,p['tam'])
            centro=(a+(tam-1)*.5-(np.array(xyz)-1)*.5)*np.array([-1.5,1.5,1.5])
            assert np.allclose(centro,p['centro'])
            sl=tuple(slice(u,u+k) for u,k in zip(a,tam))
            offset=p['mascara_inicio'];length=p['mascara_bytes'];count=int(np.prod(tam))
            assert length==(count+7)//8
            packed=masks[offset:offset+length]
            assert hashlib.sha256(packed).hexdigest()==p['mascara_sha256']
            # Lectura por desplazamientos y bits igual al contrato de UE,
            # sin usar np.unpackbits como en el codificador original.
            bits=np.frombuffer(packed,dtype=np.uint8)
            pts=np.arange(count,dtype=np.int32)
            crop=((bits[pts>>3]>>(pts&7).astype('u1'))&1).reshape(tam)
            if count%8: assert int(bits[-1])>>(count%8)==0
            assert np.array_equal(mask[sl],crop)
            assert int(np.count_nonzero(mask))==p['voxeles']==int(crop.sum())
            assert abs(3.375*p['voxeles']/1000.-p['ml'])<.00051
            num[sl]+=crop
            lab[sl][crop!=0]=p['indice']
            faltan=int(np.count_nonzero((crop!=0)&(etiquetas[sl]!=p['indice'])))
            if faltan: perdida[p['id']]=faltan
            if p['indice']%10==0:print('Máscara idéntica',p['indice'],p['id'],flush=True)
            del mask,crop,pts,ref
        assert np.array_equal(lab,etiquetas)
        cruce=int(np.count_nonzero(num>1))
        faltantes=sum(perdida.values())
        assert faltantes==int(num.sum())-int(np.count_nonzero(num))
        registros.append(dict(caso=case,hu_verificados=True,etiquetas_verificadas=True,
            posiciones_solapadas=cruce,pertenencias_recuperadas=faltantes,
            max_mascaras_por_voxel=int(np.max(num)),etiquetas_afectadas=len(perdida),
            recuperadas_por_organos=perdida))
        del lab,num,etiquetas
    return dict(casos=registros,cantidad=len(piezas),parciales=sum(x['parcial'] for x in piezas),
        bytes_mascaras=n_bits,bytes_geometria=n_bytes,total_caras=sum(x['nt'] for x in piezas),
        p95_max_mm=max(x['d95_mm'] for x in piezas),
        distancia_muestral_max_mm=max(x['dmax_muestra_mm'] for x in piezas),
        diferencia_abs_max_pct=max(abs(x['diferencia_pct']) for x in piezas),
        dice_min=min(x['dice'] for x in piezas),
        dice_mediana=float(np.median([x['dice'] for x in piezas])),
        isovalores=dict(Counter(x['isovalor_mc'] for x in piezas)),
        mascaras_no_centradas=[x['id'] for x in piezas if x['isovalor_mc']!=.5],
        lotes=dict(Counter(x['intento'] for x in piezas)),
        malla_sha256=doc['malla_sha256'],mascaras_sha256=doc['mascaras_sha256'])

if __name__=='__main__':
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('base',type=Path)
    ap.add_argument('--fuentes',type=Path,required=True)
    ap.add_argument('--informe',type=Path)
    args=ap.parse_args()
    resultado=auditoria(args.base,args.fuentes)
    texto=json.dumps(resultado,ensure_ascii=False,indent=2)
    print(texto)
    if args.informe:args.informe.write_text(texto,encoding='utf8')
