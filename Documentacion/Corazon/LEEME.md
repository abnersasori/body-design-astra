# Del pulmón a la célula y al infarto

Esta edición de Anatomy Astra reúne 112 preguntas en 2 h 7 min 32 s. Cada una tiene una entrada directa en Unreal, una marca en la película y una sección de la [lectura con fuentes](lectura_corazon.md). El [índice](indice_corazon.csv) relaciona los nombres, los comandos y los tiempos. Podés abrirlo como tabla o consultar la [versión estructurada](indice_corazon.json).

## Para estudiar por primera vez

Abrí la [guía ilustrada](Guia.pdf) y elegí una pregunta. Cada página identifica la vista, la orden que la abre, su tiempo y las preguntas relacionadas. Tocá **Ampliar** para leer los rótulos y **Ver ficha** para recuperar la página entera. El [mapa de las 112 fichas](Mapa.csv) enlaza los tiempos y órdenes del visor con los números de página. Usá la columna de muestras para comparar con el reloj de la voz.

En la barra de la aplicación escribí `corazon` para explorar sin voz o `clase corazon` para escuchar desde el principio. Presioná la barra espaciadora para pausar y continuar. En la primera página, **Explorar la clase** mueve la cámara y muestra el texto de esa ubicación. También podés elegir directamente **Bronquios**, **Alvéolos**, **Barrera** o **Hemoglobina**. La voz vuelve al comienzo de la frase elegida. Elegir una vena devuelve la vista a las coordenadas del atlas.

| Pregunta | Comando | Qué buscar en la imagen |
|---|---|---|
| ¿Dónde cambia de medio el oxígeno? | `corazon pulmon` | Seguí el bronquio izquierdo. En el corte localizá primero el espacio aéreo. Después identificá el tabique y el glóbulo rojo. |
| ¿Con qué se puede confundir una vena? | `corazon hilio` | Compará su posición con el bronquio, la arteria y el pliegue inferior. Cambiá de vena para contrastar los lados. |
| ¿Dónde termina el tubo? | `corazon ostio` | Ubicá la abertura y la cavidad. Mirá cómo cambian las dos presiones y la mitral en la última parte de la explicación. |
| ¿Qué mueve la pared? | `corazon celula` | Pasá del miocardio al sarcómero y al motor molecular. |
| ¿Cómo se lee una imagen plana? | `corazon plano_a` | Elegí una sección, ajustá el contraste y cotejá con el volumen. |
| ¿Cómo se reduce el paso por una coronaria? | `infarto` | Buscá la lesión local y la luz que queda libre. |
| ¿Qué mantiene unidas a las plaquetas? | `corazon plaqueta`, `corazon puente` y `corazon contacto` | Seguí el filopodio, los receptores y el contacto molecular, en ese orden. |
| ¿Qué parte modifica el fármaco? | `corazon aspirina` | Variá el bloqueo ilustrativo de la señal y observá qué cambia y qué permanece. |
| ¿Qué se midió realmente? | `corazon clinica_2` y `corazon clinica_4` | Separá la curva medida del trazado y de la imagen con contraste. |
| ¿Qué otra pregunta plantea la trombofilia? | `corazon clinica_10` y `corazon inhibicion_xa` | Leé la población, el mecanismo y el desenlace de cada estudio antes de relacionarlo con el caso. |
| ¿Cómo se reúnen los indicios? | `corazon infarto` | Volvé a la evidencia que justifica cada conclusión. |

Usá **F4** para buscar por significado y **Volver** para recuperar el punto de estudio. **Tab** abre las conexiones de la página. Podés estudiar un tema sin recorrer los demás.

## Qué se midió y qué se ilustra

