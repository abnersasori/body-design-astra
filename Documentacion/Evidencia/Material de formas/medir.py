"""Calcula las tablas con una sola CPU. No altera datos de Anatomy Astra."""
import argparse
from pathlib import Path
from atlas import (HERE, ROOT, TCDIR, MAIN, KIDNEY_IDS, LOBE_IDS, np, dataset, atlas_meshes,
                   ct_mesh, geometry, save_csv, save)
from distancias import Pair
from controles import audit_ct, audit_pair, axes, overlaps
from motor import backend

def family_centers(items,pairs,tc):
    out={}
    for group in (LOBE_IDS,KIDNEY_IDS):
        def center(meshlist):
            z=[geometry(*e) for e in meshlist]
            return np.average([a['center'] for a in z],axis=0,weights=[a['area'] for a in z])
        ca=center([items[i] for i in group])
        cb=center([ct_mesh(tc[int(pairs[i]['id_tc'])]) for i in group])
        for i in group:out[i]=cb-ca
    return out

def check_surface(i,s,t,mesh,common):
    seed=1000000+10*i
    m=17 if i in MAIN else 15
    p=Pair(mesh,ct_mesh(t),m,seed)
    a,b=p.ga['signed_ml'],p.gb['signed_ml']
    vol=s['mascara_ml']
    assert min(a,b,vol)>0 and abs(a-s['volumen_ml_atlas'])<.000001
    factor=float(np.cbrt(b/a))
    assert abs(a*factor**3-b)<.000001
    head=dict(id_atlas=i,estructura=s['estructura'],id_tc=s['id_tc'],tc=s['tc'])
    records=[]
    profiles=[]
    for method,scale,offset in [('centros',1.,None),('igual_volumen',factor,None)]:
        if i in MAIN:
            d,profile=p.measure(scale,offset,True)
            profiles.extend(dict(**head,ajuste=method,**f) for f in profile)
        else:
            d=p.measure(scale,offset)
        records.append(dict(**head,ajuste=method,**d))
    if i in common:
        d=p.measure(1.,common[i])
        records.append(dict(**head,ajuste='centro_grupo',**d))
    x,y=records[:2]
    out=dict(**head,estado=s['estado'],atlas_ml=round(a,7),mascara_ml=vol,tc_ml=round(b,7),
             dif_ml=round(a-vol,7),dif_pct=round(100.*(a/vol-1.),7),
             atlas_menos_tc_ml=round(a-b,7),atlas_menos_tc_pct=round(100.*(a/b-1.),7),
             media_mm=x['media_mm'],p95_mm=x['p95_mm'],factor=y['factor'],
             media_igual_mm=y['media_mm'],p95_igual_mm=y['p95_mm'],
             cambio_media_mm=round(y['media_mm']-x['media_mm'],6),
             area_atlas_mm2=round(p.ga['area'],4),area_tc_mm2=round(p.gb['area'],4),nota=s['nota'])
    return out,records,profiles

def app_entry(s,fig,d):
    v=dict(tc=s['tc'],estructura=fig['estructura'],estado=s['estado'],
           mascara_ml=round(fig['mascara_ml'],3),tc_ml=round(fig['malla_ml'],3),
           dice_tc=round(fig['dice_tc'],7),p95_tc_mm=round(fig['p95_mm'],4),
           parcial=bool(s['al_borde']),nota=s['nota'])
    if d:
        v.update({k:round(d[k],5 if k=='factor' else 3 if k=='atlas_ml' else 2)
                  for k in ('atlas_ml','dif_pct','media_mm','p95_mm','factor','media_igual_mm','p95_igual_mm')})
    return v

def run(folder,only_tc):
    folder=folder.resolve()
    if any(folder.is_relative_to(p.resolve()) for p in (ROOT,TCDIR)):
        raise ValueError('Separar los resultados del proyecto y de los activos de TC.')
    folder.mkdir(exist_ok=True,parents=True)
    backend()
    pairs,tc,dims=dataset(only_tc)
    fig={}
    parts={}
    print('Fidelidad a la máscara',flush=True)
    order=[1,2,3,4,5,15,16]+[i for i in tc if i not in (1,2,3,4,5,15,16)]
    for n,j in enumerate(order):
        fig[j],parts[j]=audit_ct(tc[j],dims)
        if (n+1)%10==0:print('  etiquetas',n+1,flush=True)
    save_csv(folder/'Fidelidad.csv',[fig[j] for j in sorted(tc)])
    save_csv(folder/'Componentes.csv',[k for j in sorted(tc) for k in parts[j]])
    if only_tc:return
    print('Topología y límites de comparación',flush=True)
    meshes=atlas_meshes(pairs)
    checks={}
    for i,r in pairs.items():
        j=int(r['id_tc'])
        checks[i]=audit_pair(i,r,meshes[i],tc[j],fig[j],parts[j])
    save_csv(folder/'Revision.csv',list(checks.values()))
    save_csv(folder/'Orientacion.csv',axes(checks.values(),tc))
    table,extra=overlaps(meshes,tc,dims)
    save_csv(folder/'Solapamiento.csv',table)
    save_csv(folder/'Parenquima.csv',[dict(id_atlas=2122,**extra)])
    print('Comparación del atlas con el caso corporal',flush=True)
    common=family_centers(meshes,pairs,tc)
    details=[]
    summary=[]
    sectors=[]
    app={}
    for i in list(MAIN)+[j for j in sorted(pairs) if j not in MAIN]:
        s=checks[i]
        j=s['id_tc']
        out=None
        if s['estado']!='excluida':
            out,recs,profile=check_surface(i,s,tc[j],meshes[i],common)
            summary.append(out)
            details.extend(recs)
            sectors.extend(profile)
            if i in MAIN or len(summary)%10==0:
                print(' ',len(summary),i,s['tc'],out['media_mm'],out['p95_mm'],out['media_igual_mm'],flush=True)
        app[str(i)]=app_entry(s,fig[j],out)
    save_csv(folder/'Comparacion.csv',summary)
    save_csv(folder/'Distancias.csv',details)
    save_csv(folder/'Sectores.csv',sectors)
    save(folder/'formas.json',app)
    print('Listo',len(app),'parejas',len(summary),'cuantificadas',len(details),'contrastes',flush=True)

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--salida',type=Path,default=HERE/'calculo')
    p.add_argument('--solo-tc',action='store_true')
    a=p.parse_args()
    run(a.salida,a.solo_tc)
