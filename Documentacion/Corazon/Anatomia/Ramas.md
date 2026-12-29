# Las dos rutas del hilio

En el recorrido cardíaco elegí «Hacia los pulmones». Cuando se muestra el tórax por detrás, la izquierda del paciente queda a la izquierda. Localizá la rama azul y el conducto claro antes de seguirlos a lo largo del lóbulo inferior izquierdo. El azul identifica arterias pulmonares en esta lámina. El sentido de la circulación da nombre al vaso.

El [inventario arterial](arterias_hilio.json) documenta 95 segmentos más allá de las arterias pulmonares principales 1183 y 1236. El [inventario de bronquios](bronquios.json) añade 45 piezas del árbol bronquial izquierdo. Se respeta el sistema de referencia en centímetros del atlas. Las dos ramas escogidas pertenecen al mismo territorio. La arteria basal posterior izquierda es la pieza 1140 y el árbol bronquial basal posterior izquierdo es la 1959. Las ramas basales anteriores quedan detrás de estas superficies en la vista posterior. Para evitar señalar una estructura tapada, seguimos las dos ramas que se ven por delante.

Ambos grupos se extraen de las mallas del proyecto. No hay un registro individual de una pieza del atlas con la micro-TC de otra persona. El corte de la barrera alveolar es didáctico. Al ampliarlo se ilustran los sentidos netos de difusión con marcadores que no representan proporciones, velocidades ni tamaños moleculares reales.

## Qué se puede comprobar

Para repetir la comprobación con Python y NumPy ejecutá desde la raíz del proyecto `python -B Documentacion/Corazon/Anatomia/verificar_hilio.py`. El control lee los dos archivos GLB, coteja centros, extensiones y número de triángulos con el atlas, convierte las coordenadas al sistema de Unreal y vuelve a reunir los índices de las mallas. Reproduce los dos archivos de geometría de C++ en una carpeta temporal y los compara byte por byte. La cuantización espacial de diez micrómetros es una propiedad del formato de almacenamiento. No mide la resolución anatómica.

Con `python -B Documentacion/Corazon/Anatomia/verificar_rotulos.py` podés auditar los seis señalamientos de esta toma. El control lee las coordenadas desde el código de Unreal, aproxima el encuadre de referencia y calcula qué triángulo aparece primero en el rayo hacia cada marca. Incluye las ramas arteriales y las vías respiratorias, con cortes de tiempo a ambos lados de cada cambio. Esta prueba geométrica se complementa con la inspección de las capturas de Unreal. No evalúa la tipografía ni sustituye una revisión anatómica independiente.

## Material y atribución

BodyParts3D, © The Database Center for Life Science licensed under CC Attribution 4.0 International. [Licencia y atribución del atlas](https://dbarchive.biosciencedbc.jp/en/bodyparts3d/lic.html) y [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).

Los GLB de origen de esta edición ya son adaptaciones del atlas. Se reutilizan su simplificación y sus identificadores. En esta lámina se seleccionan ramas, se transforman los ejes, se cuantizan posiciones y normales y se añaden colores, rótulos y recorridos de cámara.
