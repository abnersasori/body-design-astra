"""Anatomy Astra. Reconstrucción reproducible desde TC y máscaras originales.
Uso: python reconstruir_tc.py carpeta_ct [--salida CARPETA]
Dos casos independientes de TotalSegmentator. El segundo aporta solo el encéfalo.
Sigue el orden de catálogo, colores y formato de VOX de la versión anterior.
El mapa de etiquetas de VOX es solo para contexto. La referencia binaria de cada
pieza se guarda sin pérdida en mascaras.bin incluso si otras máscaras se solapan.
"""
from pathlib import Path
import argparse, csv, hashlib, json, os
for var in ('OPENBLAS_NUM_THREADS','OMP_NUM_THREADS','TBB_NUM_THREADS','MKL_NUM_THREADS'):
    os.environ.setdefault(var,'1')
import numpy as np
import nibabel as ni
from scipy import ndimage as nd
from scipy.spatial import cKDTree
from skimage.measure import marching_cubes

names={}
for line in """1 lung_upper_lobe_right Lóbulo superior derecho
1 lung_middle_lobe_right Lóbulo medio derecho
1 lung_lower_lobe_right Lóbulo inferior derecho
1 lung_upper_lobe_left Lóbulo superior izquierdo
1 lung_lower_lobe_left Lóbulo inferior izquierdo
1 trachea Tráquea
2 heart Corazón
2 atrial_appendage_left Orejuela izquierda
2 aorta Aorta
2 pulmonary_vein Venas pulmonares
2 superior_vena_cava Vena cava superior
2 inferior_vena_cava Vena cava inferior
2 brachiocephalic_trunk Tronco braquiocefálico
2 portal_vein_and_splenic_vein Venas porta y esplénica
3 kidney_left Riñón izquierdo
3 kidney_right Riñón derecho
3 urinary_bladder Vejiga
4 liver Hígado
4 gallbladder Vesícula biliar
4 pancreas Páncreas
4 stomach Estómago
4 esophagus Esófago
4 duodenum Duodeno
4 colon Colon
4 small_bowel Intestino delgado
5 thyroid_gland Tiroides
5 adrenal_gland_left Suprarrenal izquierda
5 adrenal_gland_right Suprarrenal derecha
6 spleen Bazo
7 brain Encéfalo
7 spinal_cord Médula espinal
8 prostate Próstata
9 costal_cartilages Cartílagos costales
9 sternum Esternón
9 sacrum Sacro
9 skull Cráneo parcial""".splitlines():
    k,id,name=line.split(' ',2);names[id]=(name,int(k))
for side,sex in [('right','derech'),('left','izquierd')]:
    for k,s,nom,end in [(2,'brachiocephalic_vein','Vena braquiocefálica','a'),(2,'common_carotid_artery','Carótida común','a'),(2,'subclavian_artery','Subclavia','a'),(2,'iliac_artery','Arteria ilíaca','a'),(2,'iliac_vena','Vena ilíaca','a'),(9,'clavicula','Clavícula','a'),(9,'scapula','Escápula','a'),(9,'femur','Fémur','o'),(9,'humerus','Húmero','o'),(9,'hip','Coxal','o'),(10,'iliopsoas','Iliopsoas','o'),(10,'autochthon','Músculo profundo del dorso','o'),(10,'gluteus_maximus','Glúteo mayor','o'),(10,'gluteus_medius','Glúteo medio','o'),(10,'gluteus_minimus','Glúteo menor','o')]:
        names[s+'_'+side]=(nom+' '+sex+end,k)
    for i in range(1,13):names['rib_'+side+'_'+str(i)]=(f'Costilla {sex}a {i}',9)
for serie,n in [('C',7),('T',12),('L',5),('S',1)]:
    for i in range(1,n+1):names[f'vertebrae_{serie}{i}']=(f'Vértebra {serie}{i}',9)
