# Del corte axial al árbol bronquial

En el estudio s0667 se distingue la luz de la tráquea y su división en los dos bronquios principales. La señal permite seguir ramificaciones hacia los cinco lóbulos. La guía hacia el lóbulo medio derecho llega a una zona de apoyo especialmente pequeña. El final de cada recorrido indica dónde decidimos detener la lectura de esta TC.

**La TC aporta la atenuación en cada punto.** El contorno es una selección de vóxeles de baja atenuación conectados. La superficie representa la frontera de esa selección y las líneas proponen un camino por su interior. Este único volumen permite explorar el espacio disponible. Para estimar la ventilación harían falta datos adicionales, por ejemplo imágenes tomadas a distintos volúmenes pulmonares, registro entre ellas y supuestos fisiológicos. [Revisión sobre imagen y ventilación regional](https://pmc.ncbi.nlm.nih.gov/articles/PMC3774257/).

## Lectura propuesta para principiantes

1. **Empezar en la tráquea.** En el corte 390 se ve una luz oscura. En el punto (152, 153, 390) la TC registra −992 unidades Hounsfield. Al activar y desactivar el contorno, compará su posición con el borde visible.
2. **Avanzar de 371 a 370.** Mirá el centro y mantené el cursor en (150, 144). El valor cambia de −727 a −306 UH. A ambos lados persisten valores mucho más bajos. El tejido que aparece entre las luces ayuda a situar la carina, la cresta que separa las entradas de ambos bronquios. [NCI, anatomía del pulmón y carina](https://training.seer.cancer.gov/lung/anatomy/lung-anatomy-icdO3.html).
3. **Contar las luces y girar el modelo.** En el corte 370 aparecen dos luces centrales y otra más lateral a la derecha del paciente. El mismo plano puede atravesar un bronquio principal y una rama que vuelve a subir. La vista tridimensional permite seguir la continuidad entre cortes. El lado derecho del paciente queda a la izquierda de la imagen axial.
4. **Seguir una rama.** Del bronquio principal derecho nace una vía hacia el lóbulo superior. La continuación inferior se llama bronquio intermedio y conduce hacia los lóbulos medio e inferior. El principal izquierdo tiene un recorrido más oblicuo y alcanza la división hacia sus dos lóbulos. [Drevet y cols., anatomía traqueobronquial](https://pmc.ncbi.nlm.nih.gov/articles/PMC4775257/) y [anatomía lobar en TC](https://pmc.ncbi.nlm.nih.gov/articles/PMC7122111/).
5. **Encontrar el límite.** En los cortes 339 y 338 se pierde margen para seguir la rama hacia el lóbulo medio. Cuando una pared ocupa solo parte de un vóxel, el valor mezcla contribuciones de varios tejidos. Un aumento en pantalla agranda la muestra disponible. No aparecen nuevos detalles de pared, bronquiolos distales ni alvéolos en ese acercamiento. [Mediciones de vía aérea, inclinación y volumen parcial](https://pmc.ncbi.nlm.nih.gov/articles/PMC3653346/).

El movimiento sobre una línea es una guía de lectura. Las partículas, si se usan, deben presentarse como esquema de dirección. Esta extracción no mide velocidad, presión, resistencia, perfusión ni el estado clínico.

## Qué se comprobó en la TC

Se trabajó en la retícula publicada de 1,5 mm por eje. El paso de muestreo no garantiza que se puedan distinguir dos objetos separados por esa distancia. Cada k es un índice de base cero. Los ejemplos se calculan sobre el archivo de entrada sin modificar los valores.

| k | UH en i=147, j=144 | UH en i=150, j=144 | UH en i=153, j=144 | Lectura de la máscara central |
|---|---:|---:|---:|---|
| 371 | −986 | −727 | −883 | Una luz central de 197 píxeles |
| 370 | −1012 | −306 | −922 | 63 píxeles a la izquierda anatómica y 130 a la derecha |

En 370 también hay 43 píxeles en la sección lateral de la rama superior derecha. Las cifras son recuentos de islas de la máscara axial con ocho vecinos. No equivalen a diámetros ni a áreas normales al eje de un bronquio. El plano incide en ángulos distintos y una bifurcación puede quedar en varios cortes. La separación observada de las luces depende del umbral de segmentación.

El punto (151, 144, 374) es la unión de las guías en el aire, unos cortes por encima de la separación. Para señalar la carina conviene resaltar la transición 371–370 cerca de (150, 144). Ese marcador es orientativo. Ninguna etiqueta identifica histológicamente sus tejidos.

### Cuánto cambia el resultado con el umbral

El cálculo usa la misma región, semilla y soporte espacial en todos estos ejemplos. Los criterios se escogieron para este caso y carecen de valor como umbral clínico.

| Máximo aceptado en UH | Vóxeles retenidos | Observación |
|---:|---:|---|
| −800 | 12 644 | La separación central aparece en 371 y quedan fuera partes de las guías |
| −760 | 13 302 | Las nueve guías permanecen dentro |
| −700 | 14 170 | Versión entregada, mediana −947 UH |
| −690 | 14 273 | Las nueve guías permanecen dentro |
| −668 | 14 566 | Se conserva la delimitación lateral del recorte |
| −667 | 287 262 | La selección alcanza la cara lateral en 5 555 píxeles |

Al cambiar de −668 a −667 se incorporan 272 696 vóxeles. De estos, 193 511 coinciden con la máscara del lóbulo superior derecho, 28 397 con la del medio y 50 734 con la del inferior derecho. La conexión hacia pulmón aireado ilustra una fuga del algoritmo. El estudio y la anatomía son los mismos en ambas pruebas. [Pu y cols., problemas de segmentación de vías aéreas](https://pmc.ncbi.nlm.nih.gov/articles/PMC3344883/).

## Integración en Unreal

La aplicación necesita únicamente `aire0667.astra` y su TC existente `TC/s0667.vox`. El archivo `aire0667.json` documenta los anclajes, cortes de ejemplo, fuentes y pruebas. Los programas de reproducción no son dependencias de ejecución.

### Orientación y coordenadas

El orden de la TC completa es (i,j,k). Sus dimensiones son (295,295,454). El primer bloque del VOX contiene int16 little-endian en orden C. La capa posterior de etiquetas generales se omite al leer la luz. En la orientación NIfTI del caso, i crece hacia la derecha anatómica, j hacia anterior y k hacia superior. Esta es la conversión exacta usada por el catálogo de Anatomy Astra, con coordenadas relativas al centro de la retícula en milímetros.

```cpp
const int64 IdxTC = (int64(I)*295 + J)*454 + K;
const FVector PosMM((147.0-I)*1.5, (J-147.0)*1.5, (K-226.5)*1.5);
const FVector IJK(147.0-X/1.5, 147.0+Y/1.5, 226.5+Z/1.5);
const int32 U = 294 - I;
const int32 V = 294 - J;
```

Al usar un recorte axial [iMin,iMax] × [jMin,jMax], los píxeles son u=iMax−i, v=jMax−j. Situar cada marca en el centro del píxel, sumando 0,5 en ambas coordenadas antes de normalizar por el tamaño de la imagen. La ventana pulmonar de `FSerie::Actualizar` usa centro −500 UH y ancho 1500 UH. Se debe aplicar el mismo recorte, giro y factor de escala a las muestras de TC y a la máscara.

Los vértices ya están en mm UE. Convertir únicamente los puntos IJK de las guías antes de aplicar a todos la misma transformación de escena. Para evitar que una línea interior quede tapada, se puede mostrar la silueta o seccionar la malla manteniendo el plano axial en Z=(k−226,5)×1,5 mm. Un gesto de acercamiento debe conservar el punto enfocado. El k de una ruta hacia un lóbulo superior puede aumentar tras una bajada inicial. Recorrer los puntos por longitud acumulada conserva esa geometría.

### Binario de lectura directa

Little-endian sin relleno. La cabecera mide 64 bytes, con estructura Python `<8sIf4I3i3IiI`.

| Offset en bytes | Tipo | Valor | Significado |
|---:|---|---|---|
| 0 | char[8] | AIRE0667 | Sin terminador |
| 8 | uint32 | 1 | Versión |
| 12 | float32 | 1,5 | Paso isotrópico en mm |
| 16 | uint32[4] | 10496, 20988, 9, 212 | Vértices, triángulos, rutas y puntos |
| 32 | int32[3] | 100, 114, 326 | Primer i, j, k de la máscara |
| 44 | uint32[3] | 86, 83, 99 | Tamaño ni, nj, nk |
| 56 | int32 | −700 | Umbral máximo aceptado en UH |
| 60 | uint32 | 1 | Vértices en mm UE |

| Offset en bytes | Cantidad | Tipo de registro | Uso |
|---:|---:|---|---|
| 64 | 10 496 | float32[3] | X, Y, Z en mm UE |
| 126 016 | 20 988 | uint32[3] | Índices de base cero de vértices |
| 377 872 | 9 | uint32[4] | ID, padre, primer punto, cantidad de puntos |
| 378 016 | 212 | float32[3] | i, j, k absolutos de cada guía, base cero |
| 380 560 | 706 662 | uint8 | Color de proximidad por corte axial |

Los índices de cara tienen orientación matemática exterior mediante el producto vectorial de (B−A) y (C−A). `FAstraPiel::Cara(A,B,C)` ya adapta este orden al de Unreal. Si se calcula la normal para iluminación debe usarse el producto exterior indicado antes de invertir el orden de dibujo. Las caras de cierre en los extremos resultan del recorte y del umbral. Evitar interpretarlas como obstrucciones.

Comprobar longitud, rangos y versión antes de indexar. La coordenada de la máscara no tiene el mismo paso de memoria que la TC. Una lectura directa posible es la siguiente.

```cpp
const int32 i = I - 100, j = J - 114, k = K - 326;
const bool Dentro = uint32(i)<86u && uint32(j)<83u && uint32(k)<99u;
const uint8 Grupo = Dentro ? Bytes[380560 + (int64(k)*83+j)*86+i] : 0;
```

Un valor positivo marca la luz seleccionada. La magnitud identifica la guía más próxima a través de la máscara. Estos colores no determinan fronteras entre tejidos reales. Para comparar la TC con la superficie se recomienda usar un solo contorno exterior de todos los valores positivos y resaltar aparte la ruta activa. Hay aire fuera de las zonas coloreadas y el fondo queda sin clasificar.

### Nombres, rutas y puntos de interés

La ruta 1 empieza en (152,184,420). Cada hija comienza en la última muestra de su padre. El primer punto de cada registro es un índice de punto de base cero dentro de la sección de puntos. Se multiplica por 12 para hallar su desplazamiento en bytes.

| ID | Padre | Nombre visible sugerido | Primer punto | Cantidad | Anclaje final IJK | UH finales |
|---:|---:|---|---:|---:|---|---:|
| 1 | 0 | Tráquea | 0 | 53 | 151,144,374 | −937 |
| 2 | 1 | Principal derecho | 53 | 13 | 162,135,365 | −931 |
| 3 | 1 | Principal izquierdo | 66 | 36 | 119,136,351 | −960 |
| 4 | 2 | Hacia el superior derecho | 102 | 20 | 176,140,373 | −1019 |
| 5 | 2 | Bronquio intermedio | 122 | 22 | 171,128,344 | −944 |
| 6 | 5 | Hacia el medio derecho | 144 | 15 | 182,142,339 | −1002 |
| 7 | 5 | Hacia el inferior derecho | 159 | 16 | 181,120,330 | −1021 |
| 8 | 3 | Hacia el superior izquierdo | 175 | 17 | 108,142,362 | −997 |
| 9 | 3 | Hacia el inferior izquierdo | 192 | 20 | 106,122,336 | −981 |

Cada anclaje lobar final coincide con la máscara independiente del lóbulo correspondiente incluida en el conjunto. En la ruta 6, solo 30 vóxeles de su color coinciden con esa referencia en los cortes 338 y 339. El apoyo de la guía dentro de esa coincidencia es de cinco celdas. Se conserva el término «hacia» para dejar claro el alcance. La asignación de territorio combina continuidad en la TC y topografía lobar. No equivale a una segmentación clínica anotada rama por rama.

| Plano sugerido | k | Foco IJK | Detalle |
|---|---:|---|---|
| Tráquea | 390 | 152,153,390 | Comparar ventana pulmonar con contorno |
| Aire sobre la carina | 374 | 151,144,374 | Mostrar la unión de las guías |
| Separación central | 371 → 370 | 150,144,k | Mantener la misma coordenada de pantalla |
| Principal derecho | 367 | 158,139,367 | Observar el origen de la rama que asciende |
| Principal izquierdo | 360 | 136,138,360 | Relacionar oblicuidad con recorrido en profundidad |
| Intermedio | 354 | 164,130,354 | Seguir la continuación derecha hacia abajo |
| Hacia el lóbulo medio | 339 | 182,142,339 | Ampliar y mostrar límites de la señal |

## Método y límites de validez

La reconstrucción es propia y se ajustó a un solo caso. El crecimiento desde una semilla y los operadores morfológicos tienen antecedentes en segmentación de la vía aérea, entre ellos [Duan y cols., 2020](https://pubmed.ncbi.nlm.nih.gov/32039883/). Los parámetros que siguen corresponden exclusivamente a esta demostración. No se atribuyen al artículo.

1. El programa comprueba la huella del archivo VOX y las máscaras originales. Examina i=90…204, j=100…200 y k=318…424. La semilla intraluminal es (152,153,390). El recorte superior de k=424 es deliberado.
2. Se aceptan valores de −700 UH o menores. Para la parte gruesa se exigen los seis vecinos por cara con esa misma condición. Se conserva la componente conectada por caras a la semilla y se restituye el vecindario de una celda.
3. Para las regiones más estrechas se buscan bloques completos de 2×2×2 bajo el mismo umbral. Se retienen sus celdas cuando pertenecen al núcleo conectado de −920 UH o menos, o tienen al menos dos vecinos por cara de ese núcleo. Tras unir ambos conjuntos se conserva únicamente la región conectada a la semilla. Todos sus centros mantienen el umbral de la propia TC.
4. Sobre esa máscara se fijan diez anclajes inspeccionados en el estudio. La búsqueda de caminos de Dijkstra favorece la distancia al borde y la señal aérea. En cada paso diagonal se exige que estén presentes todos los centros de la celda que lo apoya. Se suaviza la línea tres veces con pesos ¼, ½ y ¼ manteniendo fijos los extremos. El programa comprueba cada celda recorrida. Las etiquetas de proximidad utilizan distancia interna entre vecinos de la máscara con sus longitudes euclídeas.
5. La superficie se construye por marching cubes clásico en el nivel 0,5 de la máscara binaria. Los vértices se sitúan a medio camino entre centros con clasificación opuesta. Se preservan todas las caras sin suavizar la superficie. El aspecto escalonado recuerda el muestreo real.
6. El control compara los seis archivos de referencia por separado para conservar cualquier solapamiento. De 14 170 vóxeles seleccionados, 11 486 coinciden con la máscara original denominada `trachea`. La propia referencia incluye partes de los bronquios principales. Los otros 2 684 vóxeles constituyen una estimación adicional de luz apoyada en la señal y en la conectividad. La coincidencia local no establece sensibilidad, especificidad ni exactitud clínica.

El ensayo de sensibilidad compara máscaras obtenidas del mismo estudio. En los máximos −760, −725, −710, −700 y −690 UH, conservando el núcleo de −920 UH, las nueve guías permanecen dentro. Cambiar solo el núcleo a −930 o −910 UH mantiene también sus recorridos. El coeficiente Dice del informe mide estabilidad frente a la máscara entregada. No se dispone de una delineación manual exhaustiva que sirva de referencia clínica.

## Reproducción y control

Los dos programas trabajan en CPU con un hilo. Las bibliotecas probadas fueron Python 3.13.2, NumPy 2.2.3, SciPy 1.18.1 y scikit-image 0.26.0. El comprobador requiere solo NumPy además de la biblioteca estándar. Lanzar los comandos en este directorio, sin la opción de optimización que elimina comprobaciones.

```powershell
python .\reconstruir_aire.py
python .\comprobar_aire.py
```

Ambos admiten `--tc` para elegir la carpeta que contiene `s0667.vox`, `mascaras.bin` y `volumen.json`. El segundo admite `--nifti` para señalar el directorio de los originales `ct.nii.gz`, `trachea.nii.gz` y las cinco máscaras lobares. Usa la copia local de trabajo si está disponible. La lectura NIfTI se restringe a estos archivos y su cabecera concreta.

Se contrastaron los 1 242 805 valores de atenuación de la región y las seis máscaras con los NIfTI de origen. Hubo coincidencia exacta. El comprobador independiente verifica la reversión de coordenadas, las transiciones entre fondo y máscara, el cierre topológico, la orientación exterior de todas las caras, los anclajes y la ausencia de cruces de las guías con la superficie. La reproducción generó dos veces el mismo binario de 1 087 222 bytes.

SHA-256 de `aire0667.astra`

```
19eacf759b663cf04d0bcccb31cd8c9ea2e3a2324b966cf5a80f2e34efaef0dd
```

### Crédito para mantener junto al panel y sus fuentes

Jakob Wasserthal, University Hospital Basel. [TotalSegmentator, versión 2.0.1, caso s0667](https://doi.org/10.5281/zenodo.10047292), bajo [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Anatomy Astra seleccionó la región y derivó la máscara de luz, las guías y la malla educativa. La [ficha del catálogo de datos de la Biblioteca Nacional de Medicina de Estados Unidos](https://datasetcatalog.nlm.nih.gov/dataset?q=0002046815) documenta la licencia de esta versión. El [artículo de Wasserthal y colaboradores en Radiology AI](https://pubmed.ncbi.nlm.nih.gov/37795137/) describe el trabajo original y la primera edición del conjunto.

