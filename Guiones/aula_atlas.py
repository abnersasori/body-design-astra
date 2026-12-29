"""Enlaces editoriales y navegación reversible de Anatomy Astra.
Una relación nunca se calcula por semejanza léxica. Los estudios que aparecen en varios
recorridos conservan el origen real del usuario al navegar, incluso si cambia el sistema.
"""
from pathlib import Path
from collections import defaultdict,Counter
import csv,json
D=Path(__file__).resolve().parents[1]
g=D/'Guiones';s=D/'Content/Datos/Astra'
def leer(f):return json.loads(f.read_text('utf-8-sig'))
def archivo(f,x):f.write_text(json.dumps(x,ensure_ascii=False,indent=1)+'\n','utf8')
caps=leer(s/'atlas.json')['capitulos']
por={c['id']:c for c in caps}
fx={t['id']:t for t in leer(g/'farmacologia.json')}
for k,caso in leer(g/'estudios_clinicos.json').items():
    assert k in fx
    fx[k]['publicacion']=caso
links={};vistas={};ref=defaultdict(list)
def anotar(k,b):
    if k in por and b not in ref[k]:ref[k].append(b)
    if 'fx_'+k in por and b not in ref['fx_'+k]:ref['fx_'+k].append(b)
for linea in (g/'vinculos.txt').read_text('utf-8-sig').splitlines():
    if not linea.strip():continue
    head,cel,preg,lec,ens,ley,pro,lim=linea.split('|')
    b,inst,biol,mapa,panel,corte=[v if v!='-' else '' for v in head.split()]
    pat=por[b]['alteracion']
    assert b not in vistas and por[b]['seccion']=='normal' and por[pat]['seccion']=='patologias'and inst in por and biol in por
    vistas[b]=dict(id=b,funcion=b,alteracion=pat,estudio=inst,experimento=biol,mapa=mapa,panel=panel,corte=corte,celula=cel,pregunta=preg,lectura=lec,ensayo=ens,ley=ley,proceso=pro,limite=lim)
    for x in {inst,biol,pat,b}:anotar(x,b)
