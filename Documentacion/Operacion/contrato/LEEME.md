# Contrato docente de Operación

La edición 1.3.0 describe el bypass de la torácica interna izquierda a la descendente anterior con el corazón latiendo y sin circulación extracorpórea. Permite leer las quince cifras del laboratorio y consultar tres lecciones sin abrir Unreal. La tercera, sobre abdomen y respiración, es un caso independiente. Los ejemplos sirven para aprender a interpretar los datos y carecen de valor prescriptivo.

| Para consultar | Campo de [pasos.json](pasos.json) |
|---|---|
| Las 45 etapas y los 10 desvíos de Operación | `pasos` y `navegacion` |
| Las seis vistas, las 15 celdas y las órdenes del laboratorio | `conexiones` |
| Qué significa cada cifra, dónde se calcula y qué otras cifras la utilizan | `conexiones.puntero` |
| Las ocho entradas independientes de F5 y su cálculo | `calculo` |
| Las seis entradas de F6, el acoplamiento y cinco ensayos | `calculo_f6` |
| La práctica guiada de F5 con 33 frases y sus relojes propios | `practica` |
| La lección vinculada de F6 con 37 frases, el corte y la curva de volumen del VI | `vinculo` |
| Las 32 frases de F7, cuatro tomas del estudio y dos hipótesis de ventilación | `abdomen` |
| Ocho entradas de C a las imágenes de Gong y Vyas, más el apoyo de heparina | `casos` |
| Dos entradas de C a las cohortes de Halfwerk y REQUEST y nueve comparaciones del circuito | `comparacion` |

## Empezar por una ficha

Abrí [pasos.json](pasos.json) o ejecutá estos comandos en la carpeta del contrato con Python 3.10 o posterior. Solo se usa la biblioteca estándar.

```powershell
python -B generar.py --paso registro
python -B generar.py --paso aporte
python -B generar.py --practica 7
python -B generar.py --instante 3.83
python -B generar.py --vinculo 23
python -B generar.py --instante-vinculo 222
python -B generar.py --manual F6 --barra op.var.perdida=0.5 --reloj 0.19
python -B generar.py --manual F6 --cifra condiciones_pulmonares
python -B generar.py --abdomen 11
python -B generar.py --instante-abdomen 100
python -B generar.py --manual F7 --barra op.var.mezcla=0.5
python -B generar.py --rutas
python -B generar.py --comprobar
python -B pruebas.py
```

El primer comando devuelve la ficha completa de `registro` en UTF-8. Es una buena prueba para un visor. La pérdida de señal deja una lectura desconocida mientras el circuito aún calcula el caudal de cada rama. El segundo muestra cómo una hipótesis independiente sobre el volumen por latido permite calcular el aporte global de oxígeno.

Para reconstruir [pasos.json](pasos.json), ejecutá `python -B generar.py`. Solo se reescribe ese archivo una vez superadas las comprobaciones. La opción `--comprobar` vuelve a generar la edición en memoria y detecta cambios sin escribir. La opción `--paso` también trabaja en memoria. Para otra comprobación independiente, el siguiente comando funciona en PowerShell 7.6 con el [esquema JSON](contrato.schema.json) local de la edición 2020-12.

```powershell
Test-Json -LiteralPath ./pasos.json -SchemaFile ./contrato.schema.json
```

## Cómo reconstruir la navegación

Hay 45 fichas. La lista `navegacion.principal` contiene las 26 obligatorias en seis grupos. Las otras 19 se reparten entre los diez desvíos de `navegacion.desvios`. El recorrido documental intercala los desvíos donde nacen. El botón Siguiente respeta la secuencia activa. La reproducción automática se detiene al final de una secuencia. La portada y las dos lecciones de Conexiones quedan fuera de los 45 destinos.

| Origen | Entrada del desvío y pasos sucesivos | Continuación del principal al regresar |
|---|---|---|
| `sonda` | `ventana` | `plano` |
| `latido` | `segmento` | `linea` |
| `sensor` | `registro` | `lectura` |
| `lectura` | `origen` | `control` |
| `lectura` | `competencia` | `control` |
| `lectura` | `resistencia` | `control` |
| `lectura` | `mediciones` → `externa` | `control` |
| `lectura` | `inversion` → `relectura` | `control` |
| `vigilancia` | `espasmo` → `capa_media` → `moleculas` → `distension` → `nitrato` → `reevaluacion` | `recuperacion` |
| `vigilancia` | `aporte` → `pulmon` → `rinon` | `recuperacion` |

- El identificador estable es `id`. Para `registro`, el comando de apertura directa es `bypass registro`, el capítulo nativo es `by_registro` y el salto dentro de la aplicación usa `op.ir.registro`. El orden de almacenamiento y la posición en la ruta parten de cero. La portada ocupa el índice interno cero en el visor.
- Al abrir un desvío desde el mapa o el menú, `op.ir.` apila una captura de la vista de origen. Las transiciones con `op.sig` dentro de la rama conservan esa captura. El último `op.sig` devuelve el control a la vista anterior. En el final del recorrido principal abre el mapa. La continuación de la tabla corresponde a un nuevo avance tras el regreso al principal.
- El menú de una rama ofrece las opciones de su padre, incluida la propia entrada. Un salto entre ramas guarda primero la vista actual. `op.volver` recupera el registro más reciente de la pila. Al entrar directamente sin historial se utiliza el padre al inicio. `op.desvios` en `dos_vias` lleva a `lectura`.
- La lista `navegacion.estado.registro` enumera los campos de `Guardar`. Incluye la posición de lectura, la cámara, los mandos y la referencia de comparación. Se describen los nombres de esos campos sin exportar tiempos. La vuelta de Fisiología y Anatomía pasa por `op.retorno`. Conexiones guarda otra captura y sale con `op.red.cerrar`.
- Los controles de la ficha tienen el alcance de su panel. `op.atlas.0` usa la **posición local** de la pieza en `escena.anclas`. Su identificador anatómico está en el campo `id` de esa ancla. `op.fuente.0` copia el enlace de la primera referencia. `vinculo.destino` conserva el comando de Fisiología.

## Leer las fichas

| Campo | Interpretación |
|---|---|
| `referencia`, `escena` | Hito de orientación, modelo, panel y piezas de anatomía. El modelo y su fase se leen juntos. |
| `entrada.contexto` | Situación inicial declarada en el guion. |
| `entrada.local`, `entrada.sistemica` | Entradas cuantitativas disponibles en la vista. Un estado `desconocido` usa una lista de variables vacía. El esquema puede seguir explicando una relación anatómica. |
| `accion`, `instrumento` | Cambio mostrado, elemento empleado y significado de su señal. Algunas escenas usan un diagrama o un corte como referencia. |
| `observacion`, `limite`, `pendiente` | Qué se ve, a quién corresponde, en qué momento relativo y qué evidencia falta. |
| `datos_fisicos` | Magnitudes disponibles con unidad, condición de comparación, procedencia y valor. Una lista vacía indica que la ficha no aporta cifras físicas. |
| `bloques_calculo`, `conexiones` | Partes del cálculo reutilizadas por la vista y acceso independiente al ensayo de F5. |
| `navegacion`, `estado_guardado` | Transiciones, desvíos disponibles y destino de respaldo si falta historial. |
| `fuentes`, `observacion.medios` | Fuentes del paso y archivos realmente presentados. El índice global de medios contiene figura, autoría, licencia, transformaciones y huellas. |

