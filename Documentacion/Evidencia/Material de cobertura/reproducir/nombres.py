"""Nombres de lectura en español. Los dos rótulos de origen se conservan en el detalle."""
from inventario import norma
import re

# Una entrada por denominación tras retirar el lado, indexada por un ejemplo de esa pieza.
# {a} y {o} sitúan el lado en el sustantivo correspondiente.
TRADUCCIONES="""
10 Elevador del párpado superior{o}
17 Primer interóseo plantar del pie{o}
21 Segundo interóseo plantar del pie{o}
25 Tercer interóseo plantar del pie{o}
29 Abductor del quinto dedo del pie{o}
31 Flexor corto del quinto dedo del pie{o}
45 Oponente del quinto dedo del pie{o}
55 Aductor mínimo{o}
69 Flexor accesorio del pie{o} (cuadrado plantar)
384 Coccígeo{o}
135 Porción anal del periné
386 Iliococcígeo{o}
143 Intercostal íntimo
387 Pubococcígeo{o}
388 Puborrectal{o}
155 Transverso del tórax{o}
157 Conjunto de elevadores cortos de las costillas{as}
159 Conjunto de elevadores largos de las costillas{as}
161 Porción esternocostal del pectoral mayor{o}
390 Arco tendinoso del elevador del ano
165 Abductor del meñique de la mano{a}
173 Flexor corto del meñique de la mano{a}
193 Oponente del meñique de la mano{a}
211 Extensor del meñique{o}
215 Extensor del índice{o}
229 Infraespinoso{o}
247 Interóseos dorsales de la mano{a}
249 Lumbricales de la mano{a}
251 Interóseos palmares de la mano{a}
271 Rotador lumbar{o}
273 Rotador cervical{o}
275 Rotador torácico
304 Músculo espinoso
307 Espinoso torácico{o}
313 Intertransverso lumbar lateral
315 Intertransverso lumbar medial
317 Intertransversos cervicales anteriores
319 Interespinosos lumbares
321 Interespinoso torácico{o}
323 Interespinosos cervicales
325 Intertransversos cervicales posteriores
356 Oblicuo inferior{o} de la cabeza
357 Oblicuo superior{o} de la cabeza
360 Recto anterior{o} de la cabeza
361 Recto posterior mayor{o} de la cabeza
362 Recto posterior menor{o} de la cabeza
363 Recto lateral{o} de la cabeza
373 Porción vertical intermedia del músculo largo del cuello{o}
374 Cabeza anterolateral del músculo papilar lateral del ventrículo{o}
401 Geniogloso{o}
402 Hiogloso{o}
403 Constrictor inferior{o} de la faringe
404 Elevador del velo del paladar{o}
405 Constrictor medio{o} de la faringe
406 Palatofaríngeo{o}
407 Salpingofaríngeo{o}
408 Estilofaríngeo{o}
409 Constrictor superior{o} de la faringe
410 Tensor del velo del paladar{o}
411 Músculo de la úvula
421 Ariepiglótico{o}
422 Cricoaritenoideo lateral{o}
423 Aritenoideo oblicuo{o}
425 Cricoaritenoideo posterior{o}
428 Tiroaritenoideo{o}
471 Coroides{a}
477 Ligamento suspensorio del cristalino{o}
478 Cuerpo vítreo{o}
504 Atlas (primera vértebra cervical, C1)
505 Axis (segunda vértebra cervical, C2)
695 Cornete nasal inferior{o}
740 Rama central anterolateral de la arteria cerebral media{a}
756 Rama del precúneo de la arteria pericallosa{a}
759 Rama para el giro angular de la arteria cerebral media{a}
761 Rama de la arteria coroidea anterior{a} para el brazo posterior de la cápsula interna
763 Arteria talamogeniculada{a}
765 Arteria callosomarginal{a}
769 Arteria del esplenio{a}
771 Rama hipotalámica de la arteria comunicante posterior{a}
775 Rama intermediomedial de la arteria callosomarginal{a}
785 Arteria frontobasal lateral{a}
793 Arteria frontobasal medial{a}
809 Rama paracentral de la arteria callosomarginal{a}
811 Arteria pericallosa{a}
837 Arteria temporal polar{a}
841 Porción poscomunicante de la arteria cerebral posterior{a}
853 Arteria talamoperforante{a}
855 Rama central posteromedial de la arteria cerebral posterior{a}
857 Rama posteromedial de la arteria callosomarginal{a}
859 Porción precomunicante de la arteria cerebral posterior{a}
861 Arteria prefrontal{a}
869 Rama vermiana superior de la rama medial de la arteria cerebelosa superior{a}
871 Rama temporooccipital de la arteria cerebral media{a}
881 Arteria esofágica
926 Arteria dorsal del pie{o}
950 Arteria arqueada{a}
1018 Tronco costocervical{o}
1021 Rama deltoidea de la arteria toracoacromial{a}
1033 Arco arterial palmar superficial{o}
1037 Tronco tirocervical{o}
1066 Arteria radial del dedo índice{o}
1064 Rama pectoral de la arteria toracoacromial{a}
1075 Arteria principal del pulgar{o}
1094 Rama del cono de la rama interventricular anterior de la arteria coronaria{a}
1113 Arteria del cono{a}
1190 Arteria lobar superior{a}
1229 Rama mediobasal de la arteria segmentaria basal posterior{a}
1227 Rama subsuperior accesoria de la arteria segmentaria basal posterior{a}
1231 Rama laterobasal de la arteria segmentaria basal posterior{a}
1262 Arteria pancreática caudal
1269 Tronco de la arteria gastroduodenal
1331 Segmento ureteral de la arteria renal{a}
1338 Arteria gastroepiploica{a}
1357 Segmento venoso hepático IX
1457 Vena mediana del antebrazo{o}
1458 Vena mediana cubital{a}
1494 Segmento venoso hepático VII
1540 Vena cardíaca anterior
1542 Segmento venoso hepático II
1543 Segmento venoso hepático III
1544 Segmento venoso hepático IV
1545 Segmento venoso hepático V
1546 Segmento venoso hepático VI
1548 Segmento venoso hepático VIII
1643 Tramo prehepático de la vena porta
1727 Vena gastroepiploica{a}
1728 Vena iliolumbar{a}
1734 Vena pudenda interna{a}
1784 Rama comunicante del nervio nasociliar{o} con el ganglio ciliar
1792 Nervio supraorbitario{o}
1801 Brazo del colículo superior{o}
1806 Comisura del fórnix
1865 Fórnix cerebral{o}
1866 Globo pálido{o}
1870 Brazo del colículo inferior{o}
1872 Fosa interpeduncular
1884 Estría medular del tálamo{o}
1839 Estría terminal{a}
1914 Corona ciliar{a}
1915 Anillo tendinoso común{o}
1918 Conducto nasolagrimal{o}
1928 Tabique del telencéfalo
1963 Bronquio principal{o}
2052 Bronquio principal{o}, porción propia
2061 Tenia libre del colon
2062 Tenia mesocólica del colon
2063 Tenia omental del colon
2092 Unión ileocecal
2122 Parénquima pancreático
2127 Rafe pterigomandibular{o}
2131 Glándula sublingual{a}
2132 Glándula submandibular{a}
2135 Cono elástico de la laringe{o}
2158 Glándula suprarrenal{a}
2167 Conducto deferente{o}
2168 Epidídimo{o}
2170 Vesícula seminal{a}
2179 Mesenterio del intestino delgado
2180 Mesoapéndice
2181 Mesocolon transverso
2185 Ligamento de contención del recto lateral{o}
2186 Ligamento de contención del recto medial{o}
2187 Tendón del elevador del párpado superior{o}
2200 Cartílago alar mayor{o}
2205 Ligamento estilohioideo{o}
2207 Ligamento hioepiglótico
2217 Cartílago corniculado{o}
2219 Ligamento tirohioideo lateral{o}
2220 Membrana tirohioidea{a}
2221 Ligamento vocal{o}
2215 Ligamento tirohioideo mediano
2222 Ligamento tiroepiglótico
2227 Tensor{o} de la fascia lata
2229 Retináculo flexor de la muñeca{a}
"""

