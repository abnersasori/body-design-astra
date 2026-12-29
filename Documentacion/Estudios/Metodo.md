# Cómo se obtuvo y cómo se puede auditar la tabla

[Volver al resumen de cobertura](../Evidencia/Material%20de%20cobertura/Cobertura.md)

## Archivos de consulta

| Archivo | Qué contiene |
|---|---|
| [Piezas.csv](../Evidencia/Material%20de%20cobertura/Piezas.csv) | Una fila por identificador original, desde 0 hasta 2247. La última parte de la fila conserva el rótulo heredado y el archivo que contiene la superficie. |
| [Mallas_TC.csv](../Evidencia/Material%20de%20cobertura/Mallas_TC.csv) | Una fila por reconstrucción, desde 1 hasta 110. Distingue los ID de igual alcance de los de partes, conjuntos o simple contexto. Conserva la clave original de TC y los desplazamientos en bytes dentro de los archivos de la aplicación. |
| [Tecnicas.csv](../Evidencia/Material%20de%20cobertura/Tecnicas.csv) | 63 fichas de técnicas y preguntas anatómicas. 62 se usan en el atlas y una adicional cubre la glándula tiroides de la TC. Se puede consultar el alcance de cada método en las fuentes enlazadas. |
| [Referencias.csv](../Evidencia/Material%20de%20cobertura/Referencias.csv) | 42 artículos científicos, 23 guías de RadiologyInfo de ACR y RSNA, el depósito de datos, su licencia y las notas de la versión. Incluye los enlaces de PubMed, DOI y texto completo cuando están disponibles. |
| [Geometria.csv](../Evidencia/Material%20de%20cobertura/Geometria.csv) | Los dos rótulos de origen, las etiquetas de sistema, medidas de cada pieza en milímetros, lado, triángulos y firma de la malla heredada. |
| [Revisiones.csv](../Evidencia/Material%20de%20cobertura/Revisiones.csv) | 63 observaciones de procedencia, identificación, clasificación, tamaño y geometría repetida. Son advertencias para revisar, no diagnósticos. |
| [Escala.csv](../Evidencia/Material%20de%20cobertura/Escala.csv) | Dimensiones de las cajas de las 82 parejas nominales. No asigna una pieza distinta a cada porción de una máscara conjunta. |
| [Pares_cercanos.csv](../Evidencia/Material%20de%20cobertura/Pares_cercanos.csv) | 29 parejas con cajas del atlas muy próximas y firmas diferentes. La cercanía puede ser normal en estructuras contiguas o anidadas. |
| [Origenes.csv](../Evidencia/Material%20de%20cobertura/Origenes.csv) | Huellas SHA-256 del inventario, los diez archivos GLB, los rótulos superpuestos y los activos de TC consultados. |

Los CSV usan UTF-8 con marca de codificación, coma entre campos y punto decimal en columnas numéricas. Si una hoja de cálculo concentra la fila en una sola celda, importá desde texto CSV y elegí coma como separador. Las listas dentro de una celda usan una barra vertical. Las celdas de TC vacías indican que se dejó la pieza sin vínculo. Un ID del atlas no es el índice de una máscara.

## Qué se cotejó

Se usaron el inventario `Fuente/piezas.json` y los diez archivos de geometría `Fuente/*.glb` de Body Design presentes en Anatomy Astra. Se comprobaron los nombres y el orden de las piezas contra `Guiones/datos.json`. El código comprueba que todos los vértices de un triángulo compartan el identificador codificado en la primera componente de `TEXCOORD_0`. También comprueba que todos los ID del inventario aparezcan en sus archivos y que cada uno tenga superficie con área positiva.