paleta={1:0xD27368,2:0xBB3B3B,3:0xA64A40,4:0xB26656,5:0xE8B560,6:0x963553,7:0xDEC3A5,8:0xD89A7C,9:0xDFCEB7,10:0xA74443}
tonos=dict(lung_upper_lobe_right=0xCB7160,lung_lower_lobe_right=0xB9605F,lung_middle_lobe_right=0xE09078,lung_upper_lobe_left=0xD87867,lung_lower_lobe_left=0xB55A58,trachea=0xDDB699,stomach=0xD49378,pancreas=0xE0AD67,gallbladder=0x67854E,liver=0x823239,heart=0xA02E32,aorta=0xDD493C,pulmonary_vein=0xE26759,colon=0xC59472,small_bowel=0xDDA084,urinary_bladder=0xDCAA7C,costal_cartilages=0xAFB9B7)

def alisa(v,f,it=2):
    aristas=np.concatenate((f[:,[0,1]],f[:,[1,2]],f[:,[2,0]]))
    a,b=aristas[:,0],aristas[:,1];n=np.maximum(1,np.bincount(a,minlength=len(v)))[:,None]
    for _ in range(it):
        for k in [.52,-.53]:
            vecino=np.column_stack([np.bincount(a,weights=v[b,i],minlength=len(v)) for i in range(3)])/n
            v=v+k*(vecino-v)
    return v

def lista3(values):
    return [round(float(x),3) for x in values]

def guardar_json(p, obj):
    p.write_text(json.dumps(obj,ensure_ascii=False,indent=1),encoding='utf-8')

def sha_archivo(p):
    with p.open('rb') as f:
        return hashlib.file_digest(f,'sha256').hexdigest()

def extraer(datos, dest):
    meta=[]
    piezas=[]
    with (dest/'mascaras.bin').open('wb') as binario:
        for caso in ['s0667','s0187']:
            ruta=datos/caso
            ct=ni.load(ruta/'ct.nii.gz')
            assert np.allclose(ct.affine[:3,:3],np.eye(3)*1.5)
            dim=tuple(ct.shape)
            hu=np.asarray(ct.dataobj,dtype='<i2')
            lab=np.zeros(dim,dtype=np.uint8,order='C')
            shift=(np.asarray(dim)-1)*.5
            step=np.array([-1.5,1.5,1.5])
            meta.append(dict(id=caso,dim=list(dim),espaciado_mm=1.5,afine=ct.affine.tolist(),sha256=sha_archivo(ruta/'ct.nii.gz')))
            for key,(nombre,grupo) in names.items():
                if (key=='brain')!=(caso=='s0187'):
                    continue
                file=ruta/(key+'.nii.gz')
                if not file.exists():
                    continue
                n=ni.load(file)
                assert n.shape==dim and np.allclose(n.affine,ct.affine), key
                a=np.asanyarray(n.dataobj)
                if a.max()<1 or a.sum()<60:
                    print('Sin cobertura suficiente:',key,flush=True)
                    continue
                assert a.min()==0 and a.max()==1, key
                sl=nd.find_objects(a.astype(np.uint8,copy=False),max_label=1)[0]
                region=np.ascontiguousarray(a[sl],dtype=np.bool_)
                nvox=int(region.sum())
                assert nvox==int(a.sum()),key
                L=np.array([s.start for s in sl],dtype=int)
                H=np.array([s.stop-1 for s in sl],dtype=int)
                parcial=bool(np.any(L==0) or np.any(H==np.array(dim)-1))
                centro=(L+H)*.5
                indice=len(piezas)+1
                lab[sl][region]=indice
                # Filas C (Z contiguo), LSB primero, relleno cero solo al final.
                bloque=np.packbits(region.ravel(order='C'),bitorder='little')
                assert np.array_equal(np.unpackbits(bloque,bitorder='little',count=region.size).reshape(region.shape),region)
                inicio=binario.tell()
                bloque.tofile(binario)
                color=tonos.get(key,0x495890 if 'vena' in key or 'vein' in key else paleta[grupo])
                piezas.append(dict(indice=indice,id=key,organo=nombre,caso=caso,grupo=grupo,color=color,parcial=parcial,
                    centro=lista3((centro-shift)*step),tam=lista3((H-L+1)*1.5),corte=np.rint(centro).astype(int).tolist(),
                    voxeles=nvox,ml=round(nvox*3.375/1000,3),sha256=sha_archivo(file),
                    mascara_inicio=inicio,mascara_bytes=len(bloque),mascara_origen=L.tolist(),mascara_dim=list(region.shape),
                    mascara_sha256=hashlib.sha256(bloque).hexdigest()))
                print('Máscara',indice,key,nvox,len(bloque),flush=True)
                del a,n,region
            if caso=='s0187':
                hu=np.where(nd.binary_dilation(lab>0,iterations=2),hu,-1024).astype('<i2')
            with (dest/(caso+'.vox')).open('wb') as archivo:
                hu.astype('<i2',copy=False).tofile(archivo)
                lab.tofile(archivo)
            del hu,lab
    for caso in meta:
        caso['vox_sha256']=sha_archivo(dest/(caso['id']+'.vox'))
    doc=dict(casos=meta,piezas=piezas,formato_mascaras='xyz_C_lsb0_v1',
            mascaras_sha256=sha_archivo(dest/'mascaras.bin'))
    guardar_json(dest/'mascaras_idx.json',doc)
    return doc

