"""Descripción de los puertos que explica la misma simulación nativa de AstraModelo.h."""
from pathlib import Path
import json
D=Path(__file__).resolve().parents[1]
fichas=[]
def ficha(grupo,clave,entradas,salidas,ley,limite,antes,despues,alteracion,prueba):
    fichas.append(dict(grupo=grupo,clave=clave,entradas=entradas,salidas=salidas,ley=ley,limite=limite,antes=antes,despues=despues,alteracion=alteracion,prueba=prueba))
ficha('Pulmón','p_aire','Aire inspirado, presión muscular y sangre venosa','Ventilación alveolar y saturación de hemoglobina',
'La presión que mueve el aire se reparte entre la resistencia al flujo y la distensión del pulmón. La ventilación útil depende del aire que llega más allá del espacio muerto.',
'Una resistencia y una distensibilidad resumen muchos territorios. Los lóbulos se mueven según el cambio de volumen, sin calcular la deformación individual de cada alvéolo.',
'c_retorno','c_venas','p_bronquio','p_espira')
ficha('Corazón','c_venas','Retorno venoso, presión auricular y señal eléctrica','Presión arterial y gasto cardíaco',
'El gradiente de presión a través de cada válvula determina cuándo puede avanzar la sangre. El volumen que sale por latido, multiplicado por la frecuencia, da el gasto medio.',
'Las presiones y los caudales valvulares vienen del modelo cardíaco de Body Design. Los cambios globales por esfuerzo y fallo de bomba usan factores educativos.',
'p_barrera','c_arterias','c_isquemia','c_electro')
ficha('Músculo','m_pierna','Sangre arterial, impulso motor y demanda de fuerza','Extracción de oxígeno, trabajo mecánico y calor',
'La oferta de oxígeno es el producto del caudal regional y el contenido arterial. La disponibilidad de oxígeno limita la producción aeróbica cuando aumenta la demanda.',
'La cobertura aeróbica expresa la fracción de demanda cubierta por el modelo. Otras vías de suministro de energía también sostienen el esfuerzo.',
'c_arterias','k_matriz','m_miopatia','m_resonancia')
ficha('Metabolismo','k_matriz','Sustratos, coenzimas, oxígeno, ADP y fosfato','ATP, dióxido de carbono, agua y calor',
'El ciclo oxida grupos acetilo y reduce coenzimas. El oxígeno acepta electrones al final de la cadena respiratoria. La ATP sintasa aprovecha el gradiente de protones.',
'Las moléculas se presentan por etapas. La relación entre consumo de oxígeno y demanda no equivale a una determinación de concentración intracelular de ATP.',
'm_paso','m_motor','k_miopatia','k_manometro')
ficha('Riñón','r_filtro','Presión de perfusión, plasma y oxígeno arterial','Filtrado, agua y solutos excretados, control de acidez',
'La carga filtrada es la concentración en plasma multiplicada por el filtrado de un soluto libre. La excreción suma la secreción y resta la reabsorción.',
'El cálculo representa los dos riñones. El efecto de la nefropatía sobre la hemoglobina se ilustra con escenarios de larga duración, sin confundirlo con una caída inmediata.',
'c_aorta','r_anemia','r_perfusion','r_inulina')
ficha('Sistema nervioso','n_nervio_corteza','Perfusión cerebral, oxígeno y señales sensoriales','Potenciales de acción y control motor o autónomo',
'Los gradientes de iones y la apertura de canales producen cambios de voltaje. Las bombas que mantienen esos gradientes consumen ATP.',
'Se calcula el consumo cerebral agregado. La propagación en un axón representa la escala celular y no reproduce toda la red neuronal.',
'c_territorios','m_placa','n_nervio_esclerosis','n_nervio_voltaje')
ficha('Visión','n_ojo_capas','Luz, perfusión y oxígeno para la retina','Cambios eléctricos que se transmiten por la vía visual',
'La luz modifica la corriente de los fotorreceptores. El procesamiento de la retina modifica la actividad de las células ganglionares que forman el nervio óptico.',
'La perfusión arterial es contexto sistémico. La retina y su corte óptico ilustran la relación anatómica, sin predecir agudeza visual.',
'c_territorios','n_nervio_corteza','n_ojo_edema','n_ojo_oct')
ficha('Hueso','n_hueso_cadera','Carga del músculo, aporte vascular y regulación mineral','Soporte, transmisión de carga y renovación del tejido',
'El hueso se remodela por formación y resorción. Bajo carga importan la geometría, la dirección de la fuerza y la organización del material.',
'La tomografía conserva la forma de las superficies. Las cargas de referencia y el ejemplo de densitometría provienen de otros estudios.',
'm_pierna','n_hueso_remodelado','n_hueso_osteoporosis','n_hueso_dxa')
ficha('Piel','n_piel_barrera','Flujo cutáneo, temperatura y ambiente','Intercambio de calor, barrera y pérdida de agua',
'La vasodilatación cambia el transporte de calor hacia la superficie. La evaporación retira energía y la barrera epidérmica limita la pérdida de agua.',
'El flujo del organismo aporta contexto. Las respuestas locales son ejemplos, sin estimación clínica de la extensión de una quemadura.',
'c_territorios','r_asa','n_piel_quemadura','n_piel_doppler')
ficha('Digestión','v_digestivo','Nutrientes y sangre del territorio digestivo','Absorción, sangre portal y manejo hepático de nutrientes',
'Los solutos absorbidos por el intestino pueden alcanzar el hígado a través de la vena porta. El metabolismo hepático contribuye a regular los nutrientes que pasan a la circulación.',
'El territorio hepatodigestivo se agrupa en un lecho. La señal de insulina se usa como variable relativa, sin ajuste individual.',
'c_territorios','k_piruvato','v_digestivo_diabetes','v_digestivo')
ficha('Endocrino','v_endocrino','Señales del eje hormonal, sustratos y energía','Cambios en la demanda metabólica de los tejidos',
'La señal tiroidea modula la demanda energética. El modelo multiplica con ella parte de la demanda de oxígeno muscular y digestiva.',
'La actividad relativa representa una comparación de estados. No es el resultado de una prueba de laboratorio de hormona tiroidea.',
'c_arterias','m_paso','v_endocrino_hipo','v_endocrino')
ficha('Sistema linfático','v_linfa','Líquido intersticial, proteínas y material de los tejidos','Retorno de líquido al sistema venoso y vigilancia inmune',
'El drenaje devuelve al sistema circulatorio una parte del líquido que pasa de los capilares al intersticio. Si la capacidad de transporte se reduce puede aparecer edema.',
'Se ilustra el drenaje relativo. Las imágenes microscópicas y los órganos de referencia conservan la especie y el origen de cada fuente.',
'c_arterias','c_retorno','v_linfa_edema','v_linfa')
ficha('Reproducción','v_reproductor','Señales hormonales y aporte vascular','Producción de gametos y señales de retroalimentación',
'El eje hipotálamo, hipófisis y gónadas combina señales pulsátiles con respuestas de células especializadas. Las hormonas gonadales regulan la actividad del eje.',
'Se muestran referencias anatómicas de procedencia distinta. El indicador de respuesta es relativo y no predice fertilidad ni concentraciones hormonales.',
'v_endocrino','n_nervio_corteza','v_reproductor_hipo','v_reproductor_pulsos')
j=json.loads((D/'Content/Datos/Astra/atlas.json').read_text('utf8'))
caps=j['capitulos']
for f in fichas:
    for atributo in ('clave','antes','despues','alteracion','prueba'):
        if atributo=='prueba' and f[atributo] in ('v_linfa','v_digestivo','v_endocrino'):
            f[atributo]=next(c['id'] for c in caps if c['id'].startswith(f[atributo]) and c['seccion'] in ('analisis','historia'))
        if not any(t['id']==f[atributo] for t in caps):
            candidatos=[t['id'] for t in caps if t['id'].startswith(f[atributo])]
            assert candidatos,(f['grupo'],f[atributo]);f[atributo]=candidatos[0]
    assert f['grupo'] in {t['grupo']for t in caps},f
(D/'Content/Datos/Astra/contratos.json').write_text(json.dumps(dict(version=1,periodo_s=.01,fichas=fichas),ensure_ascii=False,indent=1),'utf8')
print('Contratos',len(fichas))

