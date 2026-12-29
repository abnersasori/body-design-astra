"""Cotejar las cifras del visor y el cuaderno con los datos de los ensayos."""
import json,re,hashlib,csv,sys
from pathlib import Path as P
from decimal import Decimal,ROUND_HALF_UP
p=P(__file__).resolve().parent
texto=(p.parents[1]/'Source/BodyDesign/AstraLectorClinico.cpp').read_text('utf-8-sig')
with (p/'Mapa.csv').open(encoding='utf-8-sig')as f:mapa=list(csv.DictReader(f,delimiter=';'))
def huella(f):
    with f.open('rb')as g:return hashlib.file_digest(g,'sha256').hexdigest()
registro=json.loads((p/'ensayos.json').read_text('utf8'))
assert huella(p/'Guia.pdf')==registro['edicion'] and huella(p/'Cuaderno.pdf')==registro['huella_pdf']
for k,(comando,inicio,pagina,sha)in registro['vistas'].items():
    r=mapa[int(k)];assert [comando,inicio,pagina,sha]==[r[j]for j in ('comando','inicio','pagina_ficha','sha256_captura')]
print('Once escenas, comandos, páginas y tiempos cotejados con la guía.',flush=True)
assert len(registro['vistas'])==11
# ISIS-2. Fracciones publicadas para mortalidad vascular a cinco semanas.
grupos=re.search(r'n\[\]=\{(\d+),(\d+)\},ev\[\]=\{(\d+),(\d+)\}',texto)
assert grupos and tuple(map(int,grupos.groups()))==(8587,8600,804,1016)
a,b,c,d=map(int,grupos.groups())
t,u=c/a,d/b
for k,v in dict(aspirina=t,placebo=u,RR=t/u,OR=(c/(a-c))/(d/(b-d)),diferencia=u-t).items():
    assert abs(registro['isis_2'][k]-v)<1e-9
print('ISIS-2 · diferencia en puntos porcentuales',round(100*(u-t),2),'RR',round(t/u,3),'OR',round(registro['isis_2']['OR'],3))
# AMPLIFY-EXT. Orden de grupos y posiciones 1, 3 y 11 del registro NCT00633893.
bloque=texto.split('constexpr FRama Ramas[]={')[1].split('};')[0]
ramas=[list(map(int,a))for a in re.findall(r'\),(\d+),(\d+),(\d+),(\d+),(\d+),(\d+),(\d+)\}',bloque)]
assert len(ramas)==3
for j,(n,tratados,primario,faltan,_,mayor,_)in enumerate(ramas):
    assert [primario,n]==registro['eficacia'][j]
    assert [primario-faltan,n]==registro['observados'][j]
    assert [mayor,tratados]==registro['seguridad'][j]
    print('Grupo',j+1,'· eventos',primario-faltan,'+ datos imputados',faltan,'· total',primario,'/',n,'· hemorragias mayores',mayor,'/',tratados)
def red(v):return Decimal(str(v)).quantize(Decimal('.01'),rounding=ROUND_HALF_UP)
v=texto.split('constexpr FEfecto Sangrado[2][2]={')[1].splitlines()[1]
rrs=[red(x) for x in re.findall(r'\d*\.\d+',v)]
assert rrs==[red(x)for fila in registro['intervalos']for x in fila]
assert sum(row[5] for row in ramas)==7 and all(a<1<b for _,a,b in registro['intervalos'])
print('Los seis valores de riesgo relativo e intervalos coinciden con los del visor.')
if len(sys.argv)>1:
    # Archivo opcional descargado de https://clinicaltrials.gov/api/v2/studies/NCT00633893 .
    ensayo=json.loads(P(sys.argv[1]).read_text('utf-8-sig'))
    assert ensayo['protocolSection']['identificationModule']['nctId']==registro['ensayo']
    medidas=ensayo['resultsSection']['outcomeMeasuresModule']['outcomeMeasures']
    for i,tema in [(0,'eficacia'),(2,'observados'),(10,'seguridad')]:
        dato=medidas[i]
        assert [a['title']for a in dato['groups']]==['Apixaban 2.5 mg','Apixaban 5 mg','Placebo']
        for a,b,(eventos,n) in zip(dato['denoms'][0]['counts'],dato['classes'][0]['categories'][0]['measurements'],registro[tema],strict=True):
            assert a['groupId']==b['groupId'] and int(a['value'])==n and abs(eventos/n-float(b['value']))<=.0000501
    for g,y in zip(medidas[10]['analyses'],registro['intervalos'],strict=True):
        assert int(g['ciPctValue'])==95 and [float(g[k])for k in ('paramValue','ciLowerLimit','ciUpperLimit')]==y
    print('Revisados los tres resultados contra el registro de ClinicalTrials.gov.')

