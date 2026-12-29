from pathlib import Path
import sys,json,shutil
base=Path(__file__).resolve().parent
def plan(nombre,lista,fps=24):
    d=base/nombre;d.mkdir(exist_ok=True)
    tomas=[]
    for i,a in enumerate(lista):
        if isinstance(a,str):a=(a,.41)
        if isinstance(a,dict):tomas.append(a);continue
        k,u,*op=a;panel=op[0] if op else ''
        tomas.append(dict(id=k,f=u,nombre=f'{i:03d}_{k}',cine=len(op)>1 and bool(op[1]),panel=panel,video=False))
    j=dict(carpeta=d.as_posix(),fps=fps,ffmpeg=Path(shutil.which('ffmpeg')).as_posix(),planos=tomas)
    (base/(nombre+'.json')).write_text(json.dumps(j,ensure_ascii=False,indent=1),'utf8')
    print(nombre,len(lista))
if __name__=='__main__':
    plan('abra',[('p_aire',.35),('p_aire',.08,'',True),('p_aire',.23,'tc'),('p_aire',.28,'grafo'),('p_aire',.32,'indice'),('p_aire',.4,'fuentes'),('p_aire',.46,'explica'),('p_aire',.56,'buscar'),'p_presion','p_ramas','p_saco','p_barrera','p_hematie','p_equilibrio','c_venas','c_pulso','c_mitral','c_tc','c_isquemia','c_electro','m_pierna','m_paso','m_motor','k_matriz','k_citrato','k_crio','k_manometro','k_cadena','k_miopatia'])

