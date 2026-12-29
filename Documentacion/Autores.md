# Cómo ampliar Anatomy Astra

## Abrir una ruta conocida

En la barra inferior escribí `curso bronquitis` para empezar por el flujo de aire. `guia molecular 7DHI` abre una de las prácticas. `curso documental` reúne los temas completos y `infarto ya` activa el escenario coronario. Los comandos y las secuencias de esta edición aparecen en [Rutas de aprendizaje.csv](Evidencia/Rutas%20de%20aprendizaje.csv). La guía del proyecto se conserva en [Guiones/skills/anatomy-astra](../Guiones/skills/anatomy-astra/SKILL.md). Es una skill local incluida como material editable.

## Cuatro capas que se encuentran en la misma escena

| Capa | Representa | Archivo de acceso |
|---|---|---|
| Geometría | Piezas, etiquetas, región, máscara y transformaciones | [Inventario](../Guiones/inventario_astra.py), [cobertura](Cobertura/Cobertura.md) |
| Valores fisiológicos | Estado, factores de control, flujos y balances | [Modelo](../Source/BodyDesign/AstraModelo.h), [puertos](Evidencia/Contratos%20por%20sistema.json) |
| Explicación | Relato, funciones, cambios, técnicas y estudios | [Mapa por lección](Evidencia/Relaciones%20por%20leccion.csv), [prácticas](Evidencia/Practicas.csv) |
| Recuperación | Términos, vectores, pasajes, entidades y referencias | [Lecciones](../Source/BodyDesign/AstraConsulta.cpp), [talleres](../Source/BodyDesign/AstraBuscaTalleres.cpp) |

El atlas reúne 2.248 fichas. El inventario documenta 2.963 relaciones en 1.294 piezas. Para la TC hay 110 superficies de una serie de referencia. El archivo de cobertura distingue las correspondencias revisadas de las asociaciones regionales. Una relación entre un nombre del atlas y una región de una imagen no registra directamente un cuerpo en otro. Por eso las coordenadas del modelo, las de un volumen, las del microscopio y las moleculares se tratan por separado.

### El paso de simulación

La secuencia de `FSistema::Paso` procesa la condición y el estado anterior, calcula los bloques de regulación, pulmón y corazón, obtiene el transporte en sangre, el filtrado, el reparto entre tejidos y los mensajes para la siguiente iteración. Cada mensaje contiene paso, tiempo y versión. El paso de referencia es de 0,01 s. La retroalimentación entre pasos, incluida la que modifica la ventilación, permite hablar de un circuito con dependencias acíclicas durante cada actualización.

Las trece fichas didácticas de sistema detallan entradas, salidas, ley, límites, órgano anterior y posterior. Varias comparten un cálculo. La ordenación de los cálculos del modelo reducido es explícita en el código. Los nodos del grafo de estudio tienen otra función, por ejemplo llevar desde una célula a un artículo. Para añadir un efecto cuantitativo definí la magnitud y la unidad en el código, actualizá los balances y compará un escenario aislado con otro combinado. Para trabajar sin arrancar Unreal, `Guiones/verifica_flujos.cpp` ensaya diez condiciones e imprime CSV. Compilalo con un compilador de C++17 o posterior con las aserciones activas. [Referencia de balances](Evidencia/Balances.csv).

En el pulmón se usa un compartimento de resistencia y distensibilidad variables. El movimiento de moléculas, el acercamiento entre escalas, las deformaciones de los lóbulos y las alteraciones de tejidos son recursos docentes. Los cambios calculados dependen de supuestos del modelo. Las respuestas clínicas de los estudios y los ensayos históricos se presentan con sus poblaciones y condiciones originales. La aplicación carece de validación clínica individual.

## Reconstruir la edición

Desde la carpeta que contiene el archivo del proyecto, `python -X utf8 -B Verificar.py --datos` comprueba los ficheros y regenera nueve resultados en una carpeta temporal. Guardá una referencia limpia antes de cambiar los datos. Los programas siguientes actúan en la carpeta de trabajo. El orden lógico para una revisión es el siguiente.