def leer_mascara(archivo,p):
    archivo.seek(p['mascara_inicio'])
    raw=archivo.read(p['mascara_bytes'])
    assert hashlib.sha256(raw).hexdigest()==p['mascara_sha256']
    tam=p['mascara_dim']
    a=np.unpackbits(np.frombuffer(raw,dtype=np.uint8),count=int(np.prod(tam)),bitorder='little').reshape(tam)
    assert int(a.sum())==p['voxeles']
    return a

def volumen_con_signo(v,f):
    a,b,c=(v.astype('f8')-v.mean(axis=0))[f].transpose(1,0,2)
    return float(np.einsum('ij,ij->',a,np.cross(b,c))/6000.)

def superficie_original(region, p, dim, iso=.5):
    orig,f,_,_=marching_cubes(np.pad(region,1).astype('f4'),iso,allow_degenerate=False,method='lewiner')
    shift=(np.array(dim)-1)*.5
    orig=(orig+np.asarray(p['mascara_origen'])-1-shift)*np.array([-1.5,1.5,1.5])
    f=f.copy()
    if volumen_con_signo(orig,f)<0:
        f=f[:,::-1].copy()
    return np.ascontiguousarray(orig,dtype='f8'),np.ascontiguousarray(f,dtype='i4')


def raster(v,f,p,dim,mascara):
    """Devuelve Dice y conteos por clasificación independiente de centros voxel.
    Centra y orienta los vértices serializados en la caja de la máscara, luego
    recorre rayos Z. El desplazamiento minúsculo evita aristas de la grilla.
    """
    x=v.astype('f8')/np.array([-1.5,1.5,1.5])+(np.array(dim)-1)*.5-np.array(p['mascara_origen'])+2.
    nx,ny,nz=(n+4 for n in mascara.shape)
    assert np.all(x.min(0)>=0) and np.all(x.max(0)<[nx,ny,nz]),p['id']
    for eps in (np.array([3.1742971e-6,1.3141592e-6,0.]),np.array([-7.259183e-6,4.19233e-6,0.])):
        zmap=np.zeros((nx,ny,nz+1),dtype=np.int16)
        y=x-eps
        for offset in range(0,len(f),26000):
            vf=y[f[offset:offset+26000]]
            a,b,c=vf.transpose(1,0,2)
            e1=b-a
            e2=c-a
            det=e1[:,0]*e2[:,1]-e2[:,0]*e1[:,1]
            low=np.ceil(vf[:,:,:2].min(1)).astype(int)
            high=np.floor(vf[:,:,:2].max(1)).astype(int)
            sizes=np.maximum(0,high-low+1)
            span=sizes[:,0]*sizes[:,1]
            span[np.abs(det)<1.e-13]=0
            ids=np.repeat(np.arange(len(span)),span)
            if not len(ids):
                continue
            kk=np.arange(len(ids))-(np.cumsum(span)-span)[ids]
            i=low[ids,0]+kk//sizes[ids,1]
            j=low[ids,1]+kk%sizes[ids,1]
            di=i-a[ids,0];dj=j-a[ids,1]
            u=(di*e2[ids,1]-dj*e2[ids,0])/det[ids]
            w=(dj*e1[ids,0]-di*e1[ids,1])/det[ids]
            ok=(u>=0)&(w>=0)&(u+w<=1)
            ids=ids[ok]
            z=a[ids,2]+u[ok]*e1[ids,2]+w[ok]*e2[ids,2]
            k=np.ceil(z).astype(int)
            np.add.at(zmap,(i[ok],j[ok],k),np.sign(det[ids]).astype(np.int16))
        np.cumsum(zmap,axis=2,dtype=np.int16,out=zmap)
        if not np.any(zmap[:,:,-1]) and abs(zmap).max()<=1:
            break
    else:
        raise ValueError('Clasificación inconsistente en '+p['id'])
    union=int(np.count_nonzero(zmap))
    cubiertos=int(np.count_nonzero((zmap[2:-2,2:-2,2:-3]!=0)&mascara.astype(bool)))
    origen=int(mascara.sum())
    return dict(dice=round(2*cubiertos/(origen+union),7),falsos_positivos=union-cubiertos,
                falsos_negativos=origen-cubiertos,voxeles_malla=union)

