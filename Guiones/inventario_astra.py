"""Conectar la malla heredada, el grafo documental y la cobertura TC sin atribuir
una máscara a un elemento que solo tiene referencia regional. Los nombres originales
permanecen en Guiones/datos.json y la tabla de revisión de Documentacion."""
import csv, json, sys, collections
from pathlib import Path
root=Path(__file__).resolve().parents[1]
G=root/'Guiones';A=root/'Content/Datos/Astra';D=root/'Documentacion/Cobertura'
D.mkdir(exist_ok=True,parents=True)
def leer(p):return json.loads(p.read_text('utf-8-sig'))
def registros(p):return [json.loads(q) for q in (root/'Grafo/datos'/(p+'.jsonl')).read_text('utf8').splitlines() if q]
def lista(p):
    with (D/p).open(encoding='utf-8-sig',newline='') as f:return list(csv.reader(f))[1:]
s=leer(G/'sistemas.json');j=leer(G/'datos.json');anotaciones=leer(G/'rotulos_astra.json')
piezas=lista('Piezas.csv');geo=lista('Geometria.csv')
nom=j['nom'].copy()
for i,r in anotaciones.items():
    assert nom[int(i)]==r['base']
    nom[int(i)]=r['astra']
grupos=[{i for q in range(s['FR'][z],s['FR'][z+1]) for i in range(s['FA'][q],s['FA'][q]+s['FB'][q])} for z in range(12)]
base=['n_hueso_cadera','m_pierna','c_venas','p_aire','v_digestivo_ruta','n_nervio_corteza','n_ojo_capas','r_filtro','v_reproductor_testiculo','v_endocrino_tiroides','v_linfa_flujo','n_piel_barrera']
vol={p['id']:p for p in leer(A/'TC/volumen.json')['piezas']}
caps={c['id']:c for c in leer(A/'atlas.json')['capitulos']}
fichas=[]
for i,(p,g) in enumerate(zip(piezas,geo)):
    assert int(p[0])==int(g[0])==i and nom[i]==p[1]==g[1],(i,nom[i],p[:2])
    grupos_i=[z for z,ids in enumerate(grupos) if i in ids]
    assert grupos_i
    clave=p[16];tipo=int(p[3][0])
    if clave:
        assert clave in vol and tipo!=5 and p[5]==vol[clave]['caso']
    else:assert tipo==5
    ruta=base[grupos_i[0]]
    if i in [2242,2243,2244,2245,2246]:ruta='p_aire'
    if i in [1770,1788,1768,1786,1834,1880]:ruta='n_ojo_foton'
    if i in [2055]:ruta='v_linfa_bazo'
    if i in [1930,2122]:ruta='v_digestivo_pancreas'
    if i in [2172,2174]:ruta='r_filtro'
    if s['CARD'][i]:ruta='c_pulso'
    if i in [1549,1557,1568,1574,1579,1590,1610]:ruta='c_venas'
    if 'coronaria' in p[1].lower():ruta='c_coronarias'
    if 'aorta' in p[1].lower():ruta='c_aorta'
    if any(k in p[1].lower() for k in ['hígado','hepátic']):ruta='m_hepatico'
    if 'tiroides' in p[1].lower() and 'glándula' in p[1].lower():ruta='v_endocrino_tiroides'
    if 'bronqui' in p[1].lower() or 'tráquea' in p[1].lower():ruta='p_ramas'
    assert ruta in caps
    ficha=dict(id=i,titulo=p[1],en=g[3],grupo=' · '.join(s['FXN'][m] for m in grupos_i),cap=ruta,
        centro=j['cen'][i],tam=j['tam'][i],tri=int(g[19]),aviso=p[17],gemela=g[20],
        relacion=tipo,tc=clave,nom_tc=p[4],caso=p[5],nota=p[8],tecnica=p[9],uso=p[10],limite=p[11],
        referencia=p[12],url=p[13],vinculos=[])
    fichas.append(ficha)
assert len(fichas)==2248
# Una relación de la documentación pertenece al concepto, a veces compuesto por varias
# piezas. Si hay más de una malla, indicamos que el vínculo es de grupo. Nunca se toma
# el mero contacto de dos cajas como prueba de circulación o de inervación.
nodos={x['id']:x for x in registros('nodos')}
fuentes={x['id']:x for x in registros('fuentes')}
tipos={'se_inserta_en':'se inserta en','pasa_por':'pasa por','continua_en':'continúa en','inerva_a':'inerva','irriga_a':'irriga','drena_a':'drena en','contiene':'contiene'}
vistos=set();tabla=[]
def relacion(i,k,r,url,grupo=False):
    if i==k or not url.startswith(('https://','http://')):return
    if (i,k,r) in vistos:return
    vistos.add((i,k,r))
    for a,b,lado in ((i,k,'sale'),(k,i,'entra')):
        fichas[a]['vinculos'].append(dict(otra=b,direccion=lado,accion=r,url=url,grupo=grupo))
    tabla.append((i,nom[i],r,k,nom[k],'Conjunto' if grupo else 'Individual',url))
for t in leer(G/'relaciones_sistemas.json'):relacion(t['de'],t['a'],t['accion'],t['fuente'])
for v in registros('aristas'):
    if v['tipo'] not in tipos or 'documento' not in v['origen'] or not v['fuentes']:continue
    fu=next((fuentes[q] for q in v['fuentes'] if q in fuentes and fuentes[q].get('url','').startswith(('https://','http://'))),None)
    if not fu:continue
    a=nodos[v['de']]['piezas'];b=nodos[v['a']]['piezas']
    if not a or not b:continue
    # Si una estructura se reparte en varias mallas se enlaza el concepto por un único
    # representante del otro conjunto. Se evita una multiplicación artificial de aristas.
    grupo=max(len(a),len(b))>1
    for left,right in [(x,b[0])for x in a]+[(a[0],x)for x in b[1:]]:
        i=left['pieza'];k=right['pieza']
        if i in [1416,1420,1426] or k in [1416,1420,1426]:continue
        if i in [170,171,395,405,1694,1724,1800,1801] or k in [170,171,395,405,1694,1724,1800,1801]:continue
        relacion(i,k,tipos[v['tipo']],fu['url'],grupo)
# Solo se emiten datos de lectura. El visor puede copiar fuentes, no ejecuta direcciones.
(A/'inventario.json').write_text(json.dumps(dict(version=1,piezas=fichas),ensure_ascii=False,separators=(',',':')),'utf8')
with (D/'Relaciones documentadas.csv').open('w',encoding='utf-8-sig',newline='') as f:
    w=csv.writer(f)
    w.writerow(['ID de origen','Origen','Vínculo heredado o añadido','ID de destino','Destino','Alcance','Referencia'])
    w.writerows(tabla)
print(len(fichas),'fichas,',len(tabla),'relaciones citadas,',sum(bool(t['vinculos'])for t in fichas),'piezas con vínculos,',collections.Counter(p['relacion'] for p in fichas))

