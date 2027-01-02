# De la pieza aislada al campo anatómico

**Aplicación astra-campo-09 · Skill astra-skill-operaciones-10**

[Entrar en la skill](../../Guiones/skills/anatomy-astra-operaciones/SKILL.md) · [Compartir el ZIP completo](<../../../../Videos/chat gpt/Medicina/Colección/Realidad aumentada/Guías de producción/Anatomy Astra · Operaciones y contexto.zip>) · [Abrir la aplicación en esta instalación](../../Salida_Astra3/Windows/AnatomyAstra.exe)

## Primer ejercicio

Empezá con [la pared torácica vista desde dentro](../../Guiones/skills/anatomy-astra-operaciones/assets/disecciones/to01.png). Antes de ocultar lo demás, buscá el eje del esternón y seguí una rama hasta su apoyo. En la aplicación entrá a **Operación → Bypass coronario → J → 02 Pared torácica**. Seguí el vaso, apartá la cubierta, alterná Atlas y Campo con Tab y restaurá el tejido con Ctrl+Z. Al recuperar la vista general la misma arteria debe permanecer en el mismo lado anatómico.

- [La técnica de búsqueda y reconstrucción](../../Guiones/skills/anatomy-astra-operaciones/references/de-la-diseccion-al-modelo.md) enseña a seleccionar fotos aisladas, recuperar los tejidos retirados, ubicar una cámara y comprobar la reconstrucción con otra vista.
- [Cuatro casos con imágenes](../../Guiones/skills/anatomy-astra-operaciones/references/casos-aislados.md) reúnen pared torácica, coronaria, pulmón y riñón. Hay fotografías de disección y cirugía.
- [Créditos de los originales](../../Guiones/skills/anatomy-astra-operaciones/references/fuentes-disecciones.md) enlaza cada imagen a su figura, licencia y publicación.
- [Grafo y comprobaciones](../../Guiones/skills/anatomy-astra-operaciones/references/campo-y-evidencia.md) separa piezas principales, vecinos del modelo y estudios del mismo caso. Incluye el reparto de trabajo entre los nueve equipos.
- [Volver a Campo 09](Astra45_campo.md) reúne los atajos, las lecturas de imagen y los límites de la simulación. [La revisión anterior](Astra44_replicacion.md) conserva los controles de la edición 08.

## Prueba sin historial

En **Skills → Medicina → Operaciones → Anatomy Astra · Operaciones**, compartí la carpeta completa como ZIP. El ZIP incluye 19 figuras originales, cuatro capturas nuevas de Unreal, las referencias de las 115 láminas, el lector del documental y el grafo de Campo. La versión 08 queda conservada en **Versiones anteriores**. Los vídeos y la instalación se mantienen fuera del paquete.

Pedile al chat nuevo que compare TO01 y TO02 con el modelo. Debería identificar la torácica interna izquierda 893 y explicar por qué la vena acompañante del modelo es ilustrativa. Al buscar descripciones similares a TO01 aparece la torácica del otro lado. Esa sugerencia ayuda a estudiar una bifurcación. Su lateralidad impide usarla como prueba de la posición izquierda.

Para probar el método en otro órgano, pedí TO20 y TO21. El observador debe orientarse de nuevo antes de nombrar las aberturas y describir qué no puede reconstruir sin una segunda vista. La cubierta torácica es interactiva. La práctica de hilio y riñón utiliza láminas y referencias del atlas.

## Pruebas reproducibles en la solución

Ejecutá desde la carpeta de Anatomy Astra con el Python existente.

~~~powershell
$metodo = 'Guiones/skills/anatomy-astra-operaciones'
python -I -B -X utf8 "$metodo/scripts/referencias.py" --verificar
python -I -B -X utf8 "$metodo/scripts/referencias.py" --plantilla TO01
python -I -B -X utf8 "$metodo/scripts/referencias.py" --similares TO01
python -I -B -X utf8 "$metodo/scripts/verificar_vinculos.py" --relacion comparacion lamina:tc08 pieza:1081
python -I -B -X utf8 "$metodo/scripts/verificar_vinculos.py" --relacion caso lamina:tc08 campo:3
python -I -B -X utf8 "$metodo/scripts/consultar.py" --verificar
python -I -B -X utf8 "$metodo/scripts/ensayo.py"
python -I -B -X utf8 "Documentacion/Operacion/Astra32_verificar.py" --completo --acceso --json
~~~

El [acta de pruebas de la skill](Astra46_control.json) conserva las huellas del paquete y de las capturas, las comprobaciones de vínculos y el ensayo de procedencia visual. Los 381 vectores y los cinco primeros resultados de cada una de las 115 descripciones se contrastaron con sqlite-vec. El lector portátil usa la organización del banco de esta edición. Si se regenera la base hay que revisar de nuevo la correspondencia de vectores.

La aplicación instalada está en la carpeta del acceso de escritorio. [MANIFEST_VIVO.json](../../Salida_Astra3/Windows/MANIFEST_VIVO.json) registra sus rutas relativas y huellas. Conservá esa carpeta junta y el archivo .NO_BORRAR. La instalación arranca sin depender de los archivos de producción de la skill.

El hallazgo de una coincidencia de textura comprueba que se reconoció una foto reproducida. El ajuste de cámara, la identificación del lado, la continuidad de la rama y la relación con la superficie requieren comprobaciones independientes. No hay validación clínica ni una transformación calibrada entre un paciente de una publicación y las mallas de Anatomy Astra.

## Comprobar la geometría de esta versión

La muestra de la skill conserva las huellas de las quince fuentes de la edición 07. El control histórico de `scripts/anatomia.py --proyecto` avisa si una sola fuente difiere, como ocurre en la instalación 09. Para comparar con Campo 09 usá el [contraste de esta solución](Astra46_contrastar.py).

~~~powershell
python -I -B -X utf8 "Documentacion/Operacion/Astra46_contrastar.py"
~~~

Trece archivos permanecen idénticos. En los dos restantes se comprueban las huellas de ambas revisiones y se reconstruyen en memoria los bytes históricos para verificar que solo se añadieron los bloques de código documentados. `AstraAccesoTorax.cpp` sumó 16 líneas para representar la apertura y `AstraInjerto.inl` sumó 86 para la vista de campo y la bifurcación izquierda. El ensayo contrasta las 20 piezas del ejemplo, con 37.766 triángulos, frente a los GLB de la solución. La comparación de piezas no requiere volver a renderizar ni cambiar archivos. El control de la muestra también comprobó 21 estados y 75 puntos de referencia.

En el ensayo de transferencia, un chat sin historial recuperó el recorrido del tórax, el hilio y el caso 9. Localizó tres problemas concretos de navegación. Se añadieron las dos notas portátiles, el mapa de las estaciones y el contraste directo entre la foto y la pieza. También se registró la discrepancia entre el pie y las siglas del panel pulmonar TO20 E. Se contrastaron las 115 referencias 3D y 474 relaciones de contexto por separado de la identidad de sujeto.
