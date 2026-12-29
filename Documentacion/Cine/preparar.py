"""Guión de montaje. Los tiempos pertenecen a los mismos mensajes que reproduce Unreal."""
from planos import *
import os
app=base.parents[1]
datos=app/'Content/Datos/Astra'
def cargar():
    return json.loads((datos/'atlas.json').read_text('utf8'))['capitulos']
libro=cargar()
actos=json.loads((base/'cartelas.json').read_text('utf8')) if (base/'cartelas.json').is_file() else []
talleres=json.loads((base/'talleres.json').read_text('utf8')) if (base/'talleres.json').is_file() else []
cap=[]
for c in libro:
    cap.extend(a for a in actos if a['antes']==c['id'])
    cap.append(c)
    cap.extend(t for t in talleres if t['despues']==c['id'])
cap.extend(a for a in actos if not a['antes'])
assert len(cap)==len(libro)+len(actos)+len(talleres)
reg={j['id']:j for j in cap}
from orden_cine import pelicula
cap=pelicula(reg)
fps=24
# Tramos íntegros de locución. El título completo utiliza los capítulos sin cortes.
fragmentos=[
('p_aire',0,0),('p_presion',0,1),('p_micro',0,0),('p_barrera',0,2),
('p_hematie',3,3),('c_venas',2,3),('c_pulso',0,2),('c_aorta',0,2),('eco_latido',0,1),
('m_paso',0,3),('k_matriz',1,5),('k_cadena',5,7),('k_sintasa',0,3),('m_motor',8,8)]
def hacer(codigo,lista):
    result=[]
    for i,fila in enumerate(lista):
        if isinstance(fila,str):k=fila;j=0;l=len(reg[k]['inicio'])-1
        else:k,j,l=fila
        c=reg[k]
        a=c['inicio'][j]+.000001 if j>0 else 0.
        b=c['inicio'][l+1]-.13 if l+1<len(c['inicio']) else c['duracion']
        f=round((b-a)*fps)
        assert a>=0 and f>0 and f/float(fps)<=c['duracion']-a+.03
        result.append(dict(id=k,f=a/c['duracion'],fin=f/fps,nombre=k,frases=[j,l],inicio=a,nframes=f,
           cine=True,panel='',video=True))
        if k.startswith('acto_'):result[-1]['acto']=c
        if k.startswith('taller_'):
            assert not j
            result[-1].update(taller=k,base=c['base'],f=.4,panel='formas.ir.2242' if k=='taller_formas' else c['panel'],cine=False)
    assert len(set(x['nombre'] for x in result))==len(result)
    plan(codigo,result,fps)
    print('tiempo',round(sum(x['nframes'] for x in result)/fps,2),flush=True)
if __name__=='__main__':
    if 'avance' in sys.argv:hacer('avance',fragmentos)
    if 'lotes' in sys.argv:
        # Las tandas no obligan a mantener el orden de presentación en el render.
        import math
        if actos:hacer('actos',[c['id'] for c in actos])
        for lote in range(math.ceil(len(libro)/20)):
            hacer(f'tanda{lote+1:02}',[c['id'] for c in libro[lote*20:(lote+1)*20]])