def comprobacion_caras(v,f):
    """Control de índices, caras, dirección y relación arista-cara de los bytes finales."""
    assert np.all(np.isfinite(v)) and int(f.min())>=0 and int(f.max())<len(v)
    a,b,c=v.astype('f8')[f].transpose(1,0,2)
    areas=np.linalg.norm(np.cross(b-a,c-a),axis=1)*.5
    libres=int((np.bincount(f.ravel(),minlength=len(v))==0).sum())
    tramos=np.vstack([f[:,:2],f[:,1:],f[:,[2,0]]])
    h=np.minimum(tramos[:,0],tramos[:,1]).astype('i8')*(len(v)+1)+np.maximum(tramos[:,0],tramos[:,1])
    _,inv,n=np.unique(h,return_counts=True,return_inverse=True)
    orient=np.bincount(inv,weights=(tramos[:,0]>tramos[:,1]).astype(int))
    return dict(vertices_libres=libres,caras_nulas=int(np.sum(areas<1.e-7)),aristas_abiertas=int(np.sum(n==1)),
                aristas_multiples=int(np.sum(n>2)),pares_mal_orientados=int(np.sum((n==2)&(orient!=1))))

def caracterizacion(v,f,buscar_cruces=True):
    import pymeshlab as pm
    s=pm.MeshSet();s.add_mesh(pm.Mesh(v.astype('f8'),f.astype('i4')))
    t=s.get_topological_measures()
    informe=dict(componentes=int(t['connected_components_number']),genero=int(t['genus']),
                 vertices_no_manifold=int(t['non_two_manifold_vertices']))
    cruzados=np.empty(0,dtype=int)
    if buscar_cruces:
        s.compute_selection_by_self_intersections_per_face()
        cruzados=np.flatnonzero(s.current_mesh().face_selection_array())
        informe['caras_intersecadas']=len(cruzados)
    return informe,cruzados

