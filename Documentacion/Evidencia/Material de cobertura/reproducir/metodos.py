"""Métodos propuestos para contrastar, no registros de estudios efectuados en las piezas del atlas."""
from cotejo import COSTALES,HEPATICOS
from inventario import norma
RADIOLOGIA={
 'muscmr':'Resonancia magnética musculoesquelética',
 'musculous':'Ultrasonido musculoesquelético',
 'bodyct':'Tomografía computarizada del cuerpo',
 'dentalconect':'Tomografía de haz cónico dental',
 'headct':'Tomografía computarizada de cabeza',
 'spinemr':'Resonancia magnética de columna',
 'bodymr':'Resonancia magnética del cuerpo',
 'abdominct':'Tomografía computarizada abdominal y pélvica',
 'chestct':'Tomografía computarizada del tórax',
 'angioct':'Angiografía por tomografía computarizada',
 'angiomr':'Angiografía por resonancia magnética',
 'vascularus':'Ultrasonido vascular',
 'us-carotid':'Ultrasonido de las arterias carótidas',
 'headmr':'Resonancia magnética del cerebro',
 'cardiacmr':'Resonancia magnética cardíaca',
 'angiocoroct':'Angiografía coronaria por tomografía computarizada',
 'mrcp':'Colangiopancreatografía por resonancia magnética',
 'mrenterography':'Enterografía por resonancia magnética',
 'pelvus':'Ultrasonido pélvico',
 'us-scrotal':'Ultrasonido escrotal',
 'mr_prostate':'Resonancia magnética de la próstata',
 'urography':'Urografía',
 'us-thyroid':'Ecografía de la tiroides'
}
METODOS={}
def definir(c,metodo,pregunta,limite,fuente,otra=''):
    assert c not in METODOS
    METODOS[c]=(metodo,pregunta,limite,fuente,otra)

definir('M01','RM musculoesquelética en varios planos','Contorno, relación con el hueso y continuidad hacia el tendón.',
 'El corte oblicuo y la grasa entre fascículos dificultan separar planos muy finos. No se deduce la fuerza.','muscmr',39060637)
definir('M02','RM del miembro inferior con segmentación por cortes','Delimitar el vientre muscular en cortes consecutivos y revisar las inserciones.',
 'La separación entre músculos vecinos depende de la resolución y del criterio del observador.',39060637,'muscmr')
definir('M03','Ecografía tridimensional con seguimiento de la sonda','Contrastar forma y volumen de la cabeza medial del gastrocnemio en una postura definida.',
 'La deformación por la sonda y el ángulo de la articulación cambian la geometría. No mide la fuerza por sí sola.',19375081,'musculous')
definir('M04','Ecografía musculoesquelética dinámica','Seguir un tendón, una banda fascial o fibras superficiales durante el movimiento.',
 'El hueso oculta tejidos profundos. El ángulo de la sonda altera el brillo y puede simular una discontinuidad.','musculous','muscmr')
definir('M05','RM de la pelvis en cortes finos','Relación de los planos del suelo pélvico con la próstata, el recto y las paredes laterales.',
 'Las fibras y los arcos tendinosos pequeños pueden mezclarse. El estudio estático no establece la función del esfínter.',31276002,'bodymr')
definir('M06','RM de músculos cervicales','Ubicar vientres y planos profundos respecto a la columna y a la vía aérea.',
 'La postura del cuello y el grosor de corte cambian el área observada. Los fascículos muy finos pueden confundirse.',32484835,'muscmr')
definir('M07','Ecografía de músculos intercostales y RM de pared torácica','Comparar grosor local y movimiento respiratorio con la posición de las costillas.',
 'La ecografía cubre una ventana entre costillas. Es difícil distinguir todas las capas o extrapolar a todo el tórax.',32894372,40075482)
definir('M08','Ecografía del diafragma en tiempo real','Comparar excursión y engrosamiento durante inspiración y espiración.',
 'La ventana acústica y el esfuerzo modifican la medición. Una línea de exploración no representa toda la cúpula.',23382111,40075482)
