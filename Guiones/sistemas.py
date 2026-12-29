import json, collections, itertools
from pathlib import Path
def lines(name):
 return [json.loads(l) for l in Path('../Grafo/datos/'+name+'.jsonl').read_text(encoding='utf8').splitlines()]
N={n['id']:n for n in lines('nodos')}
nexo_extra=json.loads(Path('relaciones_sistemas.json').read_text('utf8'))
def agregar(de,a,rel,interno,entra):
 R['EXT'].append(de if entra else a);R['INTP'].append(interno)
 R['DESDE'].append(J['nom'][de]);R['HASTA'].append(J['nom'][a]);R['NEXO'].append(rel)
J=json.loads(Path('datos.json').read_text(encoding='utf8'))
G=[['esquelético'],['muscular'],['corazón','arterial','venoso'],['respiratorio'],['digestivo'],['nervioso central','nervioso periférico'],['sentidos'],['urinario'],['reproductor'],['endocrino'],['linfático'],['tegumentario']]
T=J['fx'][:10]+['Linfático','Piel']
E=[e for e in lines('aristas') if e['tipo'] in ['irriga_a','inerva_a','drena_a','continua_en'] and e['fuentes'] and 'documento' in e['origen']]
R=dict(FA=[],FB=[],FR=[0],FXN=T,FXS=[0]*len(G),DIST=[],ALT=[],LAT=[],INICIO=[0],VINC=[],EXT=[],INTP=[],NEXO=[],DESDE=[],HASTA=[])
R.update(RUTA=[],TRAMO=[0],CARD=[0]*len(J['nom']))
for v in N.values():
 if v['sistema']=='corazón':
  for x in v['piezas']:R['CARD'][x['pieza']]=1
rec=[[565,480,586,602],[139,108,2225],[1745,1258,878,879],[2054,2242,2244],[2056,2057,2060],[1892,1842,1831],[467,476,2136],[2172,2171,2176],[2162,2166,2160],[1930,2157,2158],[2177,2178,2055],[2247]]
for z,g in enumerate(G):
 ids={k for k,v in N.items() if v['sistema'] in g and v['piezas']}
 pp={p['pieza'] for k in ids for p in N[k]['piezas']}
 if z==6:
  # La retina es parte del sistema nervioso y de la vía visual.
  pp.update([1770,1788])
  ids.update(k for k,v in N.items() if any(p['pieza'] in [1770,1788] for p in v['piezas']))
 if z==9:
  pp.update(i for a,b in zip(J['fa'][J['fr'][9]:J['fr'][10]],J['fb'][J['fr'][9]:J['fr'][10]]) for i in range(a,a+b))
  ids.update(k for k,v in N.items() if any(p['pieza'] in pp for p in v['piezas']))
 R["RUTA"].extend(i for i in rec[z] if i in pp);R["TRAMO"].append(len(R["RUTA"]))
 for _,items in itertools.groupby(enumerate(sorted(pp)),lambda t:t[1]-t[0]):
  a=list(items);R['FA'].append(a[0][1]);R['FB'].append(len(a))
 R['FR'].append(len(R['FA']))
 lo,hi=([min(s*J['cen'][i][k]-J['tam'][i][k]/2 for i in pp)*s for k in range(3)] for s in [1,-1])
 R['DIST'].append(max(20.,2.12*(hi[2]-lo[2]),1.65*(hi[0]-lo[0]))+(hi[1]-lo[1])*.45)
 R['ALT'].append(float((lo[2]+hi[2])/2));R['LAT'].append(float((lo[0]+hi[0])/2))
 for side in [0,1]:
  for vinc in nexo_extra:
   i,j=vinc['de'],vinc['a']
   if ((i in pp)!=(j in pp)) and ((i in pp)==bool(side)):
    agregar(i,j,vinc['accion'],i if side else j,side==0)
  for e in E:
   a,b=e['de'],e['a']
   if not N[a]['piezas'] or not N[b]['piezas'] or (a in ids)==(b in ids) or (a in ids)!=bool(side): continue
   i,j=[N[k]['piezas'][0]['pieza'] for k in [a,b]]
   R['EXT'].append(i if side==0 else j);R['INTP'].append(j if side==0 else i)
   R['DESDE'].append(N[a]['es']);R['HASTA'].append(N[b]['es'])
   R['NEXO'].append(dict(irriga_a='irriga',inerva_a='inerva',drena_a='drena en',continua_en='continúa en')[e['tipo']])
  R['INICIO'].append(len(R['EXT']))
 print(T[z],len(pp),round(R['ALT'][-1]),round(R['DIST'][-1]),[R['INICIO'][k]-R['INICIO'][k-1] for k in [-2,-1]])
del R['VINC']
Path('sistemas.json').write_text(json.dumps(R,ensure_ascii=False),encoding='utf8')
