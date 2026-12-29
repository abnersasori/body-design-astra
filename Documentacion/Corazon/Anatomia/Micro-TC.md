# De la luz a la pared en la micro-TC humana CTR2

La cámara pasa del volumen completo a una pared del **corte 45 de 64**. La muestra procede de un pulmón humano de control fijado fuera del cuerpo. El cambio desde el atlas indica un cambio de muestra. No existe un registro espacial entre el pulmón del atlas y este recorte.

## Qué se ve

El recuadro muestra el gris de la micro-TC y después superpone en dorado el contorno estimado a partir de la máscara. Los cuadrados celeste y salmón señalan las zonas de lectura, con los mismos colores que las llamadas de la vista 3D. La barra de 50 µm se calcula a partir del campo visible en el recuadro.

La imagen en gris procede de dos planos centrales por bloque de cuatro. Cada píxel mostrado representa 1,3 µm por lado. La clasificación de tejido emplea una cuadrícula de 2,6 µm. El paso de la adquisición original fue de 0,65 µm. Al repetir el recorte, el promedio y la conversión a gris del bloque local `z606.raw`, los 173 056 píxeles coincidieron con el corte guardado en el archivo de la escena.

La luz y el tabique son **interpretaciones del perfil de la muestra**. La segmentación se obtuvo por umbral y suavizado. No se dispone de anotaciones histológicas de cada alvéolo ni de un recuento de alvéolos o capilares. El color y la iluminación del volumen son ilustrativos.

## Selección comprobada

Los índices de esta tabla empiezan en cero. Se usó la columna 67 y el plano 44, que corresponde a los planos originales 607 y 608 para la foto. El promedio de cada lectura abarca cuatro píxeles ya convertidos a gris de 8 bits.

| Sitio | Fila | Cuatro grises | Media sobre 255 | Máscara |
|---|---:|---|---:|---:|
| Luz | 99 | 87, 88, 76, 86 | 84,25 | 0 |
| Última fila libre | 110 | 62, 62, 117, 92 | 83,25 | 0 |
| Primera fila de tejido | 111 | 195, 153, 246, 197 | 197,75 | 1 |

En esta columna hay tejido en las filas 86–87, luz en 88–110, tejido en 111–117 y otra abertura en 118–135. Se eligió esta zona entre doce candidatas por la diferencia de gris, la lectura de los perfiles vecinos y la continuidad de la pared. Varias aberturas están comunicadas en el corte.

La conversión al sistema de la malla es `X = (columna − 103,5) × 2,6`, `Y = (plano − 31,5) × 2,6` y `Z = (103,5 − fila) × 2,6`. El eje +Z apunta hacia arriba.

| Referencia | X en µm | Y en µm | Z en µm |
|---|---:|---:|---:|
| Centro de lectura en la luz | −94,9 | 32,5 | 11,7 |
| Borde entre celdas de la máscara | −94,9 | 32,5 | −18,2 |
| Intersección con la cara 89063 | −94,9 | 32,5 | −18,93656 |

La diferencia de 0,737 µm entre máscara y superficie es menor que medio paso de la cuadrícula. La cámara termina en la intersección de la malla. Los decimales conservan la posición geométrica, sin atribuir esa precisión a la adquisición.

## Recorrido y comprobaciones

La entrada utiliza una altura de 740 µm, giro de −120° y elevación de 20°. La cámara pasa por la luz, termina con 28 µm de alto y mira en dirección −Y. Los triángulos se cortan en su intersección con el plano. El cierre de la sección sólo cubre tejido. El límite posterior reduce progresivamente la profundidad visible a 23,4 µm para despejar proyecciones de paredes más lejanas. La cara anterior sigue fija en Y = 32,5 µm.

El control autónomo comprobó 311 instantes a 24 imágenes por segundo, incluidos ambos extremos, y 3088 proyecciones de rótulos en cuatro formatos. La separación vertical mínima del recuadro con la llamada derecha fue de 59,8 píxeles. Los 34 centros de la columna estudiada entre las filas 85 y 118 coincidieron con la máscara. Al comparar los 43 264 centros del plano, el coeficiente de Dice fue de 0,9621. Esta comparación mide la concordancia entre dos representaciones de la misma segmentación.

- Capturas de Unreal con la [señal](senal.png), el [contorno estimado](contorno.png) y la [llegada a la pared](pared.png).
- [Verificación numérica](verificar_ctr2.py) con Python y NumPy. Ejecutá el archivo para cotejar la muestra y los planos originales desde la carpeta del proyecto.
- La carpeta incluye el bloque de 4 planos de 900 × 900 muestras en coma flotante de 32 bits [z606.raw](z606.raw) utilizado en esta comparación. Su procedencia y licencia se indican debajo.

## Procedencia

[Salditt, Frohn y colaboradores, 2020, Zenodo 3892637](https://zenodo.org/records/3892637), [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). [Publicación asociada](https://elifesciences.org/articles/60408). El informe local [microtomografia.json](../../../Content/Datos/Astra/microtomografia.json) documenta recorte, intensidades, segmentación y suma de verificación.
