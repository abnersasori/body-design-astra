# ¿Cuánto se parece la mioglobina de AlphaFold a la del cristal?

**Anatomy Astra · Guía para leer la comparación en tres dimensiones**

La cinta azul sigue el modelo que S. E. Phillips obtuvo por difracción de rayos X. La dorada representa una predicción de AlphaFold 2 para la misma mioglobina de cachalote. Cuando las superponemos, **147 de los 153 puntos comparables quedan a menos de un ángstrom**. Un ángstrom, escrito Å, equivale a una décima de nanómetro. [Estructura experimental 1MBO](https://www.rcsb.org/structure/1MBO) · [Predicción AF-P02185-F1](https://alphafold.ebi.ac.uk/entry/P02185).

Conviene mirar dos lugares. En la última glicina, las cintas se separan bastante y la evidencia del propio cristal es más débil. Junto al hierro, las cintas casi coinciden, aunque la predicción omite componentes esenciales para interpretar la unión del oxígeno.

## 1. Del cristal a la malla

En 1980, [Phillips publicó la estructura de la oximioglobina](https://pubmed.ncbi.nlm.nih.gov/7463482/). El registro [1MBO](https://www.rcsb.org/structure/1MBO) se hizo público en el Protein Data Bank el 3 de febrero de 1982. La resolución de **1,6 Å** describe el detalle alcanzado por los datos de difracción. La incertidumbre de una posición atómica puede variar de un punto a otro. [Guía de cristalografía de PDB-101](https://pdb101.rcsb.org/learn/guide-to-understanding-pdb-data/crystallographic-structure-factors-and-electron-density-resolution-and-r-value).

| En pantalla | Qué representa | Cómo leerlo |
|---|---|---|
| Puntos de la izquierda | Una selección de 1.510 reflexiones entre las 18.494 del archivo experimental. | Cada punto identifica una frecuencia espacial. Su tamaño y su color indican la amplitud. La escena reorganiza los datos en tres dimensiones y con escala propia. |
| Malla alrededor del hierro | Un recorte del mapa de densidad electrónica 2Fo−Fc. | Las líneas unen lugares donde la densidad alcanza 1,5 desviaciones estándar por encima de la media de la celda del cristal. |
| Esferas y enlaces | Posiciones atómicas que el modelo cristalográfico asigna al hemo, al oxígeno y a dos histidinas. | Los tamaños y colores facilitan distinguir los átomos. Para medir distancias se usan los centros de las esferas. |

El detector registra intensidades. De ahí se estiman las amplitudes de la difracción. Para reconstruir una distribución espacial también hacen falta las fases, que en este mapa dependen del modelo. **La malla y las coordenadas atómicas comparten información.** El mapa completo se calculó con los coeficientes de validación disponibles, incluidas las reflexiones que quedan fuera de la selección visual de la izquierda. [Factores de estructura de 1MBO](https://files.rcsb.org/download/1mbo-sf.cif.gz) · [Cómo se forma el mapa 2Fo−Fc](https://www.rcsb.org/docs/general-help/electron-density-maps-and-coefficient-files).

## 2. Por qué una cadena cuenta 153 posiciones y la otra 154

Los registros se refieren al cachalote, identificado con el número taxonómico [9755](https://pubchem.ncbi.nlm.nih.gov/taxonomy/9755). Los nombres *Physeter macrocephalus* y *Physeter catodon* designan aquí la misma especie. Ambas entradas corresponden a la proteína [UniProt P02185](https://www.uniprot.org/uniprotkb/P02185/entry).

La predicción incluye una metionina inicial que se elimina al madurar la proteína. En la escena aparece en violeta. La valina que le sigue es la primera posición del modelo experimental. Así, la posición 1 del cristal se compara con la 2 de la predicción y la 153 con la 154. Los 153 aminoácidos coinciden uno por uno. Este emparejamiento se comprobó con la [anotación de la cadena madura en UniProt](https://rest.uniprot.org/uniprotkb/P02185.json) y las coordenadas de ambos archivos.

El número de versión también admite dos lecturas. [AlphaFold DB](https://alphafold.ebi.ac.uk/api/prediction/P02185) identifica la herramienta como **AlphaFold Monomer v2.0** y el archivo utilizado como **versión 6**, fechado el 1 de agosto de 2025.

## 3. Del encaje global a la última glicina

Tomamos un punto por aminoácido, el carbono alfa del esqueleto de la cadena. Giramos y desplazamos la predicción hasta minimizar la suma de las distancias al cuadrado entre puntos correspondientes. Todos reciben el mismo peso, incluidos los extremos. Cada cadena conserva sus distancias internas. [Explicación matemática del método de Kabsch](https://pmc.ncbi.nlm.nih.gov/articles/PMC7340555/), propuesto en 1976 con DOI 10.1107/S0567739476001873.

Para obtener el **RMSD**, elevamos al cuadrado las 153 separaciones, sumamos, dividimos entre 153 y sacamos la raíz cuadrada. El resultado es **0,50 Å**. Al elevar al cuadrado, las distancias grandes pesan especialmente. Los últimos seis pares aportan el **53,9 %** de la suma total.

| Aminoácido | Posición en 1MBO | Posición en AlphaFold | Distancia entre carbonos alfa | Confianza local de AlphaFold, sobre 100 |
|---|---:|---:|---:|---:|
| Histidina | 64 | 65 | 0,13 Å | 98,25 |
| Histidina | 93 | 94 | 0,12 Å | 98,00 |
| Glicina | 150 | 151 | 1,82 Å | 96,06 |
| Glutamina | 152 | 153 | 2,33 Å | 84,38 |
| Glicina final | 153 | 154 | 2,40 Å | 70,81 |

Las distancias proceden de las [coordenadas experimentales](https://files.rcsb.org/download/1MBO.cif.gz) y de las [coordenadas predichas](https://alphafold.ebi.ac.uk/files/AF-P02185-F1-model_v6.cif). La última columna procede del [archivo de confianza](https://alphafold.ebi.ac.uk/files/AF-P02185-F1-confidence_v6.json). El índice pLDDT estima cuánto confía AlphaFold en el entorno local de cada posición. Carece de unidades y no equivale a un porcentaje de aciertos. [Guía de EMBL-EBI sobre pLDDT](https://www.ebi.ac.uk/training/online/courses/alphafold/inputs-and-outputs/evaluating-alphafolds-predicted-structures-using-confidence-scores/plddt-understanding-local-confidence/).

**¿Se equivocó AlphaFold por 2,40 Å?** Esa cifra mide la separación entre dos modelos. La propia glicina 153 del cristal presenta un ajuste inusualmente débil a la densidad. La wwPDB calcula un índice de discrepancia normalizado, RSRZ, de **5,62** para ese residuo. Señala como atípicos los valores superiores a 2. No podemos atribuirle toda la separación a la predicción. [Informe de 1MBO, sección 6.1](https://files.rcsb.org/validation/view/1mbo_full_validation.pdf#page=18) · [Interpretación de los indicadores de wwPDB](https://www.wwpdb.org/validation/2016/XrayValidationReportHelp).

## 4. Qué falta en la predicción junto al hierro

La vista se abre alrededor del **hemo**, un grupo que contiene hierro. En 1MBO, el hierro queda a **1,83 Å** del átomo más cercano de la molécula de oxígeno y a **2,07 Å** del nitrógeno de la histidina 93 que lo coordina. Esa histidina lleva el número 94 en la secuencia completa. [Sitio de unión en 1MBO](https://www.rcsb.org/structure/1MBO) · [Anotación del hierro, el hemo y el oxígeno en UniProt](https://www.uniprot.org/uniprotkb/P02185/entry).

En esa histidina, los carbonos alfa de ambas estructuras apenas se separan 0,12 Å. Si comparamos el nitrógeno que apunta al hierro, la separación ya es de 0,63 Å. **Elegir qué átomo medir cambia la pregunta.** El archivo de esta predicción contiene solo la cadena proteica. La ausencia de hemo y oxígeno en el archivo tampoco permite concluir que la mioglobina sea incapaz de unirlos. [Alcance de AlphaFold 2](https://www.ebi.ac.uk/training/online/courses/alphafold/an-introductory-guide-to-its-strengths-and-limitations/strengths-and-limitations-of-alphafold/).

La wwPDB compara la densidad que corresponde a cada componente del modelo con el mapa de referencia. En esa comparación local, llamada **RSCC**, el hemo obtiene **0,979** y el oxígeno **0,911**. La glicina final obtiene **0,693**. Estos valores describen el modelo cristalográfico y sus datos. [Informe de 1MBO, sección 6.4](https://files.rcsb.org/validation/view/1mbo_full_validation.pdf#page=18) · [Valores por componente en el informe XML](https://files.rcsb.org/pub/pdb/validation_reports/mb/1mbo/1mbo_validation.xml.gz).

## 5. Qué podemos concluir

El parecido global es estrecho para esta cadena y este conjunto de puntos. La comparación deja abiertas dos preguntas.

- **¿Cómo cambia la proteína al calentarla?** La escena mueve dos estructuras estáticas para que podamos compararlas. El recorrido de la cámara y el giro de la predicción son recursos visuales. Para seguir el plegamiento o el efecto de la temperatura se necesitarían otras mediciones.
- **¿Cómo respondería AlphaFold ante una proteína completamente desconocida?** [Jumper y colaboradores](https://pmc.ncbi.nlm.nih.gov/articles/PMC8371605/) describen el uso de estructuras del PDB publicadas hasta el 30 de abril de 2018. La de 1MBO ya era pública. Es posible que la red hubiera visto esta estructura o una muy semejante. No sabemos si incluyeron exactamente esta entrada. El ejemplo no permite evaluar el rendimiento de forma independiente.

## Comprobación numérica

El cálculo de distancias se repitió con el [método de cuaterniones de Horn](https://doi.org/10.1364/JOSAA.4.000629). Por separado se reconstruyó el mapa de densidad a partir de los [coeficientes de validación de wwPDB](https://files.rcsb.org/pub/pdb/validation_reports/mb/1mbo/1mbo_validation_2fo-fc_map_coef.cif.gz). Se comparó punto por punto con el [mapa completo de PDBe](https://www.ebi.ac.uk/pdbe/entry-files/download/1mbo.ccp4).

| Control | Salida numérica |
|---|---:|
| RMSD de los 153 pares tras el ajuste de Kabsch | 0,5000571539480353 Å |
| RMSD por el método de Horn con escala fija | 0,5000571539480357 Å |
| RMSD tras leer las coordenadas de la escena | 0,5000571707905073 Å |
| Mayor separación, en la glicina final | 2,3961320952622165 Å |
| Correlación de Pearson de los dos mapas de 1MBO, en 172.800 puntos | 0,9999999999999346 |
| Mayor diferencia absoluta entre los dos mapas, en unidades del archivo | 8,109764946251374 × 10⁻⁷ |

Los decimales adicionales permiten reproducir los cálculos. La precisión física de los datos experimentales es limitada. **La correlación casi igual a uno comprueba que se reconstruyó el mismo mapa.** Ambas versiones proceden del mismo experimento. Esta cifra no evalúa a AlphaFold ni establece que cada átomo esté bien situado.

Para reproducir la malla se usaron 17.393 pares de amplitudes y fases ponderadas con valores numéricos. Se aplicó la simetría del cristal P 1 2₁ 1 y una transformada de Fourier sobre una cuadrícula de 180 × 80 × 96. Uno de cada dos puntos de cada eje coincide con la cuadrícula de PDBe de 90 × 40 × 48. La escena muestra solo la región cercana al hierro, cortada en tres direcciones con planos separados 0,6 Å. Las curvas que unen carbonos alfa y los grosores de las cintas son convenciones gráficas. Los cálculos se hacen con las posiciones atómicas de los archivos.

## Procedencia y uso

Los datos de [1MBO](https://doi.org/10.2210/pdb1MBO/pdb) y los mapas se utilizan conforme a la [política de datos públicos CC0 de PDBe](https://www.ebi.ac.uk/pdbe/about/public-data-access-statement). El modelo [AF-P02185-F1, versión 6](https://alphafold.ebi.ac.uk/entry/P02185) y sus índices de confianza proceden de Google DeepMind y EMBL-EBI, AlphaFold Protein Structure Database, bajo [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). [Condiciones del repositorio](https://alphafold.ebi.ac.uk/download).

Anatomy Astra adaptó los datos mediante una alineación rígida, una conversión de ejes, la selección de puntos y regiones, las cintas, los colores, las mediciones y las etiquetas. Los responsables de los archivos originales no avalan esta adaptación. Para conocer la base de datos pueden consultarse [Varadi y colaboradores, 2022](https://pmc.ncbi.nlm.nih.gov/articles/PMC8728224/) y su [actualización de 2024](https://pmc.ncbi.nlm.nih.gov/articles/PMC10767828/).
