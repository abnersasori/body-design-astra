# Una ventana, un contexto y varias formas de estudiarlo

## Contrato de navegación

El autor usa «tesseracto» para describir varias entradas a la misma estructura. Al tocar una región, resolvé el objeto de estudio y actualizá los módulos correspondientes en el visor. Reservá el menú principal para las acciones comunes. El resto se vuelve accesible desde el contexto adecuado, el índice o una barra de comandos.

| Estado que se conserva | Qué debe poder cambiar |
|---|---|
| Sistema, región, lado, pieza y escala anterior | Capas, plano de corte, nivel de detalle y rótulos |
| Pregunta y proceso | Anatomía, función, imagen, experimento, historia o evidencia |
| Condición inicial y perturbación | Células, proteínas, flujos, controles y mediciones pertinentes |
| Patología y comparador | Intervención, sitio de acción, respuesta, riesgos y límites |
| Ancla, origen de los datos y versión | Consulta, apertura del modelo, lectura, cita o reproducción desde la misma frase |

Al seleccionar una patología, cambiá coordinadamente la representación de la célula, la alteración de función, las técnicas de examen y la evidencia clínica. Ofrecé alternancia con la situación basal. Una técnica ajena o un capítulo histórico sin relación inmediata quedan fuera del plano. En la última escala, conectá con los fundamentos químicos o físicos que explican el fenómeno observado. Al cerrar una referencia recuperá el estado, incluidos cámara, selección, tiempo y comparación.

## Simulación y datos

Tomá de Automotive Design la separación por subsistemas y de BIM la identidad persistente de cada pieza. La similitud con Grasshopper se refiere a dependencias explícitas. Aprovechá los contratos existentes en la solución. Los siguientes son criterios para ampliarlos, no nombres obligatorios de archivos o campos.

- **Identidad.** Conservá identificador estable, versión, tipo, padre, región, lado, escala, coordenadas, referencias de anclaje y procedencia. Cada fuente debe indicar su alcance.
- **Entradas y salidas.** En la vista aislada son las conexiones anatómicas visibles que el usuario pidió conservar. En cálculo, cada interfaz tiene magnitud, unidad, sentido, intervalo de validez, paso de tiempo, incertidumbre y responsable de producir el valor. No mezcles los dos significados.
- **Estado.** Declará condición habitual, parámetros, perturbación, intervención, comparación, variables derivadas e instrumentos capaces de medirlas. Explicá la hipótesis y los límites del modelo.
- **Ejecución.** Prepará una instantánea compartida, calculá las interfaces y comprometé los estados coherentes al finalizar el paso. El grafo de cálculo de un paso puede ser acíclico. La circulación y la retroalimentación fisiológica pueden tener bucles. Cerrá el lazo mediante estado temporal o un solucionador apropiado. Evitá que el orden de ejecución de órganos cambie los resultados.
- **Verificación.** Comprobá dimensiones, conservación de balances, signo, unidades y respuesta al cambiar una sola entrada. Contrastá con una cuenta independiente. Si el fenómeno es ilustrativo, identificá la simplificación en pantalla. La existencia de una arista pedagógica entre dos vistas no crea una dependencia fisiológica calculada.

## Embeddings, base vectorial y GraphRAG

1. Para una propuesta nueva, consultá en lenguaje natural la intención, estructura, acción, condición y resultado esperados. Reutilizá el codificador local y la base vectorial de la edición. Una lista de sinónimos o la mera coincidencia de palabras no cumplen el pedido de recuperación semántica. Los comandos exactos siguen siendo atajos.
2. Recuperá candidatos por semejanza y expandí relaciones relevantes del grafo. Conservá contenido, versión de fuente, identificador de pieza, procedimiento, evidencia, controles, cita, destino interno y marca de la narración. Diferenciá una relación temática de una relación anatómica, causal o de identidad.
3. Al proponer una ampliación, distinguí **ya cubierto**, **coincidencia parcial** y **pendiente de demostrar**. Antes de recomendar reutilización, verificá que el destino se abre, que coincide la operación y que el resultado es el buscado. Si existe, mostralo dentro de la app y ofrecé escuchar desde la frase. Si falta algo, describí solo esa diferencia. La distancia vectorial por sí sola no demuestra duplicación.
4. Actualizá textos, enlaces, huellas e índices al modificar clases, imágenes, instantes o procedimientos. Al reutilizar un vector, comprobá texto, modelo, revisión, dimensión y normalización. Una cita a una frase se verifica con su texto e identificador actual. Si el audio cambió, resolvé de nuevo el tiempo.
5. Guardá en el contexto de autoría las decisiones de diseño, su motivo, versión, prueba y límites. Mantenelas separadas de la bibliografía biomédica que verá el estudiante. Un asistente debe poder reconstruir por qué existe una vista y cómo ampliarla sin depender de esta conversación.
6. Probá una paráfrasis que no contenga el título, una propuesta duplicada, dos preguntas cercanas de distinto alcance y una sin soporte. Ejemplo de contraste, distinguir «dónde se une el apixabán» de «qué desenlace se midió con apixabán». Ofrecé el resultado verificable o explicá la laguna.

## Trabajo coordinado

Dividí el desarrollo cuando convenga y esté autorizado. Un responsable puede ocuparse de geometría y función, otro de instrumentación e historia, otro de patología y evidencia y otro de integración y pruebas. Cada área debe conservar su revisión científica. Acordá identificadores, unidades, coordenadas, límites de los archivos y marcadores de voz antes de unir las partes. Serializá compilaciones o escrituras que comparten recursos.

Conservá un orden editorial. Una rama paralela puede entregar un gran modelo que no corresponde al capítulo activo. Volvé a la pregunta del alumno antes de decidir qué se muestra. La solución es ampliable cuando una nueva función utiliza los contratos y la navegación existentes y una consulta repetida puede llevar al trabajo anterior.

## Cómo se entrega el trabajo a otro equipo

**Coordinación entre especialistas.** Si un equipo programa el pulmón y otro el corazón en paralelo, acordá el punto de entrega en la vena pulmonar. Ambos deben identificar el mismo lado, el mismo instante y el sentido del flujo. Anotá la unidad, el origen y la incertidumbre de cada variable compartida. Cuando falte una medida, señalá la ausencia. En la integración, avanzá un intervalo, comprobá qué dato recibió la aurícula y regresá a la imagen del pulmón que lo justifica.

**Continuar sin el chat.** El siguiente equipo debe poder encontrar las decisiones del autor junto al proyecto. Empezá por `AGENTS.md` y `SKILL.md` o compartí `GUIA_COMPLETA.md` si el asistente solo acepta un archivo. Mantené la fuente en `Guiones/skills/anatomy-astra`. Para transmitir una preferencia, acompañá cada cambio con la captura anterior, la corrección y la prueba que permite repetirla. Comprobá desde otra carpeta que una búsqueda devuelve la decisión y que el enlace abre el documento correcto.
