# Cómo se comprueba una conexión

**Anatomy Astra · Operación · Edición 05**  
[Volver al recorrido](Astra32_continuar.md) · [Guía de la clase de piel](<../../../../Videos/chat gpt/Medicina/Corazón/Bypass coronario/Lecturas/Piel y hemostasia · Por qué sangra al abrir el pecho · Guía de lectura.md>) · [Reglas para producir otra clase](../../Guiones/skills/realidad-aumentada-por-escalas/references/pruebas-del-recorrido.md#de-la-duda-del-principiante-a-una-conexión-comprobable)

## La pregunta como prueba de diseño

El autor propuso estudiar una duda en el punto preciso donde apareció. De ahí salen dos pruebas que también sirven para una clase de otro órgano.

1. **«¿De dónde salió ese vaso?»** En la vista de la unión ya se veían la arteria y el puente. Una persona que aprende necesitaba seguir la arteria cuando todavía estaba en la pared torácica y reconocer qué extremo conservaba su conexión. En `bypass dos_vias`, abrí **F4**, buscá «¿De dónde sale el vaso que hace de puente al corazón?» entre las sugerencias y tocá **Ver en 3D**. Seguí el trayecto y volvé a la unión. Señalá el punto de partida sin depender de la voz.
2. **«¿Por qué vuelve a llenarse?»** En `bypass piel 18`, observá la punta del aspirador. En la frase siguiente, la punta se ha retirado. Compará la línea de salida con el área coloreada. En el laboratorio, detené el tiempo después de que la punta haya salido del campo y pulsá **D**. La posición es la misma. La condición sobre la fuente cambia. En una vista del latido, esa misma pregunta puede referirse al llenado del corazón.

**Prueba de comprensión.** Antes de mostrar el resultado, invitá al alumno a anticipar qué volverá a ver cuando se retire el instrumento y a indicar qué señal le permite anticiparlo. Si puede distinguir de dónde sale el líquido, lo que quedó y lo que se retiró, ya dispone de tres observaciones para fundamentar su respuesta.

### Para retomar con un agente que llega por primera vez

Un ejemplo real del método es [la práctica con dos pausas](<../../../../Videos/chat gpt/Medicina/Corazón/Bypass coronario/Extractos/Piel · Qué pasa al retirar el aspirador.mp4>). En la comparación explicada, los rótulos adelantaban la respuesta. En la práctica se reservan para después de la predicción. Al repetir un instante anterior se ve la gráfica sola y después el corte en el mismo reloj. Para revisar la correspondencia, consultá [la tabla de cuadros de origen y de montaje](<../../../../Videos/chat gpt/Medicina/Corazón/Bypass coronario/Evidencia/Piel · Qué pasa al retirar el aspirador · Control.json>).

En la vitrina de escritorio, abrí **Inference Engineering**. Las mismas instrucciones están incluidas en esta solución. Pasale al agente el material que recibe el alumno y una tarea concreta. Una captura aislada ayuda a juzgar la orientación. Para ver si una pieza parece flotar durante un movimiento hace falta la secuencia.

| Pregunta | Recurso para el agente | Evidencia que debe devolver |
|---|---|---|
| ¿Qué conexión falta? | [Graph RAG · Inferencia recursiva](../../Guiones/skills/graph-rag-sistemas/SKILL.md) | La identidad de la pieza, la procedencia de cada relación y la primera condición que todavía queda abierta. |
| ¿Dónde se ve esa relación? | [Conexión entre sistemas y realidad aumentada](../../Guiones/skills/conexion-entre-sistemas-y-realidad-aumentada/SKILL.md) | Un punto de entrada, una referencia estable, un instante que se pueda repetir y, cuando procede, una señal vinculada al modelo. |
| ¿Puede alguien descubrirlo sin que le adelantemos la respuesta? | [Vista del principiante](../../Guiones/skills/vista-del-principiante/SKILL.md) | Una consigna sin pistas, la clave de revisión aparte y una segunda vista en la que se pueda volver a probar. |

Desde `Guiones/skills` se puede repetir el [ejercicio de revisión](../../Guiones/skills/vista-del-principiante/references/prueba.md). Los ejemplos pequeños llevan su propia base en `graph-rag-sistemas/assets/preguntas.sqlite3`. Las preguntas reales del visor consultan los índices de `Coordinacion/CardioGrafo`. Esos índices, las dudas privadas y los pesos de búsqueda se gestionan por separado. Una propuesta de pregunta no altera la base clínica.

Para probar la explicación del injerto, detené la escena antes de que se junten los recorridos. Pedí que se siga la pieza, que se muestre qué permanece unido y que se señale qué haría falta para hablar de una medición. Volvé a mostrarla desde otra perspectiva. Al informar el resultado distinguí una prueba de software, una revisión por un agente y lo que efectivamente pudo demostrar una persona.

## Tres recorridos desde la misma incisión

En la aplicación, buscá `bypass 09:10.144`. La narración está hablando de los vasos pequeños. Pausá en esa frase. Abrí **F4** y mantené vacío el campo de texto. Leé las preguntas desde arriba y tocá **Ver en 3D** en la fila indicada. Volvé a pausar al llegar a la nueva frase. Para cada ejemplo empezá de nuevo en la incisión.

### Del hueso al origen del injerto

| Fila de F4 | Pregunta | Llegada |
|---:|---|---|
| 4 | ¿Cómo puede sangrar el hueso del esternón? | `piel/22` |
| 3 | ¿Qué arterias pasan a cada lado del esternón? | `piel/3` |
| 2 | ¿La mamaria ya estaba ahí o se añadió un tubo? | `trayecto/6` |

### De la primera gota a la comprobación del efecto de la heparina

| Fila de F4 | Pregunta | Llegada |
|---:|---|---|
| 2 | ¿De dónde sale la primera gota de sangre al cortar la piel? | `piel/11` |
| 3 | ¿Cómo se adhieren las plaquetas al vaso dañado? | `piel/15` |
| 1 | ¿Cómo refuerza la fibrina el tapón de plaquetas? | `piel/16` |
| 1 | ¿Cómo se comprueba el efecto de la heparina? | `heparina/1` |

### De la aspiración a volver a mirar la herida

| Fila de F4 | Pregunta | Llegada |
|---:|---|---|
| 3 | ¿Por qué puede parecer limpia una herida que sigue sangrando? | `piel/18` |
| 1 | ¿Por qué vuelve a llenarse la herida al retirar el aspirador? | `piel/19` |
| 1 | ¿En qué se diferencian aspirar la sangre y controlar su origen? | `piel/20` |
| 1 | ¿Cómo sé si la salida disminuyó cuando se apartan los instrumentos? | `piel/21` |

Las preguntas se generaron para un lugar concreto. Si continuás la narración, pueden cambiar. Antes de tocar un botón, comprobá el texto. Para ir a la clase de heparina, primero reconstruí el tapón que intenta formar el organismo. Al llegar a la clase, seguí la narración para estudiar qué mide el equipo. El orden sigue las preguntas del estudiante. Las decisiones de tratamiento requieren una evaluación clínica.

Con el [paquete portátil](../../Guiones/skills/anatomy-astra-operaciones/references/consulta.md#pedir-un-camino-entre-dos-vistas), otro chat puede obtener las preguntas sin descargar el modelo 3D. Por ejemplo, `python -I -B -X utf8 scripts/consultar.py --camino 09:10.144 trayecto/6` calcula el primer trayecto. Las conexiones describen los botones del programa. Para evaluar una explicación fisiológica hay que contrastar sus premisas y observar el resultado.

## Qué produce cada parte

| Parte | Entrada | Resultado | Cómo comprobarlo |
|---|---|---|---|
| Ubicación | Apertura del bypass y frase de origen | Posición respecto del esternón, arterias torácicas y diafragma | Con **H**, regresá a la operación desde la ampliación. |
| Tejido | Perfil local y profundidad | Vasos concretos alcanzados en ese fragmento | En **P**, variá solo la profundidad. La primera fuente surge al alcanzar el asa. |
| Intervención | Tiempo y condición A o B | Flujo hacia la abertura, cantidad retirada y cantidad restante | En **D**, alterná sin mover el reloj. Volvé a A y comprobá el estado inicial. |
| Evidencia | Frase y elemento señalado | Cita de la vista y mapa entre modelo y muestra | En la frase 7, buscá el límite superior en ambos paneles. Consultá **F**. |
| Pregunta | Vista, frase y texto | Propuesta para continuar, su procedencia o dudas pendientes | Probá la misma pregunta en dos lugares. Volvé a mirar el dato que falta. |

Las etiquetas del modelo son posiciones geométricas. La [lámina histológica humana](https://doi.org/10.3390/life11101033) permite reconocer estratos en un corte. Su coincidencia con el modelo es por estructura. La procedencia anatómica exacta de esa muestra queda sin especificar. El fragmento representa una región del tórax con geometría didáctica. Las escalas internas y el tamaño de algunos vasos y trazadores se adaptaron para poder seguirlos.

### Qué significa cada número

[Wang y colaboradores](https://qims.amegroups.org/article/view/137923/html) publicaron mediciones ecográficas en 74 adultos sanos. El [perfil](../../Source/BodyDesign/AstraBarreraPiel.h) usa dos medias independientes del pecho en el corte longitudinal de 50 MHz de la tabla 3. La epidermis mide en promedio 0,1039 mm y la dermis 1,9559 mm en esa serie. La proporción de tejido subcutáneo que entra en la vista, la ubicación de cada asa y el diámetro visible de las ramas son decisiones de representación. Una ecografía, una muestra teñida y un escenario de simulación admiten inferencias distintas.

El ensayo parte del mismo defecto en los dos casos. La abertura determina las fuentes alcanzadas. En cada instante se calcula su salida relativa, con la reducción asociada al contacto y al control local. Se descuenta del líquido disponible la cantidad que se retira en ese intervalo. La ecuación de balance es

`cantidad que queda = cantidad inicial + lo que entró en la abertura − lo que se retiró`.

La aspiración solo interviene en el término de retirada. La línea muestra la salida en cada instante. La altura del área coloreada representa la cantidad que queda. Las escalas se normalizan por separado. El área pintada bajo la línea no es una medición de pérdida en mililitros. En B el punteado conserva A como referencia. La trama de la herida y la gráfica reciben el mismo estado del ensayo.

Los coeficientes, la aceleración temporal y el cierre local se eligieron para enseñar estas diferencias. La rama del hueso modela un rezumado distribuido independiente. Las [fuentes reales de sangrado en el acceso](https://www.aats.org/tsra-primer-setting-up) y [la respuesta del organismo a la lesión vascular](https://www.nhlbi.nih.gov/es/salud/trastornos-de-la-coagulacion-sanguinea/como-se-forman) se estudian con las referencias de cada frase. La comparación no se ha calibrado para calcular la pérdida de sangre de una persona ni para decidir una intervención.

El cálculo usa pasos de 1/320 del intervalo de ensayo y un resto final. Vuelve a evaluar el mismo intervalo cuando se rebobina. Las pruebas del modelo cubren 30 828 estados, incluido el balance y la ausencia de cantidades negativas. La comprobación de software no determina la exactitud fisiológica de los parámetros.

## De la vista a una hipótesis

![F4 en la herida. La primera propuesta pregunta por qué se vuelve a llenar](Astra41_preguntas.png)

**F4** ofrece preguntas a partir del lugar donde estás. El índice local dispone de 588 puntos de partida, incluida la entrada. Una idea escrita libremente se contrasta con pasajes del grafo y con preguntas orientadas a lo que se ve. El lector usa vectores del modelo multilingüe E5 y una segunda comparación del texto con las fichas. Una sugerencia débil se muestra para revisión. Una coincidencia literal por identificador permite ir a una frase conocida. Estas operaciones no producen por sí solas datos médicos nuevos.

Por ejemplo, la pared del pecho y la superficie del corazón tienen arterias diferentes. Una consulta larga sobre un vaso se contrasta con la voz que se oirá al abrir la propuesta. Además, se comprueba si la frase de destino tiene un enlace de vuelta a la escena de partida. Si los dos resultados más probables indican estados sucesivos y la evidencia es débil, un enlace de contraste permite empezar por el anterior para ver qué cambió.

![Una duda sobre la epidermis se puede clasificar antes de guardarla](Astra41_duda.png)

Cuando persiste una duda, **Esto no responde mi duda** permite señalar si falta una conexión, una explicación o evidencia. **Mis dudas** conserva el texto y el punto de partida en la carpeta de datos guardados de Unreal, dentro de `Preguntas/Operacion`. En la aplicación, la persona puede volver, contrastar una respuesta, resolver la nota o reabrirla. Para incorporar una corrección al material de todos, el autor revisa la fuente y la prueba desde la escena donde falló la explicación. Solo entonces modifica y publica la relación.

El paquete compartible contiene el material editorial y los vectores cuantizados. Omite el cuaderno personal, las redes de inferencia y los videos. Si se elige compartir por separado una nota, su archivo JSON puede contener texto privado. Revisá el archivo antes de enviarlo. `--revisar-nota` devuelve un informe sin ese texto y advierte si cambió la revisión del banco de preguntas. Las pruebas de notas utilizan datos sintéticos.

### ¿Falta la explicación o el camino?

Se compararon las 588 posiciones del grafo con las cuatro primeras preguntas que aparecen al abrir F4. En 79 777 pares de posiciones distintas se encontró un itinerario de una o más preguntas. En 265 379 pares hace falta otra forma de navegar. Los pares cuentan por separado la ida y la vuelta. Se verificaron mediante dos cálculos independientes a partir del índice. No se pulsó cada botón en pantalla.

De las 205 preguntas distintas, 201 se ofrecen en alguna de las primeras cuatro filas. Al pegar la pregunta completa, hay 205 destinos directos. Las otras 382 frases se localizan dejando avanzar la voz desde una pregunta de esa misma escena. Esta verificación comprueba el índice, los textos y el criterio de ordenación. La búsqueda libre se mide por separado.

Por ejemplo, desde **03:40** de la clase de piel no se llega a **dos_vias/3** usando únicamente las cuatro sugerencias de cada paso. Sin embargo, podés pegar **¿Qué sigue aportando la coronaria original?** en F4, abrir la primera fila y dejar avanzar la narración dos frases. Un autor que recibe esa duda puede revisar la conveniencia del enlace. Ya existe una explicación en la escena de destino.

### Cuánto ayuda la búsqueda

Las tres primeras filas usan las mismas 20 preguntas y cuatro controles ajenos. Reflejan el ajuste del lector. Un segundo agente escribió después 18 preguntas con destino esperado y cuatro controles sin ver el índice. La primera medición con ese grupo reveló errores. Por ejemplo, una consulta sobre el color de las partículas llevó a una escena de aspirina. Se revisó el lector para contrastar la pregunta con lo que se oye en el destino y con los enlaces de regreso a la vista de partida. Las repeticiones usan preguntas que ya conocemos.

El segundo grupo independiente incluyó 24 preguntas y seis controles. Una pregunta sobre un vaso pequeño acabó en una ficha renal. Eso llevó a revisar las sugerencias que saltan a otro tema y a cotejar la voz de los planos vecinos, incluso cuando la pregunta que titula una escena es poco parecida a la del alumno. Las repeticiones de los grupos anteriores son pruebas de regresión. La última fila usa un tercer conjunto reservado de 24 preguntas y seis controles sobre los que se probó por primera vez con el código ya fijado. Cada consulta recibe el lugar de partida. La escena es una unidad más amplia que una frase. Se acepta una de las frases previstas. Los controles miden cuándo la búsqueda deja la lista vacía.

| Prueba | Escena en primer lugar | Frase en primer lugar | Frase entre las tres primeras | Controles sin sugerencia |
|---|---:|---:|---:|---:|
| Inicial | 8/20 | 5/20 | 6/20 | 4/4 |
| Con preguntas de observación | 19/20 | 19/20 | 19/20 | 4/4 |
| Segundo ajuste | 20/20 | 20/20 | 20/20 | 4/4 |
| Primer lote independiente | 14/18 | 11/18 | 14/18 | 4/4 |
| Repetición del primer lote después de corregir | 18/18 | 18/18 | 18/18 | 4/4 |
| Repetición de las 20 preguntas de desarrollo | 20/20 | 20/20 | 20/20 | 4/4 |
| Segundo lote independiente | 18/24 | 15/24 | 17/24 | 6/6 |
| Versión publicada · desarrollo | 20/20 | 20/20 | 20/20 | 4/4 |
| Versión publicada · repetición del primer lote | 18/18 | 18/18 | 18/18 | 4/4 |
| Versión publicada · repetición del segundo lote | 18/24 | 15/24 | 17/24 | 6/6 |
| Versión publicada · tercer lote independiente | 18/24 | 16/24 | 16/24 | 5/6 |

#### Si la primera sugerencia no resuelve la duda

**Una prueba de contexto.** Escribí `bypass 03:40.132` para ir al recorrido de la sonda en la película integrada. En el video independiente de piel, ese mismo instante corresponde a `bypass piel 19`. Para recuperar una escena, conservá el identificador de la película además del minuto.

Al probar «¿Cómo se ve el catéter en el esófago?» sin indicar desde dónde se hacía la consulta, el lector ordenó primero una vista abdominal de una vena. La escena pertinente quedó segunda. Antes de recomendar un resultado, compará la frase de llegada con la duda. En este ejemplo se busca una **sonda de ecografía** y la quinta frase de `bypass sonda` muestra su trayecto. La primera vista trata de otra estructura. El acta conserva el orden que produjo el buscador.

Cada fila ofrece otra ruta que se comprobó contra el texto de la aplicación. En las clases que lo admiten podés ir directamente a un número de frase. Las marcas de tiempo de la operación llevan al mismo plano de la película integrada. Cuando aparece un comando seguido de «· frase», abrí la escena con el comando y avanzá hasta ese número. Hay acciones que solo aparecen en la aplicación.

**Tercer lote, con el lector publicado**

| Punto de partida | Duda de la prueba | Primera sugerencia | Una ruta comprobada | Qué se escucha al llegar |
|---|---|---|---|---|
| `bypass 01:40.458` | ¿Quién la ayuda a respirar mientras está dormida para esta operación? | Sin sugerencia | `bypass 01:48.133` | La persona está bajo anestesia general. En esta operación un ventilador sostiene la respiración. |
| `bypass trayecto 8` | Cuando dicen que la liberan, ¿de qué estaba agarrada? | Sin sugerencia | `bypass trayecto 9` | Acercate a esta rama. A su lado se ve el tejido que sostiene la arteria. Liberar el vaso significa separarlo con cuidado de lo que lo rodea. |
| `bypass 13:18.799` | ¿Qué nervios pasan por los costados de esa bolsa y tienen que ver con la respiración? | piel · 25 | `bypass 13:26.515` | A los lados del saco descienden los nervios frénicos, que participan en el movimiento del diafragma. |
| `bypass 16:53.708` | ¿Hay algún nombre para la unión entre las dos arterias que queda rodeada por el hilo? | trayecto · 18 | `bypass trayecto 19` | A esa unión se la llama anastomosis. En el modelo quitamos una porción de la pared para mirar por dentro. En la persona esa parte queda cubierta. |
| `bypass 15:16.389` | ¿Qué cronometran en esa muestra y en qué unidad se lee? | Sin sugerencia | `bypass 15:22.165` | Se activa una muestra de sangre y se registra cuánto tarda en formarse un coágulo detectable. La unidad es el segundo. |
| `bypass 15:56.919` | ¿Para qué sirve ese cabezal si el corazón igual sigue latiendo? | estabilizador · 1 | `bypass 16:00.952` | Su función es reducir el movimiento de la zona donde se va a trabajar. |
| `bypass 31:12.958` | Ya casi terminan y aparecen otros tubos. ¿Para qué quedan los drenajes ahí? | Sin sugerencia | `bypass 31:20.756` | El equipo prepara también los drenajes temporales. Permiten evacuar y observar lo que se acumula en la zona operada. |
| `bypass 31:47.057` | Cuando se vea bien la cicatriz, ¿eso me va a decir cuánta sangre está pasando por el puente? | dos_vias · 4 | `bypass 41:10.042` | La piel y el hueso siguen procesos de reparación distintos. El aspecto externo no permite saber cuánto flujo lleva el injerto. |
| `bypass 32:21.043` | ¿Qué documentación necesito para renovar el pasaporte italiano? | corazon transcritos | Sin sugerencia | Sin coincidencia prevista |

**Segundo lote, después de la revisión**

| Punto de partida | Duda de la prueba | Primera sugerencia | Una ruta comprobada | Qué se escucha al llegar |
|---|---|---|---|---|
| `bypass trayecto 5` | Con la cámara adentro del pecho, ¿la izquierda de la persona me queda a mí a la derecha? | corazon exterior | `bypass mamaria` | Ahora mirás la pared anterior desde dentro del tórax. La izquierda de la persona queda a tu izquierda. |
| `bypass mamaria` | ¿Adónde se fue el corazón en esta vista? Recién estaba ahí delante. | corazon exterior | `bypass mamaria` · frase 2 | Para revelar lo que está detrás de los cartílagos, ocultamos por un momento el corazón. |
| `bypass piel 10` | ¿Qué se rompe un poco más abajo para que empiece a aparecer sangre en esa ranurita? | piel · 12 | `bypass piel 11` | Ahora la abertura alcanza un asa capilar. La pared del vaso se interrumpe. Mirá el punto donde la sangre sale al tejido y empieza a llenar el surco. |
| `bypass piel 12` | ¿Cómo puede ese tubito hacerse más angosto por su cuenta y dejar escapar menos sangre? | Sin sugerencia | `bypass piel 14` | Entremos en la pared de esa arteriola. La presión empuja la sangre por la brecha. El músculo que rodea el vaso se contrae, estrecha el paso y ayuda a reducir la pérdida. |
| `bypass 13:18.799` | Hay varias líneas sobre el corazón que se mueve. ¿En qué surco me tengo que fijar para ubicar la descendente anterior? | pericardio · 6 | `bypass 00:49.667` | Buscá la arteria que baja por el surco entre los ventrículos. Se llama descendente anterior. |
| `bypass trayecto 3` | Si por ese lugar angostito todavía pasa sangre, ¿qué problema aparece cuando el músculo necesita más oxígeno? | corazon dos_trombos | `bypass 01:12.576` | Al aumentar la demanda de oxígeno, esa estrechez puede impedir que el flujo aumente lo necesario. |
| `bypass piel 16` | Mientras se forma el tapón veo que también aprietan la zona. ¿Qué cambia en la herida mientras la están apretando? | piel · 15 | `bypass piel 17` | Volvamos a la herida. El equipo no depende solo de la coagulación. En este ejemplo la compresión acerca los tejidos y reduce el escape mientras hay contacto. |
| `bypass conducto` · frase 4 | Aunque el largo alcance, ¿qué pasa con la sangre si en esa curva se le hace una especie de doblez al puente? | Sin sugerencia | `bypass trayecto 15` | El equipo dirige el extremo libre hacia la coronaria. El recorrido forma una curva. Arriba seguimos viendo el mismo origen. Una torsión o una compresión podrían reducir el paso de sangre. |
| `bypass dos_vias` | Si dejaron la placa como estaba, ¿todavía puede cruzar algo por la parte angosta del camino de siempre? | dos_vias · 1 | `bypass trayecto 20` | Observá la trayectoria dorada. Una parte de la sangre todavía puede pasar por la zona estrecha de la coronaria original. La placa sigue ahí. |

**Segundo lote, antes de la revisión**

| Punto de partida | Duda de la prueba | Primera sugerencia | Una ruta comprobada | Qué se escucha al llegar |
|---|---|---|---|---|
| `bypass trayecto 5` | Con la cámara adentro del pecho, ¿la izquierda de la persona me queda a mí a la derecha? | corazon exterior | `bypass mamaria` | Ahora mirás la pared anterior desde dentro del tórax. La izquierda de la persona queda a tu izquierda. |
| `bypass mamaria` | ¿Adónde se fue el corazón en esta vista? Recién estaba ahí delante. | corazon exterior | `bypass mamaria` · frase 2 | Para revelar lo que está detrás de los cartílagos, ocultamos por un momento el corazón. |
| `bypass piel 10` | ¿Qué se rompe un poco más abajo para que empiece a aparecer sangre en esa ranurita? | piel · 12 | `bypass piel 11` | Ahora la abertura alcanza un asa capilar. La pared del vaso se interrumpe. Mirá el punto donde la sangre sale al tejido y empieza a llenar el surco. |
| `bypass piel 12` | ¿Cómo puede ese tubito hacerse más angosto por su cuenta y dejar escapar menos sangre? | red taller_estudio_r_glucosuria@9 | `bypass piel 14` | Entremos en la pared de esa arteriola. La presión empuja la sangre por la brecha. El músculo que rodea el vaso se contrae, estrecha el paso y ayuda a reducir la pérdida. |
| `bypass 13:18.799` | Hay varias líneas sobre el corazón que se mueve. ¿En qué surco me tengo que fijar para ubicar la descendente anterior? | pericardio · 6 | `bypass 00:49.667` | Buscá la arteria que baja por el surco entre los ventrículos. Se llama descendente anterior. |
| `bypass trayecto 3` | Si por ese lugar angostito todavía pasa sangre, ¿qué problema aparece cuando el músculo necesita más oxígeno? | corazon dos_trombos | `bypass 01:12.576` | Al aumentar la demanda de oxígeno, esa estrechez puede impedir que el flujo aumente lo necesario. |
| `bypass piel 16` | Mientras se forma el tapón veo que también aprietan la zona. ¿Qué cambia en la herida mientras la están apretando? | piel · 15 | `bypass piel 17` | Volvamos a la herida. El equipo no depende solo de la coagulación. En este ejemplo la compresión acerca los tejidos y reduce el escape mientras hay contacto. |
| `bypass conducto` · frase 4 | Aunque el largo alcance, ¿qué pasa con la sangre si en esa curva se le hace una especie de doblez al puente? | Sin sugerencia | `bypass trayecto 15` | El equipo dirige el extremo libre hacia la coronaria. El recorrido forma una curva. Arriba seguimos viendo el mismo origen. Una torsión o una compresión podrían reducir el paso de sangre. |
| `bypass dos_vias` | Si dejaron la placa como estaba, ¿todavía puede cruzar algo por la parte angosta del camino de siempre? | dos_vias · 1 | `bypass trayecto 20` | Observá la trayectoria dorada. Una parte de la sangre todavía puede pasar por la zona estrecha de la coronaria original. La placa sigue ahí. |

La posición se refiere a la lista devuelta. El número de frase corresponde a la interfaz, que empieza en 1. El resultado depende de una muestra pequeña de preguntas escritas para esta prueba. Conviene comprobar el destino antes de recomendar un salto. Para la navegación reproducible, usá la frase o el minuto del video correspondiente. Los datos históricos de la edición integrada se conservan en el [acta](Astra32_pruebas.json).

## Cómo verificar la edición

Se contrastaron las 587 frases de la skill portátil con el texto de la aplicación y las 16 posiciones de cada una de las 588 vistas con el índice local. Las 9 408 posiciones incluyen sugerencias que se repiten en distintos lugares. Se comprobó que conservan el destino, la explicación y una referencia. De las 16 posiciones, al abrir F4 se presentan las primeras cuatro. La verificación de los relojes contrastó el primer y el último milisegundo de cada una de las 332 entradas del bypass y de las 26 de la clase de piel. Esto permite comprobar un enlace aunque la búsqueda libre haya sido ambigua.

La aplicación de escritorio completó 1882 comprobaciones de la prueba nativa. Incluyen la ida y vuelta a la incisión, el cambio de condición y el acceso por F4. De las cinco consultas de esa ejecución, la más lenta tardó 20,0 segundos en esta máquina. Las propuestas locales se preparan antes de la búsqueda libre. La prueba del editor se hizo antes del último ajuste del lector. El ensayo de notas utiliza el mismo formato en memoria sin introducir datos de prueba en el cuaderno del usuario.

Desde la raíz del proyecto, `python -I -B -X utf8 Documentacion/Operacion/Astra32_verificar.py --completo --acceso` comprueba los archivos del inventario, los manifiestos del lector y el acceso del escritorio. [Astra32_pruebas.json](Astra32_pruebas.json) registra además el control del video, los identificadores de prueba, la versión y las huellas.

Se conserva la etiqueta local `astra-corazon-04` y la diferencia binaria `Versiones/astra-corazon-04/AnatomyAstra-04-desde-05.zst`. Para recuperar los bytes de la versión anterior hace falta el ejecutable de la 05 con SHA-256 `b3a662d3abca9c9f0a5b474c47f2d80a83749dcd5b135d2945d730a097c079f9`. Al publicar se comprobó el resultado con `zstd -d --patch-from=<ejecutable-05> -c <diferencia>` enviando su salida a un cálculo SHA-256. La huella obtenida fue `bca6ee264b2cd77f8987bd36102f3348eb9dacfa40f9a82768c179468b345c26`. Un reemplazo aislado del ejecutable dejaría los datos y el lector de la versión 05. Antes de restaurar la aplicación completa, contrastá también la etiqueta de fuentes, el inventario de la edición anterior y los paquetes que le corresponden.
