"""Orden documental. El enlace entre función e instrumento se mantiene en el montaje."""
# Las voces y los experimentos se reproducen enteros. Se puede reordenar un
# capítulo completo sin cambiar su reloj, sus datos ni la numeración del visor.
orden="""
acto_01 p_aire p_presion taller_aire p_ramas taller_arbol p_saco p_organo taller_formas p_corte p_micro p_microtc p_barrera p_hematie p_equilibrio
acto_02 c_venas c_pulso c_cuerda c_electro c_durrer c_calcio c_mitral eco_latido c_aorta c_resonancia taller_cardio c_coronarias c_arterias c_territorios c_fick c_retorno
acto_03 m_pierna m_balance m_resonancia m_paso k_glut m_fdg m_cerebro m_hepatico m_fibras m_placa m_calcio m_motor m_huxley taller_musculo m_laser m_bandas
acto_04 k_matriz k_piruvato k_citrato k_vuelta k_cadena k_sintasa k_crio k_giro k_balance
acto_05 r_filtro r_tc r_nefrona r_glomerulo r_barrera r_podocitos taller_renal r_proximal r_asa r_acido r_balance
acto_06 p_virus p_bronquio p_clinica p_oido p_edema p_pleura p_hutch p_espira p_malpighi p_rana p_rontgen p_rx p_lateral p_tc taller_mesa
acto_07 p_cirugia p_incision p_hilio p_reseccion p_recuperacion
acto_08 c_isquemia c_tc c_pet k_pliegue c_fibrina c_embolia c_estenosis c_eco c_regurgitacion eco_pared c_congestion c_bloqueo
acto_09 m_distrofia m_bomba m_anemia m_ictus m_pet m_encefalo m_miastenia m_miopatia m_pcr
acto_10 k_deficit k_manometro k_descubrimiento k_resonancia k_bombeo k_miopatia
acto_11 r_proteina r_micropuncion r_inulina r_perfusion r_bold r_anemia r_glucosuria r_concentracion r_acidosis
acto_12 n_nervio_corteza n_nervio_mielina n_nervio_voltaje n_nervio_esclerosis n_nervio_difusion rm_volumen rm_mascara n_ojo_capas n_ojo_foton n_ojo_oct n_ojo_edema n_hueso_cadera n_hueso_remodelado n_hueso_dxa n_hueso_tomografia n_hueso_osteoporosis n_piel_barrera n_piel_calor n_piel_doppler n_piel_calor_extremo n_piel_quemadura
acto_13 v_digestivo_ruta v_digestivo_acido v_digestivo_reflujo v_digestivo_ph v_digestivo_absorcion v_digestivo_celiaquia v_digestivo_mucosa v_digestivo_pancreas v_digestivo_diabetes v_digestivo_pinza v_endocrino_tiroides v_endocrino_foliculo v_endocrino_hipo v_endocrino_yodo v_linfa_flujo v_linfa_edema v_linfa_ganglio v_linfa_bazo v_linfa_asplenia v_linfa_filtrado v_reproductor_testiculo v_reproductor_hipo v_reproductor_ovario v_reproductor_insuf v_reproductor_pulsos
acto_14 c_conjunto c_reserva
acto_15
"""
def pelicula(reg):
    l=[]
    for k in orden.split():
        if k.startswith(('acto_','taller_')) and k not in reg:continue
        l.append(k)
        if 'taller_molecula_'+k in reg:l.append('taller_molecula_'+k)
        if 'fx_'+k in reg:l.append('fx_'+k)
        if 'taller_estudio_'+k in reg:l.append('taller_estudio_'+k)
    l.extend(k for k in reg if k.startswith('acto_fuente_'))
    assert set(l)==set(reg)and len(l)==len(reg),('Revisar orden',set(reg)-set(l),set(l)-set(reg),len(l),len(reg))
    return [reg[k]for k in l]