definir('H01','TC de cortes finos con ventana ósea','Corteza, relieves y superficies articulares en vistas ortogonales y tridimensionales.',
 'La TC implica radiación. El umbral cambia los bordes del hueso fino y no reproduce bien el cartílago no mineralizado.','bodyct','muscmr')
definir('H02','TC de hueso con reconstrucciones de columna','Revisar el nivel vertebral, los pedículos y el canal contando desde un nivel conocido.',
 'La numeración puede variar en transiciones vertebrales. Una máscara ósea no delimita médula, raíces o discos.','bodyct','spinemr')
definir('H03','RM de columna sagital y axial','Revisar el disco, sus límites y las estructuras neurales cercanas.',
 'La hidratación y la carga modifican el disco. El estudio acostado no reproduce todas las posiciones.','spinemr')
definir('H04','TC de cabeza con ventana ósea','Examinar los bordes de los huesos craneofaciales y sus cavidades.',
 'El espesor de corte borra tablas muy delgadas. Las suturas y los tejidos vecinos requieren revisión individual.','headct','dentalconect')
definir('H05','TC dental de haz cónico','Contorno mineralizado de corona y raíces y relación con el hueso alveolar.',
 'Usa radiación y puede presentar artefactos metálicos. El contraste para tejidos blandos es limitado.','dentalconect')
definir('H06','TC de pared torácica con reconstrucción en tres dimensiones','Seguir la unión anterior entre cada costilla y el cartílago.',
 'El cartílago poco mineralizado se confunde con tejidos blandos. Una reconstrucción solo ósea puede omitirlo.',34790302,'chestct')
definir('H07','TC de tórax en planos múltiples','Seguir cada arco costal y sus articulaciones, o las divisiones del esternón.',
 'La orientación y la respiración cambian la caja envolvente. El cartílago y las uniones no siempre quedan separados.','chestct','bodyct')
definir('O01','RM de las órbitas con cortes finos','Situar la estructura respecto al globo, los músculos extraoculares y el nervio óptico.',
 'La fijación de la mirada cambia la posición. Las inserciones, bandas finas y ligamentos pueden quedar por debajo de la resolución.',23599570,'headmr')
definir('O02','Biomicroscopía ultrasónica del ojo','Examinar el segmento anterior, la córnea, el iris y la posición del cristalino.',
 'La alta frecuencia reduce la penetración. Las fibras zonulares y los tejidos muy finos no siempre se separan.',19138310,38370284)
definir('O03','Ecografía oftálmica en modo B','Contrastar la pared del globo y el espacio vítreo en cortes desde varios ángulos.',
 'Los ecos de capas delgadas se superponen. Una sola sección no determina el volumen ocular.',38370284,19138310)
definir('O04','Tomografía de coherencia óptica de retina','Comparar el perfil y las capas de la retina en una región del fondo de ojo.',
 'La opacidad óptica y el campo de exploración limitan la imagen. Un mapa macular no cubre toda la retina.',7887846)
definir('O05','Dacriocistografía por RM o por TC','Seguir la continuidad del sistema de drenaje lagrimal y localizar estrechamientos.',
 'Depende del llenado y de la resolución. El lago lagrimal y los canalículos más finos pueden no delimitarse.',10871030,23599570)
definir('O06','Escaneo óptico tridimensional del pabellón auricular','Comparar relieves visibles, tamaño y simetría de la superficie externa.',
 'No permite ver la estructura interna ni las zonas ocultas tras pliegues sin vistas adicionales.',37891625)
definir('N01','RM cerebral en varios planos','Comparar surcos, sustancia gris y blanca, cavidades y posición de núcleos profundos.',
 'Los límites de núcleos o tractos pequeños pueden necesitar secuencias específicas. La forma no prueba la función.','headmr')
