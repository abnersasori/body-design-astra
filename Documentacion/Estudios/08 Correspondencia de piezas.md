# Anatomy Astra · Qué piezas se pueden contrastar con estas tomografías

**82 de las 2.248 piezas heredadas tienen en la tomografía una etiqueta de la misma estructura anatómica.** En nueve de esas 82, la imagen llega al borde del estudio y podría faltar parte de la estructura. El vínculo permite comparar representaciones. Todavía no demuestra que la forma de la pieza original sea correcta.

La pregunta práctica es qué puede mostrarse con respaldo de un estudio de imagen, hasta dónde se puede acercar la vista y en qué punto hace falta otra medición.

## Cómo encontrar una pieza

Abrí [Piezas.csv](../Evidencia/Piezas.csv) y filtrá por nombre, sistema o ID. Las primeras columnas indican si existe una malla comparable. Después se explica qué permite revisar cada técnica de imagen, qué podría pasar inadvertido y dónde consultar la fuente. Para partir de la tomografía, abrí [Mallas_TC.csv](../Evidencia/Mallas_TC.csv). Conservá los ID al ordenar porque algunos nombres se repiten.

| Relación con la tomografía | Piezas del atlas | Qué significa |
|---|---:|---|
| 1 · Misma estructura nominal | 73 | Coinciden la estructura, el lado y el nivel cuando corresponden. La máscara no toca el límite del estudio. |
| 2 · Misma estructura, TC en el borde | 9 | Puede faltar una parte. Sucede en ambos fémures, ambos húmeros, ambos glúteos mayores y las vértebras C5, C6 y C7. |
| 3 · Parte o conjunto | 108 | Cambia el alcance. Por ejemplo, tres piezas del esternón se comparan con una única malla del esternón. |
| 4 · Solo referencia anatómica | 174 | La TC orienta sobre el órgano o la región. No permite delimitar esa pieza individual. |
| 5 · Sin malla TC específica | 1.884 | No se asignó una etiqueta suficientemente específica. La pieza puede verse en el atlas, en cortes sin segmentar o en otros estudios. |
| **Total de identificadores heredados** | **2.248** | Cada ID aparece en una sola fila. |

Una **máscara** marca los puntos del volumen que se atribuyen a una estructura. La **malla** es la superficie tridimensional construida a partir de esa selección. La columna «Llega al borde» comprueba si la selección toca una cara del estudio. Estar lejos del borde tampoco garantiza que todos los límites sean correctos.

## Qué cambia al hacer zoom

| Ejemplo dentro de la aplicación | Qué permite comprobar la TC | Qué queda por comprobar |
|---|---|---|
| Pulmón derecho, lóbulo superior · ID 2242 | La malla 1 del caso s0667 permite comparar el contorno del lóbulo. Los otros cuatro lóbulos también tienen máscara propia. | Seguir una rama bronquial requiere revisar cortes finos. Los alvéolos individuales no se distinguen en esta serie. [Kirby y colaboradores](https://pubmed.ncbi.nlm.nih.gov/36871841/) explican los límites de resolución en las vías aéreas. |
| Vena pulmonar superior · ID 1549 | La malla 10 agrupa las venas pulmonares. | No permite adjudicar un contorno único a cada desembocadura. La [angiografía tridimensional del árbol broncovascular](https://pubmed.ncbi.nlm.nih.gov/25724170/) muestra cómo estudiar las variantes. |
| Valva anterior de la mitral · ID 1937 | La malla 7 ubica el corazón. | Se necesita una imagen dinámica para ver cómo se encuentran las valvas. Hay estudios con [ecocardiografía bidimensional y tridimensional](https://pubmed.ncbi.nlm.nih.gov/25344779/). |
| Psoas mayor derecho · ID 102 | La malla 45 agrupa el psoas y el ilíaco. | Para separarlos hay que revisar sus planos musculares en cortes sucesivos. Se puede contrastar con [resonancia y segmentación muscular](https://pubmed.ncbi.nlm.nih.gov/39060637/). |
| Riñón izquierdo · ID 2172 | La malla 15 permite comparar la forma externa y el lado. | El uréter, las vías internas y las nefronas necesitan otros niveles de detalle. La [urografía](https://www.radiologyinfo.org/es/info/urography) permite seguir la vía de salida de la orina. |
| Hipocampo izquierdo · ID 1823 | La malla 110 muestra el encéfalo del caso s0187. | El hipocampo carece de etiqueta propia. La [resonancia cerebral](https://www.radiologyinfo.org/es/info/headmr) ofrece otra referencia para revisar sus límites. |

## Qué representan las 110 mallas de TC

Leídas desde la tomografía, 82 etiquetas tienen una pieza del mismo nombre anatómico, 19 corresponden a partes o conjuntos y cinco solo aportan contexto. Estas cinco son corazón, hígado, encéfalo y los dos grupos musculares profundos del dorso. Las cuatro restantes son **orejuela izquierda, tiroides, médula espinal y vértebra S1**. No se encontró una pieza individual equivalente en el inventario heredado.

El conjunto procede de [TotalSegmentator 2.0.1, de Jakob Wasserthal](https://zenodo.org/records/10047292), con [licencia CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Anatomy Astra seleccionó, preparó y transformó las etiquetas en mallas y máscaras para Unreal. Hay 109 superficies del estudio corporal `s0667` y un encéfalo del estudio `s0187`. Son dos personas distintas. El espaciado de las muestras es de 1,5 mm en cada eje. El atlas previo tiene su propio sistema de coordenadas.

Los nombres y las medidas de una TC no bastan para trasladar una forma a otro cuerpo. Una comparación geométrica exigiría alinear las imágenes, definir los mismos límites y revisar los resultados sobre los cortes. Las técnicas propuestas son opciones de contraste documental. No consta que se hayan realizado estudios nuevos para las piezas heredadas. Este material tiene finalidad educativa.

## Qué conviene revisar primero

- **Lado y región.** Las parejas 170/171, 395/405, 1694/1724 y 1800/1801 presentan discrepancias de lado en origen. Las piezas 1416, 1420 y 1426 se describen por región mientras se identifica el vaso. [Revisiones.csv](../Evidencia/Revisiones.csv) conserva los rótulos anteriores y explica cada aviso.
- **Escápula derecha.** En la máscara 41, un único punto aislado al lado opuesto aumenta el ancho aparente de 133,5 a 306 mm. El dato original se conservó. [Escala.csv](../Evidencia/Escala.csv) compara las cajas de las 82 correspondencias nominales.
- **Recuento.** Se encontraron cinco parejas con los mismos triángulos y coordenadas. Las 2.248 piezas corresponden a 2.243 firmas geométricas distintas. El número de piezas no equivale al número de órganos.

Consultá [Técnicas](../Evidencia/Tecnicas.csv) y [Referencias](../Evidencia/Referencias.csv) para ampliar la evidencia. El [método de auditoría](Metodo.md) describe la procedencia, los controles, la lectura de las cifras y la reproducción de los resultados.

