# Método reproducible y diccionario de datos

[Cuaderno de lectura](../../Evidencia/Material%20de%20formas/Cuaderno.md) · [Exploración por ID](../../Evidencia/Material%20de%20formas/Cuaderno.ipynb) · [Tabla para el dossier](../../Evidencia/Material%20de%20formas/datos/Lectura.csv)

## 1. Qué se midió

La auditoría usa dos conjuntos de superficies independientes. Se publican las tablas completas, los contornos de ejemplo, los gráficos y el código para revisarlos. Los originales GLB, los estudios de imagen, los ejecutables y las bibliotecas de terceros quedan fuera de este paquete.

**Base anatómica del atlas.** El proyecto conserva las mallas de referencia en `Fuente/*.glb` y los identificadores en `Fuente/piezas.json`. Los créditos locales reconocen a [BodyParts3D](https://dbarchive.biosciencedbc.jp/en/bodyparts3d/lic.html), © The Database Center for Life Science licensed under CC Attribution 4.0 International. Body Design introdujo simplificación y reagrupación, y ya incluía adiciones propias. Los lóbulos están en `reconstruido.glb`. El nombre de ese archivo no identifica un estudio fuente ni acredita que sea la persona de `s0667`.

**Tomografía y máscaras.** Jakob Wasserthal, University Hospital Basel, [TotalSegmentator 2.0.1](https://doi.org/10.5281/zenodo.10047292), [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). La [publicación que describe la versión inicial](https://doi.org/10.1148/ryai.230024) trata 104 clases. El depósito utilizado tiene 117. De él proceden las máscaras y los volúmenes de los casos `s0667` y `s0187`. El proyecto seleccionó 109 etiquetas del primero y el encéfalo del segundo. Se empaquetaron las máscaras por separado y se generaron superficies de visualización. Esta auditoría añade mediciones, gráficos de cortes calculados y controles de calidad. Las personas y organizaciones citadas no avalan esta adaptación.

**Enlace entre inventarios.** [seleccion.csv](../../Evidencia/Material%20de%20formas/seleccion.csv) recoge 82 correspondencias nominales del estudio previo de cobertura de las 2.248 piezas. Procede de `Cobertura/Escala.csv`, con SHA-256 `48aba04b053304e8f1d87e385b260af6b2571355aa534527d7277c8acf6aad7b`. Conserva ID, rótulo, lado, grupo GLB, etiqueta de TC, indicador de borde y huella de los triángulos. Un mismo alcance nominal no garantiza iguales criterios de trazado. Se dejan fuera las asociaciones de parte, conjunto o contexto.

[origenes.csv](../../Evidencia/Material%20de%20formas/origenes.csv) identifica por SHA-256 los archivos consultados. El código valida tanto las huellas de los archivos como las posiciones e identificadores internos. Cada triángulo GLB pertenece a un único ID según la primera coordenada de textura. Se unifican posiciones numéricamente idénticas y se conservan las caras de origen. Para la huella geométrica se ordenan posiciones XYZ de origen, vértices de cada cara y caras de forma lexicográfica antes de concatenar coordenadas de 32 bits e índices enteros de 32 bits, primero el byte menos significativo. La auditoría del orden de recorrido usa las caras sin ordenar.

## 2. Sistema de coordenadas

Se trabaja en milímetros, con **X positiva hacia la izquierda del cuerpo, Y positiva hacia delante y Z positiva hacia arriba**. El atlas y cada TC tienen orígenes propios. Se intercambian los dos últimos ejes del GLB y se restaura el recorrido de las caras para conservar el signo del volumen. Los centros y tamaños de caja se cotejan con `Guiones/datos.json` convertido de centímetros a milímetros, con una tolerancia de 0,00525 mm para su redondeo. La [documentación de NiBabel sobre sistemas de coordenadas](https://nipy.org/nibabel/coordinate_systems.html) explica la convención física RAS+ de origen.

```text
a = 1000 × (X_glb, Z_glb, Y_glb)
b = (q − (D − 1)/2) × (−1,5, +1,5, +1,5)
```

`q` es la terna de índices del centro de vóxel y `D` la dimensión XYZ. La última multiplicación se hace componente a componente. Las matrices afines de los estudios utilizados tienen parte lineal diagonal positiva de 1,5 mm por eje. Los vértices de `volumen.bin` **ya** llevan el cambio de signo en X y están en milímetros. No se vuelven a reflejar. La fórmula se limita a estos archivos y no presupone la orientación de otra TC.

Se comprobó el sentido de los tres ejes mediante riñones, esternón, T6, T1 y L5. En las 53 parejas lateralizadas, los centros de superficie caen en el lado esperado. Es una comprobación del conjunto, capaz de advertir una inversión global. Una estructura que cruza la línea media puede tener puntos en ambos lados. [Controles de los ejes](../../Evidencia/Material%20de%20formas/datos/Orientacion.csv).

## 3. Selección y controles de los sólidos

[Revision.csv](../../Evidencia/Material%20de%20formas/datos/Revision.csv) da una fila por pareja nominal. Se registran las caras casi nulas con área inferior a `10⁻⁷ mm²`, aristas libres, incidencias múltiples, recorridos incompatibles, vértices no regulares y caras con cruces detectados por el [filtro de autointersección de PyMeshLab](https://pymeshlab.readthedocs.io/en/latest/filter_list.html#compute-selection-by-self-intersections-per-face). Se exigen superficie orientada, volumen positivo y una sola componente en el atlas para la comparación. Se conservan todos los huecos, extremos y fragmentos. Un control numérico satisfactorio no excluye todos los defectos geométricos posibles.

| Criterio aplicado por orden | Resultado |
|---|---|
| La máscara de TC toca un plano límite de la adquisición. | 9 de 82 quedan fuera. Es una señal de posible recorte. |
| Hay incidencias anómalas en el atlas. | 5 más, los ID 82, 84, 85, 487 y 559. También las presentan 589 y 694, ya apartados por borde. |
| Se detecta un fragmento contralateral a más de 10 mm de la caja principal. | ID 710. La separación entre cajas es de 171 mm. El umbral es una alerta de ingeniería. |
| Los extremos del trayecto vascular pueden no coincidir. | 1260, 1291, 1329, 1690 y 1721. |
| El contenido, la luz o la delimitación del tramo hacen difícil equiparar las formas. | 2056, 2057, 2066, 2139 y 2176. |

Quedan siete casos principales y 50 casos descriptivos. Estos últimos comprenden 44 huesos, un músculo y cinco vísceras. Los posibles cambios de postura, inclusión de tendones y tratamiento de estructuras pequeñas siguen presentes. No tocar el borde tampoco garantiza que el órgano esté completo.

Para cada superficie orientada, el volumen es la integral de flujo equivalente a sumar el volumen con signo de los tetraedros formados por cada cara y un origen común. Con vértices en mm se divide por 1.000 para obtener mL. Las integrales por los tres ejes y los volúmenes de PyMeshLab se comprueban entre sí. [Manifold](https://github.com/elalish/manifold/wiki/Manifold-Library) verifica de nuevo las superficies de las 57 parejas antes de medir intersecciones dentro de cada modelo.

## 4. Comparación entre fuentes

Sean `A` el atlas y `B` la malla de la TC. El centro de cada superficie es la suma de los centroides de cara ponderados por el área del triángulo, dividida por el área total. No se usa la media de vértices, que daría más peso a las zonas más subdivididas. La coordenada trasladada de la pieza heredada es `a' = s × a + t`. La geometría de TC queda fija.

| Valor de `ajuste` en [Distancias.csv](../../Evidencia/Material%20de%20formas/datos/Distancias.csv) | Transformación |
|---|---|
| `centros` | `s = 1`. Se traslada cada pieza mediante `t = centro_B − centro_A`. |
| `igual_volumen` | `s = raíz cúbica(volumen_malla_B / volumen_A)`. Se usa `t = centro_B − s × centro_A`. |
| `centro_grupo` | `s = 1`. Una única traslación para los cinco lóbulos y otra para los dos riñones. Cada centro grupal pondera todas las superficies por su área. |

Los ajustes excluyen rotación, deformación, reflejo y cambios de tamaño por eje. La orientación y la postura influyen en la separación medida. La escala igualada es una prueba adicional, sin optimizar las distancias. En [Comparacion.csv](../../Evidencia/Material%20de%20formas/datos/Comparacion.csv) se conservan, a tamaño original, `dif_pct = 100 × (atlas_ml / mascara_ml − 1)` y, por separado, la diferencia respecto a la malla de TC. La referencia para escalar es el volumen **de malla**. Cambiar ese denominador por el volumen de vóxeles introduciría una segunda diferencia.

### Cómo se miden las distancias

1. Para el ID `i` del atlas se inicia la semilla `1000000 + 10 × i`. Cada sentido usa dos series [Sobol de SciPy](https://docs.scipy.org/doc/scipy/reference/generated/scipy.stats.qmc.Sobol.html) con mezcla aleatoria reproducible, tres dimensiones y 30 bits. Los incrementos de semilla son 0 y 1 para A, 2 y 3 para B.
2. La primera coordenada selecciona un triángulo según su área acumulada. Con las otras dos coordenadas uniformes `u,v` se calculan los pesos baricéntricos `1 − √u`, `√u × (1 − v)` y `√u × v`. Hay 262.144 puntos por sentido en los siete casos principales y 65.536 en los otros 50. Se reutilizan los puntos entre ajustes.
3. En [geometria.cpp](../../Evidencia/Material%20de%20formas/geometria.cpp), un árbol de cajas descarta triángulos que ya no pueden mejorar la distancia. Se comprueba la proyección sobre el interior de cada candidato y, si queda fuera, sus tres segmentos. La distancia es al triángulo más cercano. El resultado por punto no depende de que exista un vértice en el lugar buscado.
4. `media_mm` es el promedio de las medias A→B y B→A. `p95_mm` es el mayor de los dos cuantiles 0,95 con interpolación lineal, calculados por separado. No representa un máximo exacto ni una correspondencia anatómica entre puntos. Se conservan ambos sentidos para que la convención sea comprobable. [Taha y Hanbury](https://doi.org/10.1186/s12880-015-0068-x) y [Reinke y colaboradores](https://doi.org/10.1038/s41592-023-02150-0) describen las limitaciones de resumir bordes y solapamiento con una sola cifra.
5. Los campos `dif_replicas_*` guardan la mayor discrepancia absoluta entre las dos series en cualquiera de los sentidos. En los 121 contrastes, los máximos fueron 0,0183 mm para la media y 0,0889 mm para el P95. En los siete casos principales se limitaron a 0,0065 y 0,0311 mm, respectivamente. Es un control del muestreo, sin interpretación de incertidumbre clínica o intervalo de confianza.

[Sectores.csv](../../Evidencia/Material%20de%20formas/datos/Sectores.csv) reparte la muestra según el eje en que más se aparta cada punto del centro de su superficie y el signo de ese desplazamiento. Cada punto pertenece a uno de seis sectores. La etiqueta derecha, por ejemplo, señala la dirección hacia la derecha del cuerpo desde ese centro. Son divisiones geométricas locales, sin significado de segmento broncopulmonar ni de región renal funcional.

## 5. Fidelidad de la TC a su máscara

Se usan los bits de cada pieza en `mascaras.bin`. El mapa de contexto con una sola etiqueta por vóxel perdería las pertenencias simultáneas entre algunas estructuras. Cada caja se lee con Z como índice más rápido y el bit menos significativo primero. Se comprueban las dimensiones, el recuento de vóxeles, el relleno de bits y las huellas.

- **Volumen de máscara.** Cada vóxel representa `1,5³ = 3,375 mm³`. El volumen en mL se calcula como `n × 0,003375`.
- **Volumen de malla.** Se lee la representación final de `volumen.bin`, que contiene vértices binarios de 32 bits y ternas de índices enteros de 32 bits. El volumen cerrado se calcula en doble precisión. La referencia del porcentaje es la máscara.
- **Ocupación.** Sobre la caja con margen de tres vóxeles se clasifican los centros mediante rayos paralelos a Y. Se repite en X y Z. Las aristas compartidas usan una convención semiabierta. El desplazamiento transversal para evitar empates es de 1,754877666 y 2,324717957 millonésimas de vóxel en los dos ejes proyectados. Se exige alternancia de entradas y salidas y retorno a cero. Las 110 etiquetas clasificaron los mismos centros en los tres recorridos. Los recuentos coinciden con los del manifiesto original.
- **Dice.** Si `C` son los centros compartidos, `M` los exclusivos de la malla y `R` los exclusivos de la máscara, se calcula `2C / (2C + M + R)`. El acuerdo se refiere a los centros de esa misma máscara. No se calculó Dice entre el atlas y otra persona.
- **Frontera digital.** Se recompone la isosuperficie inicial a partir de la máscara mediante [cubos marchantes de Lewiner](https://scikit-image.org/docs/stable/api/skimage.measure.html#skimage.measure.marching_cubes), añadiendo una capa de ceros. El nivel es 0,5 salvo intestino delgado y escápula izquierda, con 0,5001 para resolver empates. Se verifica el número de triángulos y el volumen frente al original. Se miden las dos direcciones entre la malla final A y esa superficie inicial B, sin transformación. Se emplean semillas `2000000 + 10 × índice_TC` y sus tres consecutivas, con 65.536 puntos por sentido en los siete casos principales y 32.768 en las demás etiquetas.
- **Componentes.** [Componentes.csv](../../Evidencia/Material%20de%20formas/datos/Componentes.csv) cuenta como vecinos los vóxeles que comparten cara, arista o vértice. Es posible que el número de grupos de vóxeles y el de superficies cerradas difieran, por ejemplo alrededor de cavidades. El rótulo 5 conserva los tres grupos. El rótulo 41 conserva el vóxel contralateral.

El nuevo P95 de [Fidelidad.csv](../../Evidencia/Material%20de%20formas/datos/Fidelidad.csv) usa distancias de superficie a triángulo en ambos sentidos. El antiguo `d95_mm` de `volumen.json` usaba vértices y centroides de las caras finales contra vértices del isocontorno inicial. Las cifras responden a cálculos diferentes. La estimación de exactitud anatómica exigiría referencias independientes de las mismas estructuras en el mismo estudio y un protocolo clínico adecuado.

## 6. Cortes, integración y proximidad de piezas

[perfiles.py](../../Evidencia/Material%20de%20formas/perfiles.py) corta las mallas a tamaño original por planos perpendiculares a Z, separados 1,5 mm en torno al centro de superficie de cada pieza. Las aristas cruzadas se interpolan linealmente. Los segmentos se orientan para sumar el área mediante la fórmula poligonal con signo. Una cavidad resta área. No hubo empates de altura con vértices en estos perfiles. [Cortes.csv](../../Evidencia/Material%20de%20formas/datos/Cortes.csv) registra los contornos de altura cero con coordenadas XY relativas en milímetros y cierre implícito entre el último y el primer punto. [Perfiles.csv](../../Evidencia/Material%20de%20formas/datos/Perfiles.csv) da áreas en cm² y alturas en mm. [Integracion.csv](../../Evidencia/Material%20de%20formas/datos/Integracion.csv) usa `0,15 × suma de áreas` para estimar mL. La malla de TC se corta en ese marco local, sin pretender reproducir la posición exacta de un corte adquirido.

En [solidos.py](../../Evidencia/Material%20de%20formas/solidos.py) se contemplan las 1.596 parejas posibles de 57 estructuras dentro del atlas y las mismas parejas dentro de la TC. Cuando las cajas son disjuntas el volumen compartido es cero. [Contactos.csv](../../Evidencia/Material%20de%20formas/datos/Contactos.csv) conserva los 382 y 353 pares con cajas solapadas, respectivamente, incluso si su intersección final da cero. Se calculan las intersecciones booleanas en ambos órdenes y se comprueba una diferencia menor que `10⁻⁶ mL`. El porcentaje divide el volumen común por el menor volumen individual. [Uniones.csv](../../Evidencia/Material%20de%20formas/datos/Uniones.csv) conserva los grupos de interés y la comprobación adicional del parénquima 2122. El exceso de una suma frente a la unión puede incluir múltiples coincidencias.

El [control por retículas](../../Evidencia/Material%20de%20formas/datos/Solapamiento.csv) cambia el paso y puede variar porque cuenta centros. Se usaron 1,5, 1 y 0,75 mm para lóbulos y 0,75 y 0,5 mm para los dos rótulos pancreáticos. Con 1,5 mm se reproduce la posición de los centros nativos en Z. Las otras rejillas tienen origen en cero. [Contactos_reticula.csv](../../Evidencia/Material%20de%20formas/datos/Contactos_reticula.csv) verifica los cuatro pares del atlas con más de 1 mL en común. No se trasladó ni escaló ninguna pieza en estas pruebas.

## 7. Archivo de consulta para Unreal

[formas.json](../../Evidencia/Material%20de%20formas/datos/formas.json) usa como clave el ID del atlas en texto y conserva 82 entradas. Cada una incluye `tc`, `estructura`, `estado`, `parcial`, `nota` y las magnitudes propias de su TC. Los estados `principal` y `descriptiva` incluyen los valores entre fuentes. `excluida` omite estos campos. Una clave ausente representa un cálculo que no corresponde y debe quedar sin cifra.

| Campo | Lectura recomendada |
|---|---|
| `atlas_ml`, `mascara_ml`, `tc_ml` | Volumen original del atlas, volumen de vóxeles y volumen de la malla de TC. |
| `dif_pct` | Diferencia del atlas respecto a la máscara, con signo. |
| `media_mm` y `p95_mm` | Separación entre superficies centradas a escala original. |
| `factor`, `media_igual_mm`, `p95_igual_mm` | Escala lineal aplicada solo al atlas y separaciones a igual volumen de las mallas. |
| `dice_tc` y `p95_tc_mm` | Acuerdo de ocupación y separación respecto a la isosuperficie inicial del mismo estudio. |

Se recomienda mantener separados en la ficha los controles de la misma TC y la comparación de dos fuentes. Un decimal en pantalla representa bien las distancias entre atlas y estudio. Para reconstruir una posición se usan los factores y traslaciones de [Distancias.csv](../../Evidencia/Material%20de%20formas/datos/Distancias.csv), con más decimales que la ficha. La presentación abreviada redondea las distancias ya tabuladas con seis decimales. En caso de empate puede variar el último decimal respecto a un cálculo directo.

## 8. Reproducir y verificar

Los CSV tienen codificación UTF-8 con marca inicial, coma entre campos y punto decimal. El archivo [Lectura.csv](../../Evidencia/Material%20de%20formas/datos/Lectura.csv) está pensado para hojas de cálculo. Para volver a comprobar las cifras publicadas no se necesita ni el proyecto ni una instalación científica. Desde la carpeta del paquete, con Python 3.11 o posterior y sin la opción `-O`, ejecutá lo siguiente.

```powershell
python -B comprobar.py
```

[comprobar.py](../../Evidencia/Material%20de%20formas/comprobar.py) comprueba cobertura, signos, exclusiones, redondeos, transformaciones, medias, percentiles, recuentos, contornos, integrales y archivos SVG. El [cuaderno Jupyter](../../Evidencia/Material%20de%20formas/Cuaderno.ipynb) abre directamente las tablas y tiene resultados guardados.

Para **recalcular desde las superficies** se usaron Windows x64, Python 3.13.2, las [versiones indicadas](../../Evidencia/Material%20de%20formas/requisitos.txt) y GCC 13.2.0 de MinGW UCRT. Hace falta un compilador `g++` con C++17. Se puede indicar otro ejecutable compatible mediante `CXX`. El cálculo se limita a un procesador lógico, con una hebra por biblioteca numérica. Extraé esta carpeta de trabajo fuera del proyecto y ajustá la ruta si el nombre local es distinto.

```powershell
python -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r requisitos.txt
$env:ASTRA_PROYECTO = Join-Path ([Environment]::GetFolderPath('MyDocuments')) 'Anatomy Astra'
.\.venv\Scripts\python.exe -B motor.py
.\.venv\Scripts\python.exe -B pruebas.py
.\.venv\Scripts\python.exe -B medir.py --salida calculo
.\.venv\Scripts\python.exe -B perfiles.py --salida calculo
.\.venv\Scripts\python.exe -B solidos.py --salida calculo
.\.venv\Scripts\python.exe -B laminas.py --salida calculo
.\.venv\Scripts\python.exe -B comprobar.py --datos calculo
.\.venv\Scripts\python.exe -B comprobar.py --otra calculo
```

Para medir **solo la fidelidad de TC**, bastan `volumen.bin`, `volumen.json` y `mascaras.bin` de la reconstrucción de referencia. Después de preparar el entorno y compilar `motor.py`, indicá su ubicación y ejecutá la variante siguiente. Las huellas deben coincidir con el manifiesto.

```powershell
$env:ASTRA_TC_DATOS = 'D:\Astra\TC'
.\.venv\Scripts\python.exe -B medir.py --solo-tc --salida calculo_tc
```

[pruebas.py](../../Evidencia/Material%20de%20formas/pruebas.py) incluye 13 pruebas con superficies conocidas. Entre ellas se evalúan proyección a una cara, aristas y puntos, distancia a un cubo, inversión de orientación, cara abierta, cruces, muestreo según área, cortes con cavidad, intersección de sólidos y comparación del árbol de búsqueda con una evaluación exhaustiva independiente en 1.024 puntos y 187 triángulos.

Dos cálculos completos en el mismo equipo produjeron los **19 archivos de resultados idénticos byte por byte**. La opción `--otra` repite esta comprobación. Si se cambia de equipo, compilador o biblioteca, una discrepancia del último decimal puede alterar las huellas. En ese caso corresponde conservar identificadas ambas versiones y revisar la magnitud de las diferencias.
