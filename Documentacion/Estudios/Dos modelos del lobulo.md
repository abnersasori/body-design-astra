# Dos modelos del lóbulo

Seguimos un lóbulo desde una fotografía de anatomía macroscópica hasta dos representaciones digitales y regresamos a una superficie de corte. Para repetir la experiencia en Unreal, escribí «dos modelos» o «comparar formas 2242».

## Recorrido

- **00:00:00**  Una pieza humana de pulmón
- **00:00:20**  Las cisuras
- **00:00:31**  Qué cambia al conservar la pieza
- **00:00:54**  El mismo nombre anatómico, dos geometrías
- **00:01:18**  De la TC a la máscara
- **00:01:43**  Una superficie de triángulos
- **00:02:11**  Cómo leer la coincidencia Dice
- **00:02:50**  Hacer coincidir los centros
- **00:03:13**  Medir la separación desde ambos lados
- **00:03:41**  Qué pasa al igualar el volumen
- **00:04:05**  El plano azul y la orientación
- **00:04:33**  Volumen y área en un corte
- **00:05:00**  Dos pasos por encima del centro
- **00:05:29**  Qué parte viene del instrumento
- **00:05:55**  Un contraejemplo en el riñón
- **00:06:25**  Por qué se excluyen algunas piezas
- **00:06:39**  Un ejercicio con otro lóbulo
- **00:06:57**  Bronquio o vaso en una pieza real
- **00:07:17**  El ángulo transforma el perfil

## Para volver a mirar

**¿Qué comprueba un Dice cercano a uno?**

Indica que la representación de la malla verde, al volver a una cuadrícula, coincide estrechamente con la máscara de la que procede. No comprueba que cada borde sea correcto ni que esa persona se parezca al atlas.

**¿Qué se mantiene cuando se ajusta el volumen?**

La superficie derivada de la tomografía mantiene su tamaño y su posición. La del atlas se escala en las tres direcciones. El área central naranja pasa de 6 956 a 10 500 mm². La verde conserva 10 222 mm².

**¿Por qué también aparece el riñón izquierdo?**

La media de distancias disminuye en el lóbulo de 9,76 a 5,46 mm. Al repetir la misma prueba en el riñón, aumenta de 4,61 a 4,77 mm. La geometría por sí sola no permite deducir la función renal.

**¿Cómo repetirlo con otra pieza?**

En el catálogo elegí otro lóbulo. Antes de cambiar la escala anotá qué área es mayor en el plano central. Mové el plano, repetí la lectura y compará las medidas. Con «Ver cortes de la misma TC» podés examinar la imagen y la máscara por separado.

## Imágenes y datos

Fotografías de Yale Rosen bajo CC BY-SA 2.0. S0667 de TotalSegmentator 2.0.1, CC BY 4.0. Los contornos del comparador proceden de la intersección de las mallas en Unreal. La referencia pulmonar se tomó de reconstruido.glb de Body Design. La fase respiratoria de esa pieza se desconoce. La documentación completa de las 82 correspondencias está en el estudio 16.

El vídeo está capturado en Unreal Engine. La narración en español se sintetizó con Piper. Su finalidad es docente. La interpretación de síntomas, estudios y tratamientos requiere valorar el contexto de cada persona.

## Narración y referencias por escena

### El órgano conservado

p_organo  ·  Comienza en **00:00:00**

**00:00:01**  Este es un pulmón humano conservado. La fotografía pertenece a la colección de anatomía patológica de Yale Rosen.

**00:00:09**  Seguí el contorno exterior. Arriba está el vértice. La base, más ancha, se adapta en el cuerpo a la superficie curva del diafragma.

**00:00:20**  Las hendiduras profundas corresponden a cisuras entre lóbulos. No todas las líneas que se ven en una fotografía corresponden a una división anatómica.

**00:00:31**  La fijación, el vaciamiento de los vasos y la ausencia de presión dentro del tórax cambian el color y la forma. Por eso esta pieza y la reconstrucción de tomografía se ven diferentes.

