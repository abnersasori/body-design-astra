# Cómo continuar Anatomy Astra

Leé [SKILL.md](SKILL.md) antes de editar esta solución. Elegí las referencias de la tabla según el cambio. Son documentos de texto relativos a `AnatomyAstra.uproject`, utilizables por personas y asistentes de cualquier proveedor. No se requiere la conversación original ni una instalación personal. Si solo podés leer un archivo, abrí la [guía completa con las ocho referencias](GUIA_COMPLETA.md).

- Conservá Body Design como referencia. Trabajá en esta rama de Unreal y guardá una versión recuperable antes de modificarla. Verificá qué ejecutable y qué datos están activos.
- Mantené una sola ventana. Situá el objetivo, mostrá sus conexiones y acercate al lugar preciso. Coordiná modelo, instrumentos, explicación, patología y fármaco alrededor de la misma pregunta. No uses Flow ni gastes créditos.
- Antes de duplicar una función, consultá el índice vectorial y su grafo, y comprobá el destino real. Contrastá las afirmaciones con bibliografía y datos de la edición. Una especificación no acredita que una función esté instalada.
- Usá la [ficha](Guiones/skills/anatomy-astra/references/ficha.md) para conservar criterios de aceptación y resultados. Documentá lo que falta. Evitá incorporar datos personales o secretos.

## Mantener las instrucciones dentro de la solución

La fuente editable es [Guiones/skills/anatomy-astra/SKILL.md](Guiones/skills/anatomy-astra/SKILL.md) y su carpeta `references`. Allí se incorporan las correcciones reutilizables del autor. Para actualizar el índice de la raíz y la copia completa ejecutá `python -B Guiones/sincronizar_criterios.py --actualizar`. Para comprobar los enlaces y la igualdad del texto ejecutá `python -B Guiones/sincronizar_criterios.py`. Registrá la nueva versión y su inventario al distribuirla. Estas instrucciones y el contenido didáctico llevan fuentes separadas.



## Recuperar una decisión anterior

Leé [Consultar las decisiones del autor](Guiones/criterios/LEEME.md). Esta búsqueda semántica recupera los criterios de desarrollo y sus conexiones, con cita de archivo, apartado y línea. Desde la raíz con PowerShell y el motor local de la solución, podés probar

```powershell
& ".\Coordinacion\motor\python.exe" -I -B ".\Guiones\criterios\consultar.py" "¿Cómo sigo una vena hasta el tejido sin perder la orientación?" --json
```

Para contrastar el índice con las fuentes usá `--verificar`. Al actualizar la guía o las relaciones editoriales, regeneralo con `--regenerar` y verificá de nuevo. Si la copia carece del motor, las ocho referencias siguen siendo legibles directamente en Markdown. Para responder una pregunta clínica usá el catálogo académico con sus fuentes.

## Operaciones, imágenes y control de variables

Usá también [realidad aumentada por escalas](Guiones/skills/realidad-aumentada-por-escalas/SKILL.md). Para **cada paso** recorré la [ficha del procedimiento](Guiones/skills/realidad-aumentada-por-escalas/references/paso-procedural.md). Conservá el proceso estándar y hacé explorables sus desviaciones, con retorno al mismo instante, lectura del sensor y consecuencias en el resto del organismo. Verificá la [regla de cálculo y evidencia](Guiones/skills/realidad-aumentada-por-escalas/references/contratos-y-reloj.md).

Para vincular una maniobra con otros órganos, seguí [acción y respuesta fisiológica](Guiones/skills/realidad-aumentada-por-escalas/references/accion-y-respuesta.md). Ante dos situaciones con una lectura parecida, mostrá qué otra observación permite distinguirlas. Anotá la relación que el simulador todavía deja abierta.

En Operación, **C** permite leer las figuras de los casos publicados y **F8** permite anticipar un cambio en Conexiones. En [la documentación del proyecto](Documentacion/Operacion/LEEME.md) revisá antes de programar los vínculos de evidencia, los controles de los ejercicios y sus límites.

Para comparar datos publicados y modelos, consultá [cómo conservar el momento y probar con otra población](Documentacion/Operacion/estudio/metodo.md). Con `bypass mediciones` y **C** se puede repetir la comparación en la app. Para ampliar una figura conservá por separado la frase, su leyenda y su fuente.

Para incorporar imágenes instrumentales, leé [del instrumento al plano y al movimiento](Guiones/skills/realidad-aumentada-por-escalas/references/accion-y-respuesta.md#de-la-posición-del-instrumento-a-la-imagen-en-movimiento). Comprobá los dos relojes en `bypass latido` y **C**. Ensayá tanto la búsqueda libre como el acceso directo mediante **F4** y **Leer las figuras**.

Al trabajar en un procedimiento abrí [Dentro del quirófano](Guiones/skills/realidad-aumentada-por-escalas/references/accion-y-respuesta.md#dentro-del-quirófano). Una operación necesita la ubicación de los equipos, su conexión con el paciente, el acceso en el modelo, el movimiento de la pieza y sus lecturas. Revisá sin locución antes de juzgarla.

Al entregar videos y materiales de estudio seguí [la organización por órgano y procedimiento](Guiones/skills/realidad-aumentada-por-escalas/references/accion-y-respuesta.md#entrega-organizada-por-órgano-y-procedimiento). Conservá agrupado todo lo que corresponda a cada procedimiento.
