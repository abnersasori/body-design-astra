---
name: anatomy-astra
description: Diseña, implementa y revisa en Unreal Engine las clases interactivas y los documentales de Anatomy Astra, la rama de Body Design. Aplica al ampliar su anatomía, simulación, diagnóstico, fuentes, búsqueda vectorial, experiencia de estudio y recorridos narrados.
---

# Anatomy Astra · Criterios de la solución

La referencia del proyecto es un libro de anatomía que se puede explorar. Al detenerse en cualquier detalle, una persona que empieza debe poder señalar **dónde está, qué lo sostiene, qué entra y sale, qué hace y cómo se averiguó**. Las mismas entidades, relaciones y pruebas deben servir para estudiar, para programar extensiones y para recuperar la explicación con un asistente.

Esta guía recoge decisiones del autor y correcciones de revisión. Distingue expectativas de trabajo y capacidades comprobadas. Para saber qué existe en una edición, consultá sus archivos y probá el ejecutable de esa edición. Aplicá la petición vigente del usuario cuando cambie un criterio. No conviertas un ejemplo de clase en una obligación para todas las demás.

## Antes de tocar el modelo

1. Localizá la carpeta que contiene `AnatomyAstra.uproject`, la versión activa, el acceso directo y su destino. Fechas de carpetas o nombres parecidos pueden engañar. Conservá **Body Design** como referencia. Trabajá en **Anatomy Astra** y guardá un punto recuperable antes de alterar modelos, materiales, guiones o índices.
2. Buscá en el modelo, el catálogo y el grafo qué hay ya. Consultá en lenguaje natural con **embeddings y base vectorial**. Abrí el resultado y verificá pieza, función, evidencia y versión. Si la idea ya está implementada, mostrala dentro del programa y ampliá solo lo que falta.
3. Fijá una pregunta observable, un territorio, una acción y un criterio de comprobación. Se puede trabajar en paralelo por especialidad. La persona estudia un hilo seguido, con los otros sistemas como referencias breves cuando hacen falta.

## Reglas de experiencia

- Todo el recorrido ocurre en **la misma ventana de Unreal**. La barra izquierda reúne Vista general y sistemas. Seleccionar aísla, enfoca y conserva las entradas y salidas relevantes. El doble clic profundiza. El comando `infarto ya` es un caso de acceso rápido. Evitá duplicar una botonera para cada función. Nada de abrir páginas, Three.js, otro visor o ventanas emergentes para representar anatomía.
- El «tesseracto» es navegación contextual. Al pasar de Anatomía a Funcionamiento, Diagnóstico, Patologías o Farmacología se conserva el territorio. Cambian la escala, lo visible, los controles y la evidencia. Las bases de química y física se ofrecen al llegar al fenómeno. Siempre hay forma de volver al punto anterior.
- Situá brevemente el órgano en su vecindad. En el modo aislado, usá su **misma pieza** y ocultá el resto. Abrí un corte, mantené un ancla, acercate al grupo celular, mostrá su maquinaria y regresá solo lo necesario. El principio visual es la continuidad de escala de Google Earth. Una reconstrucción independiente requiere explicar el salto.
- El alumno ve lo que escucha **cuando lo escucha**. Ante «se abre la válvula», mostrá las hojas separándose, la sangre y las presiones pertinentes. Ante «aquí se une el oxígeno», llegá al hierro del hemo. Un plano general sostenido durante la explicación microscópica falla aunque el modelo sea bonito.
- Usá bibliografía, datos y observaciones contrastables. Distinguí adquisición real, segmentación, modelo aproximado, cálculo físico, predicción y recreación. Explicá cada imagen primero para un principiante y luego con la precisión y los límites de una lectura profesional.
- **No usar Flow ni consumir créditos de generación.** Trabajá con el motor, datos autorizados y herramientas locales. La película se graba desde las visualizaciones de la aplicación. Excluí clics, esperas y transiciones de interfaz. Conservá los acercamientos anatómicos que enseñan una relación.

## Lectura según el trabajo

| Si vas a trabajar en… | Abrí esta referencia |
|---|---|
| Modelo, cámara, cortes, materiales PBR, realidad aumentada o una operación | [Escala y acabado](Guiones/skills/anatomy-astra/references/escala.md) |
| Microscopía, TC, radiografía, ultrasonido, endoscopia o historia experimental | [Aprender a leer una imagen](Guiones/skills/anatomy-astra/references/lectura.md) |
| Corazón, ciclo, coágulo, fármaco, diagnóstico y lectura de ensayos | [Recorrido cardíaco](Guiones/skills/anatomy-astra/references/corazon.md) |
| Pulmón, músculo, energía, proteínas, riñón, ojo y experimentos históricos | [Otros recorridos conectados](Guiones/skills/anatomy-astra/references/recorridos.md) |
| Estados, contratos, simulación, programación en paralelo y GraphRAG | [Arquitectura y coordinación](Guiones/skills/anatomy-astra/references/arquitectura.md) |
| Narración, montaje, control visual y versiones recuperables | [Dirección y revisión](Guiones/skills/anatomy-astra/references/documental.md) |
| Plan de una clase y procedencia de sus datos | [Ficha de trabajo](Guiones/skills/anatomy-astra/references/ficha.md) |
| Localización de fuentes, comandos y pruebas en la solución | [Mapa técnico](Guiones/skills/anatomy-astra/references/modulos.md) |

## Para cerrar una entrega

Abrí el recorrido desde la aplicación. Verificá orientación, acercamiento, detalle, intervención, comparación y regreso. Inspeccioná fotogramas y escuchá las frases reales. Probá una pregunta redactada de otra manera, una propuesta ya cubierta y una para la que falte evidencia. Guardá qué cambió, la versión, la evidencia y los límites junto a la solución. Indicá en español dónde verlo, cómo abrirlo y qué quedó sin comprobar. Si el usuario pide solo un libro o una imagen, entregá únicamente ese recurso.

Cuando aparezca una corrección reutilizable, incorporala en la referencia pertinente con un ejemplo de cómo verificarla. Sustituí el criterio obsoleto. Mantené fuera del proyecto historias clínicas familiares, credenciales, insultos y transcripciones privadas.