**00:00:44**  Podés ampliar la fotografía para observar el tejido. La siguiente imagen muestra una sección del órgano.

- [NHLBI · Cómo funcionan los pulmones](https://www.nhlbi.nih.gov/es/salud/pulmones/sistema-respiratorio)
- [Wasserthal y cols. · TotalSegmentator v2.0.1 · CC BY 4.0](https://zenodo.org/records/10047292)
- [Yale Rosen · CC BY-SA 2.0](https://commons.wikimedia.org/wiki/File%3ANormal_lung_%283661494812%29.jpg)
- [Licencia de la imagen](https://creativecommons.org/licenses/by-sa/2.0/)

### Dos modelos del lóbulo

taller_formas  ·  Comienza en **00:00:54**

**00:00:55**  Si dos modelos del mismo lóbulo tienen formas diferentes, ¿cómo averiguamos cuánto se debe al tamaño? Empecemos por identificar la pieza.

**00:01:06**  Este es el lóbulo superior del pulmón derecho. En naranja ves el modelo del atlas. Al girarlo descubrimos una superficie que antes quedaba oculta.

**00:01:18**  En verde aparece el lóbulo reconstruido a partir de una tomografía individual. En cada corte hay una región marcada. El conjunto de esas regiones se llama máscara.

**00:01:30**  La máscara está hecha de pequeños bloques de volumen, los vóxeles. Sumando sus volúmenes obtenemos algo más de un litro, unos mil cincuenta y dos mililitros.

**00:01:43**  Para mostrar el lóbulo en tres dimensiones, el programa une triángulos sobre esa frontera. Se forma una malla. Al cerrarla, podemos calcular cuánto espacio encierra.

**00:01:57**  Los volúmenes de la malla verde y de su máscara difieren en menos de un mililitro. Si solo miráramos el total, podríamos pasar por alto una protuberancia en un lado y un hueco en otro.

**00:02:11**  Para comprobar la coincidencia local, imaginá que volvemos a llenar la malla con vóxeles. La medida llamada Dice indica cuánto coinciden las dos selecciones.

**00:02:23**  Podés pensarlo como un conteo. Si las dos selecciones tienen cien vóxeles cada una y noventa son comunes, la coincidencia vale cero coma nueve.

**00:02:35**  Un valor de uno significa que coinciden por completo. Aquí se acerca a uno. Eso nos habla de la fidelidad de la malla respecto a su máscara. La delimitación original todavía requiere revisión.

**00:02:50**  Ahora volvemos a la pregunta inicial. Al superponer los dos lóbulos hacemos coincidir los centros de sus superficies y mantenemos la orientación de ambos.

**00:03:02**  Mirá la zona verde que sobresale por debajo del naranja. En la tabla, el lóbulo genérico tiene solo unos quinientos sesenta y siete mililitros.

**00:03:13**  Para medir la separación, partimos de muchos puntos del atlas. Desde cada uno buscamos el triángulo más cercano en la otra superficie. Después repetimos el viaje en sentido inverso.

**00:03:27**  Primero calculamos una media por dirección. Al promediarlas, la separación es de nueve coma setenta y seis milímetros. En algunos lugares la diferencia es mayor.

**00:03:41**  Probemos una sola modificación. Agrandamos el atlas por igual en altura, ancho y profundidad hasta que encierre tanto volumen como la malla verde.

**00:03:53**  La separación media baja a cinco coma cuarenta y seis milímetros. Aún quedan diferencias de forma y orientación. Observá cómo se cruzan los bordes al girar.

**00:04:05**  Para entender qué cambió, recuperemos el tamaño inicial y hagamos un corte. El disco azul pasa por el centro de cada superficie. A la derecha se dibuja la intersección con cada malla.

**00:04:20**  Mirá la letra de la izquierda. Corresponde a la derecha anatómica. Es como si miraras desde los pies hacia la cabeza. Arriba está la parte anterior.

**00:04:33**  En este plano, el interior del trazo naranja ocupa seis mil novecientos cincuenta y seis milímetros cuadrados. El verde ocupa diez mil doscientos veintidós.

**00:04:45**  Igualemos otra vez los volúmenes. El área naranja sube a diez mil quinientos milímetros cuadrados. Fijate que ahora es mayor que el área verde, aunque ambos volúmenes sean iguales.

**00:05:00**  Subamos el plano dos pasos. Diez coma dos milímetros por encima del centro, las áreas se acercan mucho. Seguí el contorno. Aun así, los bordes se separan en varios lugares.

**00:05:15**  Recorré el lóbulo de arriba abajo. La silueta cambia porque el plano atraviesa regiones distintas. Cada trazo proviene de cortar la superficie digital a una altura elegida.

**00:05:29**  Para ver los tonos grises que registró el equipo, podés abrir los cortes de la misma tomografía. El plano azul usa el centro de cada forma como referencia.

**00:05:41**  Un estudio midió los lóbulos de sesenta y cinco adultos al tomar y soltar aire. Aquí desconocemos la fase respiratoria del atlas. Tampoco sabemos si las formas son de la misma persona.

**00:05:55**  Veamos si igualar volúmenes siempre acerca las superficies. Elegimos el riñón izquierdo. Antes del ajuste, la distancia media es de cuatro coma sesenta y un milímetros.

**00:06:09**  Después del ajuste, la media sube a cuatro coma setenta y siete. El cambio es pequeño y va en la dirección contraria. Tampoco podemos deducir de esta medida cuánto filtra un riñón.

**00:06:25**  Algunas comparaciones se excluyen. La máscara del glúteo mayor derecho llega al borde del estudio. Como puede faltar parte del músculo, comparar el volumen con el del atlas sería engañoso.

**00:06:39**  Ahora te toca a vos. Elegí otro lóbulo, mirá sus dos volúmenes y anticipá qué pasará con la distancia media. Después mové el plano y buscá dos contornos de área parecida y forma distinta.

- [Wasserthal y cols. · TotalSegmentator, estudio s0667 · CC BY 4.0](https://zenodo.org/records/10047292)
- [Wasserthal y cols. · Método de segmentación](https://doi.org/10.1148/ryai.230024)
- [Base del inventario · BodyParts3D · DBCLS · CC BY 4.0](https://dbarchive.biosciencedbc.jp/en/bodyparts3d/lic.html)
- [Volúmenes por lóbulo en inspiración y espiración · 65 adultos](https://pubmed.ncbi.nlm.nih.gov/34679488/)
- [Posición y ejes en los datos de imagen · NiBabel](https://nipy.org/nibabel/coordinate_systems.html)

### Un corte del pulmón

p_corte  ·  Comienza en **00:06:57**

**00:06:58**  Al observar una superficie de corte se distinguen huecos de distinto calibre. Algunos corresponden a vías aéreas y otros a vasos.

**00:07:07**  Un bronquio grande conserva en su pared piezas de cartílago. En un vaso, la pared tiene otra organización y carece de esas placas.

**00:07:17**  La apariencia de cada orificio también depende del ángulo de corte. Si el plano atraviesa una estructura de forma oblicua, su perfil aparece alargado.

**00:07:28**  Para reconocer con más seguridad el tejido de la pared y los tabiques entre los alvéolos, necesitamos un corte mucho más fino y un microscopio.

- [NCBI Bookshelf · Fisiología del pulmón](https://www.ncbi.nlm.nih.gov/books/NBK545177/)
- [NHLBI · Cómo funcionan los pulmones](https://www.nhlbi.nih.gov/es/salud/pulmones/sistema-respiratorio)
- [Yale Rosen · CC BY-SA 2.0](https://commons.wikimedia.org/wiki/File%3ANormal_lung_%283661495238%29.jpg)
- [Licencia de la imagen](https://creativecommons.org/licenses/by-sa/2.0/)
