"""Controles internos por etiqueta sin comparar personas ni modificar el estudio."""
from atlas import (STEP, ROOT, MAIN, LOBE_IDS, KIDNEY_IDS, np, mask, ct_mesh, geometry,
                   inspect_mesh, read, atlas_meshes)
from motor import render_grid
from distancias import Pair,iso_mask
from scipy import ndimage as nd
from itertools import combinations

def xyz(prefix,values):
    return {prefix+axis+'_mm':round(float(val),6) for axis,val in zip('xyz',values)}

def components(x,t,dim):
    lab,n=nd.label(x,nd.generate_binary_structure(3,3))
    counts=np.bincount(lab.ravel())[1:]
    assert int(counts.sum())==t['voxeles']
    boxes=nd.find_objects(lab,max_label=n)
    center=nd.center_of_mass(x,lab,list(range(1,n+1)))
    order=np.argsort(-counts,kind='stable')
    rows=[]
    start=np.array(t['mascara_origen'])
    def bounds(i):
        return np.array([(s.start,s.stop) for s in boxes[i]])
    large=bounds(order[0])
    for rank,i in enumerate(order):
        b=bounds(i)
        # Separación mínima de las cajas de vóxeles. Una distancia cero
        # también es posible para componentes desconectados.
        gap=np.maximum(0,np.maximum(large[:,0]-b[:,1],b[:,0]-large[:,1]))
        c=(np.array(center[i])+start-(dim-1)*.5)*STEP
        rows.append(dict(id_tc=t['indice'],rotulo=t['id'],orden=rank+1,voxeles=int(counts[i]),
                  volumen_ml=round(int(counts[i])*3.375/1000.,8),
                  **xyz('centro_',c),**xyz('extension_',(b[:,1]-b[:,0])*1.5),
                  separacion_cajas_mm=round(float(np.linalg.norm(gap)*1.5),6)))
    return rows

def check_grid(x,t,dim,v,f):
    # Al invertir el signo de X en la transformación a índices vuelve a cambiar el recorrido.
    pad=3
    q=v/STEP+(dim-1)*.5-np.array(t['mascara_origen'])+pad
    faces=f[:,[0,2,1]]
    old=np.pad(x,pad)
    mesh=render_grid(q,faces,old.shape,axis=1)
    disagree=np.zeros_like(old)
    for axis in (0,2):
        other=render_grid(q,faces,old.shape,axis=axis)
        disagree|=other^mesh
    fp=int(np.sum(mesh&(1-old)))
    fn=int(np.sum(old&(1-mesh)))
    tp=int(np.sum(old&mesh))
    dice=2*tp/(2*tp+fp+fn)
    assert tp+fn==t['voxeles'] and tp+fp==t['voxeles_malla']
    assert (fp,fn)==(t['falsos_positivos'],t['falsos_negativos']),t['id']
    assert abs(dice-t['dice'])<5.1e-8
    return dict(centros_comunes=tp,solo_malla=fp,solo_mascara=fn,
                dice_tc=round(dice,9),discrepancias_xyz=int(disagree.sum()))

def audit_ct(t,dims):
    dim=dims[t['caso']]
    x=mask(t,dim)
    v,f=ct_mesh(t)
    chk=inspect_mesh(v,f)
    assert chk['topologia_ok']==1 and chk['signo']==1
    assert (chk['componentes'],chk['genero'])==(t['componentes'],t['genero'])
    assert abs(chk['volumen_ml']-t['ml_malla'])<.00051
    parts=components(x,t,dim)
    ml=int(x.sum())*3.375/1000.
    assert abs(ml-t['ml'])<.00051
    vox=check_grid(x,t,dim,v,f)
    # El isocontorno se calcula de los bits de la máscara y se deja en su posición.
    b=iso_mask(x,t,dim)
    seed=2000000+10*t['indice']
    p=Pair((v,f),b,15 if t['indice'] in (1,2,3,4,5,15,16) else 14,seed)
    d=p.measure(offset=np.zeros(3))
    vol=p.ga['signed_ml']
    out=dict(id_tc=t['indice'],rotulo=t['id'],estructura=t['organo'],caso=t['caso'],
             al_borde=int(t['parcial']),voxeles=t['voxeles'],mascara_ml=round(ml,8),
             malla_ml=round(vol,8),malla_menos_mascara_pct=round(100.*(vol/ml-1.),7),
             **vox,componentes_26=len(parts),componentes_superficie=chk['componentes'],
             genero=chk['genero'],caras=chk['caras'],caras_isosuperficie=len(b[1]),
             isovalor=t['isovalor_mc'],**{k:h for k,h in d.items() if k not in ('factor','tx_mm','ty_mm','tz_mm')})
    return out,parts

