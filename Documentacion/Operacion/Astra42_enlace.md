# De la operación a la dermis

**Edición 06 de Anatomy Astra** · [Inicio y accesos](Astra32_continuar.md) · [Procedencia anatómica y lectura de la lámina](../../Guiones/skills/anatomy-astra-operaciones/references/del-acto-al-detalle.md) · [Regla reutilizable](../../Guiones/skills/vista-del-principiante/references/del-acto-al-detalle.md)

## Prueba con la vista del estudiante

Abrí la incisión desde el inicio. Antes del contacto, identificá la piel sobre el centro del pecho, el esternón que queda debajo y la marca turquesa. Señalá en qué sitio el vaso aún contiene sangre. Al pasar la punta por la marca, seguí el cambio de continuidad del vaso. Después identificá la gota en el pecho. Si es necesario, pausá el movimiento y repetilo. La aparición de la gota se explica por la lesión de un vaso en la piel. El esternón y el corazón aún quedan por debajo.

La raya dorada es el plano de observación. La vista gira para orientar el perfil. La preparación de laboratorio se muestra por separado. La [micrografía de piel humana](https://doi.org/10.3390/life11101033) y [las medidas ecográficas](https://qims.amegroups.org/article/view/137923/html) corresponden a fuentes diferentes. La lámina permite comparar el orden de las capas. El movimiento local, la escala de herramientas y el tiempo están adaptados para enseñar. No puede deducirse profundidad en un paciente ni una pérdida de sangre en mililitros.

## Contrato de continuidad

| Origen | Entrada que se conserva | Cambio visible | Salida |
|---|---|---|---|
| Paso de incisión | Piel 2247, esternón 506 y posición local del tórax | La trayectoria del filo atraviesa el marcador y el mismo avance alimenta el corte transversal | Primer cambio del vaso y del borde |
| Reproducción automática | Se cruza el inicio de la tercera frase de la incisión, a los 11,112 s | La frase 4 del acercamiento parte de la gota ya visible | Al final sigue el esternón según la relación del paso |
| Acceso manual | Capítulo, tiempo, pausa, giro, elevación y aumento | B abre la clase. B devuelve el punto guardado. En P, A y B comparan escenarios | El regreso manual evita repetir automáticamente el acercamiento |
| Muestra humana | Orientación de la superficie, contorno y capas | La pantalla coloca juntas la recreación y la micrografía independiente | Cita, procedencia y límites en F |
| Ensayo | Herida inicial, punto de observación y reloj comunes | La punta retira líquido. En B la presión y el cierre cambian el aporte | Comparar la evolución tras retirar la punta |
| Pregunta | Capítulo y frase activa | F4 ofrece cuatro observaciones y la ruta a cada una | Si la orientación es débil queda marcada como pista verificable |

Para comprobar la animación, revisá [el reloj](../../Source/BodyDesign/AstraInstantePiel.h), [la segunda cámara](../../Source/BodyDesign/AstraDoblePiel.inl), [el plano que gira](../../Source/BodyDesign/AstraOrientarPiel.inl), [el laboratorio](../../Source/BodyDesign/AstraCorteLamina.inl), [el recipiente](../../Source/BodyDesign/AstraRecipiente.inl) y [el ensayo funcional](../../Source/BodyDesign/AstraEnsayoBorde.inl). El punto de entrada automático está en [AstraOperacion.cpp](../../Source/BodyDesign/AstraOperacion.cpp). El control de tiempo y la selección toman el mismo documento [borde.json](../../Content/Datos/Astra/operacion/borde.json).

## Material audiovisual y pruebas

| Archivo | Cuadros a 24 por segundo | Duración en s | Capítulos | Bloques SRT | Correlación de audio mínima |
|---|---:|---:|---:|---:|---:|
| Bypass coronario · La incisión en dos escalas | 852 | 35.500 | 5 | 8 | 0.9999 |
| Bypass coronario · El acercamiento durante la operación | 1017 | 42.375 | 4 | 10 | 0.9999 |
| Bypass coronario · De la incisión al capilar | 6647 | 276.958 | 7 | 73 | 0.9999 |

El video se capturó directamente en Unreal a 1920 × 1080. Para verificarlo se decodificó cada fotograma, se cotejó la voz por frase y se comprobó cada capítulo. La edición de la película de 41:52 continúa disponible. La lista de VLC hace referencia a los tres archivos. Se comprobaron los intervalos y los archivos locales. No se ensayó la reproducción en VLC. El MP4 del capítulo funciona de forma autónoma.

En [la toma de la operación](<../../../../Videos/chat gpt/Medicina/Corazón/Bypass coronario/Extractos/Bypass coronario · El acercamiento durante la operación.mp4>), el grabador cruza el mismo instante que activa la lección dentro de la aplicación. El color turquesa identifica la misma marca. Se midió el centro de ese anillo entre los fotogramas 266 y 267. Sobre una copia de análisis en memoria a 960 × 540, la diferencia pasó de 21.69 a 0.00 píxeles. Esta prueba mide continuidad visual. La comparación anatómica usa las fuentes de la lección.

El extracto de dos escalas y el capítulo largo se grabaron con el mismo modelo y tienen sus propios relojes. Los temporizadores del recorrido interactivo se prueban independientemente de los clips. La prueba desde el acceso de escritorio registró 1965 comprobaciones correctas, 0 fallos y 6 consultas dentro de la aplicación. El ensayo geométrico registró lo siguiente.

Muestras del frente 113756 intactas y 393136 abiertas. Pares A/B 20002. Error del reloj 5.551e-16. Inicio asa 0.16520, rama 0.29430

## Retomar el trabajo en otro chat

Pasá el ZIP completo. Abrí la carpeta de la skill y probá estos tres comandos desde ella. Funcionan con Python y los datos del paquete, sin consultar un servicio externo.

~~~text
python -I -B -X utf8 scripts/consultar.py --criterio 386
python -I -B -X utf8 scripts/consultar.py --dentro borde --tiempo 01:14
python -I -B -X utf8 scripts/consultar.py --camino 09:10.144 borde/12
~~~

El primero explica cómo decidir en qué instante acercarse. El segundo lleva a la micrografía. El tercero conecta la marca del largometraje anterior con la repetición de la herida en dos escalas. Mientras las vistas de la operación conservan su reloj, el detalle tiene su propio contador. En el paquete los números de frase empiezan en 1.

Para interpretar preguntas nuevas en lenguaje libre se necesita el motor de embeddings indicado en [la guía del lector](../../Guiones/skills/anatomy-astra-operaciones/references/consulta.md). El ZIP conserva vectores, pasajes, relaciones y comandos. La escena interactiva está en Anatomy Astra.

## Qué se midió en las preguntas

El lector combina la [base vectorial de la escena](../../Coordinacion/CardioGrafo/borde.sqlite3), 125 pasajes de 384 dimensiones y 125 relaciones. Son cinco pasajes y cinco salidas por momento, de las que cuatro guían la exploración y una remite al origen. El recorrido portátil contiene 53 escenas y 612 frases. La lección nueva tiene 25 instantes. Cualquier edición debe preservar el texto de la voz que el reproductor verifica antes de saltar. Los comandos se cuentan desde uno y los índices internos desde cero.

El [paquete para otro chat](<../../../../Videos/chat gpt/Medicina/Colección/Realidad aumentada/Guías de producción/Anatomy Astra · Operaciones y contexto.zip>) reúne 400 criterios de producción y 56 temas en su edición actual. Los 384 identificadores de la edición anterior conservan archivo y línea. El lector contiene 3784 vectores de pasajes y criterios. La frase 8 remite a la procedencia de la muestra. La frase 14 recupera la sincronización del corte y las cámaras. La 25 trata el regreso al punto de entrada. Los criterios de enseñanza se consultan por separado de las fuentes médicas.

Se comprobaron los 25 comandos, los 625 pares de destinos internos del capítulo, 51 intervalos del conjunto de clases y las 332 entradas del largometraje. La prueba sobre la matriz almacenada comprueba asociación y rutas. La prueba con E5 real y lenguaje libre se guarda aparte.

- El primer lote tuvo 18 preguntas sobre la escena y 6 controles. El sistema encontró 5 destinos esperados antes de introducir el contexto. Al repetirlo tras el ajuste, 6 aparecieron por recuperación, 9 mediante orientación a la vista y 12 de 12 controles se mantuvieron fuera de la ampliación. La repetición incluyó los seis controles también con el microscopio abierto.
- En un segundo lote de otro lector la primera pasada produjo 7 destinos, 5 pistas aceptables y 2 sugerencias de pantalla equivocadas en 5 controles. En la revisión intermedia se excluyeron las dos pistas contextuales erróneas, aunque quedaron dos resultados débiles de revisión. Tras ajustar la separación de temas, al repetirlo sobre las mismas preguntas se obtuvieron 7 destinos por recuperación y 6 pistas de orientación entre 16 preguntas, con 5 de 5 controles fuera de la ampliación. Se evalúa la localización de material. Una coincidencia puede ser insuficiente para responder. Los ensayos no demuestran aprendizaje en personas ni precisión para diagnosticar.
- Si la fuente es la propia pantalla, el lector separa esa orientación de una coincidencia semántica y muestra su procedencia. Una propuesta para un autor conserva el aviso de revisar duplicados. Nunca debe autorizarse contenido nuevo ni descartarse una duda por la sola similitud del texto.

### Límites planteados por el segundo lector

- **Si esta piel es de otra persona, ¿cómo sé hasta dónde llegó la hoja en el paciente?** No se observa un paciente intervenido.
- **¿Todo lo que se juntó ahí cuenta como sangre que perdió el paciente?** Recipiente esquemático sin calibración de pérdidas del paciente.
- **¿Esos hilos los largan las plaquetas o se forman en la sangre que las rodea?** Se reconoce la fibrina, no se modelan todas las vías del plasma.
- **¿Cómo les llega oxígeno a las células de la superficie de la piel si ahí no hay vasos?** La red vascular se muestra sin calcular el consumo epidérmico.
- **¿Por qué se separan los bordes de la piel después de que pasa el bisturí si nadie tira de ellos?** No hay un modelo validado de las fuerzas que separan los planos.
- **¿Cómo encuentran las plaquetas el lugar donde se rompió un vasito de la piel sin pegarse a todo el recorrido?** Se representa la agregación, no toda la selectividad molecular.
- **¿Se puede saber cuánto mide de verdad una capa de piel por una foto al microscopio si no dice cuánto la agrandaron?** Las cifras son mediciones externas, no hay una regla calibrada para esa lámina.

[Resultados y huellas de los ensayos](Astra32_pruebas.json) · [Inventario técnico](Astra32_inventario.json) · [Cómo llevarlo a otro chat](../../Guiones/skills/anatomy-astra-operaciones/references/consulta.md)
