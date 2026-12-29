# Del alvéolo al eritrocito

El plano 1000 del libro del corazón pasa de una micro-TC humana a una recreación del tabique. La leyenda «Barrera alveolar / Modelo 3D» identifica el cambio. Las dimensiones del corte y de las células se expresan en micrómetros. Las posiciones celulares, el color, las trayectorias de difusión y la duración del intercambio son ilustrativos. Las parejas turquesa representan moléculas de O₂ muy ampliadas.

## Recorrido de la cámara

| Frase local | Qué seguir |
|---|---|
| 9,26 | El límite entre el aire, arriba, y el tejido del tabique, abajo. Se conserva un campo de 28 µm, giro de −90° y elevación de 0°. |
| 9,73 | La presión parcial del O₂ en el aire alveolar y en la sangre que entra. El ángulo oblicuo deja ver el relieve y las ramas capilares. |
| 10,43 | Un par de átomos cruza el revestimiento y la porción delgada del tabique. El campo se reduce a 5,42 µm. |
| 10,83 | El O₂ disuelto en el plasma alcanza el glóbulo rojo que sigue la cámara. |
| 11,16 | El mismo glóbulo rojo comienza a abrirse. La escena ya comparte la posición de la célula y la cámara con la toma 7,02 de AstraContenidoO2. |
| 11,34 | La toma llega a 7,48. El centro está en el origen, el campo mide 9,1 µm, el giro es de −93,5° y la elevación de 5°. |

## Medidas y fundamento

| Elemento | Cómo se representa | Referencia |
|---|---|---|
| Presión parcial de O₂ | Un ejemplo de reposo respirando aire a nivel del mar. Unos 100 mmHg en el alvéolo y unos 40 mmHg en la sangre venosa mixta que llega al pulmón. El valor de entrada deja de mostrarse al seguir la captación. | [NCBI Bookshelf, Physiology, Pulmonary Ventilation and Perfusion](https://www.ncbi.nlm.nih.gov/books/NBK539907/) |
| Oxigenación | La saturación de hemoglobina que orienta el color del glóbulo rojo pasa de 0,75 a 0,98. La presión parcial refleja el oxígeno disuelto. La mayor parte del contenido de O₂ de la sangre está ligada a hemoglobina. | [The Oxygen Cascade During Exercise in Health and Disease](https://pmc.ncbi.nlm.nih.gov/articles/PMC8026750/) y [Respiratory Monitoring](https://pmc.ncbi.nlm.nih.gov/articles/PMC2662504/) |
| Revestimiento alveolar | Una película de líquido de unos 0,1 µm cubre el epitelio. El rótulo de surfactante señala la superficie en contacto con el gas. | [Siebert y Rugonyi](https://pubmed.ncbi.nlm.nih.gov/18676658/) y [On Top of the Alveolar Epithelium](https://pubmed.ncbi.nlm.nih.gov/32349261/) |
| Barrera tisular | En la zona de intercambio, la prolongación del neumocito I, las láminas basales adosadas y el endotelio suman entre 0,33 y 0,52 µm en el corte. En la cara gruesa hay intersticio y fibras de sostén. El grosor local varía con la anatomía. | [European Respiratory Review, Stereological analysis of acute lung injury](https://publications.ersnet.org/content/errev/15/101/115) y [Structure and composition of pulmonary arteries, capillaries and veins](https://pmc.ncbi.nlm.nih.gov/articles/PMC3630377/) |
| Luz capilar | Se eligió un segmento permeable de sección oval, con un diámetro vertical de 8,18 a 8,61 µm en el campo central. Este ejemplo es algo más ancho que el promedio y permite seguir el disco casi de frente. Las dos ramas profundas muestran la continuidad de la red capilar. Las vénulas y venas corresponden a la escala siguiente. | [Computational Modeling of Airway and Pulmonary Vascular Structure and Function](https://pmc.ncbi.nlm.nih.gov/articles/PMC3215333/) y [morfometría de la circulación pulmonar](https://pmc.ncbi.nlm.nih.gov/articles/PMC3630377/) |
| Eritrocito | Perfil bicóncavo de Evans y Fung. Diámetro de referencia de 7,82 µm, espesor central de 0,81 µm y máximo cercano a 2,58 µm. Las deformaciones al acompañar el flujo conservan el volumen. | [Evans y Fung, Microvascular Research](https://pubmed.ncbi.nlm.nih.gov/4635577/) y [College of American Pathologists, Erythrocyte, Normal](https://documents-cloud.cap.org/estore/pdf/color-atlas-of-hematology-pages.pdf#page=3) |

El corte visual retira la pared anterior y conserva las células completas. La superficie del fondo continúa hacia dos capilares que giran en profundidad. La capa transparente usa el material de membrana de Astra. El color y las normales del resto de la geometría alimentan el material focal del libro.

Los marcadores de gas tienen trayectorias seudoaleatorias reproducibles. Hay cinco recorridos hacia la sangre y dos en sentido contrario por cada grupo de siete, además de moléculas en el aire y una molécula destacada. Esta proporción ilustra el balance neto de entrada bajo un gradiente positivo. La escena no calcula un flujo fisiológico ni el número real de moléculas.

## Comprobaciones locales

Las pruebas geométricas usan las mismas primitivas que el [corte de Unreal](../../../Source/BodyDesign/AstraBarreraEntrada.cpp) y el [modelo de hemoglobina](../../../Source/BodyDesign/AstraContenidoO2.cpp). Los resultados siguientes corresponden a esta edición.

- Se verificaron 105 posiciones del recorrido y las proyecciones de las anclas en campos de 1536 × 727 y 1100 × 688.
- El glóbulo central teselado midió 93,76 fL y 133,91 µm² en el inicio. La separación radial mínima muestreada fue de 0,137 µm para él y de 0,146 µm para las células contiguas. La distancia mínima al contorno interpolado de las ramas fue de 0,168 µm. Son controles geométricos discretos.
- El marcador central cruzó en orden los cinco límites, desde la interfaz aire-líquido hasta la luz capilar. Entró en el disco cerca de la posición 10,958 con el reloj de la narración.
- Al iniciar la apertura en 11,16 la malla central coincide vértice por vértice con la toma 7,02. En 11,34 el error máximo respecto de la toma 7,48 fue inferior a 10⁻¹² µm.
