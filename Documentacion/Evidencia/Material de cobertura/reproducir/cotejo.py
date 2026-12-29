"""Correspondencias nominales explícitas del atlas con la versión concreta de 110 máscaras de TC."""
from collections import defaultdict,Counter
from inventario import lado,norma

MISMA='1 · Misma estructura nominal'
BORDE='2 · Misma estructura, TC en el borde'
TRAMO='3 · Parte o conjunto'
REGION='4 · Solo referencia anatómica'
SIN='5 · Sin malla TC específica'
ESTADOS=[MISMA,BORDE,TRAMO,REGION,SIN]
COSTALES=[566,569,572,575,578,581,582,660,662,664,666,668,670,672]
COSTILLAS=[553,554,555,556,557,558,559,560,561,562,563,564,657,658,659,661,663,665,667,669,671,673,674,675]
VERTEBRAS={'C5':495,'C6':498,'C7':500,'T1':486,'T2':488,'T3':491,'T4':494,'T5':497,'T6':499,'T7':501,
           'T8':502,'T9':503,'T10':482,'T11':483,'T12':484,'L1':485,'L2':487,'L3':490,'L4':493,'L5':496}
HEPATICOS=[1357,1494,1542,1543,1544,1545,1546,1547,1548]
CORONARIAS=[1082,1091,1095,1096,1097]
PARES_LADO={170:171,395:405,1694:1724,1800:1801}
PARES_LADO.update({b:a for a,b in PARES_LADO.items()})
CORRESPONDE={
    'musculo':'Músculos','hueso':'Huesos','arteria':'Arterias','vena':'Venas','nervio':'Nervios',
    'viscera':'Vísceras','union':'Uniones','fascia':'Fascias','reconstruido':'Añadidos del atlas','piel':'Piel'}
SISTEMAS={'musc':'Muscular','oseo':'Óseo','circ':'Circulatorio','sent':'Sentidos','resp':'Respiratorio','rep':'Reproductor',
          'nerv':'Nervioso','dig':'Digestivo','endo':'Endocrino','uri':'Urinario','def':'Defensas'}
NOTAS_TC={
    'scapula_right':'La máscara contiene un vóxel aislado en el lado opuesto. Su caja completa mide 306 mm en X y el bloque principal abarca 133,5 mm.',
    'brain':'Otro estudio (s0187). La máscara global del encéfalo no distingue sus partes internas.',
    'heart':'Una envolvente cardíaca. No hay cavidades, válvulas o capilares con etiqueta propia.',
    'atrial_appendage_left':'No se identificó orejuela izquierda independiente entre las piezas del atlas. La pared auricular no la sustituye.',
    'thyroid_gland':'El cartílago tiroides y la arteria tiroidea son otras estructuras.',
    'spinal_cord':'El conducto ependimario del atlas no representa la médula completa.',
    'vertebrae_S1':'El primer segmento sacro tiene máscara independiente en TC. El atlas no contiene una pieza S1 aislada.',
    'sacrum':'La TC delimita también S1 por separado. La máscara del sacro comparte 144 vóxeles con L5 y ninguno con S1.',
    'vertebrae_L5':'La máscara de L5 incluye 144 vóxeles también asignados a la del sacro.',
    'liver':'Hígado completo. Los territorios hepatovenosos del atlas requieren revisión anatómica independiente.',
    'aorta':'Tramos del atlas superpuestos. No sumar aorta descendente con sus porciones torácica y abdominal.',
    'pancreas':'El parénquima pancreático del atlas se clasifica aparte para evitar contar dos páncreas.',
    'trachea':'Los límites inferiores de la vía aérea dependen del protocolo de segmentación.',
    'pulmonary_vein':'Máscara conjunta. No proporciona una separación por lado, lóbulo o rama.',
    'portal_vein_and_splenic_vein':'Venas porta y esplénica agrupadas. No valida los afluentes intrahepáticos por separado.',
    'costal_cartilages':'Conjunto bilateral. La máscara no separa cada cartílago costal.',
    'small_bowel':'Conjunto. No identifica cada asa. El duodeno tiene etiqueta propia. Revisar la frontera con el colon.',
    'colon':'El atlas separa tramos. La distinción entre colon e intestino delgado puede ser incierta en las etiquetas publicadas.',
    'sternum':'La máscara no separa manubrio, cuerpo y apófisis xifoides.',
    'superior_vena_cava':'La longitud representada de la vena difiere entre el atlas y la máscara.',
    'inferior_vena_cava':'El atlas tiene dos tramos con igual nombre. No se atribuyen fracciones de la máscara a cada uno.'
}
def nota_tc(v):
    clave=v['id']
    if clave.startswith('iliac_'):return 'Etiqueta por lado. No hay separación entre ramas comunes, internas y externas.'
    if clave.startswith('autochthon_'):return 'Grupo profundo del dorso. No está delimitado cada músculo.'
    if clave.startswith('iliopsoas_'):return 'Grupo muscular. El atlas diferencia ilíaco y psoas mayor.'
    if clave.startswith('common_carotid_'):return 'La extensión cervical y la zona inicial se modelan por separado en el atlas.'
    if clave.startswith('lung_'):return 'Delimitación lobar. La máscara no muestra el detalle de bronquios o alvéolos.'
    if clave.startswith('rib_'):return 'Revisar los extremos hacia la columna y el cartílago. TotalSegmentator documenta límites imprecisos en esas zonas.'
    if clave.startswith(('humerus_', 'femur_')):return 'Solo hay una porción del hueso largo dentro del campo de adquisición.'
    return NOTAS_TC.get(clave,'Correspondencia por nombre. El contorno individual debe revisarse sobre los cortes.')
