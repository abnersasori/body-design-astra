from pathlib import Path
from texto_atlas import presentar
import json,struct,sys,hashlib
root=Path(__file__).resolve().parents[1]
c=root/'Content/Datos/Astra';v=root/'Saved/VozAtlas'
orden={'p_':'Pulmón','c_':'Corazón','m_':'Músculo','k_':'Metabolismo','r_':'Riñón','n_nervio':'Sistema nervioso','n_ojo':'Visión','n_hueso':'Hueso','n_piel':'Piel','v_digestivo':'Digestión','v_endocrino':'Endocrino','v_linfa':'Sistema linfático','v_reproductor':'Reproducción','rm_':'Sistema nervioso','eco_':'Corazón'}
s=['normal','patologias','analisis','historia','cirugia','farmacologia']
tmp=[];cod=set()
for a in sorted((root/'Guiones/atlas').glob('*.json')):
    listado=json.loads(a.read_text(encoding='utf-8-sig'))
    if not isinstance(listado,list):continue
    for t in listado:
        if 'id' not in t:continue
        i=t['id'];p=v/(i+'.json');pcm=c/(i+'.pcm')
        if not p.exists() and '--previo' in sys.argv:continue
        assert i not in cod,i
        cod.add(i)
        k=next(k for k in orden if i.removeprefix("fx_").startswith(k))
        fn=json.loads(p.read_text('utf8'))
        assert fn['frases']==t['frases'],i
        t['frases']=[presentar(s0) for s0 in t['frases']]
        t.update(inicio=fn['inicio'],duracion=fn['duracion'],seccion=t.get('seccion','normal'),grupo=orden[k])
        assert len(t['frases'])==len(t['inicio']) and t['duracion']>t['inicio'][-1],i
        assert abs(pcm.stat().st_size-44100*t['duracion'])<1,i
        assert t['fuentes'] and all(len(u)==2 and u[1].startswith('https://') for u in t['fuentes']),i
        tmp.append(t)
def ordenCap(t):
    if t['id'].startswith(('eco_','rm_')):return (2,int(t['id'].startswith('rm_')))
    k=list(orden.values()).index(t['grupo']);b=s.index(t['seccion'])
    return (0,k) if b==0 and k<5 else (1,k,b)
tmp.sort(key=ordenCap)
def despues(clave,anterior):
    m=next((c for c in tmp if c['id']==clave),None)
    if m:
        tmp.remove(m)
        tmp.insert(next((i+1 for i,c in enumerate(tmp) if c['id']==anterior),len(tmp)),m)
despues('v_digestivo_acido','v_digestivo_ruta')
despues('m_fdg','m_resonancia')
despues('k_glut','k_crio')
despues('k_pliegue','k_glut')
despues('c_fibrina','c_electro')
despues('p_microtc','p_micro')
despues('p_rana','c_durrer')
next(x for x in tmp if x['id']=='p_rana')['grupo']='Corazón'
despues('p_pleura','p_tc')
despues('eco_latido','c_eco')
despues('eco_pared','eco_latido')
despues('rm_volumen','n_nervio_difusion')
despues('rm_mascara','rm_volumen')
for n in ('c_conjunto','c_reserva'):
    m=next((c for c in tmp if c['id']==n),None)
    if m:tmp.remove(m);tmp.append(m)
for unidad in list(tmp):
    if unidad['seccion']=='farmacologia':
        assert unidad['id']=='fx_'+unidad['patologia'] and len(unidad['etapas'])==len(unidad['frases'])
        despues(unidad['id'],unidad['patologia'])
if "--previo" not in sys.argv:
    from puentes_atlas import adjuntar
    adjuntar(tmp)
out=dict(version=2,capitulos=tmp,rana=json.loads((root/'Guiones/rana.json').read_text('utf8')))
(c/'atlas.json').write_text(json.dumps(out,ensure_ascii=False,indent=1),'utf-8')
print(len(tmp),'capítulos',sum(len(i['inicio']) for i in tmp),'frases',round(sum(i['duracion'] for i in tmp)/60,2),'minutos')

