"""Lee solo los resultados. Requiere Python 3.11 o posterior y su biblioteca estándar."""
from pathlib import Path
from collections import Counter,defaultdict
from xml.etree import ElementTree as ET
import argparse,csv,hashlib,json,math

if not __debug__:raise RuntimeError('Habilitar aserciones. No usar Python -O.')

HERE=Path(__file__).resolve().parent
def csv_rows(p):
    with p.open(encoding='utf-8-sig',newline='') as f:
        return list(csv.DictReader(f))

def digest(p):
    with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()

def check(folder):
    def get(name):return csv_rows(folder/(name+'.csv'))
    def keyed(name,key):
        r=get(name)
        d={x[key]:x for x in r}
        assert len(d)==len(r)
        return d
    def near(x,y,tol=1.e-6):
        assert abs(float(x)-float(y))<=tol,(x,y,tol)
    q=json.loads((folder/'formas.json').read_text(encoding='utf8'))
    rev=keyed('Revision','id_atlas')
    summary=keyed('Comparacion','id_atlas')
    labels=keyed('Fidelidad','id_tc')
    dossier=keyed('Lectura','ID atlas')
    mapping={r['id_atlas']:r for r in csv_rows(HERE/'seleccion.csv')}
    assert set(q)==set(rev)==set(dossier)==set(mapping) and len(q)==82
    assert len({e['tc'] for e in q.values()})==82
    assert Counter(e['estado'] for e in q.values())==Counter(principal=7,descriptiva=50,excluida=25)
    assert len(summary)==57 and set(labels)==set(map(str,range(1,111)))
    assert sum(bool(e['parcial']) for e in q.values())==9
    assert sum(int(e['al_borde']) for e in labels.values())==13
    assert sum(r['control_lado']=='coincide' for r in rev.values())==53
    assert all(not r['control_lado'] or r['control_lado']=='coincide' for r in rev.values())
    assert sorted(int(i) for i,e in rev.items() if e['topologia_ok_atlas']=='0')==[82,84,85,487,559,589,694]
    assert rev['710']['motivo']=='fragmento contralateral'
    assert {e['eje'] for e in get('Orientacion')}=={'X','Y','Z'}
    fields={'atlas_ml','dif_pct','media_mm','p95_mm','factor','media_igual_mm','p95_igual_mm'}
    for i,e in q.items():
        z=rev[i]
        f=labels[z['id_tc']]
        assert e['tc']==f['rotulo']==mapping[i]['rotulo_tc']
        assert e['estructura']==f['estructura'] and e['estado']==z['estado']
        assert e['nota']==z['nota'] and 0<len(e['nota'])<=128 and all(c not in e['nota'] for c in ':;')
        assert e['parcial']==bool(int(z['al_borde'])) and f['caso']=='s0667'
        assert e['parcial']==(dossier[i]['Alcanza borde']=='Sí')
        for k,l,tol in [('mascara_ml','mascara_ml',.000501),('tc_ml','malla_ml',.000501),('dice_tc','dice_tc',5.1e-8),('p95_tc_mm','p95_mm',.000051)]:
            near(e[k],f[l],tol)
        if e['estado']=='excluida':
            assert i not in summary and not fields.intersection(e) and z['motivo']
            continue
        assert not e['parcial'] and fields.issubset(e)
        assert z['topologia_ok_atlas']=='1' and z['componentes_atlas']=='1'
        d=summary[i]
        assert d['tc']==e['tc']
        for k in fields:
            near(d[k],e[k],.0000051 if k=='factor' else .000501 if k=='atlas_ml' else .00501)
        a,mask,b=map(float,(d['atlas_ml'],d['mascara_ml'],d['tc_ml']))
        near(a-mask,d['dif_ml'])
        near(100*(a/mask-1),d['dif_pct'],.00001)
        near(100*(a/b-1),d['atlas_menos_tc_pct'],.00001)
        near(a*float(d['factor'])**3,b)
    print('Correspondencias correctas en 82 ID. 57 comparaciones y 25 motivos de exclusión.')
    d=get('Distancias')
    by_method={(m['id_atlas'],m['ajuste']):m for m in d}
    assert len(by_method)==len(d)==121
    for (i,t),r in by_method.items():
        s=summary[i]
        params=rev[i]
        assert r['tc']==s['tc']
        main=s['estado']=='principal'
        assert int(r['n_por_sentido'])==(262144 if main else 65536)
        near((float(r['media_ab_mm'])+float(r['media_ba_mm']))/2.,r['media_mm'],.0000011)
        near(max(float(r[k]) for k in ('p95_ab_mm','p95_ba_mm')),r['p95_mm'])
        if t=='centro_grupo':
            assert main and float(r['factor'])==1.
        else:
            assert t in ('centros','igual_volumen')
            factor=1. if t=='centros' else float(s['factor'])
            near(factor,r['factor'])
            suffix='' if t=='centros' else '_igual'
            near(s['media'+suffix+'_mm'],r['media_mm'])
            near(s['p95'+suffix+'_mm'],r['p95_mm'])
            for axis in 'xyz':
                origin=float(params['centro_'+axis+'_atlas_mm'])
                wanted=float(params['centro_tc_'+axis+'_mm'])
                near(origin*factor+float(r['t'+axis+'_mm']),wanted,.000015)
    assert max(float(r['dif_replicas_media_mm']) for r in d)<.020
    assert max(float(r['dif_replicas_p95_mm']) for r in d)<.10
    sectors=defaultdict(list)
    for row in get('Sectores'):
        sectors[(row['id_atlas'],row['ajuste'],row['desde'])].append(row)
    assert len(sectors)==28
    for (i,m,who),rs in sectors.items():
        assert len(rs)==6 and sum(int(x['muestras']) for x in rs)==262144
        near(sum(float(x['media_mm'])*int(x['muestras']) for x in rs)/262144.,
             by_method[i,m]['media_ab_mm' if who=='atlas' else 'media_ba_mm'],.00001)
    print('121 comparaciones de superficie con transformaciones coherentes y 168 sectores.')
    components=defaultdict(list)
    for row in get('Componentes'):
        components[row['id_tc']].append(int(row['voxeles']))
    for j,t in labels.items():
        a,b,c=[int(t[k]) for k in ('centros_comunes','solo_malla','solo_mascara')]
        assert int(t['discrepancias_xyz'])==0
        assert a+c==int(t['voxeles'])==sum(components[j])
        assert int(t['componentes_26'])==len(components[j])
        near((a+c)*.003375,t['mascara_ml'])
        near(2.*a/(2*a+b+c),t['dice_tc'],5.1e-10)
        near(100.*(float(t['malla_ml'])/float(t['mascara_ml'])-1.),t['malla_menos_mascara_pct'],.00001)
        assert float(t['p95_mm'])>=0 and float(t['dif_replicas_p95_mm'])<.01
    assert components['5']==[298143,63,1] and components['41']==[42471,1]
    print('110 etiquetas con los mismos centros clasificados por los tres ejes.')
    ctr=defaultdict(list)
    for p in get('Cortes'):
        ctr[p['id_atlas'],p['origen'],p['contorno']].append((float(p['x_mm']),float(p['y_mm'])))
    agg=defaultdict(float)
    for (i,g,n),line in ctr.items():
        agg[i,g]+=sum(x*v-y*u for (x,y),(u,v) in zip(line,line[1:]+line[:1]))/200.
    integrals=defaultdict(float)
    for p in get('Perfiles'):
        i,g=p['id_atlas'],p['origen']
        assert float(p['desempate_mm'])==0.
        if float(p['altura_mm'])==0.:
            near(p['area_cm2'],agg[i,g],.0001)
        integrals[i,g]+=float(p['area_cm2'])*.15
    assert len(integrals)==14
    for p in get('Integracion'):
        i,g=p['id_atlas'],p['origen']
        near(p['suma_planos_ml'],integrals[i,g],.000005)
        near(p['volumen_malla_ml'],summary[i][g+'_ml'])
        assert abs(float(p['dif_pct']))<.42
    for file,n in [('Lobulos',5),('Rinones',2)]:
        rg=ET.parse(folder/(file+'.svg')).getroot()
        assert len(rg.findall('.//{*}polyline'))==2*n and len(rg.findall('.//{*}polygon'))==2*n
    print('Las 14 curvas reproducen los volúmenes de malla con diferencias inferiores a 0,42 %.')
    u={(r['origen'],r['ids_atlas']):r for r in get('Uniones')}
    for (source,keys),value in u.items():
        ids=keys.split(' | ')
        near(sum(float(summary[i][source+'_ml']) if i!='2122' else float(get('Parenquima')[0]['volumen_ml']) for i in ids),value['suma_ml'])
        near(float(value['union_ml'])+float(value['exceso_ml']),value['suma_ml'])
    p=u['atlas','1930 | 2122']
    assert 63.98<float(p['exceso_ml'])<63.99
    for r in get('Solapamiento'):
        if r['origen']=='pancreas_atlas':
            near(r['compartido_ml'],p['exceso_ml'],.01)
            near(r['union_ml'],p['union_ml'],.02)
        if r['origen']=='mascaras_tc':assert int(r['centros_compartidos'])==0
    c={(r['origen'],r['id_atlas_a'],r['id_atlas_b']):r for r in get('Contactos')}
    for r in get('Contactos_reticula'):
        i,j=r['ids'].split(' | ')
        near(r['compartido_ml'],c['atlas',i,j]['interseccion_ml'],.015)
    print('Intersecciones contrastadas por dos métodos en el páncreas y cuatro pares adicionales.')

def hashes(root):
    index=root/'SHA256.txt'
    if index.exists():
        checked=0
        for row in index.read_text(encoding='utf8').splitlines():
            h,name=row.split('  ',1)
            p=(root/name).resolve()
            assert p.is_relative_to(root.resolve()) and digest(p)==h,name
            checked+=1
        print(checked,'archivos con huella coincidente.')

if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--datos',type=Path,default=HERE/'datos')
    cli.add_argument('--otra',type=Path)
    arg=cli.parse_args()
    check(arg.datos)
    hashes(HERE)
    if arg.otra:
        files=sorted(p for p in arg.datos.iterdir() if p.is_file())
        for file in files:assert digest(file)==digest(arg.otra/file.name),file.name
        print(len(files),'archivos reproducidos byte por byte en la segunda ejecución.')