definir('N02','Neurografía por RM de cabeza y cuello','Seguir los segmentos visibles del nervio y su relación con vasos y músculos.',
 'Las ramas milimétricas y los ganglios pequeños no siempre se distinguen. No demuestra la dirección de la señal nerviosa.',33513024,'headmr')
definir('N03','RM de órbita y vía óptica','Comprobar continuidad del nervio, el quiasma y las estructuras vecinas.',
 'Una imagen anatómica no determina la agudeza visual ni el trayecto de cada fibra.',23599570,'headmr')
definir('N04','RM dirigida de región selar y línea media','Ubicar las glándulas y sus relaciones con las estructuras cercanas.',
 'Se necesitan cortes pequeños en el plano adecuado. La señal de RM no sustituye la medición hormonal.','headmr')
definir('N05','RM de médula espinal con cortes axiales','Revisar la médula y su región central en relación con la columna.',
 'En adultos el conducto central puede estar cerrado o no ser visible. El canal y la médula completa son estructuras diferentes.',25882650,'spinemr')
definir('V01','Angiografía por TC con fase arterial','Seguir el origen, recorrido y bifurcaciones visibles de la arteria.',
 'El contraste y la resolución limitan las ramas pequeñas. El calibre aparente depende de la fase y de posibles calcificaciones.','angioct','angiomr')
definir('V02','Angiografía por RM cerebral de alta resolución','Contrastar ramas intracraneales y su origen en vasos mayores.',
 'Las perforantes muy finas o con flujo lento pueden no verse. Los resultados experimentales de siete teslas no se extrapolan a equipos habituales.',25774881,'angiomr')
definir('V03','Ecografía Doppler de carótidas y angiografía por TC','Localizar la bifurcación y seguir el flujo en los segmentos accesibles del cuello.',
 'Una ventana cervical no muestra toda la región intracraneal. El ángulo y la placa calcificada pueden dificultar la lectura.','us-carotid','angioct')
definir('V04','Ecografía Doppler arterial de extremidades','Contrastar recorrido, dirección y velocidad de flujo en puntos identificables.',
 'Las ramas digitales o profundas son difíciles de resolver. La velocidad local no determina por sí sola el caudal total.','vascularus','angioct')
definir('V05','Angiografía coronaria por TC sincronizada con el corazón','Contrastar el nacimiento y recorrido epicárdico de las coronarias y las ramas visibles.',
 'El movimiento, el calcio y el calibre pequeño dificultan el seguimiento. Una rama puede tener variantes anatómicas.','angiocoroct',25502334)
definir('V06','Angiografía pulmonar por TC de cortes finos','Seguir ramas arteriales en relación con bronquios y lóbulos pulmonares.',
 'La fase de realce importa para diferenciar arterias y venas. La ramificación individual puede diferir del atlas.',25724170,'angioct')
definir('V07','TC torácica en fase de realce venoso pulmonar','Reconstruir la conexión de las venas pulmonares con la aurícula izquierda.',
 'Las variantes de drenaje y las ramas segmentarias finas impiden suponer una correspondencia por nombre.',25724170,33381435)
definir('V08','TC cardíaca en fase venosa','Seguir seno coronario, desembocadura y venas cardíacas visibles.',
 'El momento de adquisición y el movimiento cardíaco afectan el realce. No se resuelve la microcirculación.',25071880)
definir('V09','Ecografía dúplex venosa','Seguir el trayecto venoso y el sentido del flujo en las regiones accesibles.',
 'La compresión por la sonda, la postura y las variantes del drenaje cambian la imagen. Las venas diminutas pueden no distinguirse.',18521181,'vascularus')
definir('V10','Flebografía por TC o RM del tronco','Examinar grandes venas, confluencias y trayectos torácicos, abdominales o pélvicos.',
 'Una mezcla incompleta del contraste puede simular defectos. La fase venosa y el calibre limitan las ramas distales.','angiomr',27247480)
