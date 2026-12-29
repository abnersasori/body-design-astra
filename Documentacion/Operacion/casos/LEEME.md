# Cómo leer una medida y contrastarla con el modelo

Abrí **Operación**. En una etapa de caso elegí **Explorar caso** o presioná **C**. Se detiene la narración. En cada vista se muestran a la vez el modelo 3D y el estudio del paciente. El modelo usa la anatomía del atlas. En una misma publicación sí podemos comparar momentos del mismo paciente. Entre publicaciones cambian la persona, los tiempos y los datos disponibles.

## 1. Un flujo de signo negativo

Comenzá en `bypass inversion`. Fijate dónde nace la arteria torácica interna izquierda y dónde termina su injerto. La subclavia presenta una estrechez en un punto anterior a la salida de esa rama. La figura 4 de [Gong, Zhang y Wang, 2026](https://doi.org/10.3389/fcvm.2026.1766112) ubica las conexiones. La figura 1 tiene las lecturas del medidor por tiempo de tránsito, o TTFM.

Buscá la línea de cero. Una traza que cruza el eje hacia abajo indica que el flujo se invierte en ese momento respecto al sentido elegido. Una excursión breve y una **media** negativa son observaciones distintas. Seleccioná la mamaria y luego la safena antes de la reconstrucción. ¿Tienen el mismo signo? Fijate después qué cambia al llevar la entrada de la mamaria al injerto de safena. En este caso la medición arterial central superó a la de la radial izquierda en unos 30 a 40 mmHg. El hallazgo apoyó la interpretación junto con el resto de la evaluación.

| Ingreso de la mamaria | Conducto observado | Media publicada (mL/min) | Estimación del dibujo (mL/min) | Columnas interpoladas de 757 |
|---|---|---:|---:|---:|
| Original | Mamaria | −15 | −14,32 | 33 |
| Original | Safena | +107 | +109,94 | 35 |
| Unión en Y | Mamaria | +49 | +48,81 | 15 |
| Unión en Y | Safena | +72 | +73,87 | 0 |

La comparación clínica conserva los valores del equipo. La columna estimada ayuda a verificar que se está siguiendo el trazo correcto. Cada valor se refiere al conducto en el que se colocó la sonda. En una conexión en Y hay que ubicar el punto de medida antes de sumar caudales. Una suma puede contar dos veces el mismo flujo.

**Foto opcional.** En la segunda pareja de registros, elegí **Ver foto quirúrgica** solo si querés ver el campo operatorio abierto. La figura 2 pertenece al mismo artículo. El modelo señala una relación anatómica. La ubicación exacta del paciente y la cámara de la operación no se deducen de una foto aislada.

## 2. Dos imágenes y un relato posterior

En `bypass espasmo` pulsá **C**. En [Vyas, Khan y Singh, 2020](https://doi.org/10.7759/cureus.7045), la figura 2 es el ECG de las primeras dos horas. Las figuras 3 y 4 son angiografías de la misma persona. Ubicá los alambres esternales y seguí el contraste hasta la flecha publicada. Cambiar de proyección altera la apariencia, por eso se conserva la lectura cualitativa. El modelo de la capa media propone un mecanismo para el cambio de luz. Su diámetro, velocidad de cambio y posición quedan sin ajustar a la persona.

Los autores informaron que el espasmo cedió inicialmente tras la nitroglicerina. Al día siguiente reapareció la angina y persistían cambios eléctricos. Esa evolución está escrita en el informe. Ninguna de las imágenes del visor representa un segundo ECG de ese día. **Simular aparte** permite variar supuestos del circuito docente, sin convertir las imágenes en órdenes de intervención.

## 3. De la imagen al dato

En [leer.py](leer.py) la coordenada vertical aumenta hacia abajo. En los cuatro paneles, 100 mL/min equivalen aproximadamente a 46,4 píxeles. El programa comprueba esa calibración con nueve marcas del eje antes de tratar cada gráfico. Ubica la tinta azul de cada columna restando del canal azul el mayor de los otros dos canales y descontando ocho unidades. Calcula el centro vertical ponderado de los puntos con peso positivo. Resta su altura a la del cero y usa la calibración para convertir la diferencia a mL/min.

Los intervalos sin suficiente evidencia de azul se interpolan linealmente. Un extremo sin datos conserva el valor visible más próximo. [Las 3.028 columnas](columnas.csv) registran la coordenada y un indicador de trazo visible. La estimación de la media usa el intervalo visible con separación horizontal uniforme. El instrumento puede haber calculado la media en otro intervalo y con otra resolución. El eje horizontal de la figura carece de escala temporal explícita. No se derivan frecuencia, duración, sincronización con un latido ni velocidad de partículas.

La comprobación con umbrales de 4, 8 y 15 conserva los cuatro signos. Los resultados se guardan junto a las [muestras leídas](../../../Content/Datos/Astra/operacion/ttfm_lectura.json). El programa rechaza una serie que carezca de columnas, cambie la escala indicada o falle la comprobación de integridad de sus medias. En un entorno Python con Pillow y NumPy usá `python -B leer.py` para comparar la extracción y los controles contra el archivo instalado. Desde la carpeta de esta guía, `python -B fuentes.py` coteja las [referencias y sus enlaces](fuentes.json) con las huellas de los datos de Unreal.

## Procedencia

Las figuras de Gong, Zhang y Wang se utilizan bajo [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Las figuras de Vyas, Khan y Singh se distribuyen con la [atribución de la publicación](https://pmc.ncbi.nlm.nih.gov/articles/PMC7083257/). Se añaden recortes, líneas de orientación y una lectura numérica del dibujo de Gong. La [ficha de la foto](../../../Content/Datos/Astra/operacion/caso_gong.json) describe la conversión de formato. La [procedencia de los demás estudios](../../../Content/Datos/Astra/operacion/procedencia.json) identifica las fuentes originales y sus licencias. Los 27 epígrafes son explicaciones propias vinculadas a una frase de la clase.
