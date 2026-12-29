from relato_atlas import *
ref.update(dict(
nefrona=['NCBI Bookshelf · Histología de la nefrona','https://www.ncbi.nlm.nih.gov/books/NBK554411/'],
fisiol=['NCBI Bookshelf · Fisiología renal','https://www.ncbi.nlm.nih.gov/books/NBK538339/'],
glom=['NIDDK · Enfermedad glomerular','https://www.niddk.nih.gov/health-information/kidney-disease/glomerular-disease'],
ph=['Equilibrio ácido-base y electrolitos en enfermedad renal','https://pmc.ncbi.nlm.nih.gov/articles/PMC5757582/'],
am=['Amonio urinario y acidosis en enfermedad renal','https://pmc.ncbi.nlm.nih.gov/articles/PMC5533248/'],
pod=['Cunanan, Zhang, Peired y Barua · Podocitos, 2025','https://doi.org/10.3389/fcell.2025.1564847'],
img=['Cunanan y cols. · Figura 1, CC BY 4.0','https://commons.wikimedia.org/wiki/File:Podocyte_morphology.jpg'],
))
toma('r_filtro','El circuito renal','La entrada de sangre y dos vías de salida','ren tfg ct',"""
El oxígeno que acabamos de seguir también llega a los riñones. Los dos se encuentran hacia la espalda, a cada lado de la columna, detrás de la cavidad peritoneal.
En este estudio, el riñón derecho aparece a tu izquierda. Fijate en la hendidura por donde se relaciona con sus vasos y con la vía urinaria. Es el hilio renal.
La arteria renal trae sangre desde la aorta. Por la vena renal vuelve sangre a la vena cava inferior. El uréter lleva la orina hacia la vejiga.
Los riñones reciben una parte importante del gasto cardíaco. Ese caudal sanguíneo incluye las células y el plasma. Solo una parte del plasma pasa a formar el filtrado inicial.
A lo largo del túbulo, la mayor parte del agua filtrada vuelve a la circulación. Otras sustancias se recuperan, algunas se secretan y una fracción termina en la orina.
Así que limpiar la sangre incluye una selección. Vamos a acercarnos hasta una de las unidades que toma parte en esa selección, la nefrona.
""",tipo='anatomía y modelo')
toma('r_nefrona','Corteza y médula','Dos redes recorren la misma unidad funcional','ren nefrona fisiol',"""
Este corte esquemático deja ver una franja periférica, la corteza. Hacia el centro se encuentran las pirámides de la médula renal.
En la corteza, una arteriola lleva sangre hacia un ovillo de capilares llamado glomérulo. La cápsula de Bowman lo rodea y recibe el líquido filtrado.
La sangre que sigue dentro de los vasos sale por una segunda arteriola. Después recorre otra red de capilares junto al túbulo.
El filtrado, en cambio, entra en el túbulo proximal, recorre el asa de Henle y continúa por el túbulo distal. Desde allí pasa al sistema colector.
Una parte del trayecto se hunde en la médula y vuelve hacia la corteza. Esa disposición permite construir una diferencia de concentración entre regiones.
La orina final llega a las papilas, los cálices y la pelvis renal. El uréter la conduce a la vejiga. Ahora dejemos visible una sola nefrona.
""")
toma('r_glomerulo','La presión que filtra','Fuerzas a ambos lados del capilar glomerular','tfg nefrona pod',"""
El glomérulo se encuentra entre una arteriola aferente, por donde entra sangre, y una eferente, por donde sale.
La presión hidrostática de los capilares empuja líquido hacia el espacio de Bowman. Se oponen la presión del líquido en la cápsula y la fuerza osmótica de las proteínas del plasma.
Como se filtra agua y se conservan muchas proteínas dentro del vaso, su concentración en el plasma va aumentando a lo largo del recorrido.
La tasa de filtración depende del balance de esas presiones, de la superficie disponible y de la permeabilidad de la barrera.
El número de la pantalla corresponde a la suma estimada de ambos riñones en nuestro modelo. El ovillo ampliado representa una sola unidad.
Si disminuye el suministro de sangre, el riñón puede compensar una parte del cambio modificando el calibre de las arteriolas. Fuera de ese margen, el filtrado puede caer.
""")
toma('r_barrera','El filtro microscópico','Endotelio, membrana basal y podocitos','nefrona pod glom',"""
Vamos a mirar un fragmento de pared capilar. Primero encontramos el endotelio, con fenestraciones y una cubierta de moléculas en su superficie.
Después viene la membrana basal glomerular, formada por una red de proteínas. En el otro lado se apoyan prolongaciones de células llamadas podocitos.
Las prolongaciones pequeñas se intercalan. Entre ellas queda una hendidura con un diafragma molecular que participa en la selectividad del filtro.
El agua y solutos pequeños, como sodio, glucosa y urea, pasan al espacio urinario. Las células sanguíneas quedan dentro del vaso y el paso de albúmina está muy restringido.
Por eso, encontrar cantidades elevadas y persistentes de albúmina en la orina puede señalar un problema en la barrera o en el manejo tubular de las proteínas.
La glucosa también se filtra. Para entender por qué suele aparecer muy poca en la orina final hay que seguirla por el túbulo.
""")
toma('r_proximal','La recuperación de glucosa','El sodio impulsa transporte y el oxígeno permite sostenerlo','fisiol nefrona rO2',"""
En el túbulo proximal se recupera la mayor parte del sodio y del agua filtrados. También se recupera casi toda la glucosa cuando la carga está dentro de la capacidad de transporte.
Esta célula tiene dos caras distintas. Una mira al líquido del túbulo. La otra se apoya hacia el espacio intersticial y los capilares.
En la cara que mira a la sangre, la bomba de sodio y potasio consume una molécula de a te pe para sacar tres iones de sodio e introducir dos de potasio.
Al mantener bajo el sodio dentro de la célula, la bomba crea una diferencia de concentración y de carga eléctrica.
En la cara opuesta, un cotransportador aprovecha esa diferencia. Deja entrar sodio junto con glucosa desde la luz del túbulo.
La glucosa sale al intersticio por otro transportador y vuelve a la sangre. El agua sigue gradientes osmóticos creados por el movimiento de solutos.
El uso de energía se concentra en la bomba. Las mitocondrias necesitan oxígeno para reponer esa energía de manera sostenida. Ahí se conecta este proceso con el pulmón y el corazón.
""")
toma('r_asa','Concentrar la orina','El asa de Henle y la respuesta a la vasopresina','fisiol ren nefrona',"""
En el centro de la imagen hay una curva en forma de horquilla. Es el asa de Henle. El líquido baja por un lado y regresa por el otro.
La rama descendente delgada permite que salga agua hacia una médula cada vez más concentrada. El líquido que queda dentro se concentra.
En la rama ascendente gruesa se recuperan sodio, potasio y cloruro. Esa pared deja pasar muy poca agua. El líquido que sube se diluye.
El flujo en sentidos opuestos ayuda a multiplicar pequeños gradientes locales. Los vasos rectos limitan la pérdida de ese gradiente y la urea también contribuye a la concentración medular.
Más adelante, la vasopresina puede aumentar el número de canales de agua en la cara interna del conducto colector.
Cuando hay más canales disponibles, se recupera más agua y se produce un volumen menor de orina más concentrada, siempre que se conserve el gradiente de la médula.
""")
toma('r_acido','Cómo se regula la acidez','Bicarbonato, protones y amonio conectan riñón y pulmón','fisiol ph am',"""
El metabolismo produce dióxido de carbono y otros compuestos que contribuyen a la carga ácida. Los pulmones y los riñones participan en el control de la acidez a ritmos distintos.
En el túbulo proximal, un protón secretado al líquido se combina con bicarbonato filtrado. Con ayuda de la anhidrasa carbónica, la reacción forma dióxido de carbono y agua.
El dióxido de carbono entra en la célula. Dentro, la reacción inversa vuelve a producir bicarbonato y un protón. El bicarbonato puede regresar a la sangre.
El protón puede volver a secretarse. Este circuito recupera bicarbonato filtrado. Para añadir bicarbonato nuevo al organismo también hace falta eliminar ácido de forma neta.
Parte de ese ácido se excreta unido a tampones como el fosfato. Otra vía importante es la excreción de amonio, relacionada con el metabolismo de la glutamina.
Los pulmones modifican con rapidez la cantidad de dióxido de carbono. Los ajustes renales completos tardan más tiempo. Las cifras aquí comparan escenarios y no predicen la evolución de una persona.
""")
toma('r_balance','Contar lo que sale','Filtración, reabsorción, secreción y excreción','fisiol tfg ren',"""
Hagamos la cuenta con una sustancia concreta. La cantidad que se excreta es lo filtrado, menos lo reabsorbido, más lo secretado al túbulo.
En el modelo de referencia se filtran ciento veinte mililitros de plasma por minuto en ambos riñones. Eso equivale a casi ciento setenta y tres litros de filtrado en un día.
Esa cifra no representa el volumen de orina. El agua vuelve a circular y puede filtrarse muchas veces. La mayor parte se recupera antes de llegar a la pelvis renal.
Con una concentración de sodio de ciento cuarenta milimoles por litro y ese filtrado, entran al túbulo dieciséis coma ocho milimoles de sodio por minuto.
Una diferencia pequeña en la fracción que vuelve a la sangre cambia mucho la cantidad que queda para excretar. Mirá las dos columnas y el residuo que las separa.
El volumen de orina y la cantidad de sal excretada varían con la ingesta, la regulación hormonal y el estado del organismo. Aquí son magnitudes de un balance simplificado.
""")
toma('r_proteina','Pérdida de proteínas','Cómo una lesión del filtro puede favorecer el edema','glom pod ren',"""
Volvemos al glomérulo. En este ejemplo las prolongaciones de los podocitos pierden parte de su organización y cambia la selectividad de la barrera.
Ahora se resalta la albúmina que logra pasar al filtrado. El túbulo puede recuperar una parte, pero si la carga supera su capacidad aumenta la pérdida por la orina.
Cuando las pérdidas son importantes, puede bajar la concentración de albúmina en la sangre. Cambia la presión oncótica que ayuda a retener agua dentro de la circulación.
La retención renal de sodio también puede contribuir. Al acumularse líquido en los tejidos aparece edema, por ejemplo en los párpados o las piernas.
La medición de albúmina en orina y la estimación del filtrado responden a preguntas distintas. Puede existir pérdida de proteínas incluso con filtración relativamente conservada.
""",'patologias','lesión ilustrativa',caso='glomerulo')
toma('r_perfusion','Cuando llega menos sangre','Bajo gasto cardíaco y filtración renal','tfg rO2 ren',"""
Imaginá que la bomba cardíaca pierde capacidad para impulsar sangre. Disminuyen el gasto y, en este ejemplo, la presión que llega al riñón.
La autorregulación permite conservar el flujo dentro de cierto intervalo. Si la caída es más intensa, la presión efectiva de filtración disminuye.
También llega menos oxígeno a las células tubulares. El efecto final depende de cuánto transporte activo tengan que sostener y de dónde cambie la perfusión.
El riñón puede retener sodio y agua mediante respuestas nerviosas y hormonales. Eso ayuda a sostener la circulación en algunas situaciones, pero puede agravar una congestión.
El gráfico permite seguir el efecto de la bomba sobre el filtrado y el aporte de oxígeno. No incluye toda la regulación hormonal ni la duración de una lesión.
""",'patologias','escenario hemodinámico',caso='bomba')
toma('r_anemia','Riñón, médula y sangre','Eritropoyetina, anemia y transporte de oxígeno','erit ph am',"""
Los riñones también envían mensajes. Células del intersticio renal producen eritropoyetina, una hormona que estimula la producción de glóbulos rojos en la médula ósea.
La enfermedad renal crónica puede reducir esa señal. La falta de hierro y la inflamación también pueden contribuir a la anemia.
Si disminuye la hemoglobina, baja la cantidad de oxígeno que un volumen de sangre puede transportar, aun cuando el porcentaje de sitios ocupados sea alto.
Compará la saturación y el contenido arterial. Son magnitudes diferentes. Una entrega menor puede limitar el esfuerzo muscular y aumentar las exigencias para el corazón.
La eliminación renal de ácido también puede alterarse. La reducción del bicarbonato puede acompañarse de una respuesta ventilatoria que disminuye el dióxido de carbono.
En la simulación reunimos esos cambios para permitir la comparación. La producción de células sanguíneas tarda días y la enfermedad renal crónica evoluciona durante períodos mucho más largos.
""",'patologias','comparación funcional',caso='renal')
toma('r_tc','Comprobar un riñón','Del vóxel de la tomografía a una superficie en mililitros','ct paper ren',"""
Este es el riñón izquierdo de la misma serie que usamos para los pulmones. La superficie conserva su posición a partir de las coordenadas de la tomografía.
En esta cuadrícula cada vóxel ocupa tres coma trescientos setenta y cinco milímetros cúbicos. La máscara del riñón izquierdo contiene cuarenta y dos mil trescientos setenta vóxeles.
Al multiplicar esas cantidades y convertir a mililitros obtenemos aproximadamente ciento cuarenta y tres mililitros. Es el volumen segmentado de este ejemplo concreto.
La vista de cortes permite recorrer los planos axial, coronal y sagital. Al ocultar la máscara podés comparar directamente el contorno con la intensidad original de la imagen.
El volumen geométrico no mide cuánta sangre está filtrando el órgano. Para valorar la función hace falta otra clase de observación.
""",'analisis','tomografía real')
toma('r_bold','Oxígeno y resonancia','Una señal indirecta de la oxigenación renal','bold bold2 rO2',"""
En una resonancia sensible a la oxigenación de la sangre, parte del contraste depende de las propiedades magnéticas de la hemoglobina sin oxígeno.
En un estudio clásico se comparó la señal de la corteza y la médula renal antes y después de una intervención que reduce el transporte de sal en el asa de Henle.
Cuando disminuye el transporte activo, puede disminuir también el consumo local de oxígeno. Se observaron cambios en la señal medular compatibles con una mejor oxigenación.
La medida llamada erre dos estrella se relaciona con la pérdida de señal. Puede cambiar también con el volumen de sangre, el hematocrito y otras propiedades del tejido.
El mapa de colores que ves es una ilustración de esa relación. La señal de resonancia por sí sola no equivale a una lectura directa de la presión de oxígeno dentro de cada célula.
""",'analisis','modelo de contraste')
toma('r_micropuncion','Una gota decisiva','Qué compararon Wearn y Richards en 1924','rh tfg',"""
Durante mucho tiempo se discutió si el riñón secretaba desde el principio la orina definitiva o si producía primero un filtrado que después se modificaba.
En mil novecientos veinticuatro, Wearn y Richards publicaron observaciones de líquido obtenido del espacio de Bowman en la rana. Lo compararon con plasma y orina final.
En el líquido inicial encontraron sustancias pequeñas como la glucosa, mientras que las proteínas grandes se encontraban muy restringidas.
La orina final tenía otra composición. Esa diferencia apoyaba que el líquido inicial sufría un cambio selectivo durante el recorrido tubular.
La clave fue comparar muestras de dos lugares distintos. Solo observar la orina terminada no permitía saber en qué punto se había recuperado la glucosa.
""",'historia','recreación de 1924')
toma('r_inulina','Medir sin mirar dentro','El principio del aclaramiento de inulina','smith rh tfg',"""
En los años treinta, James Shannon y Homer Smith estudiaron el manejo renal de la inulina en seres humanos. Su utilidad está en seguir una sustancia con propiedades conocidas.
La inulina se filtra y, en las condiciones usadas para medir el filtrado, prácticamente no se reabsorbe ni se secreta en los túbulos.
Por eso, la cantidad que aparece por minuto en la orina permite estimar la que entró por minuto en el filtrado.
Multiplicá la concentración urinaria por el flujo de orina y dividí el producto entre la concentración de la misma sustancia en plasma.
El resultado tiene unidades de volumen por tiempo. Es el volumen virtual de plasma que quedaría libre de esa sustancia en un minuto.
En la clínica se suelen usar otros marcadores, como la creatinina, para estimar el filtrado. Las ecuaciones y los marcadores tienen limitaciones que dependen del contexto.
""",'historia','experimento de aclaramiento')
if (d.parents[1]/'Content/Datos/Astra/placas/podocito.jpg').exists():
    toma('r_podocitos','El podocito al microscopio','Una micrografía electrónica y un dibujo interpretativo','pod img',"""
En la figura vemos dos representaciones del filtro. El dibujo permite seguir las prolongaciones de los podocitos alrededor de las asas capilares.
En la micrografía electrónica de transmisión se distinguen los perfiles de esas prolongaciones en un corte extremadamente delgado.
La imagen permite estudiar la forma y la separación de los elementos. La dirección del flujo y la cantidad de líquido que atraviesa la barrera requieren mediciones adicionales.
Al volver al modelo tridimensional, podés relacionar la pared del capilar con la superficie que mira al espacio de Bowman.
""",'analisis','figura publicada',imagen='podocito',credito='Cunanan, Zhang, Peired y Barua · Fig. 1 · 2025 · CC BY 4.0')
guarda('renal')