def asignar(datos,tc):
    assert len(tc)==110 and len(datos)==2248
    relaciones={}
    def guardar(ids,estr,estado,razon):
        if isinstance(ids,int):ids=[ids]
        for j in ids:
            assert j not in relaciones,(j,estr)
            p=datos[j]
            clave=estr
            if '{lado}' in clave:
                clave=clave.format(lado={'Izquierda':'left','Derecha':'right'}[p['lado']])
            v=tc[clave]
            if lado(clave):assert lado(clave)==p['lado'],(j,p['nombre'],clave)
            if estado in (MISMA,BORDE):
                if lado(clave):
                    assert (p['centro'][0]>0)==(p['lado']=='Izquierda'),(j,clave,p['centro'])
                    assert (v['centro'][0]>0)==(p['lado']=='Izquierda'),(j,clave,v['centro'])
                if v['parcial']:estado_final=BORDE
                else:estado_final=MISMA
                assert estado_final==estado or estado==MISMA
            else:estado_final=estado
            relaciones[j]=(estado_final,clave,razon)
    # El nombre de cada etiqueta y su lado se consultaron individualmente.
    for base,anatomia in [(80,'maximus'),(82,'medius'),(84,'minimus')]:
        guardar([base,base+1],'gluteus_'+anatomia+'_{lado}',MISMA,'Coinciden músculo y lado. La postura y la inserción pueden variar.')
    guardar([88,89,102,103],'iliopsoas_{lado}',TRAMO,'Ilíaco y psoas mayor se reúnen en la máscara del iliopsoas. No hay contorno propio para cada músculo.')
    guardar([270,271,278,279,280,281,288,289,298,299,306,307,320,321],'autochthon_{lado}',REGION,
            'Grupo profundo del dorso en ese lado. No se confirma qué porción de cada fascículo incluye.')
    guardar([374,375,376,377,378],'heart',REGION,'Contexto del corazón. El músculo papilar no está segmentado por separado.')
    for ids,clave in [([480,615],'hip'),([586,691],'femur'),([589,694],'humerus'),([565,689],'clavicula'),([606,710],'scapula')]:
        guardar(ids,clave+'_{lado}',MISMA,'Coinciden hueso y lado. El tamaño y la orientación corresponden a personas distintas.')
    for j,n in zip(COSTILLAS,[10,11,12,1,2,3,4,5,6,7,8,9]*2):
        guardar(j,'rib_{lado}_'+str(n),MISMA,'Coinciden lado y número de la costilla. Revisar los extremos junto a la columna y al cartílago, que es una etiqueta aparte.')
    for clave,j in VERTEBRAS.items():
        guardar(j,'vertebrae_'+clave,MISMA,'Coincide el nivel vertebral. No comprende el disco intervertebral.')
    guardar(719,'sacrum',TRAMO,'En TC hay máscaras distintas de sacro y de S1. No se equiparan sus límites con el sacro del atlas.')
    guardar(COSTALES,'costal_cartilages',TRAMO,'La TC reúne cartílagos costales de ambos lados. No distingue el cartílago numerado.')
    guardar([481,506,617],'sternum',TRAMO,'Es una parte del esternón. La máscara no separa sus porciones.')
    guardar([878,879,1257,1258,1265],'aorta',TRAMO,'La aorta se reconstruyó como conjunto. Algunos tramos del atlas se solapan.')
    guardar(1260,'brachiocephalic_trunk',MISMA,'Arteria braquiocefálica y tronco braquiocefálico son dos nombres para el mismo vaso.')
    guardar([1291,1329],'subclavian_artery_{lado}',MISMA,'Coinciden arteria y lado. Los puntos extremos del recorrido pueden variar.')
    guardar([1293,1321],'common_carotid_artery_{lado}',TRAMO,'Tramo proximal de la carótida común. El atlas añade la extensión cervical en otra pieza.')
    guardar([2230,2236],'common_carotid_artery_{lado}',REGION,'Extensión cervical añadida al atlas. El rótulo no delimita la transición entre carótida común e interna.')
    for ids,clave in [([1282,1283,1322,1323],'iliac_artery_{lado}'),([1683,1691,1713,1714],'iliac_vena_{lado}')]:
        guardar(ids,clave,TRAMO,'Tramo común o externo de un vaso ilíaco. La TC agrupa el trayecto por lado sin separar cada tramo.')
    for ids,clave in [([1285,1324],'iliac_artery_{lado}'),([1684,1685,1686,1701,1702,1703,1715,1716,1717,1731,1732,1733],'iliac_vena_{lado}')]:
        guardar(ids,clave,REGION,'La máscara ilíaca orienta sobre la región. No se presupone que incluya esta rama interna o este fragmento distal.')
    guardar([1690,1721],'brachiocephalic_vein_{lado}',MISMA,'Coinciden la vena y su lado. La extensión hasta las confluencias puede variar.')
    guardar([1356,1643,1744],'portal_vein_and_splenic_vein',TRAMO,'La TC agrupa porta y esplénica. Los dos rótulos portales del atlas apuntan a territorios casi coincidentes.')
    guardar([1359,1360,1492,1493,1653,1661],'portal_vein_and_splenic_vein',REGION,'Solo se reconoce el sistema portal proximal. No consta la delimitación de esta rama intrahepática.')
    guardar([1549,1557,1568,1574,1579,1590,1610],'pulmonary_vein',TRAMO,'Las venas pulmonares comparten una máscara. No se confirma cada desembocadura, rama o lado.')
    guardar([1675,1758],'inferior_vena_cava',TRAMO,'Dos piezas forman tramos de la vena cava inferior. Hay una sola máscara para el vaso.')
    guardar(1745,'superior_vena_cava',TRAMO,'Vena cava superior de extensión diferente. La caja del atlas abarca unos 35 mm cráneocaudales y la de TC, 79,5 mm.')
    # Los segmentos hepatovenosos forman territorios del aparato digestivo aun si se guardaron en vena.glb.
    guardar(HEPATICOS+[2138],'liver',REGION,'La máscara del hígado no delimita lóbulos o territorios hepatovenosos. La numeración de los segmentos requiere revisión.')
    excluidos={1795,1796,1802,1803,1819,1827,1829,1834,1857,1864,1872,1874,1880}
    guardar([j for j in range(1795,1902) if j not in excluidos]+list(range(1924,1929)),'brain',REGION,
            'La TC de la cabeza procede de otro estudio. El encéfalo global no permite aislar esta estructura.')
    guardar(range(1936,1954),'heart',REGION,'La TC muestra el corazón como conjunto. Esta válvula, cavidad o pared carece de máscara independiente.')
    guardar([1963,2052],'trachea',REGION,'La bifurcación traqueal sirve de referencia. No hay una máscara propia del bronquio principal.')
    guardar(2054,'trachea',TRAMO,'La máscara se ensancha en la bifurcación. El atlas separa los bronquios y los límites no son equivalentes.')
    for j,clave in [(2055,'spleen'),(2056,'esophagus'),(2057,'stomach'),(2066,'duodenum'),(2139,'gallbladder'),(2166,'prostate'),
                    (2176,'urinary_bladder'),(1930,'pancreas')]:
        guardar(j,clave,MISMA,'Coincide el nombre del órgano. La máscara solo representa los límites definidos en esa TC.')
    guardar([2157,2158],'adrenal_gland_{lado}',MISMA,'Coinciden la glándula y su lado.')
    guardar([2172,2174],'kidney_{lado}',MISMA,'Coinciden órgano y lado. Vasos, sistema colector y uréter no tienen aquí contornos propios.')
    guardar(2122,'pancreas',REGION,'El parénquima forma parte del páncreas. La TC no lo separa del resto del órgano.')
    guardar([2059,2060,2065],'colon',TRAMO,'La etiqueta colon no separa el tramo ascendente, el transverso y el descendente.')
    guardar([2061,2062,2063],'colon',REGION,'La pared del colon orienta. Las tenias musculares no se segmentaron de forma individual.')
    guardar([j for j in range(2067,2122) if j!=2092],'small_bowel',TRAMO,'Yeyuno e íleon comparten etiqueta. No hay correspondencia reproducible entre asas de estudios diferentes.')
    for j,clave in enumerate(['lung_upper_lobe_right','lung_middle_lobe_right','lung_lower_lobe_right','lung_upper_lobe_left','lung_lower_lobe_left'],2242):
        guardar(j,clave,MISMA,'Coinciden lóbulo y lado. El modelo previo del atlas y la reconstrucción de TC tienen procedencias distintas.')
    for p in datos:
        j=p['id']
        if j not in relaciones:relaciones[j]=(SIN,'',sin_correspondencia(p))
        p['estado'],p['clave'],p['motivo']=relaciones[j]
    unicas=Counter(reg[1] for reg in relaciones.values() if reg[0] in [MISMA,BORDE])
    assert max(unicas.values())==1
    assert set(tc)-set(a[1] for a in relaciones.values())=={'thyroid_gland','atrial_appendage_left','spinal_cord','vertebrae_S1'}
    return relaciones

