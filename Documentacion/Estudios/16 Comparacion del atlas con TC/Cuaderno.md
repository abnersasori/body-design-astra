# ¿Cuánto se parece el atlas a una tomografía?

**Anatomy Astra · Cuaderno de geometría comparada**

El lóbulo medio derecho del atlas encierra **427,5 mL**. En la tomografía, la región dibujada para ese mismo lóbulo ocupa **443,4 mL**. Los volúmenes difieren en un 3,6 %, pero al centrar los modelos, sus superficies quedan separadas una media de **7,6 mm**. ¿Cómo pueden ser tan parecidos en volumen y tener contornos distintos? La segunda fila de la [lámina de los cinco lóbulos](datos/Lobulos.svg) muestra que una forma es más ancha en algunos cortes y se extiende menos en altura.

[Consultar las 82 fichas en CSV](datos/Lectura.csv) · [Explorar el cuaderno en Jupyter](Cuaderno.ipynb) · [Ver los métodos y repetir las pruebas](Metodo.md)

## Dos preguntas con respuestas diferentes

| Pregunta | Qué ponemos lado a lado | Qué aprendemos |
|---|---|---|
| ¿Qué cambia entre dos representaciones? | Una pieza heredada de Body Design y la superficie reconstruida de la TC corporal `s0667`. | Cuánto se separan los contornos al conservar la escala y qué sucede al igualar los volúmenes. |
| ¿Qué se perdió al convertir la región dibujada en una malla? | La máscara, su superficie inicial y la superficie final **del mismo estudio**, sin moverlas. | Cuántos centros de vóxel cambiaron de clasificación y cuánto se desplazó la frontera digital al procesarla. |

Una **máscara** identifica las pequeñas celdas tridimensionales, los vóxeles, que se asignaron a una estructura. Una **malla** representa su superficie con triángulos. Ambas admiten mediciones, aunque el borde inclinado de un triángulo puede atravesar una celda por la mitad.

