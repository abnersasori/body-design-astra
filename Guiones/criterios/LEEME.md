# Consultar las decisiones del autor

Desde la carpeta que contiene `AnatomyAstra.uproject`, ejecutá en PowerShell

```powershell
$python = '.\Coordinacion\motor\python.exe'
$lector = '.\Guiones\criterios\consultar.py'
& $python -B $lector "El riñón se ve de lejos, falta zoom" --limite 1
```

La primera cita lleva al registro de correcciones en `ficha.md`. La frase sobre el filtro requiere ver la barrera glomerular ampliada. Los enlaces llevan al encuadre de la nefrona y al recorrido dentro del riñón. Abrí cada archivo por su ruta desde la raíz del proyecto. La numeración de líneas empieza en uno.

**Sin el motor**, abrí [SKILL.md](../skills/anatomy-astra/SKILL.md) en un editor y seguí la tabla «Lectura según el trabajo». Podés empezar por el [registro de correcciones](../skills/anatomy-astra/references/ficha.md), la [dirección y la voz](../skills/anatomy-astra/references/documental.md) o la [lectura de imágenes](../skills/anatomy-astra/references/lectura.md).

## Otras consultas

```powershell
& $python -B $lector "¿Cómo diferencio la adquisición real de una reconstrucción o una recreación?"
& $python -B $lector "¿Qué voz quería el autor en los documentales?" --limite 1 --enlaces 3
& $python -B $lector "¿Se puede seguir usando Flow?" --json
```

El lector devuelve hasta tres resultados y dos relaciones por cita. Podés elegir de uno a diez resultados con `--limite` y de cero a seis relaciones con `--enlaces`. La opción `--json` escribe un objeto UTF-8 en la salida estándar. Incluye la huella de las fuentes y, para cada resultado, la ruta, sección, línea, texto original, similitud, tipo de coincidencia y pasajes relacionados. El identificador numérico es local a esa revisión. Si usás Windows PowerShell clásico para leer JSON, configurá antes `[Console]::OutputEncoding = [Text.Encoding]::UTF8`.

La búsqueda es local y usa el codificador multilingüe E5 de la edición, con un hilo de CPU. `autor.sqlite3` contiene solo criterios extraídos de la guía editable y sus referencias. Quedan fuera las filas de navegación de la guía, las referencias bibliográficas iniciales y las líneas con URL externas. No se consulta ni modifica el índice de los alumnos. Los ejemplos de las guías describen lo que se quiere comprobar. Confirmá cada función en la edición correspondiente.

La consulta usa sqlite-vec y embeddings de 384 componentes. Los vectores de cada cita se comparan con la pregunta y se agrupan por tema. Cada grupo incorpora el contexto de sus citas, el título del tema y, cuando existe, un ejemplo de uso del campo `caso`. Estos ejemplos editoriales ayudan a encontrar una decisión. La evidencia que se devuelve es el texto de la solución, con ruta y línea. La búsqueda por tema resta la parte común de las representaciones y compara lo que distingue a cada grupo. No usa una lista de sinónimos.

El valor `similitud` es el coseno de la mejor ventana asociada a la cita. La `afinidad_tematica` compara grupos y tiene otra escala. La cita principal de un tema puede encabezar la lista aun cuando una frase aislada alcance un coseno mayor. Ninguno de estos números representa una probabilidad.

Para esta edición se pide un máximo global de 0,85 o bien de 0,83 si la afinidad temática alcanza 0,25. Si se cumple esa condición, pueden entrar hasta dos grupos cercanos y luego citas directas dentro de 0,025 del máximo con piso 0,81. Los límites son orientativos y se revisan al cambiar el corpus. Una pregunta ajena todavía puede devolver coincidencias. Si no hay respaldo suficiente, `resultados` queda vacío. Comprobá la cita y su contexto antes de dar por resuelta una pregunta.

## Actualizar y verificar

1. Editá la [guía fuente](../skills/anatomy-astra/SKILL.md) o sus referencias. Conservá la versión anterior. Cuando corresponda, actualizá la copia de la raíz según las indicaciones de `AGENTS.md`.
2. Para vincular una nueva corrección, añadí un grupo a `relaciones.json`. Indicá un tema breve, un ejemplo opcional en `caso` y una lista de triples con función, nombre del documento sin extensión y un fragmento literal único. El primer triple señala la cita principal. El texto de anclaje se usa al construir el grafo. Si deja de coincidir con una única línea, corregilo antes de regenerar.
3. Desde la raíz, con las variables del primer ejemplo, ejecutá

   ```powershell
   & $python -B $lector --regenerar
   & $python -B $lector --verificar --json
   ```

4. Repetí una pregunta con otras palabras y cotejá los enlaces con las citas. Si los archivos cambiaron, la consulta se detiene para evitar referencias desactualizadas. La regeneración compara huellas de contenido, modelo y codificador, conserva el índice cuando no hay cambios y valida la copia nueva antes de sustituir la anterior. El modo de verificación también comprueba los archivos del modelo.

Distribuí juntos `consultar.py`, `autor.sqlite3`, `relaciones.json` y este documento en `Guiones/criterios`. Si probás una copia del lector desde otra carpeta, agregá `--proyecto "ruta a la raíz de Anatomy Astra"`. La base se crea junto a esa copia.