| Archivo de origen | ID | Piezas | Mismo alcance nominal, sin borde | Mismo alcance nominal, con borde | Parte o conjunto | Solo contexto | Sin vínculo específico |
|---|---|---:|---:|---:|---:|---:|---:|
| musculo.glb | 0–431 | 432 | 4 | 2 | 4 | 19 | 403 |
| hueso.glb | 432–721 | 290 | 47 | 7 | 18 | 0 | 218 |
| arteria.glb | 722–1355 | 634 | 3 | 0 | 11 | 2 | 618 |
| vena.glb | 1356–1758 | 403 | 2 | 0 | 17 | 27 | 357 |
| nervio.glb | 1759–1902 | 144 | 0 | 0 | 0 | 94 | 50 |
| viscera.glb | 1903–2181 | 279 | 12 | 0 | 58 | 30 | 179 |
| union.glb | 2182–2223 | 42 | 0 | 0 | 0 | 0 | 42 |
| fascia.glb | 2224–2229 | 6 | 0 | 0 | 0 | 0 | 6 |
| reconstruido.glb | 2230–2246 | 17 | 5 | 0 | 0 | 2 | 10 |
| piel.glb | 2247 | 1 | 0 | 0 | 0 | 0 | 1 |
| **Total** | **0–2247** | **2.248** | **73** | **9** | **108** | **174** | **1.884** |

El archivo de origen es una agrupación de almacenamiento. Por ejemplo, `hueso.glb` incluye estructuras del ojo y `vena.glb` incluye territorios hepáticos. El nombre `reconstruido.glb` identifica añadidos del atlas anterior, incluidos cinco lóbulos pulmonares. No acredita que procedan de las TC actuales. En las tablas de anatomía se preservan 1.683 rótulos heredados distintos. Un mismo nombre puede corresponder a varios fragmentos, divisiones o representaciones.

El rótulo de lectura se contrasta contra `Guiones/rotulos_astra.json`. La versión auditada contiene 351 ajustes de texto, entre ellos 335 adaptaciones al español, ocho cambios de lado, cinco aclaraciones sobre ramas coronarias y tres descripciones por región. Los rótulos superpuestos no alteran los vértices. La columna «Sistema de consulta» ayuda a localizar las piezas y evita algunas asociaciones heredadas equívocas, como los ventrículos del encéfalo etiquetados también como circulatorios. Las categorías originales siguen disponibles en [Geometria.csv](../Evidencia/Material%20de%20cobertura/Geometria.csv).

## Reglas de correspondencia

El cruce se definió mediante listas explícitas de ID en [cotejo.py](../Evidencia/Material%20de%20cobertura/reproducir/cotejo.py). Se usaron denominación anatómica, lado, nivel, tipo de tejido, extensión de la etiqueta y relaciones parte–todo. Se revisaron las cajas de las 82 parejas nominales. No se calculó un ajuste espacial entre los modelos.

- Un mismo vaso, músculo, órgano, hueso o lóbulo con nombre y lado compatibles puede tener relación nominal. Esta clasificación exige una sola pieza candidata por máscara.
- Si el dominio de una máscara es mayor o menor que el de la pieza se consignó como parte o conjunto. El sacro heredado, por ejemplo, no se equiparó a una etiqueta de S1.
- Cuando se conoce el órgano de referencia pero no se puede afirmar la inclusión de la pieza, la relación se limita al contexto. Un encéfalo global no individualiza una región cerebral.
- Sin evidencia suficiente se dejaron vacías las columnas de la malla. No se cruzaron tráquea y ramas distales, arterias y venas pulmonares, vértebras y discos, tiroides y cartílago tiroides, ni ventrículos cerebrales y cardíacos.
- Para cada TC se muestra el vínculo más específico disponible. Diez máscaras tienen vínculos de más de una categoría. Las tres columnas de ID en la tabla inversa conservan esas diferencias.

Las preguntas y técnicas de [metodos.py](../Evidencia/Material%20de%20cobertura/reproducir/metodos.py) se escogieron por región y escala. Un artículo sobre una región concreta puede orientar una comparación análoga sin validar todos los rótulos de ese grupo. La propuesta no implica que sea necesario solicitar una exploración médica ni que deba administrarse un medio de contraste.

## Medidas y controles geométricos

En las superficies originales se transformaron los metros del archivo GLB en milímetros y se reordenaron los ejes como `(X, Z, Y)`. En este modelo X positiva señala el lado izquierdo del cuerpo, Y positiva apunta hacia delante y Z positiva hacia arriba. Se compararon centro y dimensiones de la caja de cada pieza con los valores de `datos.json` convertidos de centímetros a milímetros. Las 2.248 piezas cumplen una tolerancia de 0,00525 mm debida al redondeo de los archivos. Es una comprobación de coherencia digital, no de exactitud anatómica. El conjunto abarca aproximadamente 1.719,47 mm de altura.