def audit_pair(i,r,mesh,t,figures,parts):
    a=inspect_mesh(*mesh)
    b=ct_mesh(t)
    g=geometry(*b)
    cx,cy=a['centro_x_mm'],float(g['center'][0])
    side=1 if r['lado']=='Izquierda' else -1 if r['lado']=='Derecha' else 0
    side_ok=not side or (cx*side>0 and cy*side>0)
    alerts=[]
    if t['parcial']:alerts.append('borde')
    if not a['topologia_ok'] or a['componentes']!=1 or a['signo']!=1:alerts.append('geometría')
    if not side_ok:alerts.append('lateralidad')
    # Fragmento a más de 10 mm de la caja principal en el lado opuesto.
    far=any(s['separacion_cajas_mm']>10 and s['centro_x_mm']*side<0 for s in parts[1:])
    if far:alerts.append('fragmento contralateral')
    if i in (1260,1291,1329,1690,1721):alerts.append('tramo vascular')
    if i in (2056,2057,2066,2139,2176):alerts.append('luz o llenado')
    if alerts:
        state='excluida'
        reason={'borde':'La máscara llega al borde. El volumen de TC representa solo lo capturado.',
                'geometría':'Se detectaron cruces o aristas anómalas en el atlas. Se omite su volumen.',
                'lateralidad':'Los centros sugieren una discordancia de lado. Revisar antes de comparar.',
                'fragmento contralateral':'La máscara incluye un vóxel aislado al otro lado. Se conserva y se excluye la comparación.',
                'tramo vascular':'El inicio y el final de los tramos vasculares pueden diferir entre las dos fuentes.',
                'luz o llenado':'Los límites, el contenido o el llenado pueden cambiar el contorno de esta estructura.'}
        note=reason[alerts[0]]
        if alerts[:2]==['borde','geometría']:
            note='La máscara toca el borde y la pieza del atlas presenta cruces. Se omite la comparación.'
    else:
        state='principal' if i in MAIN else 'descriptiva'
        if i==2246:
            note='La máscara incluye dos grupos aislados de 63 y 1 vóxeles. Se conservan los tres grupos.'
        elif i in LOBE_IDS:
            note='La respiración y la delimitación de las fisuras cambian el contorno. Se desconoce la fase del atlas.'
        elif i in KIDNEY_IDS:
            note='Se compara el contorno renal. Los límites del seno pueden diferir. Este volumen no mide la filtración.'
        elif i==1930:
            note='Se usa solo el páncreas 1930. Sumar el parénquima 2122 contaría gran parte del mismo espacio dos veces.'
        elif i==83:
            note='La postura y la inclusión de tendón pueden cambiar el contorno del músculo.'
        elif i in (2157,2158,2166):
            note='Las pequeñas dimensiones o las pocas caras del atlas limitan la comparación de detalles.'
        elif i==2055:
            note='El bazo del atlas tiene 568 triángulos. Los detalles pequeños pueden perderse.'
        elif len(parts)>1:
            note=f'La máscara tiene {len(parts)} grupos separados. Se conservaron todos al calcular las distancias.'
        elif figures['componentes_superficie']>1:
            note='Hay más de una superficie cerrada en la TC. Todas intervienen en la medición.'
        else:
            note='Se conservan las diferencias de postura y orientación. El tamaño puede variar entre personas.'
    assert len(note)<=128
    return dict(id_atlas=i,estructura=r['nombre'],id_tc=t['indice'],tc=t['id'],estado=state,
                motivo=' | '.join(alerts),nota=note,lado=r['lado'],control_lado=('coincide' if side_ok else 'revisar') if side else '',
                **{k+'_atlas' if not k.endswith('_mm') else k.replace('_mm','_atlas_mm'):v for k,v in a.items()},
                **xyz('centro_tc_',g['center']),**xyz('extension_atlas_',np.ptp(mesh[0],axis=0)),
                **xyz('extension_tc_',np.ptp(b[0],axis=0)),componentes_26=figures['componentes_26'],
                componentes_malla_tc=figures['componentes_superficie'],
                al_borde=int(t['parcial']),mascara_ml=figures['mascara_ml'],tc_ml=figures['malla_ml'])