definir('V11','Eco Doppler hepático y TC en fase portal','Distinguir la entrada portal del drenaje por las venas hepáticas y seguir bifurcaciones visibles.',
 'Las ramas distales y variantes pueden no distinguirse. El trayecto de un vaso no delimita por sí solo un segmento hepático.',23396216,21507229)
definir('V12','Doppler del cuello y angiografía por RM','Identificar el trayecto superficial, el drenaje y las confluencias.',
 'El giro de la cabeza y la presión de la sonda alteran el calibre. Son frecuentes las variantes venosas.','vascularus',30131919)
definir('V13','Flebografía por TC del tórax','Seguir los troncos venosos centrales y sus conexiones con venas del tórax.',
 'La mezcla de sangre y contraste depende del sitio de administración y de la fase. Las pequeñas ramas pueden pasar inadvertidas.',14530642,29698414)
definir('V14','Ecografía dúplex de venas de la extremidad inferior','Seguir el vaso hasta una confluencia e identificar su relación con músculos y fascia.',
 'La posición en la pierna orienta, pero la denominación de una vena exige seguir su trayecto y reconocer sus conexiones.',28260355,18521181)
definir('C01','RM cardíaca en secuencias de cine','Comparar cavidades, paredes y músculos papilares a lo largo del latido.',
 'La fase cardíaca modifica la forma y el volumen. Las trabéculas y bordes papilares requieren criterios de trazado explícitos.','cardiacmr',33381435)
definir('C02','TC cardíaca sincronizada y RM de cine','Examinar la posición de las valvas y su apertura en distintas fases.',
 'Las valvas se mueven con rapidez y son delgadas. Una superficie estática no determina la gravedad de una alteración valvular.',33381435,'cardiacmr')
definir('C03','Ecocardiografía bidimensional y tridimensional','Observar cómo se encuentran las valvas mitrales durante el ciclo cardíaco.',
 'La ventana acústica, la orientación de los cortes y la fase del latido limitan la identificación de cada segmento.',25344779,'cardiacmr')
definir('R01','TC de tórax de cortes finos','Contrastar cisuras y límites de los lóbulos en planos axial, coronal y sagital.',
 'El volumen cambia con la inspiración. Las cisuras pueden ser incompletas. La TC habitual no separa alvéolos individuales.','chestct',36871841)
definir('R02','TC de tórax con reconstrucción de la vía aérea','Seguir el aire dentro de la tráquea y los bronquios a través de sus divisiones.',
 'El diámetro de ramas distales se aproxima al tamaño del vóxel. El umbral y el moco modifican la luz reconocible.',36871841,25724170)
definir('R03','TC o RM dirigida a laringe y faringe','Examinar la relación del hioides, los cartílagos y los planos musculares con la vía aérea.',
 'La fonación y la deglución cambian la posición. Un ligamento o una capa muscular fina puede no distinguirse.',37974698,32484835)
definir('R04','Ecografía de alta frecuencia de la nariz','Seguir el perfil de los cartílagos nasales superficiales.',
 'La posición de la sonda y la sombra de hueso y aire limitan las porciones profundas.',25368692)
definir('D01','TC abdominal y pélvica con reconstrucción multiplanar','Comprobar forma, límites y relaciones del órgano con estructuras vecinas.',
 'La distensión y la fase de contraste alteran los límites. Un contorno externo no demuestra la función.','abdominct','bodymr')
definir('D02','RM del abdomen con cortes finos','Distinguir parénquima, contorno y relaciones con planos vecinos.',
 'El movimiento respiratorio y el espesor de corte afectan estructuras pequeñas. La imagen no mide por sí sola la secreción.','bodymr','abdominct')
definir('D03','Colangiopancreatografía por RM','Seguir en tres dimensiones las vías biliares, la vesícula y el conducto pancreático.',
 'Las ramas pequeñas o con poco líquido pueden no visualizarse. El movimiento puede interrumpir el trayecto aparente.','mrcp')