1. Adaptá en `Guiones/atlas` la clase y sus fuentes. Conservá la clave que enlaza con el código de escena. El relato de `p_aire`, por ejemplo, está en `pulmon.json`. Para un caso, revisá `farmacologia.json`, `estudios_clinicos.json` y `vinculos.txt` en `Guiones`.
2. Los capítulos usan PCM mono, 22.050 Hz, entero de 16 bits con el byte menos significativo primero, y una lista de inicios en segundos. La narración de referencia forma parte de `Content/Datos/Astra`. Una edición con palabras nuevas puede regenerarse con `Guiones/narrar_atlas.py`, NumPy, ONNX Runtime, Piper TTS 1.9.2 y una voz española que admita esa frecuencia. `ASTRA_VOZ` indica el archivo local ONNX y debe tener su configuración `.onnx.json`. Otra voz tendrá tiempos distintos.

```powershell
python -X utf8 Guiones/narrar_atlas.py pulmon:p_aire
python -X utf8 Guiones/armar_atlas.py
python -X utf8 Guiones/aula_atlas.py
python -X utf8 Guiones/contratos_atlas.py
python -X utf8 Guiones/recorridos_atlas.py
python -X utf8 Guiones/inventario_astra.py
```

3. Compará `atlas.json` con los relojes de `Saved/VozAtlas`. Cada guía en `taller_*.json` incluye el punto de entrada y las acciones. Los archivos de `Documentacion/Cine` deben compartir las guías, el orden y las mismas marcas. El programa `cine.py verificar` suma duración y fotogramas. Recalculá las muestras de las prácticas si cambiás la voz.
4. Regenerá los índices afectados. Prepará el modelo y las herramientas por separado, sin incluir datos personales de búsqueda. Probá las consultas de referencia, las que requieren abstención y las fuentes. Después de cambiar un archivo de datos repetí la cocción del juego.
5. Revisá tanto el control de la escena como la captura. El origen de las coordenadas, el carácter ilustrativo de las transiciones y el tamaño de las muestras pertenecen al contenido de la clase. Para una fuente nueva anotá además la licencia y el tratamiento de su imagen en el registro de créditos.

## Buscar, citar y volver al contexto

El índice principal usa 8.098 vectores de 384 componentes, cuantizados a ocho bits. Combina comparación vectorial con BM25, alias y relaciones de evidencia. El material de referencia contiene 1.801 frases, 338 aristas temáticas y 583 fuentes normalizadas. El componente de recuperación del sistema se ejecuta localmente. Cada respuesta apunta a pasajes del atlas y sus fuentes, con navegación al contexto. No se envía la pregunta a un generador externo. El buscador de prácticas emplea un índice aparte para 58 guías. Las [pruebas de lecciones](Estudios/09%20Evaluacion%20del%20buscador.md) y [pruebas de talleres](Estudios/13%20Buscador%20de%20talleres.md) describen las preguntas de control y los errores.

Para reconstruir el índice principal, `Guiones/indice_atlas.py` busca la copia local del [modelo multilingüe MiniLM](https://huggingface.co/sentence-transformers/paraphrase-multilingual-MiniLM-L12-v2) con `tokenizer.json` y `onnx/model_quint8_avx2.onnx` en la caché estándar de Hugging Face. La revisión de referencia es `e8f8c211226b894fcb81acc59f3b34ba3efd5f42`. Usa NumPy, tokenizers y ONNX Runtime. Guardá la versión, el resumen del corpus y el informe de consultas al sustituir el modelo. Consultá los programas de contraste conservados en [Evidencia](Evidencia/).

## Localizar la evidencia visual

En la [guía de reconstrucción](De%20la%20imagen%20al%20organo.md) se explican TC, RM, ecografía, radiografía y microscopía, con sus límites. Los volúmenes preparados y las mallas de uso habitual están en el proyecto. Para repetir una reconstrucción desde los datos originales, cada estudio identifica las descargas externas necesarias. Los ficheros de referencia completos de TC, los mapas volumétricos originales de proteínas y los modelos de aprendizaje no se vuelven a distribuir aquí.

Para la farmacología, compará [los 40 estudios por caso](Evidencia/Estudios%20clinicos.csv) y [las once estructuras con mapas](Estudios/17%20Moleculas%20y%20medicamentos.md). En la tabla clínica hay 39 publicaciones distintas. Los modelos permiten medir ubicación y distancia, y el mapa permite explorar la señal. Los resultados en personas se leen en la publicación correspondiente. El material explica diseños y resultados, sin recomendar tratamientos personales.