def decimar(orig,tri,objetivo,suavizado,libre,protegidos=None):
    """Colapso cuadrático con condición de enlace y protección de normales."""
    import pymeshlab as pm
    if objetivo>=len(tri):
        return orig.astype('<f4'),tri.astype('<i4')
    v=alisa(orig,tri,suavizado) if suavizado else orig.copy()
    s=pm.MeshSet()
    restringido=False
    if protegidos is not None and len(protegidos):
        distancia=cKDTree(protegidos).query(orig,distance_upper_bound=5.5)[0]
        peso=np.clip((distancia-3.3)/2.,0,1)
        v=orig+(v-orig)*peso[:,None]
        permitidas=(distancia>3.3)[tri].all(1)
        restringido=True
    if restringido:
        if not np.any(permitidas):return orig.astype('<f4'),tri.astype('<i4')
        s.add_mesh(pm.Mesh(v,tri,f_scalar_array=permitidas.astype('f8')))
        s.compute_selection_by_scalar_per_face(minq=.5,maxq=1.,inclusive=True)
        assert s.current_mesh().selected_face_number()==int(permitidas.sum())
    else:
        s.add_mesh(pm.Mesh(v,tri))
    s.meshing_decimation_quadric_edge_collapse(targetfacenum=int(objetivo),preserveboundary=True,
        preservenormal=True,preservetopology=True,autoclean=False,optimalplacement=bool(libre),
        qualitythr=.48,selected=restringido)
    s.current_mesh().compact()
    vv=s.current_mesh().vertex_matrix().astype('<f4')
    ff=s.current_mesh().face_matrix().astype('<i4')
    return vv,ff

