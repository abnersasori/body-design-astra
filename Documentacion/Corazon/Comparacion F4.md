# Búsqueda de cardiología · revisión 02
Esta evaluación corresponde a la revisión previa a Operación. Buscá por significado con F4 en el libro. Los resultados abiertos llevan al capítulo y, cuando procede, a la frase o a la imagen. Las propuestas de incorporación se comparan con lo existente y requieren revisión humana. La similitud vectorial no demuestra identidad ni valida una afirmación clínica.

## Qué cambió
El índice combina las representaciones vectoriales multilingües E5 de 384 componentes y el reordenamiento de pasajes con MiniLM. Se comparan el capítulo, la descripción de su imagen y la ventana de frases contiguas. La relación con el grafo conserva una ruta verificable al modelo. Hay 1.505 frases y 112 lecturas visuales. La selección de las ventanas parte del libreto. No se entrenó el modelo con las preguntas.

## Cómo leer los resultados

| Conjunto | En primer lugar, antes | En primer lugar, revisión 02 | Entre los tres, antes | Entre los tres, revisión 02 |
|---|---:|---:|---:|---:|
| Ajuste, 30 preguntas | 23 | 28 | 27 | 30 |
| Reserva, 18 preguntas | 8 | 12 | 11 | 16 |

Cuatro controles de ajuste y tres de reserva trataron asuntos sin respuesta directa. Ninguno dio coincidencia fuerte. El tamaño de la muestra es pequeño. Los fallos de la reserva incluyen la distinción entre contracción y relajación isovolumétricas y una ruta al pulso. No extrapolar estos números a otras especialidades.

Ejecutá verificar_preguntas.py para repetir el recuento y abrí preguntas_corazon.json para ver cada consulta, respuesta admitida, pasaje propuesto y posición. Las preguntas de ajuste se usaron para escoger la versión. Las de reserva se evaluaron por separado. Para volver a ejecutar el motor de esta fecha, usá la revisión astra-corazon-02 y el punto de entrada de Coordinacion/consultar.py.

En el paquete de esta revisión se comprobaron otras cuatro preguntas de lectura de la coronaria. Las cuatro llegaron a una vista admitida. La cámara de la demostración de infarto quedó 1,7 píxeles fuera del margen vertical de centrado a 1,50 s en la prueba de 1600 por 900. Las siguientes posiciones sí cumplieron. La revisión se mantiene como punto recuperable.
