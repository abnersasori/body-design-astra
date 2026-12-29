"""Selecciones que se reproducen dentro de una única ventana. Cada práctica se toma de su clase."""
from pathlib import Path as P
import json,re,sys,os
from orden_cine import pelicula
def leer(f):return json.loads(f.read_text('utf-8-sig'))
d=P(os.environ.get('ASTRA_DATOS',str(P.home()/'Documents/Anatomy Astra/Content/Datos/Astra')))
o=P(os.environ.get('ASTRA_DESTINO',str(d)))
caps=leer(d/'atlas.json')['capitulos'];reg={c['id']:c for c in caps}
t={i['despues']:i for i in map(leer,o.glob('taller_*.json'))}
def ruta(i,n,sub,lista):
    clases=[]
    if type(lista)is str:
        for k in lista.split():
            assert k in reg,k
            clases.append(k)
            if 'fx_'+k in reg:clases.append('fx_'+k)
    else:clases=lista
    assert len(set(clases))==len(clases)
    assert all(('fx_'+k not in reg or clases[j+1]=='fx_'+k)for j,k in enumerate(clases))
    temas.append(dict(id=i,titulo=n,pregunta=sub,clases=clases,duracion=round(sum(reg[k]['duracion']+t.get(k,{}).get('duracion',0.) for k in clases),4),guias=sum(k in t for k in clases)))
