# Cómo se obtiene una medida en la resonancia cerebral

En **Sistema nervioso → Análisis instrumental**, abrí **Resonancia cerebral** y después **Medir una lesión**. Los dos capítulos usan el mismo estudio real. La barra de la derecha permite elegir la altura del corte. **Segmentación** muestra u oculta la superposición y **Seguir guion** retoma el recorrido.

## Qué procede del estudio

Se usan dos volúmenes sin rostro ni cráneo y una máscara revisada por especialistas de la colección de [Filimonova y colaboradores, Scientific Data, 2026](https://doi.org/10.1038/s41597-026-07953-2). Los datos están en [OpenNeuro, ds007045, versión 3.0.0](https://openneuro.org/datasets/ds007045/versions/3.0.0). El [registro del conjunto](https://raw.githubusercontent.com/OpenNeuroDatasets/ds007045/main/dataset_description.json) declara la licencia [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/) y describe la aprobación para publicar datos anonimizados. La aplicación conserva solo muestras de intensidad, etiquetas derivadas y superficies. Los créditos, direcciones de descarga y sumas de verificación constan en el archivo de procedencia.

Los gradientes magnéticos permiten codificar el origen espacial de la señal. El punto de partida de esta reconstrucción son los volúmenes ya procesados que publicaron los autores. El atlas no reconstruye la señal cruda del equipo. [Física de la resonancia, NCBI Bookshelf](https://www.ncbi.nlm.nih.gov/sites/books/NBK564320/).

- **T1 con contraste** permite apreciar zonas donde aumenta la señal después de administrar contraste.
- **FLAIR** atenúa la señal del líquido cefalorraquídeo y ayuda a distinguir alteraciones del contenido de agua en el tejido. Una región brillante puede incluir edema. [Revisión de técnicas de imagen neurológica](https://pmc.ncbi.nlm.nih.gov/articles/PMC3869600/).
- **Coral** reúne todas las regiones etiquetadas, incluidas áreas con realce, otras sin realce o con edema y un posible núcleo de necrosis. Esta unión no indica cuántas células tumorales hay.
- **Dorado** muestra una modificación hecha en el atlas para explorar la sensibilidad de la medición.

## Cómo comprobar el resultado

Ambas secuencias tienen una matriz de 182 × 218 × 182 posiciones alineadas con la plantilla MNI152. El espaciado de la cuadrícula procesada es de un milímetro en las tres direcciones. Copiar ese valor como resolución original de adquisición sería un error. Las tres dimensiones y la [transformación de coordenadas](https://nipy.org/nibabel/coordinate_systems.html) se verificaron antes de combinar las series.

La vista axial se lee desde los pies. Las letras D e I corresponden a la derecha y la izquierda anatómicas de la persona. En este caso la región marcada está en el hemisferio izquierdo, a la derecha de la pantalla. La barra mide 20 mm en la cuadrícula. En el plano de coordenada vertical +23 mm la unión alcanza su mayor área, de 2.389 mm².

Cada vóxel marcado ocupa 1 mm³. Para obtener el volumen se suman los vóxeles de todos los cortes y se divide por mil para pasar de milímetros cúbicos a mililitros. Al dibujar, el motor usa superficies de triángulos obtenidas con [marching cubes](https://thomas.lewiner.org/pub/marching_cubes_jgt.html), suavizadas y simplificadas. Los volúmenes se calculan antes de esos pasos.

| Región | Volumen por vóxeles | Volumen encerrado por la malla | Diferencia |
|---|---:|---:|---:|
| Envolvente tras la extracción, con tejido y líquido | 1.714,109 ml | 1.713,301 ml | −0,047 % |
| Unión de las etiquetas del estudio | 76,549 ml | 76,435 ml | −0,149 % |
| Contorno ampliado en el ensayo | 86,525 ml | 86,430 ml | −0,109 % |

## Qué demuestra el ensayo

Una [dilatación tridimensional](https://docs.scipy.org/doc/scipy/reference/generated/scipy.ndimage.binary_dilation.html) incorpora una sola vez los vecinos que comparten una cara con un vóxel marcado. El cambio añade 9.976 vóxeles, equivalentes a 9,976 ml. El volumen aumenta un **13,03 %** sin que haya transcurrido tiempo entre las imágenes. Cambió la regla de delimitación. Esta variación ilustra la sensibilidad al contorno y no mide el error del especialista ni una progresión clínica.

Las pequeñas diferencias de la tabla describen la conversión de una máscara en una superficie. Una malla podría conservar el volumen y aun así estar desplazada. Para evaluar la coincidencia espacial haría falta comparar referencias con medidas de solapamiento y distancia entre bordes. [Taha y Hanbury, evaluación de segmentaciones tridimensionales](https://pubmed.ncbi.nlm.nih.gov/26263899/).

Se validaron las intensidades de las dos secuencias, las etiquetas y la orientación en los 145 planos con datos. El archivo conserva todos esos planos. La reproducción guiada recorre parte de ellos y el control manual selecciona una posición porcentual. Las cifras se refieren al espacio de la plantilla. Para informar clínicamente el volumen en el espacio original se necesitarían las imágenes y transformaciones de ese estudio, junto con una revisión especializada.