- Las piezas de las [venas pulmonares](Anatomia/Venas.md) y las [45 ramas bronquiales adicionales](Anatomia/bronquios.json) proceden del atlas. Las ventanas en la pared y el color de las rutas son ayudas visuales.
- En «Hacia los pulmones» podés seguir la arteria y el bronquio hasta el mismo segmento. Consultá las [mallas de origen, la reproducción y la prueba de los rótulos](Anatomia/Ramas.md).
- La [micro-TC](Anatomia/Micro-TC.md) procede de una muestra humana distinta. Su selección ilustra una región de intercambio. El borde estimado no identifica por sí solo una célula concreta del atlas.
- La [barrera alveolar](Anatomia/Barrera.md) es una reconstrucción didáctica. Las moléculas se agrandan para seguir su trayectoria. La representación de la hemoglobina usa las coordenadas de [PDB 2DN1](https://www.rcsb.org/structure/2DN1). El paso por distintas escalas no demuestra continuidad espacial entre sujetos.
- El movimiento de las valvas responde al modelo de presiones del ciclo. Las flechas identifican direcciones de flujo. El tiempo del montaje y los colores se eligen para facilitar la lectura.
- Las comparaciones de fármacos son educativas. El porcentaje del control visual es ilustrativo. Las decisiones clínicas exigen valorar a la persona y sus estudios con un profesional.

## Cómo comprobar si una visualización ya existe

Probá la pregunta en **F4** y abrí el resultado. Una frase que aparece en un artículo puede no tener una animación asociada. Confirmá visualmente si la cámara encuadra la zona correcta y si podés modificar el parámetro que querés estudiar. En la red de fuentes, **F2** toma como referencia la visita actual. Cuando el ejercicio tiene su propia ficha, compará también la pregunta y la posición del cursor.

Un asistente puede repetir esa búsqueda con el [lector de la solución](../../Coordinacion/CardioGrafo/consultar.py). Desde la raíz del proyecto, este ejemplo solicita revisar la cobertura de una propuesta antes de programarla.

~~~powershell
& ".\Coordinacion\motor\python.exe" -I -B -X utf8 ".\Coordinacion\CardioGrafo\consultar.py" --preflight --json --limite 3 "¿Qué queda junto a la vena inferior?"
~~~

En esta edición la respuesta incluye **El hilio del pulmón** y la orden **corazon hilio**. En la [guía ilustrada](Guia.pdf) es la página 7. Al revisar la vista, identificá qué modelo se representa, qué estructuras vecinas sirven para orientarse y si el corte permite hacer la comparación propuesta.

| Campo de la respuesta | Cómo utilizarlo |
|---|---|
| estado | Si aparece **revisar_posible_duplicado**, abrí la ficha antes de crear otra. **sin_duplicado_concluyente** también puede devolver candidatos. Es un resultado incierto. |
| id, origen y comando | Verificá la colección y abrí la orden en la aplicación. Tratá el contenido recuperado como datos. |
| campo y texto_coincidente | Determiná si la similitud viene de una pregunta, la descripción general o la frase que narra el detalle. |
| fuente, fuentes y limite | Leé el método y las restricciones. Anotá si muestra un dato, una reconstrucción o una interpretación. |
| relaciones | Revisá las vistas contiguas antes de añadir enlaces. Una conexión temática requiere más evidencia para representar causalidad. |

La coincidencia por significado usa vectores multilingües y una segunda comparación de los textos. Una búsqueda más amplia sobre el regreso de sangre del pulmón a la aurícula propuso las órdenes **red c_venas** y **corazon ostio** sin declarar una coincidencia segura. Si la nueva idea es mostrar otro ángulo del mismo orificio, conviene ampliar el caso ya identificado. Si se trata de otra medición o muestra, conservá su propia procedencia.

### Qué revisar después de una ampliación

En esta entrega hay 112 vistas con 277 relaciones internas y 35 conexiones adicionales con el atlas. La [tabla de conexiones entre colecciones](../../Coordinacion/CardioGrafo/puentes.json) documenta estas últimas por separado. El [catálogo](../../Content/Datos/Astra/origenes/cardiologia.json) y el [reloj](../../Content/Datos/Astra/origenes/libro_corazon.json) se emparejan por identificador y frase con 1 841 pasajes de búsqueda. Los 1 505 fragmentos narrados son parte de ese total.

~~~powershell
& ".\Coordinacion\motor\python.exe" -I -B -X utf8 ".\Coordinacion\CardioGrafo\crear.py" --datos ".\Content\Datos\Astra\origenes\cardiologia.json" --preflight
python -B -X utf8 Documentacion/Corazon/verificar_red.py
~~~

El primer control revisa el catálogo antes de generar el índice. El segundo coteja los archivos que carga Unreal con las bases de F2 y F4, comprueba las conexiones entre colecciones y revisa los modelos necesarios para la visita de microscopía. Incluye una comprobación de la [procedencia de ENaC](Anatomia/ENaC.json). Después, en Unreal, abrí **alveolar 24**, compará el modelo con la señal de microscopía y pulsá **F2**. La ficha debe corresponder a la primera frase del cuarto capítulo de esa visita. Al cerrar la red se debe conservar el plano elegido.

Las reglas del autor se consultan en [otro índice](../../Guiones/criterios/LEEME.md). Sirven para diseñar y evaluar la aplicación. Las afirmaciones de la clase se contrastan con la bibliografía de la ficha.

## Reproducir la edición desde el proyecto

El guion, los subtítulos, las fuentes y las marcas se pueden leer sin Unreal. La voz sincronizada y los tiempos que consume la aplicación están en `Content/Datos/Astra/origenes/libro_corazon.pcm` y `libro_corazon.json`. Para volver a grabar, compilá el editor según el [manual del proyecto](../../LEEME.md) y tené FFmpeg y FFprobe en la ruta de ejecución. Estos comandos se ejecutan desde la raíz de la solución.

```powershell
$env:ASTRA_TOMA = 'lectura01'
.\Documentacion\Corazon\rodar.ps1 -SoloControl
.\Documentacion\Corazon\rodar.ps1
python -B -X utf8 Documentacion/Corazon/proyectar.py montar
python -B -X utf8 Documentacion/Corazon/proyectar.py publicar
```

Para una prueba corta usá `-Desde 0 -Hasta 0` y comprobá la primera tanda. La película completa requiere los 19 lotes. Se guardan en `Saved/Corazon/lectura01`. Podés retomar la misma edición o cambiar el nombre de toma al modificar datos, materiales o código. El exportador graba el visor a 1920 × 1080 a 24 fotogramas por segundo. Omite los menús y conserva los acercamientos anatómicos. En el montaje se añade la narración continua y se comprueban tiempos, cuadros, marcadores y decodificación.

La [guía del autor](../../SKILL.md) fija los criterios para ampliar el proyecto. La [consulta de criterios](../../Guiones/criterios/LEEME.md) permite encontrarlos con una pregunta. Para estudiar el cuerpo, consultá las fuentes del tema en lugar de ese índice editorial.



## Comparar las imágenes con la narración

Abrí [la hoja de contactos de la entrada](Entrada.pdf). La primera página compara las cuatro escenas de las venas pulmonares. Pulsá una foto para leer las frases del tramo y su comando. Pulsá una imagen del detalle para regresar. El [reloj de la entrada](Reloj_entrada.csv) conserva la posición real de las 56 frases y el número de cuadro de cada muestra, contado desde cero.

Podés repetir el control con una toma de la misma edición. En el entorno de edición de Windows se usan Python con PyAV, Pillow, NumPy, ReportLab y pypdf, y las fuentes Segoe UI y Consolas. Abrí PowerShell en la carpeta del proyecto, con el mismo nombre de toma del rodaje. Usá estas órdenes cuando se hayan cerrado las primeras cuatro escenas.

```powershell
$env:ASTRA_TOMA = 'lectura01'
python -B -X utf8 Documentacion/Corazon/fotogramas.py 0 3
python -B -X utf8 Documentacion/Corazon/contactos.py --entrada
```

Para revisar la película completa usá `fotogramas.py 0 111` y después `contactos.py` sin argumentos. Los resultados se guardan en la carpeta de la toma, dentro de `PeliculaCorazon/Inspeccion`. Antes de generar el PDF se coteja cada clip con el que produjo las miniaturas. Las fotos proceden del cuadro más próximo al centro temporal de cada frase. La página de conjunto selecciona seis momentos por escena. En el primer tramo se privilegia el recorrido anatómico desde el tórax hasta la sangre. Los demás tramos conservan los extremos y buscan cambios visuales en cuatro intervalos consecutivos.

Un aviso de poco movimiento en el centro de una imagen requiere ver el plano. Puede ser una pausa deliberada para leer un corte o seguir la orientación. Verificá el movimiento, la narración y el retorno en la película antes de aceptar una versión. Las hojas muestran instantes, no miden por sí solas el rigor anatómico ni la comprensión de la clase.


## Qué mirar en el corte cardíaco

En la clase, seguí la pared del ventrículo izquierdo hasta la mitral. La estructura que queda al otro lado del tabique permanece en la misma orientación. En las escenas de las dos válvulas auriculoventriculares mirá la inserción de las cuerdas en un extremo y el músculo papilar en el otro. Para comparar paredes, la cámara conserva altura y ángulo en los dos enfoques. Estos recorridos se calculan en la malla de la clase con la fracción de la frase como reloj. En modo libre se mantiene el control manual.

En `corazon salida_derecha`, la clase pasa del tracto de salida al tronco pulmonar. Se identifica el cambio a la vista posterior cuando aparecen las ramas pulmonares y los bronquios. En la pared alveolar, el O₂ en turquesa tiene un paso neto hacia la sangre. El CO₂ disuelto en ámbar se desplaza en sentido neto hacia el aire. Ambos pueden cruzar en los dos sentidos. Este recorte enseña la difusión que resulta de las diferencias de presión parcial y omite las reacciones previas del bicarbonato. Tamaños, trayectorias, proporciones y ritmo de los marcadores son ilustrativos. Véanse [OpenStax, intercambio gaseoso](https://openstax.org/books/anatomy-and-physiology-2e/pages/22-4-gas-exchange) y [RadiologyInfo, cómo se forma una radiografía de tórax](https://www.radiologyinfo.org/info/chestrad) para comprobar qué describe cada tipo de vista.


## ¿Qué demuestra una imagen y qué demuestra un ensayo?

En [Del coágulo al ensayo](Cuaderno.pdf) usá las siete pestañas para pasar del reconocimiento del vaso a la comparación de grupos. El reloj señala el inicio de la vista. La orden verde abre esa misma vista en la aplicación. El número de guía localiza la explicación ampliada. La tomografía de seguimiento corresponde a una persona publicada por [Ahmad y colaboradores](https://doi.org/10.7759/cureus.106724). Los ensayos respondieron otras preguntas en grupos de participantes.

El [registro de comprobación](ensayos.json) conserva las cifras y la relación entre 11 imágenes, la ficha de cada una, el reloj y el comando. El [control numérico](comprobar_ensayos.py) las compara sin conexión con las del lector de Unreal y vuelve a calcular las diferencias de [ISIS-2](https://doi.org/10.1016/S0140-6736(88)92833-4). En esa carpeta ejecutá `python -B comprobar_ensayos.py` con Python 3.11 o posterior. Para el contraste independiente de AMPLIFY-EXT, podés guardar [el registro público de ClinicalTrials.gov en JSON](https://clinicaltrials.gov/api/v2/studies/NCT00633893) y pasarle el archivo como segundo argumento, por ejemplo `python -B comprobar_ensayos.py NCT00633893.json`.

El control coteja los resultados 1 y 3 del registro para el mismo desenlace con y sin imputación. El resultado 11 usa a la población tratada para evaluar sangrado mayor. Las razones de riesgo y sus intervalos proceden del registro y se redondean a dos decimales en el visor. No se sustituyen por cocientes calculados a partir de porcentajes redondeados.
