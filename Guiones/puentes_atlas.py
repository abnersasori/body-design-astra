"""Cada función normal tiene una alteración relacionada y una forma de estudiarla.
Los enlaces señalan el capítulo del mecanismo pertinente, no son reglas diagnósticas.
El capítulo instrumental muestra cómo se observó una parte de la función.
"""
import csv
from pathlib import Path
datos=Path(__file__).resolve().parents[1]/'Content/Datos/Astra'
puentes="""p_aire p_virus p_tc
p_presion p_bronquio p_espira
c_conjunto c_reserva c_eco
p_ramas p_bronquio p_oido
p_saco p_edema p_microtc
p_barrera p_edema p_micro
p_hematie m_anemia p_malpighi
p_equilibrio c_embolia p_espira
c_venas c_congestion c_resonancia
c_pulso c_bloqueo c_electro
c_calcio c_isquemia p_rana
c_mitral c_regurgitacion c_eco
c_aorta c_estenosis c_eco
c_coronarias c_isquemia c_pet
c_arterias m_ictus c_tc
c_territorios m_bomba c_pet
c_fick m_anemia m_pet
c_retorno c_embolia c_resonancia
m_pierna m_distrofia m_resonancia
m_balance m_anemia m_resonancia
m_paso v_digestivo_diabetes m_fdg
m_cerebro m_ictus m_pet
m_hepatico m_encefalo k_resonancia
m_fibras m_distrofia m_huxley
m_placa m_miastenia n_nervio_voltaje
m_calcio m_miastenia m_huxley
m_motor m_miopatia m_laser
m_bandas m_distrofia m_huxley
k_matriz k_miopatia k_crio
k_piruvato k_deficit k_resonancia
k_citrato k_deficit k_descubrimiento
k_vuelta k_miopatia k_resonancia
k_cadena k_miopatia k_manometro
k_sintasa k_miopatia k_giro
k_balance k_bombeo m_pcr
r_filtro r_perfusion r_tc
r_nefrona r_concentracion r_micropuncion
r_glomerulo r_perfusion r_inulina
r_barrera r_proteina r_podocitos
r_proximal r_glucosuria r_micropuncion
r_asa r_concentracion r_bold
r_acido r_acidosis r_micropuncion
r_balance r_perfusion r_inulina
n_nervio_corteza m_ictus rm_volumen
n_nervio_mielina n_nervio_esclerosis n_nervio_difusion
n_ojo_capas n_ojo_edema n_ojo_oct
n_ojo_foton n_ojo_edema n_ojo_oct
n_hueso_cadera n_hueso_osteoporosis n_hueso_tomografia
n_hueso_remodelado n_hueso_osteoporosis n_hueso_dxa
n_piel_barrera n_piel_quemadura n_piel_doppler
n_piel_calor n_piel_calor_extremo n_piel_doppler
v_digestivo_ruta v_digestivo_celiaquia v_digestivo_mucosa
v_digestivo_acido v_digestivo_reflujo v_digestivo_ph
v_digestivo_absorcion v_digestivo_celiaquia v_digestivo_mucosa
v_digestivo_pancreas v_digestivo_diabetes v_digestivo_pinza
v_endocrino_tiroides v_endocrino_hipo v_endocrino_yodo
v_endocrino_foliculo v_endocrino_hipo v_endocrino_yodo
v_linfa_flujo v_linfa_edema v_linfa_ganglio
v_linfa_bazo v_linfa_asplenia v_linfa_filtrado
v_reproductor_testiculo v_reproductor_hipo v_reproductor_pulsos
v_reproductor_ovario v_reproductor_insuf v_reproductor_pulsos"""
rutas=Path(__file__).resolve().parent/'vinculos.txt'
# La prueba de una función puede estar documentada en el propio capítulo.
# El cuadro de vínculos es la referencia común para el visor y los informes.
metodos={}
for lin in rutas.read_text('utf-8-sig').splitlines():
    if lin.strip():
        n,p,*_=lin.split('|',1)[0].split()
        metodos[n]=p
pares=[(f,e,metodos[f])for f,e,_ in (s.split() for s in puentes.splitlines() if s.strip())]
def adjuntar(cap):
    mapa={c['id']:c for c in cap}
    normales={k for k,c in mapa.items() if c['seccion']=='normal'}
    assert len(pares)==len(normales) and {s[0] for s in pares}==normales,normales-{s[0] for s in pares}
    with (datos/'relaciones.csv').open('w',encoding='utf-8-sig',newline='') as f:
        w=csv.writer(f)
        w.writerow(['Sistema','ID función','Función','ID alteración','Patología relacionada','ID estudio','Observación relacionada','Referencia de la función','Referencia de la alteración','Referencia del estudio'])
        for a,b,c in pares:
            t,u,v=(mapa[k] for k in (a,b,c))
            assert u['seccion']=='patologias' and (v['seccion'] in ('analisis','historia')or c==a or a=='p_equilibrio'and c=='c_embolia'),(a,b,c)
            t['alteracion']=b;t['evidencia']=c
            w.writerow([t['grupo'],a,t['titulo'],b,u['titulo'],c,v['titulo']]+[p['fuentes'][0][1] for p in (t,u,v)])

