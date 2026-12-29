# Buscar mecanismos y estudios en Anatomy Astra

La búsqueda abarca 203 lecciones. Las 40 de farmacología distinguen la alteración, la intervención, la medición y los límites de los resultados. Para explorar, escribí en el buscador y abrí el capítulo numerado junto al fragmento que te interese. Desde allí se pueden consultar sus fuentes. La pestaña Talleres tiene un índice separado. Las cifras de este informe corresponden a las lecciones del atlas.

## Consultas para empezar

| Escribí en el buscador | Qué devuelve y cómo interpretarlo |
|---|---|
| `Qué bloquea el omeprazol` | La lección de farmacología identifica la bomba de protones de la célula parietal y explica por qué disminuye la secreción de ácido. [Revisión farmacológica](https://pmc.ncbi.nlm.nih.gov/articles/PMC3548122/) |
| `Cómo se midió el pH` | El registro gástrico distingue el intervalo de lectura, cada seis segundos, del tiempo observado, veinticuatro horas. Esa frecuencia corresponde al estudio citado. [Publicación original](https://pubmed.ncbi.nlm.nih.gov/9305485/) |
| `Proteínas y calor` | La lección de plegamiento relaciona el aumento de las fluctuaciones térmicas con los cambios de forma y la agregación de proteínas. [Mioglobina y movilidad iónica](https://pmc.ncbi.nlm.nih.gov/articles/PMC7790998/) |
| `GLUT4 y el sóleo` | Se puede pasar de las vesículas de la fibra muscular a la estructura del transportador y luego a la captación de un trazador durante la marcha. La PET resume la actividad de numerosas células en cada vóxel. [Estructura de GLUT4](https://doi.org/10.1038/s41467-022-30235-5) y [estudio de marcha](https://doi.org/10.1371/journal.pone.0215276) |
| `Cómo se mide la fuerza de una fibra de fibrina` | Recupera el ensayo de fuerza sobre una fibra. La resistencia de un filamento aislado resulta insuficiente para predecir una obstrucción coronaria. [Estudio mecánico](https://pmc.ncbi.nlm.nih.gov/articles/PMC2965937/) |

También podés buscar un identificador. [PDB 7WSM](https://www.rcsb.org/structure/7WSM) lleva al modelo de GLUT4 y [EMD-32760](https://www.ebi.ac.uk/emdb/EMD-32760) al mapa de criomicroscopía asociado. El primero describe coordenadas. El segundo representa un volumen reconstruido a partir de imágenes. Consultar estos registros sirve para estudiar la evidencia estructural. Para evaluar el transporte hace falta conocer el ensayo de función.

El objetivo es educativo. Las preguntas que piden elegir un medicamento, ajustar una dosis o recetar para un caso individual quedan fuera de la búsqueda prevista. Una cita junto al resultado señala la referencia disponible en la lección. Una coincidencia por tema no demuestra la premisa de la pregunta.

## Qué se comprobó

Se ejecutó el código de recuperación de C++ con una adaptación de las cadenas, colecciones y lectura de datos del motor. Las 798 preguntas se evaluaron por identificador de capítulo. Se contrastaron los textos y los títulos de las referencias con el catálogo de esta edición. La comprobación fue local, sin abrir enlaces. La prueba no evalúa la interfaz, la voz ni la calidad clínica de los artículos.

| Indicador | Resultado |
|---|---:|
| Capítulo esperado en primer lugar | 533 de 537 |
| Capítulo esperado entre los tres primeros | 535 de 537 |
| Primer capítulo y criterio textual cumplidos | 526 de 537 |
| Abstenciones correctas ante consultas sin respaldo | 260 de 261 |
| Preguntas bibliográficas con el capítulo y la pista de referencia solicitados | 86 de 86 |
| Identificadores de publicaciones y registros recuperados | 372 de 372 |
| Intervenciones encontradas al escribir el subtítulo | 40 de 40 |

Las consultas bibliográficas están incluidas en las 798 preguntas. Los identificadores se comprobaron aparte. Entre los controles adicionales, 282 búsquedas generadas con fórmulas fijas comprobaron subtítulos, nombres de sustancias y la etapa de la explicación. El título de cada intervención se comparte con la patología. Su subtítulo permite distinguir ambas versiones. Dos capítulos de patologías se llaman «Miopatía mitocondrial».

**Alcance de la prueba.** El equipo del buscador escribió las preguntas y revisó los resultados. Las cifras describen una batería de regresión. Para estimar la precisión con visitantes reales harían falta consultas recogidas de forma independiente.

## Comparación con la versión anterior

| Mismas 544 preguntas | 163 capítulos | 203 capítulos |
|---|---:|---:|
| Capítulo esperado primero | 346/354 | 352/354 |
| Capítulo esperado entre los tres primeros | 352/354 | 354/354 |
| Abstenciones correctas | 187/190 | 190/190 |
| Referencias bibliográficas esperadas | 63/63 | 63/63 |

Además de esas 544 preguntas, se usaron 64 de instrumentos y mecanismos, 70 de farmacología y 30 de descarte. Se reservaron otras 60 para examinar vocabulario nuevo. Una vez conocidos los resultados se amplió el reconocimiento de variantes verbales y se contrastó el resultado con 30 formulaciones adicionales. En las 708 preguntas anteriores a esa revisión se mantuvo el primer resultado.

| Preguntas de vocabulario | Primera evaluación | Tras el ajuste |
|---|---:|---:|
| Capítulo correcto entre las 40 consultas con respuesta | 29/40 | 39/40 |
| Abstención correcta entre las 20 sin respaldo | 19/20 | 20/20 |
| Capítulo correcto en las variantes adicionales | 4/20 | 19/20 |
| Abstención correcta en las variantes adicionales | 8/10 | 9/10 |

La primera columna conserva los fallos de la reserva. La evaluación posterior reutiliza esas preguntas y sirve como control de regresión.

### Dónde falló

- Una pregunta sobre espectroscopia muscular recuperó primero «Seguir el carbono». Las otras dos lecciones esperadas figuraban entre las tres primeras. Al comparar las hojas de la pleura, el primer capítulo explicó su anatomía y el segundo mostró la ecografía buscada.
- La consulta sobre cómo se protege la mucosa del estómago recuperó el capítulo del reflujo. Una forma de llegar al mecanismo es buscar `El ácido del estómago`. Para la pregunta que usaba «se borran las cargas», funciona `proteínas y calor`.
- Una pregunta sobre neuronas en la vena de un árbol devolvió una explicación de las neuronas. Es un falso positivo. La coincidencia de palabras no establece esa relación.
- Al preguntar por el hallazgo de los capilares en el pulmón de rana, el buscador localizó el capítulo correcto. El extracto describía cómo se observó el tejido y omitió la continuidad de los vasos. Abrí la lección para ver la explicación completa.
- El control textual es estricto. Por ejemplo, una consulta exigía «hemorragia» y la lección emplea «sangrado». En dos consultas de código estructural, el buscador devolvió el título del registro solicitado y el control esperaba además una frase de narración. Ambos casos figuran como fallos de extracto.

## Cómo se relacionan los capítulos

El índice de prueba contiene 1801 fragmentos, 874 referencias de capítulo a 583 fuentes distintas, 203 rutas de aula y 338 conexiones temáticas. Cada fuente conserva su URL completa. Por ejemplo, se distinguen 16 fichas de DailyMed por su identificador `setid`, aunque compartan la ruta del sitio web.

El buscador combina coincidencias de términos mediante BM25 y 8098 vectores de 384 componentes producidos con [MiniLM multilingüe](https://huggingface.co/sentence-transformers/paraphrase-multilingual-MiniLM-L12-v2). La consulta se proyecta con los términos y expresiones reconocidos. Se consideran vecinos del grafo con bibliografía comprobable. Hay 30 secuencias que pueden cruzar de capítulo y 64 pasajes anotados para localizar explicaciones dentro de una misma lección.

Las rutas del aula sirven para explorar. Los enlaces de búsqueda siguen el proceso estudiado. Compartir una tomografía o una licencia de imagen no crea un vínculo de evidencia. Las citas conservan su origen, incluso cuando la respuesta reúne fragmentos de varios capítulos.

Al repetir el banco con las aristas desactivadas cambió el primer resultado de una pregunta. También cambiaron 176 listas de tres y 62 respuestas textuales. La pregunta sobre el paso del oxígeno desde los alvéolos al corazón recuperó con el grafo la barrera alveolar, las vénulas y la llegada a la aurícula izquierda. Sin aristas, uno de los fragmentos se refería a los lóbulos pulmonares. En `GLUT4 y el sóleo`, el grafo permite abrir desde los resultados las otras dos escalas de observación.

## Repetir la prueba

En la carpeta `muestra` del archivo `PruebasBusqueda203.zip`, abrí `comparacion.csv` para revisar cada consulta o `resumen.json` para ver los recuentos, las huellas de los archivos y los errores. La versión actual se identifica por la huella SHA-256 de `indice.json`.

```text
86d66e923e494ac670854cc2d547d516b3931e538d13abc22320cfb800c9c57c
```

Para repetir el cálculo, descomprimí el paquete y ejecutá en su carpeta los comandos que quieras probar. Se necesitan Python 3 y GNU g++ con C++20 accesible mediante PATH o la variable CXX. No se requieren Unreal, conexión de red, descargas ni paquetes adicionales de Python.

```powershell
python reproducir.py
python consultas.py actual "Cómo se midió el pH" "Qué bloquea el omeprazol"
python consultas.py actual "GLUT4 y el sóleo" "PDB 7WSM" "EMD-32760"
python consultas.py actual "GLUT4 y el sóleo" --sin-grafo
```

El ensayo escribe en `resultados`. La carpeta `anterior` contiene el catálogo de 163 capítulos. La carpeta `primera` conserva el índice previo a la ampliación de vocabulario. La carpeta `actual` contiene el índice reciente. Los scripts de la subcarpeta `generador` documentan cómo se construyó cada índice en el proyecto. La prueba utiliza directamente los vectores guardados.