La superficie heredada contiene 1.754.466 triángulos. Por pieza se ordenaron las coordenadas originales de los vértices y se normalizó el orden de los vértices de cada cara y de las caras entre sí. La firma SHA-256 ignora numeración, orientación de la cara y orden de almacenamiento, sin redondear las coordenadas binarias. Las parejas **479/529, 873/901, 875/1078, 876/1079 y 2198/2206** tienen la misma firma. Esta cuenta distingue 2.243 geometrías por triangulación y coordenadas. Una retriangulación de la misma superficie puede dar otra firma.

Para una segunda revisión se buscaron cajas cuyos seis extremos difieren menos de 1 mm y cuyas firmas no coinciden. Para cada vértice de una pieza se midió la distancia al vértice más cercano de la otra en milímetros y se repitió en sentido inverso. [Pares_cercanos.csv](../Evidencia/Material%20de%20cobertura/Pares_cercanos.csv) registra las medianas y el percentil 95. Un valor redondeado a cero no prueba igualdad. Las distancias dependen de la densidad de la malla. El límite de 1 mm es un filtro de revisión y carece de significado clínico.

En [Escala.csv](../Evidencia/Material%20de%20cobertura/Escala.csv) se compara, para cada pareja nominal, la mayor de las tres dimensiones de la caja del atlas con la mayor dimensión de la caja de la máscara. La orientación, la postura y la extensión capturada alteran esas dimensiones. La rotación de las costillas, el llenado de la vejiga y la inspiración son ejemplos de posibles diferencias. No se usó la razón entre dimensiones para escalar o deformar modelos.

### Casos que necesitan especial cuidado