def axes(checked,tc):
    # Cajas de referencia de anatomía con distintas unidades convertidas a milímetros.
    a=read(ROOT/'Guiones'/'datos.json')['cen']
    b={s['id']:s['centro'] for s in tc.values()}
    rows=[]
    for pos,neg,pp,nn,k,lab in [(2172,2174,'kidney_left','kidney_right',0,'izquierda frente a derecha'),
                                (506,499,'sternum','vertebrae_T6',1,'anterior frente a posterior'),
                                (486,496,'vertebrae_T1','vertebrae_L5',2,'superior frente a inferior')]:
        hi=float(a[pos][k])*10
        lo=float(a[neg][k])*10
        assert hi>lo and b[pp][k]>b[nn][k]
        rows.append(dict(eje='XYZ'[k],orientacion=lab,id_atlas_mayor=pos,id_atlas_menor=neg,
                         coord_atlas_mayor_mm=round(hi,4),coord_atlas_menor_mm=round(lo,4),
                         tc_mayor=pp,tc_menor=nn,coord_tc_mayor_mm=b[pp][k],coord_tc_menor_mm=b[nn][k]))
    assert all(r['control_lado']!='revisar' for r in checked)
    return rows

def raster_set(meshes,pitch,origin):
    """Distribución de presencia conjunta en la posición propia de cada fuente."""
    lo=np.floor((np.min([v.min(0) for v,_ in meshes],axis=0)-origin)/pitch).astype(int)-2
    hi=np.ceil((np.max([v.max(0) for v,_ in meshes],axis=0)-origin)/pitch).astype(int)+3
    assert np.prod(hi-lo)<50000000
    scene=np.zeros(hi-lo,dtype='u1')
    for k,(v,f) in enumerate(meshes):
        q=(v-origin)/pitch-lo
        l=np.floor(q.min(0)).astype(int)-2
        h=np.ceil(q.max(0)).astype(int)+3
        sl=tuple(slice(x,y) for x,y in zip(l,h))
        g=render_grid(q-l,f,h-l)
        scene[sl]+=g*(1<<k)
        del g
    return scene

def summarize_overlap(scene,ids,source,pitch,oz):
    hist=np.zeros(2**len(ids),dtype='i8')
    for plane in scene:
        hist+=np.bincount(plane.ravel(),minlength=len(hist))
    out=[]
    def register(indices):
        bits=sum(1<<i for i in indices)
        size=np.array([(i&bits).bit_count() for i in range(len(hist))])
        union=int(hist[size>=1].sum())
        mult=int(hist[size>=2].sum())
        triple=int(hist[size>=3].sum())
        total=int(size@hist)
        def ml(n):return round(float(n*pitch**3/1000.),8)
        out.append(dict(origen=source,ids=' | '.join(str(ids[i]) for i in indices),
                        paso_mm=pitch,desfase_z_mm=oz,centros_union=union,
                        centros_compartidos=mult,centros_tres_o_mas=triple,
                        suma_ml=ml(total),union_ml=ml(union),compartido_ml=ml(mult),
                        dice_entre_dos=round(2.*mult/total,8) if len(indices)==2 else ''))
    register(list(range(len(ids))))
    if len(ids)>2:
        for i,j in combinations(range(len(ids)),2):register([i,j])
    return out

def overlaps(meshes,tc,dims):
    out=[]
    ids=tuple(range(1,6))
    # Centros exactos del caso corporal en mm. Z tiene dimensión par.
    scene=np.zeros(dims['s0667'],dtype='u1')
    for j in ids:
        t=tc[j]
        x=mask(t,dims['s0667'])
        sl=tuple(slice(s,s+d) for s,d in zip(t['mascara_origen'],x.shape))
        scene[sl]+=x*(1<<(j-1))
    out.extend(summarize_overlap(scene,ids,'mascaras_tc',1.5,-.75))
    del scene
    for source,idx,family in [('mallas_tc',ids,[ct_mesh(tc[j]) for j in ids]),
                              ('lobulos_atlas',LOBE_IDS,[meshes[i] for i in LOBE_IDS])]:
        for pitch,shift in ((1.5,-.75),(1.,0.),(.75,0.)):
            scene=raster_set(family,pitch,np.array([0.,0.,shift]))
            out.extend(summarize_overlap(scene,idx,source,pitch,shift))
            del scene
    extra=atlas_meshes({2122:dict(archivo='viscera.glb',huella_triangular=
        '6b6340c68023327a9877637711c01ecce7764bb4e06c09bdd70e67f9a35ff604')})[2122]
    check=inspect_mesh(*extra)
    assert check['topologia_ok'] and check['componentes']==check['signo']==1
    for pitch in (.75,.5):
        scene=raster_set([meshes[1930],extra],pitch,np.zeros(3))
        out.extend(summarize_overlap(scene,(1930,2122),'pancreas_atlas',pitch,0.))
        del scene
    return out,check
