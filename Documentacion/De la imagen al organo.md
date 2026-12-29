# Anatomy Astra · De la imagen al órgano que funciona

**Cuaderno de reconstrucción, fisiología y evidencia experimental**  
Pulmón, circulación, músculo y respiración celular

Una radiografía frontal puede mostrar la silueta del corazón. Para saber cuánto bombea, hay que observar cómo cambia el volumen de sus cavidades durante el latido o medir el flujo de salida. Y para explicar qué hace el músculo con el oxígeno que le llega, necesitamos seguir reacciones químicas. **Cada pregunta requiere una medición distinta.**

En este cuaderno, *medido* indica que existe una señal instrumental. *Reconstruido* identifica una geometría calculada a partir de imágenes o coordenadas experimentales. *Simulado* señala un resultado calculado por el programa. Una *recreación* explica el mecanismo o el experimento original. Pueden coexistir en un mismo plano. Por ejemplo, la forma del ventrículo puede proceder de una tomografía y su contracción de un modelo matemático.

## 1. Qué se puede comprobar en Anatomy Astra

| Elemento | Procedencia y transformación | Qué permite comprobar |
|---|---|---|
| Tronco y estructuras asociadas | [TotalSegmentator 2.0.1](https://zenodo.org/records/10047292), caso `s0667`. A partir de la tomografía computarizada y de las máscaras publicadas se generaron 109 superficies. | Posición relativa, forma y volumen cubierto por cada etiqueta. Algunas estructuras alcanzan el borde de la adquisición. |
| Encéfalo | Mismo conjunto, caso `s0187`. Se reconstruyó por separado y se limitó el campo visible a la zona de interés. | Morfología externa segmentada en un segundo estudio. La posición de este encéfalo respecto del tronco no procede de una exploración conjunta. |
| Corazón de cuatro cámaras | [Rodero y colaboradores, 2021](https://zenodo.org/records/4593739). Se seleccionaron 13 superficies de la forma media de un modelo estadístico y se redujo su complejidad para Unreal. | Relaciones entre paredes, cavidades y grandes vasos. Los planos valvulares representan zonas de paso y no resuelven las valvas individuales. |
| Electricidad cardíaca | [Wagner y colaboradores, PTB-XL 1.0.3](https://physionet.org/content/ptb-xl/1.0.3/). Derivación II del registro `00001_lr`, a 100 muestras por segundo. | Una señal de electrocardiograma registrada. La propagación coloreada por el corazón es una interpretación didáctica. El registro y la malla proceden de fuentes distintas. |
| Alvéolos | [Micrografía pulmonar de Yale Rosen](https://commons.wikimedia.org/wiki/File%3ANormal_lung_Alveoli_%283678762542%29.jpg) y [mediciones confocales en seres humanos](https://pubmed.ncbi.nlm.nih.gov/19213792/). | Tejido real en una imagen y una referencia de tamaño para la recreación del intercambio gaseoso. |
| Parénquima pulmonar | Microtomografía de la muestra humana de control CTR2, [Salditt, Frohn y colaboradores](https://zenodo.org/records/3892637). | Comparar un corte real de tejido fijado, su máscara experimental y la malla del mismo recorte. |
| Pleura | [Gillman y Kirkpatrick, suplemento 1](https://doi.org/10.1186/1757-7241-20-18). Se extrajo el campo de la ecografía con 166 cuadros, sin datos de consola. | Examinar el deslizamiento en una región. El derrame que se puede activar a la derecha es una ilustración. |
| Latido en ecografía | [Yuan y colaboradores, 2014](https://doi.org/10.1186/1476-7120-12-7), segundo suplemento. | Seguir el tabique y la pared posterior en el mismo latido, y comparar el cambio de las medidas. |
| Resonancia cerebral | [OpenNeuro ds007045 v3.0.0](https://doi.org/10.18112/openneuro.ds007045.v3.0.0), dos volúmenes y una segmentación revisada de la misma exploración. | Contrastar T1 con contraste y FLAIR, revisar el límite y sumar los vóxeles etiquetados. |
| ATP sintasa humana | [Protein Data Bank 8H9S](https://www.rcsb.org/structure/8H9S). Se reconstruyó la superficie de las cadenas proteicas a partir de coordenadas atómicas. | Un estado estructural de la proteína. La animación de protones y de rotación funcional se presenta en otro modelo. |

Los dos estudios de TC aportan **110 estructuras reconstruidas**, entre las que se cuentan lóbulos, huesos y vasos por separado. Trece máscaras llegan al límite del campo y quedan marcadas como potencialmente incompletas. El inventario anatómico independiente aporta 2.248 fichas. Al compararlas por nombre y lateralidad, 73 coinciden de forma nominal con una máscara sin recorte detectado y otras 9 con una máscara que toca un límite. Otras 108 son una parte o un conjunto, 174 solo tienen una referencia regional y 1.884 carecen de una máscara propia en estos dos casos. Las mallas del atlas y los dos estudios de TC tienen distintos orígenes y no comparten el mismo sistema de coordenadas. La cifra describe el material reconstruido y revisado geométricamente. La validación clínica de cada órgano requeriría referencias independientes y revisión experta.

En Unreal, abrí **Cortes TC** y cambiá entre axial, coronal y sagital. El plano coloreado se desplaza sobre la superficie mientras se recorre el volumen. En **Piezas**, probá con «riñón izquierdo», activá su conexión de irrigación y usá **Ver TC**. El enlace lleva a la misma región anatómica y lado. Los casos de TC citados no contienen una resonancia ni una ecografía simultáneas. Las publicaciones externas tampoco pertenecen a una sola persona.

## 2. Elegir la técnica según la pregunta

### ¿Por qué una radiografía aislada deja ambigua la profundidad?

El detector registra cuánto se atenúa el haz de rayos X a lo largo de cada trayectoria. Distintas distribuciones de tejido pueden producir una sombra parecida. Si en la proyección frontal una costilla se superpone al pulmón, el píxel contiene la contribución de ambos. La [explicación del NIBIB sobre rayos X](https://www.nibib.nih.gov/sites/default/files/Xray%20Fact%20Sheet%20508a.pdf) describe cómo se forma este contraste.

Compará las radiografías [posteroanterior](https://commons.wikimedia.org/wiki/File%3ANormal_posteroanterior_%28PA%29_chest_radiograph_%28X-ray%29.jpg) y [lateral](https://commons.wikimedia.org/wiki/File%3ANormal_lateral_chest_radiograph_%28X-ray%29.jpg) de Mikael Häggström. En una proyección interesa la extensión de izquierda a derecha. La otra separa mejor las regiones anterior y posterior. Para calcular coordenadas tridimensionales hay que conocer la posición de la fuente y del detector y poder relacionar los mismos puntos o contornos entre vistas.

En [un estudio de reconstrucción biplanar del fémur](https://pubmed.ncbi.nlm.nih.gov/15792937/) se compararon 25 piezas óseas con su geometría de TC. Con ese montaje y ese algoritmo se obtuvo un error medio de **0,7 mm**. El dato se refiere al fémur proximal estudiado. Los límites del corazón, un bronquio fino o una lesión superpuesta a otras estructuras plantean problemas diferentes. Si se completa una región oculta mediante una forma promedio, conviene señalar dónde termina el contorno observado y dónde empieza la estimación.

### ¿Cómo recupera la TC el interior del tórax?

La TC combina proyecciones tomadas desde muchas direcciones para estimar la atenuación en pequeños elementos de volumen, llamados *vóxeles*. La idea se puede seguir en la [descripción original de Hounsfield, de 1973](https://pubmed.ncbi.nlm.nih.gov/4757352/). En la escala habitual, el agua se sitúa alrededor de 0 unidades Hounsfield y el aire alrededor de −1.000. Cambiar la ventana de visualización ayuda a inspeccionar pulmón, hueso o partes blandas sobre los mismos datos. [Fundamento de la escala de unidades Hounsfield](https://www.ncbi.nlm.nih.gov/books/NBK547721/).

Separar pulmón aireado de la pared del tórax suele ser más sencillo que delimitar dos tejidos blandos vecinos. En una reconstrucción vascular también importa la fase del contraste. Si dos vasos se tocan en la imagen, un pequeño error de segmentación puede crear una conexión inexistente o cerrar una rama que debería mantenerse abierta.

La publicación de [Wasserthal y colaboradores](https://pubmed.ncbi.nlm.nih.gov/37795137/) evaluó la primera versión de TotalSegmentator con 104 estructuras. La [versión 2.0.1 de los datos](https://zenodo.org/records/10047292) contiene 117 clases en 1.228 exploraciones. El indicador de rendimiento del artículo original pertenece a su conjunto de evaluación. No califica automáticamente cada estructura utilizada en Astra.

### ¿Cómo se reconstruye un latido con resonancia?

La resonancia magnética registra señales de núcleos atómicos en un campo magnético. La secuencia elegida modifica el contraste entre tejidos. En la resonancia cardíaca *cine*, los cortes se relacionan con distintas fases del ciclo cardíaco. El [NIBIB explica el fundamento de la resonancia](https://www.nibib.nih.gov/sites/default/files/2022-05/Fact-Sheet-Magnetic-Resonance-Imaging-MRI.pdf). El [proyecto ACDC](https://pubmed.ncbi.nlm.nih.gov/29994302/) reunió 150 estudios con referencias de especialistas para comparar la segmentación de ambos ventrículos y del miocardio.

Un ejemplo permite distinguir forma y movimiento. Si el ventrículo izquierdo contiene 120 ml al final del llenado y conserva 50 ml tras la contracción, el volumen expulsado por diferencia es 70 ml. La fracción de eyección es 70 ÷ 120, aproximadamente **58,3 %**. A 72 latidos por minuto, el producto es **5,04 L/min**. Son cifras ilustrativas. En presencia de regurgitación, parte del volumen expulsado puede retroceder a otra cavidad y el flujo hacia la aorta será menor.

Para comprobar qué cantidad avanza realmente por el vaso, la resonancia con codificación de velocidad permite estimar la velocidad de la sangre en varias direcciones y fases del ciclo. Al integrar la componente perpendicular al corte sobre el área vascular se obtiene caudal. La integral temporal da volumen por latido. Un [estudio de validación de resonancia de flujo 4D](https://pubmed.ncbi.nlm.nih.gov/20815066/) comparó esta medición en varios vasos con la técnica bidimensional.

### ¿Cómo se obtiene volumen y dirección con ultrasonido?

La ecografía localiza interfaces mediante los ecos de pulsos acústicos. Una sonda volumétrica puede formar un volumen directamente. Con una sonda bidimensional que se desplaza a mano hay que saber dónde estaba cada plano y con qué orientación. Un [estudio de calibración de ecografía tridimensional](https://pubmed.ncbi.nlm.nih.gov/15313332/) muestra cómo se relaciona la imagen con un sensor de posición mediante un objeto de geometría conocida.

El Doppler estima la componente de la velocidad en la dirección del haz. Un flujo rápido casi perpendicular al haz puede producir una señal pequeña. También afectan la calidad de la ventana acústica y el movimiento de la estructura. [Principios instrumentales del Doppler](https://pmc.ncbi.nlm.nih.gov/articles/PMC5024856/).

Una comparación especialmente instructiva incluyó [92 pacientes de cuatro centros](https://pubmed.ncbi.nlm.nih.gov/19356461/). Los volúmenes ventriculares obtenidos por ecografía 3D se correlacionaron bien con los de resonancia. Aun así, fueron un 26 % menores al final del llenado y un 29 % menores al final de la contracción en ese estudio. El sesgo de ese estudio depende de las condiciones de adquisición y de análisis.

### Qué conviene medir en otros órganos

| Órgano | Qué se reconstruye | Qué conviene contrastar |
|---|---|---|
| Riñón | Volumen y superficie mediante ecografía 3D o RM. | Comparar el volumen del mismo órgano entre técnicas. La función de filtración necesita otra medición. [Comparación en seres humanos](https://pubmed.ncbi.nlm.nih.gov/7754576/). |
| Hígado | Superficie y ramificaciones de vasos portales y hepáticos en TC. | Revisar la continuidad de las ramas y los territorios que irrigan o drenan. [Análisis vascular hepático](https://pubmed.ncbi.nlm.nih.gov/12575871/). |
| Encéfalo | Interfaz entre sustancias gris y blanca en RM. | Verificar si los surcos permanecen separados en una reconstrucción cortical. [Dale, Fischl y Sereno](https://pubmed.ncbi.nlm.nih.gov/9931268/). |
| Músculo | Longitud y volumen de un vientre muscular mediante ecografía 3D registrada. | Mantener comparable el ángulo articular y contrastar con RM. [Estudio del gastrocnemio medial](https://pubmed.ncbi.nlm.nih.gov/19375081/). |

## 3. Del archivo médico a una malla verificable

1. **Separar los estudios.** Conservar un identificador seudonimizado, la modalidad, la fecha o fase relativa, la versión de los datos y su licencia. Un pulmón en inspiración y el mismo pulmón al espirar pueden ocupar volúmenes muy distintos.
2. **Recuperar la posición física.** El [estándar DICOM](https://dicom.nema.org/medical/dicom/2026c/output/chtml/part03/sect_C.7.6.2.html) define posición, orientación y espaciado de los píxeles. Para ordenar cortes oblicuos se proyecta su posición sobre la normal al plano. El nombre del archivo es insuficiente. En NIfTI, la [transformación afín](https://nipy.org/nibabel/coordinate_systems.html) vincula los índices del volumen y las coordenadas físicas. Hay que verificar derecha e izquierda con referencias anatómicas.
3. **Segmentar.** Cada máscara identifica qué vóxeles pertenecen a una estructura. Para los ejemplos de TC se usaron las máscaras distribuidas con el conjunto de datos. Una revisión completa compara la superposición sobre los cortes axial, coronal y sagital, especialmente en el borde del estudio, el hilio pulmonar y las bifurcaciones.
4. **Extraer la superficie.** Una máscara binaria tiene valores cero y uno. El programa aproxima su frontera a mitad de camino entre esos valores y une los puntos mediante triángulos. El método se conoce como [Marching Cubes, de Lorensen y Cline](https://www.graphics.stanford.edu/courses/cs348a-20-winter/Papers/Marching_Cubes.pdf). [Lewiner y colaboradores](https://thomas.lewiner.org/pub/marching_cubes_jgt.html) describen cómo resolver configuraciones ambiguas.
5. **Preparar la visualización.** Se suaviza el escalonado y se reduce la cantidad de triángulos para dibujar la superficie en tiempo real. El [método de Taubin](https://graphics.stanford.edu/courses/cs468-01-fall/Papers/taubin-smoothing.pdf) aborda la contracción que puede provocar el alisado. Un vaso pequeño puede desaparecer aunque el volumen de todo el órgano apenas cambie.
6. **Comparar antes y después.** Se revisan la escala, la lateralidad, la continuidad de ramas, los huecos, las caras invertidas y la diferencia entre la geometría inicial y la simplificada. Cada pieza conserva la referencia a su caso, su máscara y su escala.

### Ejemplo reproducible con el riñón izquierdo

En el caso `s0667`, el riñón izquierdo ocupa 42.370 vóxeles. El conjunto de datos se distribuye en una cuadrícula con lados de 1,5 mm para este caso. Cada vóxel representa 1,5 × 1,5 × 1,5 = 3,375 mm³. Por lo tanto, el volumen de la máscara equivale a 42.370 × 3,375 ÷ 1.000 = **142,999 ml**, redondeado a tres decimales. La malla reducida ocupa **142,848 ml**. La diferencia relativa es aproximadamente **−0,105 %**.

Esa coincidencia indica que la reducción conservó bien el volumen de la máscara. Si la máscara original omitiera una zona del riñón, ambos cálculos podrían coincidir y compartir el mismo error.

| Comprobación | Qué pregunta responde | Cómo interpretar el resultado |
|---|---|---|
| Diferencia de volumen | ¿Cuánto cambió el volumen al convertir la máscara en malla? | Se calcula como 100 × (volumen de malla − volumen de máscara) ÷ volumen de máscara. Dos deformaciones opuestas pueden compensarse. |
| Distancia `d95_mm` de Astra | ¿Qué tan cerca quedan los vértices y centros de caras reducidos de los vértices del contorno inicial? | Se usa el percentil 95 de distancias al vértice original más próximo en una dirección. Para el riñón del ejemplo da 0,855 mm. Falta la dirección inversa para evaluar también omisiones. |
| Dice con referencia independiente | ¿Cuánto se superponen dos segmentaciones del mismo volumen? | Dos veces el volumen común dividido por la suma de ambos volúmenes. El valor 1 indica superposición total. Hace falta una segunda segmentación fiable. |
| Distancia de superficie en ambos sentidos | ¿Dónde aparecen las mayores discrepancias de borde? | Conviene declarar si se usa máximo, percentil 95 o tolerancia en milímetros, además del modo de muestrear la superficie. |
| Continuidad anatómica | ¿Se conservó cada bifurcación o paso relevante? | Examinar cortes y conectividad local. Un buen promedio global puede ocultar la pérdida de un conducto estrecho. |

La distinción entre medidas se desarrolla en [Taha y Hanbury](https://pubmed.ncbi.nlm.nih.gov/26263899/) y en [el trabajo sobre errores al validar imágenes médicas](https://pubmed.ncbi.nlm.nih.gov/38347140/). Para comparar dos instrumentos interesa la distribución de sus diferencias y el sesgo, además de la correlación. [Bland y Altman explican cómo evaluar la concordancia](https://pubmed.ncbi.nlm.nih.gov/2868172/).

## 4. Del alvéolo a la proteína

### Qué vio Malpighi

En 1661, Marcello Malpighi utilizó el microscopio para estudiar el pulmón de rana y describió la conexión entre ramificaciones arteriales y venosas a través de vasos pequeños. La observación permitió explicar por dónde continuaba la sangre. Qué gas cambiaba de compartimento y qué reacción ocurría en una mitocondria eran preguntas todavía abiertas. [Reconstrucción histórica de John B. West](https://pubmed.ncbi.nlm.nih.gov/23377345/).

Conviene observar tres escalas por separado.

- **En el tórax**, una TC con pasos de 1,5 mm representa la geometría de los lóbulos. Un paso de esa rejilla equivale a 1.500 micrómetros.
- **En el acino pulmonar**, la [microscopía confocal en personas vivas](https://pubmed.ncbi.nlm.nih.gov/19213792/) permitió registrar 192 acinos y medir un diámetro medio de apertura alveolar de **278 ± 53 µm**. La dispersión indicada es una desviación estándar. Se midió la entrada del alvéolo, que es distinta del diámetro de una esfera que intentara representar todo su volumen.
- **En una muestra pulmonar**, la [microtomografía de sincrotrón](https://pubmed.ncbi.nlm.nih.gov/20687188/) permitió segmentar acinos tridimensionales con vóxeles de 4 µm por lado. La preparación de una muestra y el estudio en una persona que respira tienen condiciones físicas distintas.

Un paso del volumen de TC de Astra mide unas 5,4 veces el diámetro medio de esa apertura. Ampliar la imagen 200 veces agranda los píxeles disponibles. Para explicar la pared alveolar y el capilar hace falta incorporar la evidencia microscópica y conservar una barra de escala.

### Qué representa la superficie pulmonar que podés recorrer

Abrí **Pulmón → Análisis instrumental → Un corte dentro del alvéolo**. La barra de profundidad mueve el plano y la sección de la derecha. Alterná **Segmentación** para decidir si la frontera coloreada se ajusta a la señal. Para una comparación más exigente, seguí el mismo hueco a lo largo de varios planos. Dos espacios aislados en un corte pueden comunicarse a otra altura.

El [estudio de tomografía de contraste de fase](https://elifesciences.org/articles/60408) proporciona las [mediciones originales](https://zenodo.org/records/3892637) bajo [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Astra usa el control hidratado y fijado CTR2. De un volumen de 1.824 × 1.791 × 1.102 muestras se extrajo una región de 832 × 832 × 256, a 0,65 µm por muestra. Esto abarca 540,8 × 540,8 × 166,4 µm. Los **256 planos de origen** se agrupan en **64 posiciones**. Cada imagen mostrada contiene 416 × 416 valores. El análisis de superficie usa una retícula de 208 × 208 × 64 y paso de 2,6 µm. Los controles y transformaciones se documentan en la carpeta de evidencia.

Para obtener la superficie se promediaron bloques de 4 × 4 × 4, se suavizó el volumen y se separaron regiones por intensidad. De 1.570.901 triángulos iniciales se conservaron 121.954. La consecuencia más importante se puede ver al mover el umbral de intensidad. En las mismas coordenadas el porcentaje de vóxeles conservados pasó de 35,93 % a 32,56 % y a 29,34 % con umbrales de 2,684, 2,704 y 2,724 en la escala interna. Este ensayo mide la sensibilidad de la segmentación. Las fronteras del recorte están abiertas y los porcentajes carecen de validación histológica independiente.

![Microtomografía y superficie correspondiente](Vistas/Microtomografia.png)

### Lo que puede verse al mover el pulmón

En **La línea que se mueve**, la izquierda reproduce el [suplemento de Gillman y Kirkpatrick](https://commons.wikimedia.org/wiki/File:Portable-bedside-ultrasound-the-visual-stethoscope-of-the-21st-century-1757-7241-20-18-S1.ogv) de 2012. El recorte elimina la información de la consola y convierte el campo acústico a grises. Se conservan 166 cuadros a 30.000/1.001 por segundo. Se puede recorrer el fragmento de unos 5,54 segundos en bucle, a velocidad normal o a un cuarto. [Licencia CC BY 2.0](https://creativecommons.org/licenses/by/2.0/).

Las sombras costales dejan disponible una ventana donde se observa una línea luminosa y sus ecos en movimiento. La separación entre la pleura de la pared y la del pulmón se amplifica en el esquema tridimensional. Al simular un derrame cambia esa separación. La ecografía sigue siendo la misma. Esa comparación ilustra un mecanismo sin atribuir un diagnóstico al caso publicado. [Declaración de la European Respiratory Society](https://pubmed.ncbi.nlm.nih.gov/33033148/).

![Registro pulmonar y modelo de derrame](Vistas/Ecografia%20pulmonar.png)

### Cómo se reconstruyó la ATP sintasa

[George Palade describió en 1952 la estructura fina de la mitocondria](https://pubmed.ncbi.nlm.nih.gov/12996882/). La microscopía electrónica hizo visibles las membranas y sus pliegues. Para examinar una proteína de esas membranas se requiere una escala aún menor.

En la criomicroscopía electrónica de partícula única se combinan muchas proyecciones de moléculas en diferentes orientaciones. El [EMBL-EBI explica el cálculo del volumen](https://www.ebi.ac.uk/training/online/courses/structural-biology-learning-pathway/intro-to-cryoem-spa/image-processing/) y el [ajuste de un modelo atómico al mapa](https://www.ebi.ac.uk/training/online/courses/structural-biology-learning-pathway/intro-to-cryoem-spa/model-building/). [Lai y colaboradores, 2023](https://doi.org/10.1016/j.molcel.2023.04.029) publicaron varios estados de la ATP sintasa humana. La entrada [8H9S](https://doi.org/10.2210/pdb8H9S/pdb) corresponde al estado 1 y comunica una resolución global de 2,53 Å para el mapa experimental.

Astra partió de **38.630 posiciones atómicas en 28 cadenas de proteína**. Para mostrar las formas generales, se suavizó la distribución de los átomos de cada cadena y se extrajo una superficie. Se omitieron lípidos y ligandos. Las 28 piezas suman **43.090 triángulos**. La comprobación de aristas encontró dos caras por arista en cada una de las piezas. Se adaptó la orientación a los ejes de Unreal para conservar la disposición espacial.

La cifra de 2,53 Å pertenece al mapa experimental. La superficie simplificada sirve para ubicar la cabeza, el eje, el anillo y el soporte. La cámara puede rodear esta estructura estática. El movimiento funcional de los protones y el rotor se ilustra por separado.

## 5. Cómo se dedujo el ciclo de Krebs

**La evidencia decisiva fue química y manométrica.** El microscopio ayuda a localizar las estructuras en las que tiene lugar la respiración celular. El orden de las reacciones se dedujo comparando consumo de oxígeno, aparición de productos y regeneración de intermediarios.

### Primera pista · un consumo mayor de lo esperado

En la manometría de respiración se sigue un cambio de presión. Si el tejido utiliza oxígeno y el dióxido de carbono liberado queda retenido por un absorbente, disminuye la cantidad de gas libre. La diferencia de altura entre dos columnas de líquido permite estimar el consumo de oxígeno. [Fundamento de la medición](https://college.holycross.edu/faculty/kprestwi/physiology/phys_labs/phys_resting_metabolism_lab/phys_supplement_manometry.pdf).

En 1936, Stare y Baumann observaron el efecto del fumarato sobre la respiración de músculo pectoral de paloma. En una de las comparaciones, oxidar por completo el fumarato añadido explicaba **20 µl** adicionales de oxígeno. El aumento medio medido fue de **151 µl**. La relación, 151 ÷ 20 = 7,55, indicaba que el fumarato facilitaba también la oxidación de otros materiales. Las cifras son *incrementos* respecto de la condición de comparación. [Tabla 1 de la conferencia Nobel de Krebs](https://www.nobelprize.org/uploads/2018/06/krebs-lecture.pdf#page=3).

### Segunda pista · algo vuelve al punto de partida

En 1937, Hans Krebs y William Johnson reunieron varias observaciones. El citrato podía convertirse en alfa cetoglutarato. Al interrumpir la transformación del succinato se acumulaba ese compuesto. También era posible formar citrato a partir de preparaciones con oxaloacetato. La secuencia que conduce del succinato al fumarato, al malato y de nuevo al oxaloacetato permitía cerrar el recorrido. La regeneración explicaba por qué una cantidad pequeña de un intermediario podía actuar repetidamente. [Artículo de Krebs y Johnson, reeditado en 1980](https://doi.org/10.1016/0014-5793(80)80564-3) y [comparación de los esquemas originales y posteriores](https://www.nobelprize.org/uploads/2018/06/krebs-lecture.pdf#page=4).

El descubrimiento de la función del acetil-CoA completó después el detalle de la entrada de dos carbonos. Conviene conservar esa diferencia entre el esquema histórico y la representación bioquímica actual.

### Dónde entra el oxígeno que inspiramos

| Transformación | Qué cambia |
|---|---|
| Glucólisis | Una glucosa de seis carbonos produce dos piruvatos de tres carbonos en el citosol. Se obtienen dos ATP netos y dos NADH. |
| Transformación del piruvato | Por piruvato se forma un acetil-CoA, se libera un CO₂ y se obtiene un NADH. |
| Una vuelta del ciclo | El grupo acetilo aporta dos carbonos a cuatro del oxaloacetato. Se regenera oxaloacetato y se obtienen dos CO₂, tres NADH, un par de electrones para la coenzima Q mediante el complejo II y un ATP o GTP, según la enzima. |
| Cadena respiratoria | Los electrones terminan en el complejo IV. Una molécula de O₂ recibe cuatro electrones y cuatro protones para formar dos moléculas de agua. Los complejos I, III y IV impulsan el traslado de protones a través de la membrana. |
| ATP sintasa | El retorno de los protones favorece el giro de un anillo y un eje. La cabeza cambia de conformación y permite formar ATP a partir de ADP y fosfato. |
| Contracción y recuperación | El ATP permite a la miosina soltarse de la actina y prepararse para otro ciclo. También alimenta las bombas que retiran calcio del citosol durante la relajación. |

Dos detalles evitan confusiones frecuentes. En la primera vuelta, los carbonos recién incorporados por el acetilo permanecen en los intermediarios. Los dos que salen entonces proceden del oxaloacetato previo. Además, el oxígeno molecular se consume al final de la cadena respiratoria. Cuando escasea, cuesta regenerar los aceptores de electrones y se limita la continuidad del ciclo. [Trazado de carbonos del MIT](https://ocw.mit.edu/courses/7-05-general-biochemistry-spring-2020/cd03756f9711294ddd0ab26ebd19a43f_3fSY92mJwQY.pdf#page=9), [bioquímica del ciclo](https://www.ncbi.nlm.nih.gov/books/NBK541072/), [variantes enzimáticas que forman ATP o GTP](https://pubmed.ncbi.nlm.nih.gov/15234968/), [respiración mitocondrial](https://www.ncbi.nlm.nih.gov/books/NBK26894/) y [contracción muscular](https://www.ncbi.nlm.nih.gov/books/NBK559006/).

### Cómo se pudo ver el movimiento y estimar la velocidad química

En 1961, [Peter Mitchell propuso el acoplamiento mediante un gradiente de protones](https://pubmed.ncbi.nlm.nih.gov/13771349/). En 1997, [Noji y colaboradores](https://pubmed.ncbi.nlm.nih.gov/9069291/) hicieron visible el giro del eje de la porción F1 de una enzima bacteriana mediante un filamento fluorescente. Observaron más de cien vueltas. En ese experimento el motor consumía ATP. En la síntesis mitocondrial, la energía del retorno de protones impulsa el proceso inverso.

En seres humanos, la espectroscopia de resonancia magnética permite seguir la incorporación de carbono 13, un isótopo estable, a metabolitos como el glutamato. Como el glutamato intercambia carbono con el alfa cetoglutarato, el cambio de señal en el tiempo permite estimar el flujo del ciclo mediante un modelo. [Befroy y colaboradores, 2008](https://doi.org/10.1073/pnas.0808889105) estimaron en reposo **59,6 nmol/g/min** en ocho participantes sedentarios y **91,7 nmol/g/min** en siete entrenados en resistencia. El paso de fosfato a ATP en reposo fue similar en ambos grupos. El valor unidireccional incluye intercambios, por lo que no basta para calcular la cantidad neta de ATP mitocondrial. Son mediciones distintas en una muestra pequeña. [Consenso sobre espectroscopia de fósforo](https://doi.org/10.1002/nbm.4246). [Principios y limitaciones de la espectroscopia en músculo](https://pmc.ncbi.nlm.nih.gov/articles/PMC4788529/).

## 6. Cómo convertir la anatomía en un sistema programado

Para que dos órganos interactúen, cada conexión necesita una magnitud, una unidad y una referencia temporal. En Astra, los cálculos de un mismo paso avanzan en un orden definido. El resultado de la regulación se guarda para el siguiente paso. Así se pueden representar reflejos y compensaciones sin crear una dependencia circular imposible de resolver dentro del mismo instante.

| Parte del modelo | Entradas principales | Salidas que recibe el resto del cuerpo |
|---|---|---|
| Pulmón | Resistencia, distensibilidad, impulso ventilatorio y producción previa de CO₂ | Ventilación alveolar en L/min, presiones parciales en mmHg, saturación como fracción |
| Corazón | Estado hemodinámico, frecuencia, esfuerzo y respuesta vascular previa | Gasto en L/min, presión arterial media en mmHg y volumen sistólico en ml |
| Transporte sanguíneo | Hemoglobina, saturación, presión de oxígeno y gasto | Contenido de O₂ en ml/dl y entrega de O₂ en ml/min |
| Riñón | Perfusión, presión, oxigenación y estado funcional | Filtración y orina en ml/min, consumo de O₂ y estimación del equilibrio ácido-base |
| Tejidos | Flujo disponible, demanda y capacidad oxidativa | Consumo, extracción y oxígeno venoso. Para el músculo se calcula la fracción de demanda aeróbica cubierta. |
| Regulación | Gases, presión, déficit de suministro y esfuerzo | Estímulos ventilatorio y vascular para el paso siguiente |

### Un cambio que se puede calcular

Para estimar el contenido arterial de oxígeno, el modelo suma el oxígeno unido a la hemoglobina y el disuelto en plasma. Usa la saturación **como fracción**, de modo que 97 % se introduce como 0,97. [Relación entre contenido, perfusión y oxigenación tisular](https://pmc.ncbi.nlm.nih.gov/articles/PMC3391361/).

- **Contenido arterial de O₂** = 1,34 × hemoglobina en g/dl × saturación + 0,0031 × presión arterial de oxígeno en mmHg.
- **Entrega sistémica de O₂** = contenido arterial × gasto cardíaco en L/min × 10. El factor 10 convierte litros en decilitros.

Con 15 g/dl de hemoglobina, una saturación del 97 %, una presión de oxígeno de 94 mmHg y un gasto de 5 L/min, se obtienen aproximadamente **19,79 ml de O₂ por dl de sangre** y **989 ml de O₂ entregados por minuto**. Si solo se reduce la hemoglobina a 9 g/dl, el mismo 97 % de saturación coincide con una entrega de unos **599 ml/min**. Esta comparación mantiene las demás variables constantes para aislar el efecto de la hemoglobina. El organismo puede modificar el gasto y la extracción.

### Cómo separar alteraciones que se parecen

| Situación | Dónde empieza la limitación | Qué dato ayuda a distinguirla |
|---|---|---|
| Gasto cardíaco insuficiente durante el ejercicio | Llega menos sangre de la requerida por el músculo. | Relacionar trabajo, gasto cardíaco y extracción periférica de oxígeno. [Fisiología del ejercicio en insuficiencia cardíaca](https://pubmed.ncbi.nlm.nih.gov/28679061/). |
| Anemia | Disminuye la cantidad de hemoglobina que transporta oxígeno. | Comparar hemoglobina, saturación y gasto en lugar de tomar una sola lectura. [Fisiología del transporte de oxígeno](https://pmc.ncbi.nlm.nih.gov/articles/PMC10034933/). |
| Miopatía mitocondrial | El músculo puede aprovechar menos oxígeno del que recibe. | Un [estudio de 40 pacientes](https://pubmed.ncbi.nlm.nih.gov/12538407/) estimó una diferencia arteriovenosa de oxígeno al máximo esfuerzo de 7,7 ml/dl frente a 15,2 ml/dl en controles. Son medias de grupo y existe amplia variación individual. |
| Déficit primario de piruvato deshidrogenasa | Se dificulta la transformación del piruvato en acetil-CoA. | Se integran manifestaciones neurológicas, resultados metabólicos, imagen cerebral y estudios enzimáticos o genéticos. [Descripción en GeneReviews](https://www.ncbi.nlm.nih.gov/books/NBK571223/). |

La fracción de demanda aeróbica cubierta que muestra el modelo compara el consumo muscular calculado con su demanda. Para medir ATP en una fibra, actividad enzimática o fuerza de contracción harían falta observaciones adicionales. Las curvas sirven para explorar relaciones causales en un modelo educativo. Los ajustes de enfermedad y de regulación no se han calibrado para el diagnóstico de una persona.

## 7. Procedencia y reutilización

- **TC y máscaras.** Wasserthal y colaboradores, [TotalSegmentator 2.0.1](https://zenodo.org/records/10047292) y [artículo de referencia](https://pubmed.ncbi.nlm.nih.gov/37795137/). Se seleccionaron casos y etiquetas, se extrajeron superficies simplificadas y se prepararon cortes para visualización. [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).
- **Corazón.** Rodero y colaboradores, [datos de las formas estadísticas](https://doi.org/10.5281/zenodo.4593739) y [estudio de 2021 sobre forma y función simulada](https://doi.org/10.1371/journal.pcbi.1008851). Se ajustaron ejes y se redujo el número de caras de las piezas seleccionadas. [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).
- **Electrocardiograma.** P. Wagner, N. Strodthoff, R. Bousseljot, W. Samek y T. Schaeffter. [PTB-XL 1.0.3 en PhysioNet, 2022](https://doi.org/10.13026/kfzx-aw45). Se extrajo una derivación del registro citado. [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).
- **Imágenes de referencia.** Radiografías de Mikael Häggström bajo [CC0](https://creativecommons.org/publicdomain/zero/1.0/). Micrografía alveolar de Yale Rosen bajo [CC BY-SA 2.0](https://creativecommons.org/licenses/by-sa/2.0/). Los enlaces a los originales figuran junto a su explicación.
- **Estructura molecular.** Y. Lai y colaboradores, [artículo de 2023](https://doi.org/10.1016/j.molcel.2023.04.029), [RCSB PDB 8H9S](https://www.rcsb.org/structure/8H9S). Coordenadas distribuidas bajo [CC0 por wwPDB](https://www.rcsb.org/pages/policies). La selección de proteínas, la superficie alisada y los colores se prepararon para Astra.

**Al interpretar cualquier acercamiento, fijate en tres cosas.** Qué instrumento produjo la señal, qué transformación convirtió esa señal en geometría y qué parte del movimiento se calcula en tiempo real. Esa distinción permite volver del modelo a la evidencia que lo sostiene.