assert len(vistas)==61
# Prioridad de acceso directo y casos en que el estudio es una rama adicional.
origenes="""p_organo p_aire
p_corte p_ramas
p_rx p_aire
p_lateral p_aire
p_pleura p_presion
p_rontgen p_aire
p_clinica p_ramas
p_virus p_ramas
p_bronquio p_ramas
p_edema p_barrera
p_espira p_presion
p_malpighi p_barrera
p_hutch p_presion
p_rana c_calcio
p_cirugia p_saco
p_incision p_aire
p_hilio p_ramas
p_reseccion p_saco
p_recuperacion p_equilibrio
c_isquemia c_coronarias
c_cuerda c_pulso
c_bloqueo c_pulso
c_embolia p_equilibrio
c_fibrina c_coronarias
m_resonancia m_balance
m_fdg m_paso
m_huxley m_fibras
m_laser m_motor
m_pet m_cerebro
m_bomba m_balance
m_anemia c_fick
m_ictus m_cerebro
m_distrofia m_fibras
k_glut m_paso
k_giro k_sintasa
k_crio k_sintasa
k_pliegue m_balance
k_miopatia k_cadena
k_descubrimiento k_citrato
k_resonancia k_vuelta
r_anemia r_balance
r_inulina r_glomerulo
r_podocitos r_barrera
r_concentracion r_asa
r_micropuncion r_proximal
n_nervio_voltaje n_nervio_mielina
rm_volumen n_nervio_corteza
rm_mascara n_nervio_corteza
n_hueso_osteoporosis n_hueso_remodelado
v_digestivo_diabetes v_digestivo_pancreas
v_digestivo_celiaquia v_digestivo_absorcion
v_digestivo_pinza v_digestivo_pancreas
v_digestivo_mucosa v_digestivo_absorcion"""
prior={k:b for k,b in (line.split()for line in origenes.splitlines())}
for k,b in prior.items():anotar(k,b)
for k,b in [('m_resonancia','m_paso'),('k_pliegue','m_paso'),('m_bomba','m_paso'),('r_anemia','c_fick'),('c_resonancia','c_aorta'),('c_resonancia','c_calcio'),('c_eco','c_mitral'),('c_electro','c_coronarias'),('p_oido','p_aire'),('p_espira','p_aire'),('p_rx','p_presion'),('p_pleura','p_equilibrio'),('p_corte','p_saco'),('c_fibrina','c_retorno'),('k_glut','m_pierna'),('r_acido','v_digestivo_acido')]:anotar(k,b)
assert set(ref)==set(por),set(por)-set(ref)
variantes={
 'p_virus':('p_oido','p_espira','lupa_aire'),
 'p_bronquio':('p_espira','p_hutch','lupa_aire'),
 'p_edema':('p_micro','p_oido',''),
 'p_clinica':('p_oido','p_espira','lupa_aire'),
 'c_isquemia':('c_pet','c_fibrina',''),
 'c_bloqueo':('c_electro','c_cuerda',''),
 'c_congestion':('eco_latido','c_resonancia','lupa_cardio'),
 'c_regurgitacion':('eco_latido','c_resonancia','lupa_cardio'),
 'c_embolia':('c_embolia','c_fibrina',''),
 'c_reserva':('c_eco','m_pet','lupa_cardio'),
 'm_distrofia':('m_huxley','p_espira','lupa_musculo'),
 'm_bomba':('m_resonancia','c_eco','lupa_cardio'),
 'm_miopatia':('m_pcr','k_manometro',''),
 'm_anemia':('p_hematie','m_pet',''),
 'm_ictus':('rm_volumen','m_pet',''),
 'r_anemia':('r_anemia','p_hematie',''),
 'r_perfusion':('r_inulina','r_tc','lupa_cardio'),
 'n_nervio_esclerosis':('rm_mascara','n_nervio_difusion',''),
 'n_piel_calor_extremo':('n_piel_doppler','k_pliegue','')
}
# Momentos que hacen visible el método. Ningún índice se convierte en consejo sanitario.
primeras={'p_micro':6,'m_paso':3,'r_barrera':7,'c_calcio':9,'m_hepatico':-2,'r_acido':-3,'p_hematie':4,'k_glut':3,'m_fdg':4,'p_organo':1,'p_lateral':1,'c_fibrina':6,'k_giro':3,'p_rana':3,'v_digestivo_ph':1}
tc={t['id'] for t in leer(s/'TC/volumen.json')['piezas']}
for k,c in por.items():
    origen=k.removeprefix('fx_')
    b=k if k in vistas else prior.get(origen,ref[k][0])
    z=vistas[b].copy()
    z.update(id=k,origenes=ref[k],funcion=b)
    if origen in fx:
        z['alteracion']=origen
        if origen in variantes:z['estudio'],z['experimento'],z['panel']=variantes[origen]
        z['celulaLocal']=fx[origen]['celula']
    if c['seccion']=='analisis':z['estudio']=k
    if c['seccion']=='historia':z['experimento']=k
    if k in ('p_rx','p_lateral'):z['experimento']='p_rontgen'
    if k=='p_rontgen':z['estudio']='p_rx'
    if c['seccion']=='cirugia':
        z['estudio']='p_tc';z['experimento']='p_corte';z['panel']=''
    if k in ('p_rx','p_lateral','p_rontgen','p_corte','p_organo','p_pleura','c_eco','p_rana','k_pliegue','m_laser','c_resonancia','c_fibrina'):
        z['panel']='lupa_cardio' if k in ('c_eco','c_resonancia')else'lupa_musculo' if k=='m_laser'else''
    if k in ('p_pleura','p_rx','p_organo','p_lateral','p_rontgen','p_corte'):z['corte']='lung_upper_lobe_right'
    if k in ('p_micro','c_calcio','r_barrera','m_paso'):z['mapa']=k
    if k in ('c_tc','c_eco','c_cuerda','c_durrer','eco_pared','eco_latido','c_resonancia'):z['mapa']='c_calcio'
    if k=='m_paso':z['mapa']='m_paso'
    assert not z['mapa']or z['mapa']in por and por[z['mapa']].get('via')
    assert not z['corte']or z['corte']in tc,(k,z['corte'])
    assert z['funcion']in ref[k] and z['alteracion']in fx
    assert z['estudio']in por and z['experimento']in por
    assert por[z['funcion']]['seccion']=='normal'
    z['farmacologia']='fx_'+z['alteracion']
    if k=='p_ramas':
        z['panel']='lupa_arbol'
        z['pregunta']='¿Dónde se divide la tráquea y qué permite distinguir el interior de los bronquios?'
        z['lectura']='Compará la misma coordenada en los cortes 371 y 370. Apagá la máscara antes de decidir dónde ves la cresta de la carina.'
    z['preguntaLocal']=c['subtitulo']
    z['lecturaLocal']=c['frases'][primeras.get(k,1)]
    z['procesoLocal']=c['frases'][-2]
    z['limiteLocal']=c['frases'][-1]
    if origen in fx:
        z['lecturaLocal']=fx[origen]['observacion']
        z['procesoLocal']=fx[origen]['mecanismo']
        z['limiteLocal']=fx[origen]['limite']
        z['preguntaLocal']=por[origen]['subtitulo']
    links[k]=z
for b,x in links.items():
    for id in (x['experimento'],x['estudio']):
        if id not in vistas and x['funcion']not in links[id]['origenes']:links[id]['origenes'].append(x['funcion'])
assert len(links)==203 and len(fx)==40
archivo(s/'aula.json',dict(version=2,vinculos=list(links.values()),farmacologia=list(fx.values())))
for filename,rows,cols in [
 ('aula.csv',list(links.values()),['id','funcion','celula','estudio','experimento','alteracion','farmacologia','mapa','panel','corte','pregunta','lectura','ensayo','ley','proceso','limite']),
 ('tratamientos.csv',list(fx.values()),['id','celula','mecanismo','intervencion','diana','observacion','limite','fuentes'])]:
    with (s/filename).open('w',encoding='utf-8-sig',newline='') as f:
        w=csv.writer(f);w.writerow(cols)
        for row in rows:
            w.writerow([row[l] if l!='fuentes' else ' | '.join(i[1]for i in row['fuentes'])for l in cols])
print('Aula',len(links),'vistas',len(vistas),'funciones',len(fx),'tratamientos',sum(len(t['fuentes']) for t in fx.values()),'citas de tratamiento')