definir('D04','Enterografía por RM','Seguir asas, luz y pared del intestino delgado en series multiplanares.',
 'La distensión y el peristaltismo modifican su forma y posición. No hay una ubicación universal de cada asa.','mrenterography')
definir('D05','TC abdominal con contraste y segmentación vascular hepática','Comparar los territorios del hígado con la ramificación portal y las venas hepáticas.',
 'Los límites entre territorios son inferidos. La numeración y las variantes vasculares requieren una definición explícita.',21507229,33330828)
definir('D06','TC y ecografía endoscópica del esófago','Comparar recorrido y relaciones externas con la estructura por capas de la pared.',
 'El esófago colapsado y el grado de distensión cambian el espesor aparente. La TC no distingue todas las capas.',39416323)
definir('D07','RM de boca y suelo oral','Localizar los músculos, la mucosa y su relación con la mandíbula.',
 'Los dientes, el movimiento y el pequeño espesor de algunos planos dificultan separar cada banda.',37693857,'bodymr')
definir('D08','Ecografía de glándulas y tejidos suprahioideos','Comparar contornos y relaciones con músculos, mandíbula y estructuras del cuello.',
 'La mandíbula oculta regiones profundas y las estructuras finas pueden confundirse.',23396801,37693857)
definir('U01','Urografía por TC o RM','Seguir riñón, vía excretora y uréter hasta la vejiga.',
 'El llenado depende de la fase y del peristaltismo ureteral. Una interrupción aparente no prueba una obstrucción.','urography')
definir('U02','Ecografía pélvica con la vejiga distendida','Ver el contorno y estimar el volumen en distintos planos.',
 'El tamaño varía con el llenado. Una estimación geométrica no describe toda la pared ni el vaciado.','pelvus','urography')
definir('U03','RM pélvica de alta resolución','Revisar próstata, vesículas seminales y trayecto pélvico de las vías seminales.',
 'La RM de pelvis no cubre necesariamente todo el conducto hasta el escroto ni establece por sí sola la permeabilidad.',31276002,'mr_prostate')
definir('U04','Ecografía escrotal con Doppler','Separar testículo de epidídimo y observar el patrón vascular.',
 'Es una exploración local que depende del plano y del operador. No mide la producción hormonal o de espermatozoides.','us-scrotal')
definir('U05','RM de uretra y tejidos periuretrales','Contrastar uretra y cuerpos eréctiles en cortes ortogonales.',
 'La posición, el grado de distensión y el campo de visión cambian la anatomía visible.',23686749)
definir('P01','Ecografía cutánea de alta frecuencia','Revisar localmente el espesor y la interfaz entre dermis y tejido subcutáneo.',
 'La presión de la sonda y la frecuencia cambian la imagen. Una ventana local no reconstruye toda la superficie corporal.',33877462)
definir('T01','TC de tórax o RM del mediastino','Situar el timo respecto al corazón y los vasos del mediastino.',
 'La proporción de grasa cambia con la edad y puede dificultar distinguir lóbulos individuales.',37706407,'chestct')
definir('T02','Ecografía de tiroides','Ubicar ambos lóbulos y el istmo en relación con la tráquea.',
 'El aire y el hueso pueden ocultar porciones profundas. La forma no determina la función hormonal.','us-thyroid')