temas=[]
ruta('documental','Recorrido completo','Desde la primera inspiración hasta los efectos de una alteración en varios órganos. Podés empezar en cualquier capítulo.',[i['id']for i in pelicula(reg)])
ruta('oxigeno','Del aire al músculo','¿Cómo se sigue el oxígeno desde la primera entrada de aire hasta el músculo que mueve el talón?',
'p_aire p_presion p_ramas p_saco p_micro p_microtc p_barrera p_hematie p_equilibrio c_venas c_pulso c_calcio c_mitral c_aorta c_resonancia c_coronarias c_arterias c_territorios c_fick c_retorno m_pierna m_balance m_resonancia m_paso k_glut m_fdg m_motor')
ruta('bronquitis','Tos y bronquitis','¿Qué cambia en la vía aérea y qué distinguen el estetoscopio, la espirometría y un ensayo clínico?',
'p_ramas p_presion p_virus p_bronquio p_oido p_espira p_clinica p_edema p_pleura')
ruta('corazon','Electricidad y latido','¿Cómo viaja un impulso por el corazón y por qué hace falta calcio para que el músculo produzca fuerza?',
'c_venas c_pulso c_cuerda c_electro c_durrer c_calcio p_rana c_mitral eco_latido c_aorta c_resonancia c_bloqueo c_estenosis c_eco c_regurgitacion')
ruta('coagulacion','Coagulación e infarto','Compará una coronaria obstruida y una embolia pulmonar. ¿Qué función cumplen las plaquetas, la fibrina y el factor Xa?',
'c_coronarias c_isquemia c_tc c_pet c_fibrina p_equilibrio c_embolia c_congestion')
ruta('proteinas','Forma de las proteínas','¿Cómo se relacionan la forma de la mioglobina, el daño por calor y los cambios de carga en un medio ácido?',
'm_pierna m_balance m_resonancia k_pliegue n_piel_calor n_piel_doppler n_piel_calor_extremo n_piel_quemadura v_digestivo_acido v_digestivo_reflujo v_digestivo_ph')
ruta('ph','Ácidos y bases','Seguí un protón en la célula parietal y relacioná la secreción gástrica con la regulación del pH de la sangre.',
'v_digestivo_ruta v_digestivo_acido v_digestivo_reflujo v_digestivo_ph p_barrera r_filtro r_nefrona r_proximal r_acido r_acidosis')
ruta('glucosa','Glucosa e insulina','¿Qué camino sigue una molécula de glucosa hasta la fibra muscular? ¿Cómo cambia el control de la glucemia en la diabetes?',
'v_digestivo_ruta v_digestivo_absorcion v_digestivo_pancreas m_pierna m_paso k_glut m_fdg v_digestivo_diabetes v_digestivo_pinza r_proximal r_glucosuria n_ojo_edema n_ojo_oct')
ruta('krebs','Krebs y energía','¿Cómo se averiguó que las reacciones forman un ciclo y dónde se utiliza el oxígeno que llega en la sangre?',
'm_paso k_matriz k_piruvato k_citrato k_vuelta k_manometro k_descubrimiento k_resonancia k_cadena k_sintasa k_crio k_giro k_balance k_deficit k_miopatia')
ruta('musculo','Motores musculares','¿Cómo se convierte la energía en un cambio de longitud del sarcómero? Pasá de la pierna a las proteínas y a las mediciones.',
'm_pierna m_fibras m_placa m_calcio m_motor m_huxley m_bandas m_laser m_miastenia m_distrofia m_miopatia m_pcr')
ruta('rinon','Cómo filtra el riñón','¿Qué queda en la sangre y qué pasa al filtrado? Mirá la barrera, los túbulos y la respuesta de otros órganos.',
'r_filtro r_tc r_nefrona r_glomerulo r_barrera r_podocitos r_proteina r_micropuncion r_inulina r_proximal r_asa r_concentracion r_acido r_acidosis r_balance r_perfusion r_bold r_anemia')
ruta('cirugia','Anatomía quirúrgica','Ubicá el pulmón, el lóbulo, la pared del tórax y el hilio en una lobectomía ilustrativa. La secuencia es de anatomía y orientación.',
'p_organo p_corte p_rx p_lateral p_tc p_cirugia p_incision p_hilio p_reseccion p_recuperacion')
ruta('imagen','Cómo leer imágenes','De la radiografía plana a los cortes, las superficies y el movimiento. Identificá la señal de cada técnica y sus límites.',
'p_rontgen p_rx p_lateral p_tc p_organo p_pleura p_micro p_microtc eco_latido eco_pared c_resonancia m_fdg rm_volumen rm_mascara n_ojo_oct')
ruta('historia','Cómo se descubrió','De los vasos en el pulmón de una rana al registro del corazón, la medición de gases y la observación de un motor molecular.',
'p_malpighi p_micro p_rana c_calcio p_hutch p_espira c_durrer m_huxley k_manometro k_descubrimiento k_crio k_giro')
ruta('farmacologia','Leer estudios clínicos','Recorré ocho comparaciones. Distinguí cambios de síntomas, medidas instrumentales y resultados clínicos. Cada caso termina con una pregunta.',
'p_virus p_bronquio c_embolia m_distrofia n_ojo_edema n_hueso_osteoporosis r_anemia v_digestivo_reflujo')
ruta('cerebro','Cerebro y visión','¿Qué significa una señal nerviosa y cómo se estudian los trastornos del cerebro y la retina?',
'n_nervio_corteza n_nervio_mielina n_nervio_voltaje n_nervio_esclerosis n_nervio_difusion rm_volumen rm_mascara m_ictus n_ojo_capas n_ojo_foton n_ojo_oct n_ojo_edema')
ruta('moleculas','Moléculas y tratamientos','Viajá desde el órgano hasta la molécula, compará sus átomos con un mapa experimental y leé cómo se estudió el efecto en personas.',
'p_bronquio c_embolia k_bombeo r_glucosuria r_proteina r_concentracion n_hueso_osteoporosis v_digestivo_diabetes v_endocrino_hipo v_reproductor_hipo v_reproductor_insuf')
assert len(temas)==17 and len(reg)==len(set(temas[0]['clases']))==203
for k,i in t.items():assert k in reg and i['base']in reg,(k,i['base'])
if 'prueba' not in sys.argv:assert len(t)==58,len(t)
rutas=dict(temas=temas,practicas=[dict(id=c['id'],panel=c['panel'],base=k)for k,c in t.items()])
(o/'rutas.json').write_text(json.dumps(rutas,ensure_ascii=False,indent=1)+'\n','utf8')
print('Recorridos',len(temas),'clases y prácticas',len(reg),len(t),'minutos',round(temas[0]['duracion']/60,1))