def sin_correspondencia(p):
    j=p['id']
    if j in (1416,1420,1426):return 'El nombre de origen y la región geométrica discrepan. No se atribuye una identidad vascular definitiva.'
    if 1954<=j<=2053:return 'No se segmentó esta rama bronquial. El lóbulo pulmonar no equivale a su vía aérea.'
    if 1140<=j<=1236 or j==2140:return 'No hay contorno propio de esta arteria pulmonar. La máscara venosa no se puede usar para ella.'
    if 1549<=j<=1640:return 'No hay contorno para esta rama. Una etiqueta de venas pulmonares no garantiza la inclusión de afluentes distales.'
    if 1081<=j<=1139 or 1498<=j<=1541 or j==2124:return 'Los vasos cardíacos individuales no están segmentados en estas dos TC.'
    if 530<=j<=552:return 'No hay máscara de discos. Los cuerpos vertebrales no representan el disco adyacente.'
    if 432<=j<=459:return 'No se reconstruyeron dientes individuales en estas dos TC.'
    if j in (504,505,489,492):return 'No hay vértebras cervicales altas aisladas. La serie de etiquetas cervicales comienza en C5.'
    if j==431:return 'No hay máscara independiente del diafragma. El límite pulmonar no equivale al músculo.'
    if j in (2171,2173,2175):return 'Riñones y vejiga tienen etiquetas propias. Esta vía urinaria no.'
    if j in (1929,1931,2123) or 2141<=j<=2156:return 'No hay máscara de este conducto. El órgano vecino no permite recuperar su recorrido.'
    if j in (2058,2064,2092):return 'No hay máscara específica. No se deduce su inclusión a partir de la etiqueta colon o intestino delgado.'
    if j==2223:return 'El cartílago tiroides es laríngeo. La glándula tiroides tiene otra anatomía.'
    if j==1802:return 'El conducto central es una cavidad. No equivale al tejido de la médula espinal.'
    if j in (1795,1796,1803,1829,1874,1923):return 'Espacio del sistema ventricular cerebral. No equivale al encéfalo ni a una cavidad cardíaca.'
    if j==2247:return 'La piel se representa en el atlas. No se reconstruyeron sus capas en estos casos de TC.'
    if p['glb']=='reconstruido':return 'Modelo añadido al atlas previo, sin una máscara propia entre las 110 reconstrucciones de TC.'
    if p['glb'] in ('arteria','vena') or 1932<=j<=1935:return 'Sin etiqueta propia para este vaso o rama. No se atribuye la malla de un vaso vecino.'
    if p['glb']=='musculo':return 'No hay máscara independiente de este músculo, fascículo o inserción.'
    if p['glb']=='hueso' and 'oseo' in p['sistemas']:return 'No se identificó una máscara de esta pieza ósea en los dos estudios seleccionados.'
    return 'Sin etiqueta propia en las 110 mallas de TC. Puede ser visible en los cortes o en otra modalidad.'