- Los pares de lado 170/171, 395/405, 1694/1724 y 1800/1801 se contrastaron con la posición, la mediana de los vértices y sus parejas. En una estructura oblicua o en un órgano que cruza el plano medio, el lado de una rama puede referirse al órgano, aunque la rama esté en la otra mitad del cuerpo. Por esa razón no se invirtieron automáticamente otros rótulos.
- El ID 1420 está en el muslo izquierdo, con el centro a 77,37 mm a la izquierda del plano medio y a una altura local de −151,28 mm. El rótulo original indica vena peronea derecha. El atlas tiene otras dos piezas de pierna con el nombre peronea en 1417 y 1427. Se conserva la descripción de región sin proponer un nombre vascular definitivo.
- Las parejas 1494/1546 y 1357/1547 tienen rótulos de segmentos hepáticos diferentes y extremos de caja que difieren menos de 0,32 mm. Para distinguir territorios hepáticos hay que examinar las ramificaciones en los cortes. La [segmentación de vasos hepáticos](https://pubmed.ncbi.nlm.nih.gov/21507229/) y la [definición del lóbulo caudado por ramas portales](https://pubmed.ncbi.nlm.nih.gov/33330828/) muestran por qué es importante explicitar el criterio.
- En la escápula derecha de `s0667` la coordenada de volumen `[85, 92, 398]` corresponde a un vóxel aislado. Los otros 42.471 puntos ocupan índices X de 200 a 288. Con paso de 1,5 mm, 89 posiciones ocupan 133,5 mm. La caja completa de 204 posiciones abarca 306 mm. La comprobación conserva el dato aislado y no modifica la máscara.
- La máscara del sacro comparte 144 vóxeles con L5 y ninguno con S1. Las etiquetas se consultaron por separado en `mascaras.bin`. Un mapa de una sola etiqueta por punto pierde información en solapamientos.

## De la imagen al modelo tridimensional

La [guía del grupo de modelos 3D de la RSNA](https://doi.org/10.1186/s41205-018-0030-y) sirve de referencia metodológica para exigir una resolución adecuada y verificar la geometría derivada. Esta auditoría no certifica usos clínicos.

1. Elegir una serie que cubra la estructura y conservar el espaciado, la orientación y la matriz que sitúa los cortes. Un vóxel es una muestra tridimensional del estudio.
2. Identificar el contorno de interés. En estos dos casos se partió de máscaras ya publicadas. Una etiqueta global no genera por sí misma los límites de los componentes internos.
3. Reconstruir la superficie de la máscara en unidades físicas. El generador de Anatomy Astra empleó extracción de isosuperficie, suavizado y reducción de triángulos con controles de volumen y topología.
4. Cotejar la superficie con la máscara de origen y con los cortes. El coeficiente de Dice mide el solapamiento entre dos selecciones de puntos. En las 110 superficies de TC, el mínimo registrado es 0,9953045 frente a sus propias máscaras. Este valor no mide la semejanza con Body Design ni verifica la exactitud clínica de las etiquetas originales. Los 683.620 triángulos de TC y sus métricas se tomaron de la auditoría previa.
5. Para comparar con otra persona haría falta alinear los sistemas de coordenadas, comprobar puntos anatómicos independientes y registrar el error local. No se realizó esa transformación entre atlas y pacientes. Una radiografía simple pierde información de profundidad. Un [sistema radiográfico biplanar](https://pubmed.ncbi.nlm.nih.gov/26883033/) puede estimar modelos óseos con vistas calibradas y supuestos adicionales. La [ecografía tridimensional con sonda rastreada](https://pubmed.ncbi.nlm.nih.gov/19375081/) permite contrastar localmente algunos músculos.

Las fuentes de las imágenes son las TC y máscaras de [TotalSegmentator 2.0.1](https://zenodo.org/records/10047292), publicadas por Jakob Wasserthal bajo [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). La [publicación original](https://pubmed.ncbi.nlm.nih.gov/37795137/) trata 104 estructuras de la primera versión. En la siguiente versión pública hay 117 etiquetas. El proyecto [documenta precauciones sobre los extremos de las costillas y la distinción entre colon e intestino delgado](https://github.com/wasserth/TotalSegmentator/blob/master/resources/improvements_in_v2.md).

En esta selección se excluyeron las dos etiquetas de quistes renales y las del cráneo y de las vértebras C1 a C4 con cobertura insuficiente. Del estudio de la cabeza se usó la etiqueta del encéfalo y se limitó el contexto de imagen visible. Se conservaron los tamaños de rejilla de 295 × 295 × 454 para `s0667` y 180 × 180 × 125 para `s0187`. Las dos rejillas son independientes. Trece etiquetas alcanzan un borde del volumen y 20 superficies tienen componentes desconectados. Esto último requiere interpretación según el caso, porque algunas etiquetas agrupan estructuras separadas por diseño.

## Cómo reproducir la auditoría

El paquete incluye consultas, resultados y programas, sin redistribuir los modelos GLB ni los volúmenes médicos. Para comprobar **las tablas entregadas** basta con Python 3.11 o posterior. Desde la carpeta donde se extrajo el paquete, ejecutá el siguiente comando con las comprobaciones de Python habilitadas.

```powershell
python .\reproducir\validar_tablas.py .
```

Para generar las tablas desde los archivos del proyecto se necesitan Python y NumPy. La prueba se hizo con Python 3.13.2 y NumPy 2.2.3. En una copia de trabajo del directorio `reproducir`, reemplazá la ruta de ejemplo por la carpeta del proyecto que contiene `Fuente`, `Guiones` y `Content`. Los programas leen el proyecto y escriben en el directorio donde se ejecutan.

```powershell
$proyecto = 'D:\Proyectos\Anatomy Astra'
python .\inventario.py $proyecto
python .\comparar.py $proyecto
python .\exportar.py $proyecto
python .\validar_tablas.py .
```

[Inventario](../Evidencia/Material%20de%20cobertura/reproducir/inventario.py) crea el registro intermedio desde GLB. [Comparar](../Evidencia/Material%20de%20cobertura/reproducir/comparar.py) evalúa las parejas de cajas próximas. [Exportar](../Evidencia/Material%20de%20cobertura/reproducir/exportar.py) integra las asignaciones y la bibliografía con las [comprobaciones focalizadas](../Evidencia/Material%20de%20cobertura/reproducir/auditoria.py). [Validar](../Evidencia/Material%20de%20cobertura/reproducir/validar_tablas.py) vuelve a leer las nueve tablas, verifica recuentos, nombres, enlaces entre tablas, avisos, correspondencia de lados y controles negativos. Las aserciones están ligadas al inventario auditado. Si cambia una versión, se debe revisar la correspondencia antes de adoptar nuevas cifras.