El guion y la presentación conservan sus propios campos. En `motor/AstraOperacionVista.cpp`, `segmento` alterna entre los modos 10 y 11, `resistencia` usa el 3 aunque declara la fase 2 y `reevaluacion` usa el 16 aunque declara la fase 5. `modos_visibles` conserva las excepciones. El cambio de fase de una representación no produce una medición.

### Interpretar un valor ausente

Una magnitud puede tener un número, un intervalo o carecer de ambos. La unidad `1` representa una razón adimensional. El valor numérico cero conserva su significado físico. Estos casos exigen una presentación distinta.

| Estado | Ejemplo |
|---|---|
| `desconocido` | El sensor de `registro` no aporta el valor oculto. La curva de referencia sigue disponible como cálculo independiente. |
| `indefinido` | El índice de pulsatilidad de `origen` carece de una media positiva suficiente en el estado alterado. |
| `publicado` con intervalo y valor nulo | La diferencia entre presión central y radial de Gong está descrita mediante un intervalo aproximado. |
| `publicado` con valor y cuartiles | Halfwerk y REQUEST comunican una mediana con dispersión entre los cuartiles primero y tercero. |

Las fuentes de magnitudes son claves de la lista local `fuentes` o rutas del proyecto con un localizador después de `#`. Los datos de grupo, los resultados ajustados y el circuito interactivo ocupan filas distintas. La referencia de Halfwerk tiene 50 personas y la de REQUEST tiene 212 injertos. La prueba de ajuste usa sus propias condiciones, distintas de las de la simulación interactiva.

Los medios conservan su identidad. El video de Jan, la lámina de Torre y Pirri y el atlas son independientes. Las proteínas 4FR8, 6JT2 y 4Z07 proceden de experimentos distintos. Ninguna imagen de la persona del caso mide el mensajero intracelular.

## Lectura C y materiales de apoyo

En ocho etapas, `C` abre el lector y deja la voz en pausa. Cada entrada en `casos.accesos` indica el paso inicial según la frase. Las flechas recorren las cuatro vistas del caso. `C` o `Esc` devuelve la referencia guardada. `F5` abre un experimento con datos propios. Ninguna medida publicada se convierte en un mando del laboratorio.

```powershell
python -B generar.py --caso relectura
python -B generar.py --columna 2 378
python -B generar.py --caso reevaluacion
python -B generar.py --caso heparina
python -B generar.py --epigrafe pdb_1tb6_1
```