def reconstruir_pieza(p,region,dim):
    # Empates exactos en sillas de la interpolación de celdas binarias
    # pueden dar aristas cuádruples con isovalor 0.5. Desempatar hacia
    # dentro solo cuando haga falta, sin cambiar ningún bit de la máscara.
    for iso in (.5,.5001,.4999):
        orig,tri=superficie_original(region,p,dim,iso)
        raw_datos=comprobacion_caras(orig,tri)
        if any(raw_datos.values()):continue
        base,_=caracterizacion(orig,tri,False)
        if not base['vertices_no_manifold']:break
    else:raise ValueError((p['id'],'Isocontorno original ambiguo',raw_datos))
    original_ml=p['voxeles']*3.375/1000.
    vmc=volumen_con_signo(orig,tri)
    nombre=p['id']
    nv=12500 if p['grupo'] in (1,3,7) or nombre in ('heart','aorta','liver') else (8800 if p['grupo'] not in (9,10) else 2900)
    objetivo=min(nv,max(len(tri)//5,900))
    if base['genero']>28 or base['componentes']>8:
        objetivo=max(objetivo,len(tri)//6)
    if nombre in ('costal_cartilages','sacrum','small_bowel'):
        objetivo=max(objetivo,len(tri)//5)
    if p['grupo']==2 and original_ml<12:
        objetivo=max(objetivo,len(tri)//2)
    kdt=cKDTree(orig)
    puntos=[]
    for intento,(n,it,libre,proteger) in enumerate([
            (objetivo,1,True,False),
            (max(objetivo*3//2,len(tri)//4),1,True,True),
            (max(objetivo*2,len(tri)//3),0,False,True),
            (len(tri),0,False,False)]):
        v,f=decimar(orig,tri,n,it,libre,np.asarray(puntos) if proteger and puntos else None)
        errores=comprobacion_caras(v,f)
        topo,cruces=caracterizacion(v,f)
        if len(cruces):
            puntos.extend(v[f[cruces]].reshape(-1,3).tolist())
        if any(errores.values()) or topo['caras_intersecadas'] or any(topo[k]!=base[k] for k in base):
            print('Reintento topológico',nombre,intento,len(f),errores,topo,flush=True)
            continue
        vm=volumen_con_signo(v,f)
        if vm<=0: raise ValueError('Orientación incorrecta en '+nombre)
        dif=100.*(vm/original_ml-1)
        muestras=np.vstack((v,v[f].mean(axis=1)))
        dist=kdt.query(muestras)[0]
        d95=float(np.percentile(dist,95))
        dmax=float(dist.max())
        try:
            prueba=raster(v,f,p,dim,region)
        except ValueError:
            print('Reintento de clasificación',nombre,intento,flush=True)
            continue
        # Preservar el máximo de superficie original cuando la simplificación
        # no representa la máscara. El Dice usa los centros de vóxel.
        if n<len(tri) and (prueba['dice']<.994 or d95>1.24 or dmax>2.1 or abs(dif)>max(3.,abs(100.*(vmc/original_ml-1.))+.51)):
            print('Reintento de cobertura',nombre,intento,len(f),prueba['dice'],round(dif,3),round(d95,3),round(dmax,3),flush=True)
            continue
        extra=dict(nv=len(v),nt=len(f),ml_malla=round(vm,3),ml_original_mc=round(vmc,3),
                diferencia_pct=round(dif,3),d95_mm=round(d95,3),dmax_muestra_mm=round(dmax,3),
                componentes_mc=base['componentes'],genero_mc=base['genero'],nt_mc=len(tri),
                intento=intento+1,isovalor_mc=iso,iteraciones_suavizado=it,**errores,**topo,**prueba)
        return v,f,extra
    raise ValueError('No existe candidato válido para '+nombre)

def crear_mallas(doc,dest):
    # Caché optativa fuera de Content, invalidada por el SHA del programa.
    temp=os.environ.get('ASTRA_TC_TRABAJO','')
    cache=Path(temp) if temp else None
    if cache:cache.mkdir(parents=True,exist_ok=True)
    codigo=sha_archivo(Path(__file__))
    dimensiones={x['id']:x['dim'] for x in doc['casos']}
    with (dest/'mascaras.bin').open('rb') as mascaras, (dest/'volumen.bin').open('wb') as archivo:
        for p in doc['piezas']:
            key=p['id'];ficha=cache/(key+'.npz') if cache else None
            region=leer_mascara(mascaras,p)
            clave=codigo+p['mascara_sha256']
            guardado=False
            if ficha and ficha.exists():
                with np.load(ficha,allow_pickle=False) as datos:
                    if str(datos['clave'])==clave:
                        v,f,extra=datos['v'],datos['f'],json.loads(str(datos['extra']))
                        guardado=True
            if not guardado:
                v,f,extra=reconstruir_pieza(p,region,dimensiones[p['caso']])
                if ficha:np.savez(ficha,v=v,f=f,extra=json.dumps(extra),clave=clave)
            p['inicio']=archivo.tell()
            p.update(extra)
            v.astype('<f4',copy=False).tofile(archivo)
            f.astype('<i4',copy=False).tofile(archivo)
            print('Malla',p['indice'],key,p['nt'],p['diferencia_pct'],p['d95_mm'],p['dice'],p['intento'],flush=True)
    doc['malla_sha256']=sha_archivo(dest/'volumen.bin')
    doc['script_sha256']=codigo
    guardar_json(dest/'volumen.json',doc)
    csvdir=(Path(__file__).resolve().parent/'atlas') if Path(__file__).resolve().parent.name=='Guiones' else dest
    csvdir.mkdir(parents=True,exist_ok=True)
    with (csvdir/'mediciones_tc.csv').open('w',encoding='utf-8-sig',newline='') as fo:
        tabla=csv.DictWriter(fo,list(doc['piezas'][0]))
        tabla.writeheader();tabla.writerows(doc['piezas'])
    print('TOTAL',len(doc['piezas']),flush=True)

def main():
    home=Path(__file__).resolve().parent
    defecto=(home.parent/'Content/Datos/Astra/TC') if home.name=='Guiones' else home
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('datos',type=Path)
    ap.add_argument('--salida',type=Path,default=defecto)
    modos=ap.add_mutually_exclusive_group()
    modos.add_argument('--solo-mascaras',action='store_true')
    modos.add_argument('--desde-mascaras',action='store_true')
    args=ap.parse_args()
    dest=args.salida
    dest.mkdir(exist_ok=True,parents=True)
    if args.desde_mascaras:
        doc=json.loads((dest/'mascaras_idx.json').read_text(encoding='utf8'))
        assert doc['mascaras_sha256']==sha_archivo(dest/'mascaras.bin')
    else:
        doc=extraer(args.datos,dest)
    if not args.solo_mascaras:
        crear_mallas(doc,dest)

if __name__=='__main__':
    main()