def codigo(p):
    j=p['id']
    if j<14 or j in [465,474,1906,1911,1912,1915,1920,1921] or 2182<=j<=2188:return 'O01'
    if j in [40,41]:return 'M03'
    if j<130:return 'M02'
    if j in [134,135,136,141,148,149,162,163] or 379<=j<=390:return 'M05'
    if j in [137,138,142,143,144,145,154,155]:return 'M07'
    if 328<=j<=373 or 391<=j<=392 or j in [401,402,2197,2204,2205]:
        if j in [328,329,332,333,335,349,351,352,353,355,369,391,392,401,402,2197,2204,2205]:return 'D08'
        return 'M06'
    if 374<=j<=378:return 'C01'
    if 393<=j<=430 or j in [2126,2133,2134,2135,2198] or 2206<=j<=2223:return 'R03'
    if j==431:return 'M08'
    if j<432 or j in [1922,2189,2190,2195,2196,2226,2227]:return 'M01'
    if 432<=j<=459:return 'H05'
    if j in [460,463,464,466,468,472,473,475,477,1905,1913,1914]:return 'O02'
    if j in [461,462,467,469,470,471,476,478]:return 'O03'
    if j in [479,529]:return 'R03'
    if j in [489,492,504,505,719] or 482<=j<=503:return 'H02'
    if 530<=j<=552:return 'H03'
    if j in COSTALES:return 'H06'
    if j in [481,506,617] or 'costilla' in norma(p['nombre']):return 'H07'
    if j<=721:
        if p['centro'][2]>640:return 'H04'
        return 'H01'
    if j in [776,777,1293,1321,2230,2231,2236,2237]:return 'V03'
    if 722<=j<=872:return 'V02'
    if 915<=j<=973 or 976<=j<=1077 or 1932<=j<=1935:
        if any(w in norma(p['origen']) for w in ['cervical','thyroid','thoracic','costocervical','thyrocervical','thoracodorsal','thoraco-acromial']):return 'V01'
        return 'V04'
    if 1081<=j<=1139:return 'V05'
    if 1140<=j<=1236 or j==2140:return 'V06'
    if 873<=j<=1355:return 'V01'
    if j in HEPATICOS or j==2138:return 'D05'
    if 1356<=j<=1361 or 1492<=j<=1497 or 1641<=j<=1666 or j==1744:return 'V11'
    if 1373<=j<=1430:return 'V14'
    if 1432<=j<=1491:return 'V09'
    if 1498<=j<=1541 or j==2124:return 'V08'
    if 1549<=j<=1640:return 'V07'
    if j in [1692,1693,1722,1723,2232,2235,2238,2241]:return 'V12'
    if 1362<=j<=1371 or j in [1669,1672,1690,1721,1745]:return 'V13'
    if 1356<=j<=1758:return 'V10'
    if j in [1770,1788]:return 'O04'
    if j in [1768,1786,1833,1834,1879,1880,1925,1927]:return 'N03'
    if 1759<=j<=1794 or j in [2233,2234,2239,2240]:return 'N02'
    if j in [1856,1857]:return 'N04'
    if j==1802:return 'N05'
    if 1795<=j<=1902 or 1923<=j<=1928:return 'N01'
    if j in [1903,1904,2125,2127,2128,2137]:return 'D07'
    if 1907<=j<=1910 or 1916<=j<=1919:return 'O05'
    if j in [1929,1931,2123,2139] or 2141<=j<=2156:return 'D03'
    if j in [1930,2122,2157,2158]:return 'D02'
    if j in [1937,1947]:return 'C03'
    if 1936<=j<=1953:return 'C02' if 'válvula' in p['nombre'].lower() else 'C01'
    if 1954<=j<=2054:return 'R02'
    if j==2056:return 'D06'
    if 2055<=j<=2065 or j in [2179,2180,2181]:return 'D01'
    if 2066<=j<=2121:return 'D04'
    if 2129<=j<=2132:return 'D08'
    if j==2136:return 'O06'
    if j in [2159,2160,2161,2175]:return 'U05'
    if j in [2162,2164,2166,2167,2170]:return 'U03'
    if j in [2163,2165,2168,2169]:return 'U04'
    if 2171<=j<=2174:return 'U01'
    if j==2176:return 'U02'
    if j in [2177,2178]:return 'T01'
    if 2191<=j<=2194 or j in [2224,2225,2228,2229]:return 'M04'
    if 2199<=j<=2203:return 'R04'
    if 2242<=j<=2246:return 'R01'
    if j==2247:return 'P01'
    raise ValueError(f'Sin método para {j} {p["nombre"]}')