**Gong.** En [el estudio](https://www.frontiersin.org/journals/cardiovascular-medicine/articles/10.3389/fcvm.2026.1766112/full), la figura 1 contiene los trazos y las medias publicadas. La figura 4 sitúa la unión en Y, con un círculo de referencia por panel en la aplicación. En `inversion` aparece a partir de la frase 6 y en `relectura`, hasta la frase 3 inclusive. Las frases y los índices empiezan en cero.

| Paso de C | Botón | Serie en el archivo | Punto y momento | Media publicada en mL/min |
|---|---|---|---|---:|
| 0 | 1 | 0 | Mamaria al inicio | −15 |
| 1 | 2 | 2 | Safena al inicio | 107 |
| 2 | 3 | 1 | Mamaria después | 49 |
| 3 | 4 | 3 | Safena después | 72 |

`--columna 2 378` consulta la columna central del trazo posterior de la mamaria. Cada una de las 757 columnas por serie representa una posición del dibujo. `interpolada` identifica las zonas sin tinta suficiente, con interpolación interior o extensión del extremo más próximo. El eje horizontal carece de escala temporal. La media estimada del dibujo puede diferir del valor publicado. Sumar ramas de la unión en Y sin ubicar la sonda puede contar un mismo caudal dos veces. `R` vuelve hacia atrás en el dibujo y deja la primera lectura en pausa.

La **fotografía de la figura 2** de Gong requiere una elección expresa dentro de C en el paso 2 o 3. Queda fuera de la película y de los medios ordinarios del recorrido. Las consultas devuelven metadatos y textos sin mostrar la fotografía.

**Vyas.** [El otro caso](https://pmc.ncbi.nlm.nih.gov/articles/PMC7083257/) compara dos angiografías. El ECG que reaparece en la evolución corresponde a las primeras dos horas. La evolución posterior procede del relato. `R` regresa a la primera angiografía. La pared animada ilustra el cambio de calibre y carece de ajuste individual.

**Heparina.** La consulta informa sobre dos apoyos de la etapa, sin abrir C. Las frases 2 y 3 muestran la [estructura 1TB6](https://www.rcsb.org/structure/1TB6), un complejo estático con mimético SR123781 y trombina S195A inactiva. Las frases 4 a 6 ilustran el detector magnético del tiempo de coagulación activado. El resultado individual permanece desconocido. Las referencias añadidas se copian con `op.fuente.3` y `op.fuente.4`.

`casos.materiales` identifica nueve recursos por procedencia y huella. `casos.epigrafes` remite a 27 textos mediante la etapa, la frase y el localizador en `casos/fuentes.json`. Para leer uno con su fuente, usar `--epigrafe`. Estos textos de apoyo mantienen los 45 pasos y sus desvíos.

## Comparar el circuito con datos de grupo

En `bypass mediciones` y `bypass externa`, pulsá **C** para detener el relato y abrir la comparación. La sonda del dibujo rodea el injerto. Primero leé el caudal de esa vía y después mirá qué aporta la coronaria nativa a la región. El punto sobre la curva representa un instante del ejemplo simulado. Las cifras de los artículos resumen grupos.

### Qué se midió

| Orden | Serie y condición | Caudal Q en mL/min | Pulsatilidad PI | Fracción diastólica DF |
|---|---|---:|---:|---:|
| 1 | Halfwerk, vía interrumpida | 30 [22–41] | 2,1 [1,7–2,5] | 73 ± 6,0 % |
| 2 | Halfwerk, vía abierta | 20 [14–30] | 3,0 [2,2–4,0] | 73 ± 6,5 % |
| 3 | Leviner, registro REQUEST | 26 [17–36] | 2,4 [2,0–3,1] | 74 [69–78] % |

Los corchetes indican los percentiles 25 y 75 alrededor de una mediana. El signo ± acompaña la media con su desviación estándar. **El tamaño de la muestra depende de la medida.**

* [Halfwerk y colaboradores, tabla 2](https://doi.org/10.1111/jocs.16103) registraron las dos condiciones en las mismas 50 personas. La medición con la vía interrumpida fue la primera. La diferencia de las medianas, 30 − 20 = 10 mL/min, describe el grupo. No revela el cambio de cada persona.
* [Leviner y colaboradores, tabla 3](https://pmc.ncbi.nlm.nih.gov/articles/PMC9579515/#tbl3) informaron 212 injertos simples de torácica interna izquierda a descendente anterior en la columna sin bomba para Q y PI, y 193 para DF. El contraste externo representa ese grupo con la vía nativa abierta como supuesto del modelo.

### Qué aprendió el modelo

La presión arterial media de 66 mmHg y la frecuencia de 63 latidos por minuto proceden de la media y la mediana de Halfwerk, respectivamente. Se usan para los nueve ejemplos. Las tres variantes conservan la misma presión y frecuencia.

1. **Sin ajuste** mantiene las conductancias iniciales del modelo. La conductancia expresa el caudal por unidad de diferencia de presión.
2. **Ajuste de caudal** usa dos conductancias elegidas para reproducir las dos medianas de Q de Halfwerk. Ver 30 y 20 mL/min comprueba que se consiguió el ajuste. PI y DF quedaron fuera de ese cálculo.
3. **Con compresión** conserva las conductancias ajustadas. El volumen que almacena el lecho depende ahora de la presión interior menos la exterior. La contracción puede expulsar líquido almacenado. Esta variante se probó sin volver a ajustar las conductancias.

Para comprobar qué ocurre fuera del grupo de ajuste, elegí **REQUEST**. Las tres variantes dan 23,99, 20,00 y 19,75 mL/min frente a la mediana de 26. Con compresión, PI llega a 2,37 y se acerca a 2,4. A la vez, el modelo concentra el 89,97 % del volumen que avanza en la diástole, frente a una mediana publicada del 74 %. Las definiciones del monitor y del modelo pueden diferir. Una coincidencia en PI deja abiertas las diferencias de Q y DF.

### Cómo recorrerlo

`mediciones` empieza con la vía abierta y `externa`, con REQUEST. Ambas entradas arrancan en el plano Dos vías con el ajuste de caudal y la fila Q seleccionada, desde el primer instante y en movimiento. Los índices de los comandos empiezan en cero. La tabla ordena las condiciones como aparecen de izquierda a derecha. Las teclas numéricas eligen la variante.

| Acción de la aplicación | Efecto en el lector |
|---|---|
| `op.estudio.abrir` | C o el botón del paso conserva el instante de la película. La consulta `--comparar` abre la misma referencia. |
| `op.estudio.paso.0`, `.1`, `.2` o `op.estudio.anterior` y `op.estudio.siguiente` | Elegir la condición o recorrerlas con las flechas. |
| `op.estudio.variante.0`, `.1`, `.2` | Las teclas 1, 2 y 3 eligen las variantes en el orden anterior. La curva continua muestra la elegida. Si la variante es distinta del ajuste, la discontinua indica el ajuste de caudal. |
| `op.estudio.medida.0`, `.1`, `.2` | Pulsar las filas de Q, PI o DF para cambiar la explicación. DF resalta el volumen que avanza en diástole. |
| `op.estudio.detalle`, `op.estudio.pausa` | D alterna Dos vías y Sonda. La barra espaciadora detiene y reanuda el reloj. Cambiar de vista, variante o condición mantiene la fase y la pausa. |
| `op.var.secuencia` | Arrastrar entre 0 y 1 y detener el reloj en esa fase. El ciclo completo corresponde a 60/63 s simulados y dura 360/63 s en pantalla. |
| `op.estudio.volver` | R rebobina en 0,85 s y recupera la condición de entrada, la variante ajustada, Dos vías y Q en el primer instante en pausa. Si la fase es inferior a 0,005, el retorno es inmediato. |
| `op.estudio.copiar` | Recuperar la referencia de la serie. La consulta devuelve su enlace sin escribir en el portapapeles. |
| `op.estudio.salir`, `op.estudio.red` | C o Esc devuelve al instante guardado. F5 abre Sensor en un experimento aparte con sus propios valores. |

```powershell
python -B generar.py --comparar mediciones
python -B generar.py --comparar mediciones --accion op.estudio.paso.0 --avanzar 1
python -B generar.py --comparar externa --accion op.estudio.variante.2 --barra op.var.secuencia=0.35 --accion op.estudio.detalle --accion op.estudio.medida.2
python -B generar.py --comparar externa --accion op.estudio.variante.0 --avanzar 2 --accion op.estudio.volver --avanzar 0.85
python -B pruebas_comparacion.py
```

Cada consulta [reproduce las acciones en orden](comparacion_docente.py). Leé `condicion.publicado` con el tamaño y el estadístico de cada medida. `ciclo.calculado` resume la onda y `instante.simulacion` ofrece el flujo de cada vía y la suma en el punto del reloj. `ciclo.diferencia` resta el valor central publicado al simulado. Para DF la diferencia se expresa en puntos porcentuales. Tras salir, la consulta informa el destino y conserva la última lectura para examinarla sin intervenir en la sesión de la aplicación.

### Qué muestra la narración

`--narrado` lee los segundos desde el comienzo de la etapa. El reloj de `--comparar` pertenece a la copia que abre C. Para comprobar la diferencia, consultá el primer instante de `mediciones` en ambos modos.

```powershell
python -B generar.py --narrado mediciones --reloj 0
python -B generar.py --comparar mediciones
python -B generar.py --narrado externa --reloj 0
python -B generar.py --comparar externa
```

En `mediciones` la narración empieza con la vía interrumpida y la abre durante la segunda frase. Al llegar a la frase de índice 5, se seleccionan la sonda y PI. En `externa` empieza con la sonda, destaca PI en la frase de índice 3 y muestra la variante sin ajuste en la de índice 4. Después recupera el ajuste de caudal. C siempre comienza con la variante ajustada, Dos vías y Q. Volver a la etapa conserva la imagen narrada en su propio instante.

`comparacion.narracion.tramos` guarda los intervalos de frase de `SincronizarEstudio` con final excluido. El umbral entre las condiciones de Halfwerk se lee del código de la aplicación. La posición local suma el índice de frase desde cero y su fracción ya reproducida. Las marcas de tiempo y los textos permanecen en `operacion/recorrido.json`. La consulta los resuelve al leer, y devuelve el instante de la curva, la medida seleccionada y la fuente.

### Cómo verificar el contraste

En `comparacion`, cada par de índices `condicion` y `variante` identifica una de las nueve filas de `resultados`. Las tres filas de REQUEST reutilizan los mismos ciclos que la vía abierta. Los seis ciclos distintos apuntan a `calibracion/ciclos_simulados.csv` por modelo y estado de la vía. `tablas` conserva las huellas de los siete CSV. El programa lee las fuentes del ensayo estático sin compilarlo.

Las [pruebas de grupo](pruebas_comparacion.py) contrastan los denominadores con las publicaciones, el reloj de 200 muestras por ciclo y el balance entre los vasos y el reservorio. Q usa el promedio con signo. PI divide el recorrido entre máximo y mínimo por ese promedio. Para DF se integran segmentos lineales de flujo positivo entre el cierre aórtico y el siguiente cierre mitral y se divide por el avance del ciclo. Un segundo cálculo separa los cruces por cero y los límites de cada fase. Las curvas son simulaciones educativas y carecen de umbrales de tratamiento.

## Separar el cálculo de la navegación

El grafo en `calculo` corresponde al ensayo independiente de **Conexiones**. Los mandos y las constantes declaran los puertos iniciales. Los bloques se leen en el orden de la lista. Cada puerto tiene un único productor. La interfaz puede incluir enlaces de ida y vuelta sin introducir ciclos en este cálculo.

1. El radio relativo determina la conductancia del tramo ideal y la contribución del puente. La conductancia relativa se expresa como razón. Convertirla en un porcentaje de estenosis sería incorrecto.
2. El solucionador coronario recibe las dos fuentes y sus condiciones de contorno. Resuelve conjuntamente el estado periódico del reservorio. La entrada regional es la suma con signo de las ramas. El almacenamiento permite que difiera de la salida instantánea.
3. El gasto se obtiene a partir del volumen sistólico y la frecuencia. El contenido arterial y el gasto alimentan el cálculo de aporte de oxígeno. La presión pulmonar necesita además la presión auricular y la resistencia. El gradiente renal usa las presiones arterial y venosa. Ninguno de estos cálculos recibe la lectura del sensor del puente.
4. El sensor decide qué lectura está disponible para el observador. Guardar, ocultar, comparar y recuperar la señal son acciones del visor. El ejemplo no gobierna dispositivos.

En la gráfica local, `op.var.presion` controla directamente la presión de origen. En F5, `op.var.diferencia` controla la diferencia **origen menos aorta**. El panel presenta la resta inversa después de aplicar el límite. El signo importa al reproducir la conversión. Las cotas del modelo son dominios de los controles educativos.

En el modo libre de F5, `op.red.guardar` conserva la referencia. `op.red.senal` cambia la disponibilidad de la lectura. `op.red.volver` recupera el estado guardado. `op.red.base` restablece los supuestos de la red. En la práctica guiada, `op.red.volver` reinicia el relato.

## Entrar en el laboratorio y conservar la referencia

**Desde una etapa**, F5 abre Conexiones. `pasos[i].conexiones.panel` indica el foco inicial. El orden visual es Dos vías, Sensor, Calibre, Cuerpo, Pulmón y Riñón. Sus sufijos en `op.red.ver.` son 0, 5, 1, 2, 3 y 4 respectivamente. Los registros `sensor` y `registro` entran directamente en la sonda. El control de Dos vías conserva el sufijo 0.

`conexiones.entrada_f5.reglas` detalla qué valores se importan desde cada etapa. Por ejemplo, la gráfica transforma la presión de origen en `delta` restando la presión aórtica. El paso `pulmon` comienza con un volumen sistólico de `5000 / 75` mL por latido y toma la presión auricular del ensayo. Al abrir la guía se crean las condiciones propias del laboratorio, con 70 mL por latido. Los mandos de `--manual F5` se aplican sobre esta base general.

**Desde el buscador del cuerpo o F4**, buscá «conexiones» y abrí la lección de laboratorio. El capítulo es `by_laboratorio` y su comando es `bypass laboratorio`. También se accede desde Conexiones con `op.red.demo`. La lección corre en F5. Para ensayar los valores del instante actual, elegí **Explorar este instante**. El botón pausa la voz y el latido, conserva la señal, el plano, los mandos, la fase y los trazadores. Ahora se puede usar F6.

| Acción | Durante la guía | Durante el ensayo libre |
|---|---|---|
| F5 | Regresa al paso previo o abre `lectura` si falta una captura | Cierra primero los supuestos si están abiertos y después regresa |
| F6 | El estado guiado continúa | Alterna los dos modelos |
| F7 | Visita el caso de abdomen y pulmón | Visita ese caso cuando las notas están cerradas |
| R | Vuelve al segundo cero de la guía | Recupera la referencia del modo actual en 1,46 s |
| Pausa | Actúa sobre la reproducción de la lección | Detiene o reanuda el reloj del latido |
| Volver al ejemplo | Las flechas cambian de frase | Tras explorar vuelve al inicio de la frase, con las condiciones del guion |

La referencia inicial de la guía tiene reloj y trazadores en cero. Al explorar una frase se conserva esa referencia, aunque la vista muestre otro instante. Para fijar el instante explorado, usá `op.red.guardar`. En modo libre, `op.red.base` conserva la referencia aunque vuelva a los valores iniciales. La tecla R compara el resultado recuperado con el ensayo que se acaba de abandonar.

Al alternar por primera vez se crean los valores iniciales del otro modo y se activa el sensor. El reloj y los trazadores parten de la posición actual. En cambios posteriores se recuperan por separado los mandos, el estado del sensor, la referencia, la comparación, el reloj y las marcas de cada modo. Ambos comparten la pausa y el foco. El corte se restituye al regresar a F6 si el foco compartido sigue en Cuerpo. Si hay un retorno en curso, el motor lo completa antes de alternar.

En modo libre las vueltas duran 1,46 segundos de pantalla. Si el reloj actual dista como máximo dos ciclos del guardado, el programa interpola directamente el tiempo y los trazadores. Si la distancia es mayor, conserva el sentido y la fase de uno a dos ciclos finales del ensayo abandonado. Al terminar vuelve a la posición exacta que se guardó.

### Consultar y fijar una cifra

En la exploración libre de F5 y F6, el puntero resalta una cifra en ámbar, sus antecedentes en azul y sus consecuencias en verde agua. El rótulo explica qué representa, muestra la cuenta asociada y especifica su límite. La caja de un dato y su cuenta de apoyo pueden mostrar magnitudes diferentes. Por ejemplo, la del radio local explica la conductancia del tramo. Señalar una cifra conserva la cámara y los resultados.

Un clic fija la cifra y, si pertenece a otro foco, cambia de plano. En el mismo foco conserva el acercamiento y el corte. Las flechas recorren las tres columnas de cinco filas y se detienen en el borde. `Enter` fija la cifra bajo el puntero o la primera cuando ninguna está señalada. Otra pulsación de `Enter`, `Esc`, un segundo clic en la misma cifra u `op.red.soltar` la liberan. Si el puntero sigue sobre una cifra, su explicación puede seguir visible. La cifra fija se conserva al alternar modos y al regresar de una visita a F7.

La clave `conexiones.celdas[i].vista` abre el plano equivalente mediante una pestaña y libera la selección. El clic sobre la cifra usa `conexiones.puntero.cifras[i].fijar`. Su índice es `5 × columna + fila`, empezando por cero. `mover` contiene los cuatro destinos del teclado. El puntero no se activa en el relato guiado, en el vídeo, con notas abiertas ni durante un retorno.

```powershell
python -B generar.py --manual F5 --cifra sensor --sin-registro
python -B generar.py --manual F5 --cifra 9
python -B generar.py --manual F6 --cifra 9 --barra op.var.perdida=0.5
```

La primera consulta deja `lectura.valor` en `null` y conserva `salidas.media_puente`. Las otras dos muestran la inversión de la relación pulmonar. En F5 se impone la resistencia y se calcula la presión. En F6 el caudal pulmonar es un resultado del ciclo que participa en la cuenta aunque carezca de celda propia. `lectura.operandos` identifica los valores y sus unidades. La lectura conserva el valor interno del cálculo con la precisión del contrato. La aplicación redondea el texto que pinta.

Las rutas se leen de `AstraRelacionesRed.h` y los significados y límites de `AstraExplicarCifra.inl`. Hay cuatro redes, una por combinación de modo y estado de la sonda. Las flechas auxiliares de la vía nativa se ven únicamente al señalar sus rutas. Para saber cómo se obtiene un resultado se consulta además el grafo físico `calculo` o `calculo_f6`.

## Interpretar el modo vinculado de F6

`calculo_f6` aplica el mismo contrato de productores y consumidores. El bloque `circulacion` encierra el ciclo físico de ocho compartimentos. Resuelve en conjunto los ocho balances durante 56 latidos y toma 800 muestras del último. La frecuencia permanece fija en 75 latidos por minuto. La presión media de aorta, la de cavas, la auricular izquierda y el volumen sistólico pasan a ser **resultados**. Los intervalos de las cuatro barras de F5 dejan de aplicarse a esas salidas.

| Mando de F6 | Conversión desde la posición `f` de la barra | Alcance |
|---|---|---|
| `op.var.perdida` | `0,58 × f`, presentado en porcentaje | Pérdida relativa en el componente activo del ventrículo izquierdo |
| `op.var.carga` | `0,86 + 0,32 × f` | Factor de resistencia sistémica |
| `op.var.radio` | `tono = 1 − f`, luego `radio_rel = 1 − 0,705 × tono` | Calibre de un tramo ideal |
| `op.var.diferencia` | `delta = 30 − 75 × f` en mmHg | Condición de origen del puente |
| `op.var.nativa` | `gn = f` | Conductancia relativa de la vía nativa |
| `op.var.directa` | `gp = f` | Conductancia inicial relativa del puente |

El acoplamiento va **de la circulación hacia la rama coronaria**. Esta recibe las medias aórtica y de cavas y dos ondas de presión, de aorta y ventrículo izquierdo, reducidas a 200 muestras. Se conserva una de cada cuatro. El flujo del injerto no cambia el gasto cardíaco del modelo. La sonda observa una sola rama. Las posiciones de los trazadores son coordenadas de la animación.

En F6, la presión arterial pulmonar media viene del último ciclo. La resistencia efectiva se deduce de la diferencia entre esa presión y la auricular izquierda dividida por el flujo pulmonar calculado. En F5, la resistencia se fija en 1,5 mmHg·min/L y se calcula la presión. Ambos modos usan el mismo contenido de oxígeno de 19,7281 mL O₂/dL. El gradiente renal representa una resta de presiones. La filtración queda fuera del modelo.

### Comprobar la dirección del acoplamiento

Estos tres ensayos parten de los valores iniciales de F6. Se pueden repetir con `--manual F6` y las barras indicadas. El generador acepta la posición entre 0 y 1 con punto decimal. `--reloj` elige la fase de las muestras instantáneas. Las medias de ciclo permanecen iguales al mover solo ese reloj.

| Ensayo | Posición añadida | Gasto en L/min | Presión arterial media en mmHg | Media del injerto en mL/min |
|---|---|---:|---:|---:|
| Inicial | Ninguna | 5,152 | 94,998 | 35,316 |
| Pérdida del 29 % | `--barra op.var.perdida=0.5` | 4,935 | 91,050 | 34,174 |
| Mayor conductancia nativa | `--barra op.var.nativa=1` | 5,152 | 94,998 | 15,296 |

El último ensayo cambia el reparto entre las dos ramas y conserva el gasto y las presiones generales. Los cinco casos completos, incluidos los extremos de pérdida y carga, están en `calculo_f6.ejemplos`. Las tolerancias de conservación y cierre se expresan en mL. La tolerancia del balance de las ramas se expresa en mL/min. Son verificaciones numéricas.

## Reconstruir las 33 frases de F5

`practica.pasos` conserva la locución y la ficha textual de cada instante. `indice` va de 0 a 32 y `numero` corresponde al contador de pantalla de 1 a 33. El reloj de 6.766 cuadros a 24 por segundo dura aproximadamente 281,917 s. El reloj de autoría usa 24.000 muestras por segundo. La pista de la aplicación usa 22.050. Las huellas de cada versión se guardan por separado.

1. Buscá la fila cuyo `inicio_s` ya se alcanzó y cuyo `fin_s` todavía no llegó. El último instante de la lección se consulta en la última fila. `muestra_fin` y `cuadro_fin` también son exclusivos.
2. Leé `vistas` para elegir el modelo y `resaltadas` para iluminar las celdas. En los índices 17 y 22, la fila del tema siguiente se ilumina una frase antes del cambio de cámara. En la primera frase el foco cambia a Sensor a los 3,83 s. El encuadre se conserva al explorar hasta seleccionar una vista.
3. Buscá el identificador `puntos[j].estado` en `practica.estados`. Allí están los mandos, las posiciones normalizadas de sus barras y las medias de ciclo. El punto contiene también la fase, los trazadores, la lectura del sensor y las seis muestras instantáneas. El último punto de una frase describe su límite por la izquierda. El inicio de la frase siguiente ya puede tener otra vista.
4. Para cualquier instante intermedio, `--instante` devuelve el estado completo. `cambios` indica los extremos del movimiento y el comando manual equivalente. La interpolación usa `x² × (3 − 2x)` con `x` limitado a la fracción de la rampa. Se interpolan los mandos y se resuelve de nuevo el circuito. Los cuatro retornos reproducen como máximo dos latidos y corrigen la posición de los trazadores hasta alcanzar la referencia.

| Índices | Cambio visible en el ensayo | Vuelta al inicio |
|---|---|---|
| 0–13 | La señal falta después de 30,457848 s y reaparece en el índice 5. En el 7 el radio queda a la mitad. El factor del puente completo queda en 0,4. | 13 |
| 14–17 | La conductancia nativa aumenta de 0,15 a 1. La media del injerto baja y el total regional sube. | 17 |
| 18–26 | El volumen por latido pasa de 70 a 50 mL en el 20. En el 24 se conserva ese volumen y se aumenta la presión auricular izquierda de 8 a 14 mmHg. | 26, con dos mandos a la vez |
| 27–31 | La presión de cavas pasa de 6 a 16 mmHg en el 28. El gradiente baja de 89 a 79 mmHg. | 31 |
| 32 | Se recupera el estado inicial con el reloj del grupo en cero. | Fin de la guía |

En `--practica 7` se observa por qué una barra a la mitad no equivale a un radio a la mitad. El valor de `tono` llega a `0,5 / 0,705`. La posición manual equivalente es aproximadamente 0,29078. En `--instante 35` la lectura `sensor_mL_min` es nula mientras `media_puente` sigue calculándose.

## Reconstruir las 37 frases de F6

El comando `bypass vinculo` abre «Una lectura, dos estados del corazón». La acción `op.red.demo` desde F6 libre lleva a la misma lección si está disponible. Después de explorar un instante, esa acción vuelve al comienzo de la frase en la guía de origen. La lección conserva el modelo vinculado durante 340,5 segundos o 8.172 cuadros a 24 por segundo. El instante cero queda guardado al entrar. El reloj y las posiciones de las marcas direccionales arrancan en cero y el sensor informa en todas las frases.

En `vinculo.pasos`, cada fila enlaza a `vinculo.estados` con el identificador `estado` de cada punto. `referencia` identifica el estado usado en ese punto para calcular las diferencias visibles. El ejemplo tiene ocho configuraciones y 89 instantes de comprobación. Los dos extremos de cada fila se evalúan con su propia vista. Las cinco frases con rampa agregan el inicio, el centro y el fin del cambio. `--instante-vinculo` acepta cualquier posición en segundos de la narración y elige la frase nueva si se consulta una frontera exacta.

| Índice desde cero | Cambio | Intervalo dentro de la frase | Mando equivalente al final |
|---|---|---|---|
| 8 | Pérdida de elastancia activa de 0 a 0,58 | 8 % a 82 % | `op.var.perdida=1` |
| 23 | Carga de 1 a 1,18 con la pérdida anterior | 8 % a 79 % | `op.var.carga=1` |
| 30 | Vuelta conjunta de ambos mandos al inicio | 4 % a 71 % | `op.var.perdida=0` y `op.var.carga=0.4375` |
| 31 | El radio local se reduce a la mitad | 8 % a 78 % | `op.var.radio=0.2907801418439716` |
| 35 | Vuelta del tono al inicio | 3 % a 69 % | `op.var.radio=1` |

Cada cambio usa la fracción de frase antes de aplicar la rampa de interpolación. Los mandos intermedios originan una solución nueva del modelo. El periodo del latido es 0,8 s. La curva `curva_vi_mL` reúne 200 muestras de volumen del ventrículo izquierdo separadas por 0,004 s. Se interpola entre puntos vecinos y se enlaza el último con el primero. Los extremos telediastólico y telesistólico, `vtd` y `vts`, se obtienen de las 800 muestras del ciclo previo a la reducción. La fracción de eyección se calcula a partir del volumen eyectado y el telediastólico. Las lecturas conservan su precisión antes del redondeo del rótulo.

| Estado simulado | VTD y VTS en mL | Eyección en % | Gasto en L/min | Media del puente en mL/min |
|---|---|---|---|---|
| Inicio | 123,72 y 55,03 | 55,52 | 5,152 | 35,316 |
| Pérdida | 163,34 y 103,37 | 36,72 | 4,498 | 31,344 |
| Pérdida y carga | 168,84 y 111,73 | 33,83 | 4,283 | 35,448 |
| Solo radio a la mitad | 123,72 y 55,03 | 55,52 | 5,152 | 22,435 |

En el ejemplo de pérdida y carga la lectura del sensor difiere apenas 0,132 mL/min de la inicial. El gasto y la fracción de eyección caen. En cambio, el cambio aislado de radio conserva el ciclo circulatorio y altera el reparto coronario. El acoplamiento en una sola dirección impide inferir del sensor una respuesta del organismo.

**Corte y toma manual.** La selección 6 de `vinculo.json` aparece en los índices 2, 3, 4, 8, 9, 10 y 24. Equivale al foco 2, Cuerpo, con la marca `corte`. La acción `op.red.corte` alterna ese plano en F6 libre. Para fijar el cuerpo sin corte se usa `op.red.ver.2`. Las seis vistas conservan su numeración, de 0 a 5. Explorar conserva el mismo instante y el mismo encuadre. Las celdas `resaltadas` siguen la narración. `diferencias_visibles` indica qué diferencias alcanzan el umbral de cada celda. En el radio se expresan en puntos porcentuales.

**Relojes y vuelta.** Los grupos empiezan en las frases de índice 0, 31 y 36. El reloj vuelve por el último ciclo completo y la fracción de fase que le sigue. Al alcanzar el 100 % de la vuelta en 30 y 35, las diferencias pasan a compararse con el ensayo que se acaba de abandonar. En la frase siguiente la referencia vuelve al inicio. Las marcas de dirección se obtienen integrando la onda de flujo del estado actual. Solo en 35 retroceden por la curva del ensayo anterior para mantener la continuidad en la sonda. Los mandos y la señal se calculan con los valores del instante en todo momento.

## Reconstruir las 32 frases de F7

El comando de la aplicación es `bypass abdomen` y el capítulo es `by_abdomen`. En F5 o F6 se accede con F7 u `op.red.abdomen` cuando las notas están cerradas. La visita conserva la guía o el ensayo libre, su referencia, los mandos, el reloj, los trazadores, la cámara, la cifra fijada y el corte. Al volver se recupera el laboratorio. Los cálculos de F7 permanecen independientes de la operación coronaria.

### Elegir una consulta

```powershell
python -B generar.py --abdomen 11
python -B generar.py --instante-abdomen 110
python -B generar.py --abdomen 21
python -B generar.py --abdomen 25
python -B generar.py --abdomen 30
```

El índice de frase empieza en cero. `numero` representa el número que ve el estudiante. `--abdomen N` devuelve `frase`, `estados` y los respaldos pertinentes. En los paneles con cifras, `lecturas` aporta el valor y la unidad en tres instantes. `--instante-abdomen S` recibe los segundos de voz y compara `guia.lectura` con `al_tomar_control.lectura`. Al explorar se supone que la voz estaba en marcha.

Para explicar la pantalla a otra persona o a un asistente, conviene seguir este orden.

1. Leer `accion`, `mecanismo` y `limite` junto con `locucion`. `foco` identifica uno de los cinco encuadres en `abdomen.planos`. Cada uno de los nueve grupos de cámara incluye la frase `desde` y termina antes de `hasta`.
2. Mirar `entrada.contexto` y `salida.panel`. El motor conserva un índice interno de toma incluso mientras el estudiante observa un esquema anatómico. `estados_motor` describe esa memoria. `tablas_base` indica qué registros hacen falta para explicar la comparación.
3. Para responder qué se ve, usar `cifras_en_panel`. `calculo` contiene también resultados internos, ocultos o derivados. `panel.serie` identifica las variables de las barras de cuatro tomas. `panel.con_DE` indica qué cifras de la fila muestran dispersión. `panel.referencia` identifica una segunda curva cuando corresponde.
4. Para responder de dónde sale una cifra, inspeccionar `estado`, `origen_motor`, `toma` y `reparto`. Buscar el mismo identificador en `abdomen.estados`. Los extremos del ensayo son referencias de familia. Durante las rampas se usa el aumento del instante, que puede ser parcial.
5. Para citar el respaldo, usar `referencias`, `guion` y `cotejo`. Los identificadores `op.gas.enlace.N` remiten a `abdomen.manual.enlaces`. Los demás localizadores indican un archivo y, cuando corresponde, una ruta JSON o una función. Los enlaces del visor copian una dirección. La consulta de Python no navega ni modifica el portapapeles.

| Índices | Lectura de la escena | Precaución al interpretarla |
|---|---|---|
| 0 a 6 | Estómago, diafragma, espacio peritoneal y base pulmonar | La posición y la carga son ilustrativas. Las cifras del motor quedan fuera del panel. |
| 7 a 10 | Grupo de control, referencia T1 y paso a T2 | En 10 la toma pasa a T2 al alcanzar el 60 % de la frase. La cúpula termina su movimiento antes. |
| 11 | Se anticipa la respuesta de la meseta | Solo se enseña el pico. La curva queda truncada al terminar la entrada de aire y se ocultan meseta y PaCO₂. |
| 12 a 15 | Flujo, pausa y diferencia pico menos meseta | En 15 la lectura vuelve a T1 desde el inicio y la carga del dibujo disminuye durante el primer 24 %. |
| 16 a 21 | Dos hipótesis a igual aumento del pico | En 19 se rebobina. En 21 la segunda curva se compara con la primera hipótesis. No hay gasometría ni dispersión simulada. |
| 22 a 24 | Regreso a las medias publicadas y su dispersión | El parecido con un ejemplo no identifica la causa en una persona. |
| 25 y 26 | Barras de PaCO₂ arterial en mmHg | La presión del aire se expresa en cmH₂O. La gasometría proviene de otra medición. |
| 27 a 29 | Retirada del gas, T3 y T4 | La toma cambia de T2 a T3 a mitad de la frase 27. La 28 conserva T3 mientras anticipa T4. |
| 30 | Esquema de tránsito del alimento tras una comida | El ejemplo procede del NIDDK. Es una pregunta de seguimiento independiente del artículo. |
| 31 | La guía destaca T2 | Al tomar control se abre un ensayo con el reparto de las diferencias de medias. |

### Separar la tabla, el ensayo y el dibujo

El único registro de consulta de las medias y desviaciones estándar se encuentra en `abdomen/contraste.json`. `abdomen.tabla` identifica el grupo C de 30 personas, las variables, las unidades y las referencias. La [tabla 3 del estudio](https://pmc.ncbi.nlm.nih.gov/articles/PMC7224081/#Tab3) respalda pico y meseta. La [tabla 2](https://pmc.ncbi.nlm.nih.gov/articles/PMC7224081/#Tab2) respalda la PaCO₂. Solo T1 a T4 tienen ambas clases de mediciones. T5 queda fuera del gráfico. Las barras representan una desviación estándar en cada dirección. La diferencia de medias se calcula sin inferir su desviación estándar a partir de las dispersiones marginales.

Cada `registro` es una referencia, por ejemplo `abdomen/contraste.json#/estudio/datos_publicados/1` para T2. Se resuelve el nombre de archivo según la tabla de ubicaciones y se siguen las claves o índices tras `#`. `--abdomen` ya hace esa resolución. `datos_registro` devuelve la fila y `datos_separacion` sus diferencias descriptivas. Si falta una fuente, la validación se detiene antes de escribir. `pasos.json` evita mantener otra matriz de mediciones.

En el ensayo, `d` equivale al aumento de pico entre T1 y T2 multiplicado por `aumento`. El pico simulado suma `d` al pico inicial. La meseta simulada suma `mezcla × d` a la meseta inicial. La separación es la diferencia entre ambos resultados. `mezcla = 0` coloca todo el aumento en el componente bajo flujo y `mezcla = 1` lo coloca en la meseta. «Como las medias» usa el cociente entre los dos cambios medios. El supuesto es una ventilación pasiva con volumen, flujo inspiratorio de comparación y PEEP total iguales. La pausa conserva el volumen y anula el flujo en la abertura de la vía aérea. La meseta se interpreta tras la equilibración y en la misma fase. La tabla no demuestra que estos supuestos se cumplieran en cada persona.

Los minutos de T1 a T4 se cuentan desde el evento de cada fila. Las frases tienen un reloj de voz de 328,875 s y 7.893 cuadros a 24 por segundo. Las muestras de inicio y fin se expresan en la frecuencia original de 24.000 Hz. La reproducción de la aplicación usa 22.050 Hz. El inicio está incluido y el fin es exclusivo. `limite` evalúa el instante representable inmediatamente anterior al fin. El extremo exacto de toda la lección puede consultarse como final de la frase 31.

En las frases 10 y 27, `cambios` distingue la rampa de la selección discreta. `inicio_s` de la selección coincide con la marca nominal del informe independiente. Para consultar la primera lectura de la nueva toma usá `primer_instante_s` o `primer_cuadro`. En la frase 27 el valor nominal, al dividirse de nuevo por la duración de la frase, queda una fracción mínima por debajo de la mitad. La aplicación cambia en el siguiente número representable y el vídeo incluye la nueva lectura desde el cuadro 6673, contado desde cero.

El ciclo ilustrativo dura 4,5 segundos. La fase y la expansión del atlas tienen valores entre cero y uno. La respiración se reinicia en las frases 16 y 20. En 19 la fase retrocede hacia cero. La curva ilustrativa y la carga corporal describen el modelo visual. Las barras, en cambio, pertenecen a las cuatro mediciones discretas del grupo. Los intervalos entre tomas no son iguales.

### Ensayar controles de F7

```powershell
python -B generar.py --manual F7 --accion op.gas.aire
python -B generar.py --manual F7 --accion op.gas.carga
python -B generar.py --manual F7 --accion op.gas.comparar
python -B generar.py --manual F7 --barra op.var.mezcla=0.5 --accion op.red.volver --avanzar 1
python -B generar.py --manual F7 --reloj 82 --accion op.gas.toma.1 --avanzar 0.36
python -B generar.py --manual F7 --reloj 110 --accion op.red.tomar
```

En F7, `--reloj` selecciona el instante de la **guía** al tomar control. Si se omite, la consulta parte del comienzo de la frase 31, donde la aplicación abre el ensayo. `--accion`, `--barra` y `--avanzar` se aplican en el orden escrito. Los controles de F5 y F6 conservan su propio reloj de latido.

| Orden de la aplicación | Efecto en F7 |
|---|---|
| `op.red.tomar` | Pausa el relato y permite explorar. Desde la exploración recupera el instante guardado y su estado de reproducción. |
| `op.gas.toma.0` a `op.gas.toma.3` | Seleccionan T1 a T4. Las medias cambian al instante y la carga ilustrativa se ajusta en 0,72 s incluso en pausa. |
| `op.gas.aire`, `op.gas.carga`, `op.gas.comparar` y `op.var.mezcla` | Eligen una hipótesis o un reparto. El control acepta una fracción de 0 a 1. |
| `op.red.anterior` y `op.red.siguiente` | En la guía se mueven entre frases. En libre recorren las tomas en ciclo a partir de `toma_para_flechas`. |
| `op.red.pausa` | En la guía alterna la reproducción. En libre actúa sobre el reloj de respiración. |
| `op.red.volver` | En la guía repite desde el inicio. En libre rebobina en dos segundos hasta T1 o hasta la base simulada y queda en pausa. |
| `op.var.guia` | Sitúa el relato en la fracción elegida de su duración. Libera primero el ensayo si estaba activo. |
| `op.gas.fuentes` | Abre o cierra las fuentes. El cuadro cubre la lectura y congela la reproducción o el ensayo. |
| `op.red.cerrar` u `op.volver` | Cierra primero las fuentes si están abiertas. Al salir restaura la visita previa o regresa al inicio según el origen. |

El caso de seguimiento ilustra cómo extender el contrato a otra lección. Antes de enlazar un resultado con otro sistema, se identifica la población, la señal, la unidad, el evento de referencia y el respaldo. En el ejemplo del tránsito gástrico siguen sin medirse la velocidad y los síntomas individuales. Se conserva la pregunta sin agregar un cálculo ni trasladar presiones del bypass.

## Procedencia y alcance de las pruebas

El generador contrasta `recorrido.json` con `guion.py` y su catálogo `fuentes.json`. Las marcas de locución, los inicios, las duraciones y la condición provisional de las 45 etapas quedan fuera del contrato. Las versiones definitivas de `laboratorio.json`, `vinculo.json` y `abdomen.json` aportan relojes a sus respectivas lecciones. La identidad de los medios se contrasta con `procedencia.json`. Los ensayos reutilizan `circuito/prueba25.txt`, las tablas de calibración y las cabeceras originales.

[Las pruebas](pruebas.py) recorren las diez ramas y comprueban las vueltas, los casos, el balance regional, las salidas sistémicas, los tiempos, los focos, las rampas y el estado de la señal. También ensayan datos ausentes, unidades incorrectas, comandos con índices erróneos y dependencias cíclicas. El generador inspecciona las convenciones del código local de Operación. La ejecución visual, los clics, la persistencia de la cámara real y la apertura de enlaces externos quedan fuera de estas pruebas.


## Ubicaciones y publicación

La carpeta `contrato` es válida en las dos distribuciones. El generador parte de su propia ubicación. En `Documentacion/Operacion` toma la raíz del proyecto dos niveles por encima de `Operacion`. En la carpeta de trabajo, la raíz es el directorio que contiene `contrato`. `python -B generar.py --rutas` imprime las 48 entradas necesarias con rutas relativas. Los alias de `pasos.json` permanecen estables.

| Archivos o alias | Carpeta de trabajo | Publicación |
|---|---|---|
| Generador, esquema, datos, pruebas y esta guía | `contrato/` | `Documentacion/Operacion/contrato/` |
| `guion.py`, `fuentes.json` y `documentacion/abdomen.py` | En la raíz de trabajo | `Documentacion/Operacion/` |
| `abdomen/` con `grupo_c.csv`, `contraste.json`, `relojes.json`, `verificar.py` y `cotejar_motor.py` | `abdomen/` | `Documentacion/Operacion/abdomen/` |
| Catálogo de nueve recursos y 27 textos | `casos/fuentes.json` | `Documentacion/Operacion/casos/fuentes.json` |
| `circuito/prueba25.txt` | `circuito/` | `Documentacion/Operacion/circuito/` |
| `parametros.csv`, `datos_ajuste.csv`, `datos_externos.csv` y `resultados.csv` | `calibracion/` | `Documentacion/Operacion/calibracion/` |
| `contexto.csv`, `ciclos_simulados.csv`, `cambios.csv`, `AstraCircuitoPuente_base.h`, `CircuitoEnsayo.h` y `ajuste.cpp` | `calibracion/` | `Documentacion/Operacion/calibracion/` |
| `AstraPulsoCalibrado.h`, `AstraCompararCaudal.h` y `AstraOperacionEstudio.cpp` | `motor/` | `Source/BodyDesign/` |
| `motor/`, `codigo_base/AstraLatido.h` y `circuito/AstraCircuitoPuente.h` | `motor/`, `codigo_base/` y `circuito/` | `Source/BodyDesign/` |
| `operacion/` con `recorrido.json`, `laboratorio.json`, `vinculo.json`, `abdomen.json`, `toracoabdomen.bin`, `procedencia.json` y los 11 medios listados | `activos/operacion/` | `Content/Datos/Astra/operacion/` |
| `caso_gong.json`, `ttfm_lectura.json`, `anticoagulacion.json`, `antitrombina.bin` y `gong_02.png` | `activos/operacion/` | `Content/Datos/Astra/operacion/` |
| Pistas opcionales `by_laboratorio.pcm`, `by_vinculo.pcm` y `by_abdomen.pcm` | `activos/` | `Content/Datos/Astra/` |

La preparación aislada en `Micro26/contrato4` toma la documentación de `Puente24`, el cotejo de `Micro26/gastrico/contraste`, el catálogo de `Micro26/casos/fuentes.json` y el código y los datos activos de `A2/Astra`. La edición publicada resuelve todo en su propio proyecto. `dependencias()` enumera los archivos de código, incluidos el lector de casos, el esquema del detector y la estructura de antitrombina. Las huellas de `abdomen.fuentes` comprueban los once archivos de respaldo de F7. Si existe alguna de las pistas PCM se verifica su huella. Las pistas originales de F7 y las locuciones individuales también se comprueban cuando están disponibles.

La consulta y las pruebas ordinarias requieren Python 3.10 o posterior y la biblioteca estándar. `generar.py` importa [calculo_docente.py](calculo_docente.py), [practica_docente.py](practica_docente.py), [vinculo_docente.py](vinculo_docente.py), [abdomen_docente.py](abdomen_docente.py), [lectura_docente.py](lectura_docente.py) y [casos_docente.py](casos_docente.py). El contraste de estudio se utiliza en su propia carpeta. La transcripción verificada funciona sin descargar el artículo.

### Integrar la carpeta

Desde esta carpeta, [el integrador](integrar_contrato.py) comprueba las fuentes, la versión y el contenido de `pasos.json` antes de copiar los dieciséis archivos del contrato. El destino se indica expresamente. El ejemplo supone que la variable `$proyecto` ya apunta a la raíz de la publicación.

```powershell
python -B integrar_contrato.py "$proyecto/Documentacion/Operacion/contrato" --analizar
python -B integrar_contrato.py "$proyecto/Documentacion/Operacion/contrato"
python -B "$proyecto/Documentacion/Operacion/contrato/generar.py" --comprobar
```

La primera orden enumera los cambios. La segunda copia únicamente el paquete docente. Las dependencias del proyecto deben estar disponibles en las ubicaciones de la tabla para ejecutar la tercera orden.

### Pruebas adicionales

```powershell
python -B pruebas.py --traslado
python -B comprobar_cpp.py
```

La primera prueba crea temporalmente la distribución alternativa dentro de esta misma carpeta. Copia solo las entradas declaradas y el generador, prescinde de las pistas opcionales y compara la nueva salida byte por byte. Al terminar retira la copia.

La segunda es optativa y requiere `g++` o `clang++` con C++17. [El contraste nativo](comprobar_cpp.py) compila las cabeceras de cálculo y fragmentos del motor en un directorio temporal propio. Sustituye los tipos de la ventana y las operaciones matemáticas de apoyo. Compara las 90 entradas a F5 desde las 45 etapas, 158 instantes de la guía F5, 145 instantes de la guía F6 y 3.654 muestras de 18 ensayos con tolerancia absoluta de 10⁻⁸. Comprueba el corte, las referencias por modo, la señal, la pausa y el retorno. Además contrasta las teclas, los textos y las 900 relaciones de las quince celdas en las cuatro variantes de la red.

[Las pruebas de F7 y de las cifras](pruebas_abdomen.py) se ejecutan también desde `pruebas.py`. Comparan 8.053 instantes con el cálculo independiente, incluidos todos los cuadros, las fronteras y los extremos de las rampas. Al ejecutar `comprobar_cpp.py` se incluye el programa nativo del cotejo abdominal, que evalúa además 10.201 repartos y 64 cambios entre guía y control manual. Se usan los datos locales y se eliminan los temporales al terminar. Ninguna de estas verificaciones requiere iniciar Unreal.