El atlas reúne modelos de referencia y piezas incorporadas en etapas distintas. La documentación original atribuye la base a [BodyParts3D](https://pubmed.ncbi.nlm.nih.gov/18835852/) e identifica los cinco lóbulos como reconstrucciones heredadas. No hay un emparejamiento acreditado con la persona de `s0667` ni una exploración del atlas en las mismas condiciones. Tratamos las fuentes como independientes. Las separaciones reúnen diferencias entre anatomías, postura, trazado y simplificación. **Estos números no permiten decidir cuál persona está sana, estimar una enfermedad o certificar exactitud clínica.**

## 1. Recorrer los cinco lóbulos

![Corte central y evolución del área de los cinco lóbulos en el atlas y en la TC](datos/Lobulos.svg)

En cada fila se mueve la pieza del atlas hasta que coincide su centro de superficie con el de la TC. Las dos conservan su tamaño y orientación. En el corte transversal, la parte delantera queda arriba y el lado izquierdo del cuerpo queda a la derecha de la página. A la derecha, cada curva indica el área que corta un plano horizontal a distintas alturas. La línea vertical en cero sitúa el corte dibujado.

El perfil permite imaginar cómo se forma el volumen. Si una sección mantiene un área de 10 cm² durante 1,5 mm de altura, esa franja ocupa 1,5 cm³, equivalentes a 1,5 mL. Al sumar franjas de 1,5 mm en las catorce formas ilustradas, las diferencias con el volumen calculado directamente de los triángulos quedaron por debajo de **0,42 %**. Es un control numérico de las mismas superficies. Los dibujos son cortes calculados, sin intensidades de una radiografía ni de una TC. [Perfiles completos](datos/Perfiles.csv) y [prueba de integración](datos/Integracion.csv).

### Volúmenes en su tamaño original

| ID del atlas | Estructura | Atlas en mL | Máscara de TC en mL | Malla de TC en mL | Atlas menos máscara en mL | Diferencia sobre la máscara |
|---:|---|---:|---:|---:|---:|---:|
| 2242 | Lóbulo superior derecho | 567,1 | 1.052,3 | 1.051,6 | −485,2 | −46,1 % |
| 2243 | Lóbulo medio derecho | 427,5 | 443,4 | 443,0 | −15,9 | −3,6 % |
| 2244 | Lóbulo inferior derecho | 629,1 | 1.183,5 | 1.183,0 | −554,4 | −46,8 % |
| 2245 | Lóbulo superior izquierdo | 521,5 | 1.446,8 | 1.445,7 | −925,3 | −64,0 % |
| 2246 | Lóbulo inferior izquierdo | 831,3 | 1.006,4 | 1.005,7 | −175,1 | −17,4 % |
| 2172 | Riñón izquierdo | 102,7 | 143,0 | 142,8 | −40,3 | −28,2 % |
| 2174 | Riñón derecho | 105,7 | 169,7 | 169,6 | −64,0 | −37,7 % |

El porcentaje toma siempre como referencia el volumen de la máscara. Los cálculos usan los datos antes del redondeo. Los [resultados por pieza](datos/Comparacion.csv) incluyen también la diferencia frente a la malla final de TC.

La diferencia más amplia de estos siete ejemplos aparece en el lóbulo superior izquierdo. Atribuirla por completo a la inspiración sería injustificado. Wu y colaboradores midieron [los cinco lóbulos en inspiración y espiración en las mismas personas](https://pubmed.ncbi.nlm.nih.gov/34679488/). Chan y colaboradores estudiaron [la variación de forma entre personas aun después de ajustar el tamaño](https://pubmed.ncbi.nlm.nih.gov/25727935/), incluida la orientación de las fisuras que separan los lóbulos. Aquí se desconoce la fase del modelo heredado.

## 2. Seguir el contorno de los riñones

![Cortes axiales y perfiles de área de los riñones izquierdo y derecho](datos/Rinones.svg)

El riñón izquierdo del atlas mide aproximadamente **105,8 mm** de arriba abajo y **40,5 mm** de delante atrás. En la malla de TC esas extensiones son **99,2 mm** y **67,8 mm**. La diferencia depende de qué eje se mire. Los valores describen las extensiones en los ejes de la escena, sin girar la pieza para buscar su eje largo. [Consultar las cajas envolventes](datos/Revision.csv).

El volumen encerrado incluye todo lo que cada contorno abarca. El seno renal, región interna por donde pasan vasos y vías urinarias, exige precisar qué se incluye al medir. Por ejemplo, un [estudio de volúmenes cortical y medular](https://pmc.ncbi.nlm.nih.gov/articles/PMC3943620/) separó tejidos y excluyó grasa del seno, quistes y otros componentes para estimar parénquima. Johnson y colaboradores encontraron una [relación entre volumen de parénquima y tamaño corporal](https://pubmed.ncbi.nlm.nih.gov/20847095/). Los contornos de estas láminas carecen de esa separación interna. La evaluación de la filtración renal requiere otras mediciones, como explica el [NIDDK](https://www.niddk.nih.gov/health-information/informacion-de-la-salud/enfermedades-rinones/informacion-general/diagnostico).

## 3. ¿Qué pasa si las dos piezas encierran el mismo volumen?

Para la **media**, elegimos puntos repartidos por el área de una forma y buscamos el punto más cercano de la otra superficie. Repetimos en sentido contrario y promediamos las dos medias. Para el **P95**, obtenemos en cada sentido la distancia que abarca el 95 % de la muestra y conservamos la mayor de las dos. Así se puede detectar una discrepancia amplia que se pierde en el promedio. Las distancias carecen de signo y un punto cercano puede pertenecer a otra zona anatómica.

La segunda comparación multiplica los tres ejes del atlas por el mismo factor. El volumen de la malla resultante coincide con el volumen de la **malla** de TC. La orientación permanece fija. Un factor de 1,405 aumenta las longitudes aproximadamente un 40,5 %. El volumen se multiplica por el cubo de ese factor.

| ID | Media original en mm | P95 original en mm | Factor lineal del atlas | Media a igual volumen en mm | P95 a igual volumen en mm |
|---:|---:|---:|---:|---:|---:|
| 2242 | 9,76 | 24,76 | 1,229 | 5,46 | 15,35 |
| 2243 | 7,58 | 19,82 | 1,012 | 7,61 | 19,50 |
| 2244 | 11,85 | 28,61 | 1,234 | 7,97 | 22,12 |
| 2245 | 15,70 | 44,23 | 1,405 | 11,45 | 35,35 |
| 2246 | 6,08 | 16,52 | 1,066 | 5,67 | 14,92 |
| 2172 | 4,61 | 13,83 | 1,116 | 4,77 | 12,72 |
| 2174 | 5,13 | 12,88 | 1,171 | 4,66 | 12,08 |

**Igualar el volumen puede incluso aumentar la separación media.** Ocurrió en 17 de las 57 comparaciones, entre ellas el riñón izquierdo. Un cambio uniforme ensancha el riñón y al mismo tiempo lo alarga, aunque en el atlas ya era más alto. Las centésimas facilitan la comparación del cálculo y exceden la resolución anatómica que cabe atribuir a esta retícula.

**La posición también importa.** Para comparar la disposición de los dos riñones se hizo otra prueba. Esta vez se trasladaron juntos, conservando la distancia mutua. La media del izquierdo pasó de 4,61 a 11,01 mm. En el lóbulo inferior izquierdo, mover juntos los cinco lóbulos llevó la media de 6,08 a 13,56 mm. Centrar por pieza permite estudiar cada contorno y descarta información sobre su ubicación relativa. [Examinar las traslaciones y las distancias por sentido](datos/Distancias.csv).

## 4. Volver a la misma tomografía

La fidelidad digital se comprueba **sin centrar ni cambiar el tamaño**. Se pregunta para cada centro de vóxel si queda dentro de la máscara y si queda dentro de la malla final. El coeficiente Dice vale 1 cuando ambas listas de centros coinciden. Una segunda prueba compara la superficie final con la que se extrajo antes de suavizar y simplificar. La frontera inicial se calculó interpolando la máscara binaria. [Consultar las 110 etiquetas](datos/Fidelidad.csv).

| Etiqueta de TC | Estructura | Solo dentro de malla | Solo en máscara | Dice | P95 de superficie en mm |
|---:|---|---:|---:|---:|---:|
| 1 | Lóbulo superior derecho | 129 | 145 | 0,999561 | 0,324 |
| 2 | Lóbulo medio derecho | 8 | 7 | 0,999943 | 0,195 |
| 3 | Lóbulo inferior derecho | 0 | 2 | 0,999997 | 0,130 |
| 4 | Lóbulo superior izquierdo | 461 | 594 | 0,998769 | 0,400 |
| 5 | Lóbulo inferior izquierdo | 207 | 278 | 0,999187 | 0,345 |
| 15 | Riñón izquierdo | 3 | 7 | 0,999882 | 0,228 |
| 16 | Riñón derecho | 15 | 7 | 0,999781 | 0,236 |

En el riñón izquierdo, por ejemplo, **42.363 centros** aparecen en ambas versiones. Otros tres quedan solo en la malla y siete solo en la máscara. Es posible conservar casi todos los centros y, al mismo tiempo, cambiar la posición del borde entre ellos.

En las 110 etiquetas estudiadas, los tres ejes de comprobación clasificaron los mismos centros. El menor Dice fue 0,995304 y el mayor P95 entre superficie inicial y final fue 0,5805 mm. Los cálculos entre triángulos pueden arrojar fracciones de milímetro aunque la retícula de partida tenga pasos de **1,5 mm**. Estas cifras informan sobre el proceso geométrico y dejan sin evaluar el trazado original frente a la anatomía real. Los [límites de las métricas de segmentación](https://www.nature.com/articles/s41592-023-02150-0) y el [efecto de volumen parcial en TC](https://pubmed.ncbi.nlm.nih.gov/24184707/) explican por qué conviene distinguir estas preguntas.

## 5. Piezas que conviene revisar antes de sumar o comparar

- **Páncreas.** El ID 1930 encierra 64,36 mL. El parénquima 2122 encierra 64,21 mL. En sus posiciones originales comparten 63,99 mL. La unión encierra 64,59 mL y sumarlos daría 128,58 mL. Para comparar el órgano con la TC se usó solo el 1930. El 2122 se estudió aparte para detectar el doble conteo. [Ver uniones de sólidos](datos/Uniones.csv).
- **Suprarrenales.** En el atlas, las superficies encierran zonas compartidas de 1,85 mL entre el riñón y la suprarrenal izquierdos, de 1,94 mL entre esa suprarrenal y el bazo y de 1,00 mL entre el riñón y la suprarrenal derechos. Son solapamientos geométricos de modelos. Conviene revisar estas uniones al diseñar cortes o simulaciones de contacto. [Verificación en dos retículas](datos/Contactos_reticula.csv).
- **Lóbulos.** Las cinco máscaras originales suman 5.132,47 mL sin centros en común entre ellas. El procesamiento individual de las mallas deja pequeñas interpenetraciones. Su suma geométrica da 5.129,13 mL y su unión 5.127,80 mL. Son tres mediciones con definiciones distintas. [Superposiciones por pares](datos/Solapamiento.csv).
- **Fragmentos.** La máscara del lóbulo inferior izquierdo conserva 298.143 vóxeles unidos y dos fragmentos de 63 y 1 vóxeles. La de la escápula derecha incluye además del grupo principal un vóxel aislado en el lado izquierdo. La anchura de su caja pasa de 133,5 a 306 mm al incluirlo. Se conserva el dato y se omite esa comparación. [Revisar los componentes](datos/Componentes.csv).
- **Costillas.** La séptima izquierda tiene la mayor media a tamaño original, de 20,75 mm. La octava izquierda tiene el mayor P95, de 47,02 mm. Su extensión vertical pasa de unos 137 a 201 mm entre modelos y la máscara presenta varios grupos. Las cifras mezclan forma, orientación y segmentación. No identifican una lesión.

## 6. Qué cubre la entrega

De las 2.248 piezas heredadas, el inventario previo identificó 82 con un rótulo equivalente en la TC. Nueve de esas máscaras llegan al borde del estudio. Entre las 73 restantes se apartaron cinco piezas con defectos geométricos, cinco tramos vasculares de extremos inciertos, cinco estructuras con contenido, luz o límites difíciles de equiparar y la escápula derecha. Quedan **7 comparaciones principales y 50 descriptivas**. El [registro completo de decisiones](datos/Revision.csv) deja constancia también de las piezas que se excluyeron.

Los 57 pares cuantificados pertenecen al mismo caso corporal de TC. La verificación de fidelidad digital cubre, por separado, las 109 estructuras de ese estudio y el encéfalo de `s0187`. Son dos estudios del [conjunto TotalSegmentator 2.0.1 de Jakob Wasserthal](https://zenodo.org/records/10047292). El [artículo del equipo de Basilea](https://pubmed.ncbi.nlm.nih.gov/37795137/) describe la versión inicial del conjunto.

El [método reproducible](Metodo.md) identifica los archivos, las licencias, la escala, la orientación, las exclusiones y las pruebas. El [cuaderno ejecutable](Cuaderno.ipynb) permite escribir el ID de una pieza para leer su correspondencia y explorar cómo cambia el resultado con el ajuste.