def base(txt):
    return re.sub(r'\s+',' ',re.sub(r'\b(?:izquierd[oa]s?|derech[oa]s?|left|right)\b','',norma(txt))).strip()

def traducir(datos):
    normas={}
    for linea in TRADUCCIONES.strip().splitlines():
        indice,valor=linea.split(' ',1)
        clave=base(datos[int(indice)]['nombre'])
        assert clave not in normas,clave
        normas[clave]=valor
    for pieza in datos:
        i=pieza['id']
        es=pieza['nombre']
        raiz={'Izquierda':' izquierd','Derecha':' derech','':''}.get(pieza['lado'],'')
        if es==pieza['origen']:
            plantilla=normas[base(es)]
            assert not raiz or '{' in plantilla,(i,es,plantilla)
            es=plantilla.replace('{a}',raiz+'a' if raiz else '').replace('{o}',raiz+'o' if raiz else '').replace('{as}',raiz+'as' if raiz else '')
        elif i in [1082,1091,1095,1096,1097]:
            ordinal=pieza['origen'].split()[0].lower()
            es={'first':'Primera','second':'Segunda','third':'Tercera'}[ordinal]+' rama anterior derecha de la rama interventricular anterior de la coronaria izquierda'
        elif i in [420,429]:
            es='Músculo vocal'+(raiz+'o' if raiz else '')
        assert not re.search(r'\b(left|right|of|aortic|vein|artery|muscle|tendon of|nerve)\b',norma(es)),(i,es)
        pieza['es']=es

def superponer(datos):
    traducir(datos)
    for a,b in [(170,171),(395,405),(1694,1724),(1800,1801)]:
        datos[a]['es'],datos[b]['es']=datos[b]['es'],datos[a]['es']
    datos[1420]['es']='Vena del muslo izquierdo (identificación pendiente)'
    datos[1416]['es']='Venas del dorso del pie izquierdo (identificación pendiente)'
    datos[1426]['es']='Venas del dorso del pie derecho (identificación pendiente)'
    return {str(i['id']):i['es'] for i in datos if i['nombre']!=i['es']}

if __name__=='__main__':
    import json
    from inventario import Path,leer
    superpuestos=superponer(leer(Path('inventario.json'))['piezas'])
    Path('rotulos_sugeridos.json').write_text(json.dumps(superpuestos,ensure_ascii=False,indent=2)+'\n',encoding='utf8')

