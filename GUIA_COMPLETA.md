# Anatomy Astra · Criterios de la solución

Esta copia reúne la guía y todas sus referencias en un solo archivo. Podés leerla o entregársela completa a un asistente. Editá el original en `Guiones/skills/anatomy-astra` y regenerá esta copia al actualizar el índice.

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
| Modelo, cámara, cortes, materiales PBR, realidad aumentada o una operación | [Escala y acabado](#escala) |
| Microscopía, TC, radiografía, ultrasonido, endoscopia o historia experimental | [Aprender a leer una imagen](#lectura) |
| Corazón, ciclo, coágulo, fármaco, diagnóstico y lectura de ensayos | [Recorrido cardíaco](#corazon) |
| Pulmón, músculo, energía, proteínas, riñón, ojo y experimentos históricos | [Otros recorridos conectados](#recorridos) |
| Estados, contratos, simulación, programación en paralelo y GraphRAG | [Arquitectura y coordinación](#arquitectura) |
| Narración, montaje, control visual y versiones recuperables | [Dirección y revisión](#documental) |
| Plan de una clase y procedencia de sus datos | [Ficha de trabajo](#ficha) |
| Localización de fuentes, comandos y pruebas en la solución | [Mapa técnico](#modulos) |

## Para cerrar una entrega

Abrí el recorrido desde la aplicación. Verificá orientación, acercamiento, detalle, intervención, comparación y regreso. Inspeccioná fotogramas y escuchá las frases reales. Probá una pregunta redactada de otra manera, una propuesta ya cubierta y una para la que falte evidencia. Guardá qué cambió, la versión, la evidencia y los límites junto a la solución. Indicá en español dónde verlo, cómo abrirlo y qué quedó sin comprobar. Si el usuario pide solo un libro o una imagen, entregá únicamente ese recurso.

Cuando aparezca una corrección reutilizable, incorporala en la referencia pertinente con un ejemplo de cómo verificarla. Sustituí el criterio obsoleto. Mantené fuera del proyecto historias clínicas familiares, credenciales, insultos y transcripciones privadas.

<a id="escala"></a>

# Cómo pasar del cuerpo a la maquinaria celular

## Encuadre y vecindad

- **Primero, situar.** En la vista normal del cuerpo, marcá lado del paciente, región, profundidad, vecino anterior y posterior cuando importen. Si se nombra un conducto o vaso, mostrá de dónde viene, por dónde pasa, qué lo acompaña o sostiene y adónde llega. Mantené el tiempo suficiente para señalarlo.
- **Luego, aislar.** Al elegir un sistema se eliminan los sistemas ajenos. Dejá solamente ese sistema y sus conexiones de entrada y salida pertinentes. Por ejemplo, en una explicación de perfusión renal quedan los riñones, sus arterias y venas y el tramo necesario de aorta y cava. Mostrá drenaje urinario cuando sea parte de la pregunta. Huesos o soportes se recuperan con un control de contexto explícito. Una demostración puede enseñarlos antes del aislamiento.
- **Después, entrar.** Aprovechá la pieza del modelo, su orientación y su material. Mové el plano de corte o quitá una capa para ver el interior. Hacé visible qué borde fue seccionado. Identificá qué se conserva en cada paso. Evitá encadenar alejamientos al cuerpo completo y objetos que aparecen solos sobre un fondo vacío.
- **Regresar con intención.** Al explicar una consecuencia, volvé desde el detalle a la región que cambió y dejá al alumno comparar. Conservá el último punto, la orientación y el estado al visitar una referencia. La vista manual admite rotación, pausa, selección y centrar en la pieza.

## Continuidad de escala

Guardá el identificador de la pieza, el sistema de coordenadas, el ancla local y su conversión a la siguiente escala. Una estructura que se mueve debe arrastrar su marcador. Para revisar continuidad, proyectá el ancla antes y después del cambio de nivel y compará ambas imágenes.

| Tipo de unión | Qué se puede afirmar | Cómo mostrarla |
|---|---|---|
| Misma malla y mismo origen | Es la misma pieza | Conservá el transformado y cambiá cámara, máscara, corte o detalle |
| Volumen y máscara del mismo estudio | La región procede de esos vóxeles | Conservá orientación, espaciado, transformada y plano de origen |
| Campo celular representativo | Es un ejemplo de ese tipo de tejido | Insertá la región en la pared, mostrá tejido vecino y rotulá la escala. Explicá que la distribución es ilustrativa |
| Muestra, persona o especie diferente | La relación es anatómica o funcional | Situá la referencia y declará el cambio antes de comparar |
| Estructura molecular | Es una cadena, un sitio o una conformación concreta | Mostrá membrana, compartimentos, dirección, ancla y procedencia |

Para simular un territorio enorme, usá niveles de detalle, instancias, generación determinista y coordenadas locales. Un campo pequeño puede quedar comprimido en su región y revelarse con el acercamiento. Dibujá el conjunto circundante antes de entrar en una célula. «Una ciudad de células» describe esa organización espacial. Google Earth y Maps son referencias de navegación y escala. No requieren mapas externos.

Un detalle colocado por heurística debe seguir el tipo de tejido, sus capas, la orientación de sus fibras y la posición relativa de los vasos. Explicá dónde termina la resolución del estudio original. No atribuyas a una tomografía una célula individual o una proteína. Para un aumento como 200× verificá magnificación y tamaño de referencia. Si faltan, usá una barra de escala fiable o declará el esquema sin escala métrica.

## Acabado realista con geometría verificable

1. Estudiá un atlas y vistas reales compatibles con la región. Compará silueta, espesor, uniones, inserciones, luces y superficies internas en varias orientaciones. Conservá lo que ya funcionaba en la versión anterior. Un modelo de catálogo requiere demostrar una mejora anatómica y visual antes de sustituir el propio.
2. Derivá materiales propios de la observación. Como en el trabajo de mobiliario, tomá muestras de zonas comparables, mirá la dispersión del color y la distribución de reflejos. Cuando haya datos suficientes, contrastá la respuesta con el ángulo de incidencia. Separá la iluminación de la pigmentación. La textura de una fotografía comprimida no determina unívocamente rugosidad o dispersión subsuperficial.
3. Probá color base, normales finas, rugosidad, componente especular, humedad, dirección de fibra, translucidez y dispersión en las escalas adecuadas. La pared de un vaso necesita espesor. Un corte debe mostrar volumen y continuidad. Evitá brillos de plástico y patrones que se deslicen al latir. Indicá qué parámetros son aproximaciones artísticas.
4. Compará dos acabados a igual cámara, luces, exposición, resolución, material de referencia y opacidad. En la espalda, probá la vista posterior con piel visible, tenue y oculta. Compará número de piezas, geometría y normales antes de atribuir una pérdida de definición muscular a la malla.
5. Inspeccioná la imagen real a tamaño de entrega. Una etiqueta que cruza otro órgano, una membrana que tapa el calcio o una línea que termina fuera del objeto exigen corregir cámara, corte o ancla.

## Realidad aumentada y operación

La navegación de escalas en el visor y la cámara física son experiencias distintas. La primera funciona sin cámara. Si se usa seguimiento real, conservá registro, tamaño de referencia, orientación y comportamiento al perder el marcador. La cámara física se activa mediante una acción consciente del usuario.

Para la demostración de una intervención, situá en la vista general una zona o línea de incisión sobre la malla. Mostrá los planos anatómicos, vecinos y estructuras de sostén al abrir el modelo. Cada pieza se puede identificar como en un inventario BIM. Relacioná el hallazgo con una referencia publicada y explicá qué partes son una recreación. La escena enseña relaciones anatómicas y límites de lo observable. No presentes el atlas como guía clínica de intervención ni como ubicación exacta de un paciente.

## Una prueba de orientación sin narración

Si el alumno se pierde en el viaje de cámara, detené el plano a mitad del acercamiento. Pedile que señale el tejido donde está, el lado por el que llegó y la estructura vecina que lo sostiene. Hacé visible la misma bifurcación o inserción durante la entrada y la vuelta. Si para responder tiene que adivinar dónde apareció el detalle, ajustá primero la trayectoria o el plano de corte.

Un buen ejemplo se ve en las cuatro cavidades. Tras ubicar la punta, seguí la pared ventricular hasta la inserción de la válvula. Desde las valvas, recorré una cuerda hasta el músculo papilar. Al comparar las dos paredes, conservá la escala y orientá el tabique por su relación con ambos ventrículos. El punto del rótulo debe caer en la pieza que nombra, incluso durante el movimiento.

<a id="lectura"></a>

# Enseñar a observar y medir

La clase de funcionamiento y la de análisis instrumental estudian el mismo órgano, la misma región y la misma pregunta. Al activar una patología, adaptá lo que se resalta, el instrumento, la interpretación y las comparaciones. Dejá volver al estado habitual.

## Del volumen a la imagen plana

1. En el modelo 3D, rotulá órgano y lado del paciente. Pedí ubicar una estructura reconocible antes de destacar el hallazgo. Mostrá el eje de observación.
2. Hacé visible la geometría de la adquisición. En TC o resonancia, desplazá y orientá el plano en el volumen. En rayos X, ubicá fuente, objeto y detector y explicá la superposición. Identificá axial, sagital y coronal y usá los marcadores de orientación del estudio. Una imagen plana puede representar una sección, una proyección, una reconstrucción o una fotografía.
3. Hacé coincidir las referencias entre volumen y plano. Para un principiante, empezá con la imagen limpia, después un contorno, una leyenda y la región relevante. Permití encender y apagar cada ayuda. Al volver desde el píxel, indicá qué volumen o qué posibles estructuras contribuyeron a él.
4. Explicá qué significan los tonos, cuál es la unidad y cómo se reconoce el tejido vecino que sirve de control. Marcá un punto, leé un valor y explicá por qué la interpretación es razonable y qué otra causa podría dar una apariencia parecida.
5. Cuando el modelo provenga de otra adquisición, usá una comparación orientativa. Reservá «mismo corte» para imágenes efectivamente vinculadas por sus coordenadas. Mostrá el resultado al lado del órgano o en el mismo lugar con profundidad y contexto, sin obligar a cambiar de aplicación.

## El instrumento depende de la pregunta

| Instrumento | Lo que debe poder explicar el alumno |
|---|---|
| Rayos X, TC y resonancia | Qué originó la señal y el contraste, cómo se definió el plano o la proyección, dónde se superponen estructuras y qué resolución se obtuvo |
| Ecografía y Doppler | Dónde está la sonda, hacia dónde apunta, qué representa el sector, qué devuelve un eco y qué significan la dirección, la escala y el ajuste del color |
| Broncoscopia, colonoscopia y otras vistas internas | A qué cavidad se accede, qué ilumina la cámara, qué referencia permite orientarse y qué queda fuera del campo |
| Ecocardiografía, angiografía y OCT | Qué cavidad, vaso o pared se examina, cómo se produce la señal y por qué varía su aspecto con el plano o el contraste |
| Auscultación | Qué zona se escucha, cómo se captó o sintetizó el sonido, en qué fase aparece y con qué otros hallazgos debe contrastarse |
| Microscopía e histología | Qué preparación, corte, tinción o canal genera el contraste, cuál es la escala y qué parte de la célula o de la matriz puede reconocerse |
| Electrocardiografía y registro eléctrico celular | Qué diferencia de potencial o corriente se mide, entre qué referencias, con qué calibración y qué representa el eje temporal |
| Difracción y criomicroscopía | De dónde vienen las observaciones, qué mapa se reconstruye, qué modelo se ajustó y dónde faltan datos |

En **Diagnóstico** agrupá las técnicas pertinentes. Una exploración endoscópica necesita un lumen o una cavidad accesible. Para el corazón o el diafragma elegí la técnica que efectivamente permita ver lo explicado. Cuando exista material público con permiso de uso, citá autor, licencia, modalidad y caso. Una recreación con gráficos debe estar rotulada como tal. No atribuyas una técnica a una captura solo por su color.

## Reconstrucción y microscopía

- Conservá serie, orientación anatómica, resolución de origen, espaciado, transformadas, calibración, etiquetas, máscara y malla. Registrá cómo se suavizó, redujo o completó la superficie y qué incertidumbre añadió cada paso. Probá cortes ortogonales, un contorno superpuesto al original y puntos independientes de referencia. Una radiografía aislada carece de profundidad suficiente para una reconstrucción única.
- Al explicar un alvéolo, mostrá primero la región pulmonar y el racimo. En la micrografía ayudá a reconocer espacios aéreos, tabiques y posibles capilares según lo que realmente se distinga. Explicá por qué lo claro y lo teñido se ven así. Un espacio claro por sí solo no identifica un alvéolo.
- Para miocardio, relacioná pared, orientación de las fibras, vasos y grupo de células. Hacé avanzar cortes contiguos antes de mostrar el volumen segmentado. Conservá el identificador de la célula al navegar. Diferenciá resolución de imagen y precisión de segmentación.
- Cuando se compare visión clásica, una red 3D y su combinación, usá la misma muestra, escalas, región y referencia experta. Mostrá señal original, contornos, falsos positivos y negativos, fusiones y fragmentaciones. Informá cuántas células se recuperan, el criterio de correspondencia y el solapamiento por instancia. Una máscara puede cubrir una célula y varias vecinas a la vez. Separar por colores ayuda a ver el error y requiere validación.
- Separá ajuste y evaluación por muestras independientes cuando se pretenda generalizar. Un ensayo sobre los datos de ajuste es exploratorio. Documentá la red, los parámetros, el conjunto de datos, la revisión y el origen de las etiquetas.

## Historia como razonamiento

Partí de la duda que motivó el experimento. Ubicá lo que se conocía, qué instrumento y qué preparación estaban disponibles, qué cambió respecto a un control, qué observó la persona y hasta dónde autorizaba concluir. Compará con la explicación contemporánea. Referí trabajos originales, documentación del instrumento, atlas y estudios accesibles. Identificá recreaciones y posibles anacronismos. Una medición química o eléctrica puede ser la mejor prueba aunque no produzca una fotografía.


## De la imagen del microscopio al modelo de una célula

Una micrografía es una imagen adquirida con el microscopio. Una reconstrucción 3D de la misma muestra se obtiene al alinear cortes y delimitar estructuras. Mostrá el plano original en escala de grises o con su canal de adquisición, activá solo el contorno de una célula y luego levantá el volumen sobre el corte. Al volver atrás, cada contorno debe coincidir con la sección de la malla correspondiente y se debe poder apagar para inspeccionar la señal. Si se regularizó la malla, ilustrá y cuantificá el desplazamiento. Conservá una barra de escala calibrada.

Dale al estudiante tres opciones visibles, **Señal original**, **Segmentación** y **Reconstrucción**. Si el origen es fluorescencia, explicá qué marca el canal, si el color es asignado y qué se pierde en profundidad. Cuando solo exista un plano, identificá la geometría fuera de él como ilustrativa. Verificá con un segundo campo sin usar durante los ajustes antes de atribuir precisión general al método.

## Dos preguntas para comprobar una lectura

**¿En qué dirección viajan los rayos hasta la placa?** En una proyección de tórax, mostrá el tubo, el cuerpo y el detector. Marcá los dos extremos de la trayectoria y pedí al alumno que indique por qué lado entran los rayos. Mantené un contorno anatómico reconocible en la proyección. Si el dato sobre la posición del paciente no figura en la fuente, indicá que la orientación es ilustrativa.

**¿Qué registró el instrumento y qué añadió el modelo?** Alterná señal original, marcas de interpretación y reconstrucción usando el mismo encuadre. Dejá que el alumno oculte las marcas y encuentre por sí mismo el borde. Si una rama o región queda fuera del campo adquirido, indicá su límite y mostrá la continuación estimada con una leyenda independiente.

<a id="corazon"></a>

# Caso de referencia · Corazón

La prioridad acordada fue profundizar un órgano, una patología y una intervención hasta demostrar la arquitectura. Este recorrido sirve como prueba de extremo a extremo. Desarrollá los módulos en paralelo si conviene y mantené una secuencia de estudio única.

## Seguir la sangre antes de nombrar las fases

1. Orientá el cuerpo con el tórax, esternón, pulmones y diafragma. Localizá el corazón y mostrá qué lo rodea. Enfocá el corazón desde la misma escena y habilitá su sección.
2. Presentá brevemente la oxigenación pulmonar. Al volver desde el pulmón, seguí la vena seleccionada desde el hilio al orificio correspondiente en la cara posterior de la aurícula izquierda. Especificá lado del paciente, lóbulo o territorio, dirección de la imagen, referencias inmediatas y variantes relevantes. Girá lo necesario para mostrar lo que oculta la vista anterior. Verificá cada relación en las fuentes y en la malla.
3. De la aurícula izquierda seguí mitral, ventrículo izquierdo y válvula aórtica hacia la aorta. Situá ramas sistémicas, entrega de oxígeno a los tejidos y regreso venoso. Cerrá el circuito por cavas, aurícula derecha, tricúspide, ventrículo derecho, válvula pulmonar, arterias pulmonares y capilares. No uses el color como definición de arteria o vena.
4. Mostrá cavidades, tabique, diferencias de grosor, cúspides, cuerdas, músculos papilares y continuidad con los grandes vasos. Pedí ubicar una estructura respecto de sus vecinas. La cámara debe permitir reconocerla en un atlas independiente.

## Del latido al motor

- Recorré un ciclo completo, después ampliá llenado pasivo, aporte auricular, contracción isovolumétrica, eyección y relajación isovolumétrica. Para cada fase mostrá qué puerta se abre o cierra, qué diferencia de presión la gobierna, la dirección del flujo, el volumen y el tiempo. Señalá una zona de valva antes de dibujar fuerzas opuestas.
- La curva, el cursor, el movimiento de las hojas y los valores que se leen deben provenir del mismo instante. Si hay cámara lenta o repetición, explicitala. El control manual debe poder reproducir ese instante. Enseñá los ejes, las unidades, el cruce y el cálculo con las entradas del modelo. Revisá que la voz, los subtítulos y la simulación redondeen igual.
- Situá el nodo sinusal en su vecindad y seguí la conducción por las aurículas, nodo AV, haz de His, ramas y red de Purkinje. Diferenciá señal eléctrica y respuesta mecánica. Mostrá un esquema de potencial celular con la pregunta que resuelve y enseñá por separado a leer el ECG de superficie.
- Abrí la pared ventricular conservando fibras, capilares y matriz. Elegí una célula y seguí túbulo T, retículo, canal CaV1.2, liberación de calcio, troponina, tropomiosina y deslizamiento de actina y miosina. Señalá dónde se une ATP y qué cambia. Al relajar, ubicá SERCA y el intercambiador de sodio y calcio en sus respectivas membranas. Mostrá ambos lados y el balance de iones. Diferenciá estructura depositada, estados comparados y movimiento didáctico.
- Seguí el glóbulo rojo hasta una hemoglobina. Mostrá las cadenas, el grupo hemo y el hierro. Enseñá la saturación contando sitios ocupados frente a disponibles. Calculá por separado contenido unido y disuelto, volumen bombeado por minuto y entrega de oxígeno. Para hablar de consumo hace falta también una diferencia arteriovenosa adecuada.

## Una patología hasta su evidencia

Trabajá un episodio principal, por ejemplo una aterotrombosis coronaria. Mostrá la pared habitual, formación y alteración de la placa, adhesión y agregación plaquetaria, coagulación y fibrina, obstrucción, pérdida de aporte de oxígeno, alteración celular y mecánica. Vinculá síntomas, tiempo, factores de riesgo y alcance de las pruebas. Integrá una intervención pertinente en su punto de acción y el cambio que realmente se puede observar.

Guardá la distinción entre **viscosidad**, **tendencia a coagular**, **trombo venoso**, **embolia** y **trombosis arterial**. «Sangre espesa» es una expresión inicial que hay que aclarar. La posible trombofilia por variante de la protrombina F2 es otra pregunta. No deduzcas una variante ni la causa de un infarto a partir de una historia familiar. Mantené separados los casos. Enlazalos solo para comparar mecanismos o pruebas.

En una vista de intervención, distinguí la inhibición plaquetaria por aspirina y la inhibición del factor Xa por apixabán en sus contextos pertinentes. Explicá qué se modifica en la producción del coágulo y qué se observa en el seguimiento. Una comparación antes y después no basta para atribuir causalidad, demostrar una disolución directa o estimar la supervivencia de alguien.

## Cómo leer un resultado clínico

- Identificá población de origen, lugar, periodo, selección y denominador. Separá frecuencia poblacional, probabilidad en una población clínica y diagnóstico individual.
- Presentá el caso con su cronología y enseñá a ubicar los datos en ECG, biomarcadores, angiografía u otra imagen pertinente. Aclará qué cambia con la hora de la muestra y qué incertidumbre queda. No inventes una continuidad entre pacientes de fuentes distintas.
- Para un ensayo nombrá intervención, comparador, desenlace primario y componentes, seguimiento, números absolutos y relativos, intervalo de confianza, seguridad y límites. Explicá no inferioridad, superioridad y una diferencia incierta en función de la pregunta y el diseño. Señalá en la tabla o gráfico el dato que se lee.
- La captura sobre agonistas del receptor GLP-1 y los estudios ELIXA y EXSCEL ejemplifica la profundidad deseada. Verificá las publicaciones primarias antes de citar resultados. No conviertas esa captura en una indicación para el caso de trombosis.
- Toda hipótesis de detección temprana debe presentarse como pregunta de investigación, con datos y validación pendientes. Esta aplicación es educativa.

## Referencias iniciales

Elegí fuentes específicas antes de incorporar una afirmación nueva. Para orientación se propuso [Revisiting Cardiac Anatomy, en Perlego](https://www.perlego.com/book/1014573/revisiting-cardiac-anatomy-a-computedtomographybased-atlas-and-reference-pdf). Para el motor y el transporte, consultá las estructuras [2DN1](https://www.rcsb.org/structure/2DN1), [6HXB](https://www.rcsb.org/structure/6HXB), [8SGT](https://www.rcsb.org/structure/8SGT) y [8HLP](https://www.rcsb.org/structure/8HLP). Para la relación entre tejido e imagen, consultá el [estudio del miocardio](https://doi.org/10.1113/JP288557) y sus [datos](https://doi.org/10.5281/zenodo.16362349). Respetá la licencia de cada recurso.

<a id="recorridos"></a>

# Ejemplos para ampliar el atlas

Estos recorridos conservan requisitos de diseño. Consultá cada versión para saber qué está implementado. Elegí el que corresponda a la pregunta del alumno. Un curso largo puede enlazar capítulos sin mezclarlos en cada plano.

## Pulmón y circulación

- Mostrá la vía de entrada del aire y los movimientos del diafragma, la caja torácica y los pulmones. Separá el cambio de presión que mueve el aire, la resistencia de la vía, la distensibilidad y el intercambio en la superficie alveolar. Para una simulación de flujo definí los parámetros y el alcance. Una animación de partículas por sí sola no prueba que se haya resuelto un modelo de fluidos.
- Seguí bronquio, bronquiolo, conducto, racimo y alvéolo. Orientá el corte con epitelio, intersticio, endotelio y eritrocito. Mostrá la dirección neta de difusión y el papel de las presiones parciales, el área y el espesor. El número de Reynolds puede ayudar a estudiar un régimen de flujo. No explica por sí solo el intercambio gaseoso. No dibujes una bomba de aire molecular en la barrera.
- Acompañá a la sangre desde el capilar pulmonar al corazón y de ahí a los órganos. Aclará en qué parte circula la sangre y por dónde se intercambian sustancias. Un glóbulo rojo se mantiene en la luz del capilar en la representación habitual.
- En una clase de bronquitis empezá con la vía bronquial habitual. Relacioná alteración del epitelio y del moco, calibre, movimiento del aire, tos y hallazgos pertinentes. Compará controles. No atribuyas a una imagen o un ruido aislado un diagnóstico específico. Vinculá medidas e intervenciones según la causa y la evidencia.
- En la historia del pulmón y los capilares, distinguí qué pudo observarse en una rana y qué se estudió en humanos. Diferenciá los experimentos con el corazón de rana de los que mostraron la microcirculación pulmonar. Documentá autor, fecha, pregunta e instrumento antes de poner nombres a la recreación.

## Músculo, energía y proteínas

1. Desde el territorio muscular, seguí la rama arterial, arteriola, capilar, vénula y vena. Antes de ampliar, mostrá dónde está el vaso entre las fibras y qué tejido lo sostiene. Al pasar de sangre a fibra, ubicá endotelio, intersticio y membrana muscular. Separá el movimiento de los nutrientes y el del oxígeno.
2. Localizá la mitocondria en la fibra, después matriz, membrana interna, crestas y compartimentos. Seguí el carbono, los electrones y el ATP con códigos visuales coherentes. Ubicá las etapas de glucólisis, entrada de piruvato, formación de acetil-CoA y ciclo de Krebs. La función del oxígeno como aceptor final se observa al seguir la cadena respiratoria. Evitá ponerlo como reactivo directo de cada vuelta del ciclo.
3. Mostrá cómo se crea y mantiene el gradiente electroquímico, por qué hay dirección neta y qué acopla el transporte de protones a la rotación y a los cambios de conformación de la ATP sintasa. Indicá rotor, soporte, eje, sitios catalíticos, sustratos y productos. La analogía de la turbina sirve solo donde el mecanismo la justifica. Contrastá una proteína rotatoria, una bomba que cambia de conformación, un intercambiador, un canal y la miosina.
4. Vinculá el ATP con trabajo celular concreto, como el ciclo de la miosina o la recaptación de calcio. Demostrá qué cambia al limitar el aporte de oxígeno. Para pasar a otro órgano, explicá por qué su uso local de energía difiere. Diferenciá la entrega de oxígeno al órgano de lo que ese órgano consume.
5. Cuando se estudie cómo se descubrió una ruta, reconstruí las observaciones químicas y fisiológicas, los controles y las hipótesis alternativas. Identificá qué instrumento midió qué variable. No inventes una imagen histórica de un ciclo metabólico completo.

## Forma, síntesis y alteración

Al llegar a la proteína, situá la célula que la fabrica, su información genética, transcripción, traducción, plegamiento, ensamblaje, transporte y ubicación funcional según el caso. Mostrá el sitio o la forma responsable de una tarea. Explicá cómo se comprobó por separado la estructura y la función.

Preferí coordenadas experimentales y mapas asociados cuando existan. Para AlphaFold identificá versión, secuencia y confianza local. Una predicción de estructura no es un registro de la proteína funcionando. Una interpolación requiere declarar qué extremos se midieron, qué partes faltan y qué movimientos solo ilustran el mecanismo.

Para explicar pH, carga, uniones, calor o desnaturalización, elegí un caso fisiológico o patológico documentado. Separá regulación reversible, protonación, cambio de afinidad, pérdida de estructura, degradación y agregación. El ejemplo de calentar una proteína y el de coagular sangre son preguntas diferentes. Cuando haya un fármaco pertinente, enfocá el sitio de acción y el efecto medible.

## Riñón y ojo

**Riñón.** Desde la circulación renal, identificá el hilio y sus conexiones. Cortá el mismo riñón y ubicá corteza y médula. Marcá en la corteza un corpúsculo representativo antes de entrar en la nefrona. Seguí arteriola aferente, ovillo glomerular, arteriola eferente y, por separado, espacio de Bowman y vía tubular. En el aumento explicá barrera, podocitos y fuerzas que intervienen en el filtrado. Diferenciá filtración, reabsorción, secreción y excreción. Compará una alteración de la barrera con una medición de proteínas en orina. El alumno debe ver este trayecto en la animación mientras se narra, además de poder explorarlo manualmente.

**Ojo.** Ubicá la órbita, estructuras de sostén, músculos y nervio. Nombrá las partes visibles antes de atravesar la córnea, cámara anterior, pupila, cristalino y vítreo hasta la retina. Mostrá una sección con profundidad que permita relacionar el enfoque con la ubicación de los componentes. Para una técnica de imagen, vinculá el campo observado con su lugar en el ojo. Conservá el eje y el lado del paciente al regresar.

<a id="arquitectura"></a>

# Una ventana, un contexto y varias formas de estudiarlo

## Contrato de navegación

El autor usa «tesseracto» para describir varias entradas a la misma estructura. Al tocar una región, resolvé el objeto de estudio y actualizá los módulos correspondientes en el visor. Reservá el menú principal para las acciones comunes. El resto se vuelve accesible desde el contexto adecuado, el índice o una barra de comandos.

| Estado que se conserva | Qué debe poder cambiar |
|---|---|
| Sistema, región, lado, pieza y escala anterior | Capas, plano de corte, nivel de detalle y rótulos |
| Pregunta y proceso | Anatomía, función, imagen, experimento, historia o evidencia |
| Condición inicial y perturbación | Células, proteínas, flujos, controles y mediciones pertinentes |
| Patología y comparador | Intervención, sitio de acción, respuesta, riesgos y límites |
| Ancla, origen de los datos y versión | Consulta, apertura del modelo, lectura, cita o reproducción desde la misma frase |

Al seleccionar una patología, cambiá coordinadamente la representación de la célula, la alteración de función, las técnicas de examen y la evidencia clínica. Ofrecé alternancia con la situación basal. Una técnica ajena o un capítulo histórico sin relación inmediata quedan fuera del plano. En la última escala, conectá con los fundamentos químicos o físicos que explican el fenómeno observado. Al cerrar una referencia recuperá el estado, incluidos cámara, selección, tiempo y comparación.

## Simulación y datos

Tomá de Automotive Design la separación por subsistemas y de BIM la identidad persistente de cada pieza. La similitud con Grasshopper se refiere a dependencias explícitas. Aprovechá los contratos existentes en la solución. Los siguientes son criterios para ampliarlos, no nombres obligatorios de archivos o campos.

- **Identidad.** Conservá identificador estable, versión, tipo, padre, región, lado, escala, coordenadas, referencias de anclaje y procedencia. Cada fuente debe indicar su alcance.
- **Entradas y salidas.** En la vista aislada son las conexiones anatómicas visibles que el usuario pidió conservar. En cálculo, cada interfaz tiene magnitud, unidad, sentido, intervalo de validez, paso de tiempo, incertidumbre y responsable de producir el valor. No mezcles los dos significados.
- **Estado.** Declará condición habitual, parámetros, perturbación, intervención, comparación, variables derivadas e instrumentos capaces de medirlas. Explicá la hipótesis y los límites del modelo.
- **Ejecución.** Prepará una instantánea compartida, calculá las interfaces y comprometé los estados coherentes al finalizar el paso. El grafo de cálculo de un paso puede ser acíclico. La circulación y la retroalimentación fisiológica pueden tener bucles. Cerrá el lazo mediante estado temporal o un solucionador apropiado. Evitá que el orden de ejecución de órganos cambie los resultados.
- **Verificación.** Comprobá dimensiones, conservación de balances, signo, unidades y respuesta al cambiar una sola entrada. Contrastá con una cuenta independiente. Si el fenómeno es ilustrativo, identificá la simplificación en pantalla. La existencia de una arista pedagógica entre dos vistas no crea una dependencia fisiológica calculada.

## Embeddings, base vectorial y GraphRAG

1. Para una propuesta nueva, consultá en lenguaje natural la intención, estructura, acción, condición y resultado esperados. Reutilizá el codificador local y la base vectorial de la edición. Una lista de sinónimos o la mera coincidencia de palabras no cumplen el pedido de recuperación semántica. Los comandos exactos siguen siendo atajos.
2. Recuperá candidatos por semejanza y expandí relaciones relevantes del grafo. Conservá contenido, versión de fuente, identificador de pieza, procedimiento, evidencia, controles, cita, destino interno y marca de la narración. Diferenciá una relación temática de una relación anatómica, causal o de identidad.
3. Al proponer una ampliación, distinguí **ya cubierto**, **coincidencia parcial** y **pendiente de demostrar**. Antes de recomendar reutilización, verificá que el destino se abre, que coincide la operación y que el resultado es el buscado. Si existe, mostralo dentro de la app y ofrecé escuchar desde la frase. Si falta algo, describí solo esa diferencia. La distancia vectorial por sí sola no demuestra duplicación.
4. Actualizá textos, enlaces, huellas e índices al modificar clases, imágenes, instantes o procedimientos. Al reutilizar un vector, comprobá texto, modelo, revisión, dimensión y normalización. Una cita a una frase se verifica con su texto e identificador actual. Si el audio cambió, resolvé de nuevo el tiempo.
5. Guardá en el contexto de autoría las decisiones de diseño, su motivo, versión, prueba y límites. Mantenelas separadas de la bibliografía biomédica que verá el estudiante. Un asistente debe poder reconstruir por qué existe una vista y cómo ampliarla sin depender de esta conversación.
6. Probá una paráfrasis que no contenga el título, una propuesta duplicada, dos preguntas cercanas de distinto alcance y una sin soporte. Ejemplo de contraste, distinguir «dónde se une el apixabán» de «qué desenlace se midió con apixabán». Ofrecé el resultado verificable o explicá la laguna.

## Trabajo coordinado

Dividí el desarrollo cuando convenga y esté autorizado. Un responsable puede ocuparse de geometría y función, otro de instrumentación e historia, otro de patología y evidencia y otro de integración y pruebas. Cada área debe conservar su revisión científica. Acordá identificadores, unidades, coordenadas, límites de los archivos y marcadores de voz antes de unir las partes. Serializá compilaciones o escrituras que comparten recursos.

Conservá un orden editorial. Una rama paralela puede entregar un gran modelo que no corresponde al capítulo activo. Volvé a la pregunta del alumno antes de decidir qué se muestra. La solución es ampliable cuando una nueva función utiliza los contratos y la navegación existentes y una consulta repetida puede llevar al trabajo anterior.

## Cómo se entrega el trabajo a otro equipo

**Coordinación entre especialistas.** Si un equipo programa el pulmón y otro el corazón en paralelo, acordá el punto de entrega en la vena pulmonar. Ambos deben identificar el mismo lado, el mismo instante y el sentido del flujo. Anotá la unidad, el origen y la incertidumbre de cada variable compartida. Cuando falte una medida, señalá la ausencia. En la integración, avanzá un intervalo, comprobá qué dato recibió la aurícula y regresá a la imagen del pulmón que lo justifica.

**Continuar sin el chat.** El siguiente equipo debe poder encontrar las decisiones del autor junto al proyecto. Empezá por `AGENTS.md` y `SKILL.md` o compartí `GUIA_COMPLETA.md` si el asistente solo acepta un archivo. Mantené la fuente en `Guiones/skills/anatomy-astra`. Para transmitir una preferencia, acompañá cada cambio con la captura anterior, la corrección y la prueba que permite repetirla. Comprobá desde otra carpeta que una búsqueda devuelve la decisión y que el enlace abre el documento correcto.

<a id="documental"></a>

# Dirección de una clase filmada

## Qué debe entender alguien que empieza

Antes de escribir, anotá qué podrá encontrar, explicar y comprobar el alumno al terminar. Mostrá una relación por vez. El tema activo tiene continuidad, incluso cuando distintos equipos están desarrollando en paralelo pulmón, circulación, músculo y energía. Cuando aparezca una dependencia, orientá, mostrá dónde se conecta y retomá la pregunta inicial.

Elegí una estructura que pueda seguirse con la mirada. Por ejemplo, acompañá la sangre desde una vena pulmonar hasta la aurícula izquierda. Ubicá primero el hilio y la cara posterior. Mantené visible la desembocadura al abrir un corte. Mostrá el cambio de presión y la posición de la válvula durante el paso. Cuando el tema sea la unión del oxígeno, acercate al eritrocito y al grupo hemo. Un alumno debe poder pausar en cada nombre y señalar de qué se habla.

## Preparar y rodar en la aplicación

1. Usá actualizaciones de las mismas piezas, cortes y cámaras con las que estudia el usuario. Una ruta de clase se puede conducir a mano. La película recorre estados de esa misma ruta. Si una vista solo existe en el editor de video, queda pendiente integrarla.
2. Escribí por frase el instante, el destino interno, la pieza y sus vecinas, la acción que se ve, la señal que se lee, el dato que se cita y qué cambia al terminar. Verificá que la cámara llega al detalle antes de la explicación y que sigue ahí mientras se lo nombra. Evitá tiempos elegidos a ojo cuando existe la grabación.
3. Conservá los acercamientos que explican procedencia y escala. Quitá arranques, fundidos de menú, esperas, clics, cargas y transiciones entre paneles. Usá un corte directo entre estados cuando no se pierde la orientación. Mantené un ancla, un contorno o una referencia lateral en el paso entre escalas. Evitá alejar hasta el cuerpo completo para cada frase.
4. Al pasar a una adquisición, superponé el plano o el haz en el modelo, hacé corresponder dos referencias, orientá la imagen y leela. Dedicá el cuadro principal al fenómeno explicado. Una miniatura de la nefrona junto a un plano lejano del riñón no permite aprender a reconocerla.
5. Mostrá primero lo habitual. Al intervenir, repetí el mismo encuadre, orientación, escala temporal y leyenda. Solo así podrá verse qué cambió. Para una curva, marcá el punto o tramo nombrado y explicá los ejes antes del resultado.
6. Conservá controles durante la exploración. En la película reservá solo rótulos, unidades, datos, orientación y subtítulos necesarios. Revisá la legibilidad sobre fondos alternos. Ninguna línea debe apuntar a un volumen vacío, tapar la cifra que explica o atravesar una palabra.
7. Trabajá en Unreal y con recursos autorizados locales. **Flow quedó descartado por el autor. No generar tomas, iniciar sesión ni consumir créditos en ese servicio.** Los pedidos antiguos de usarlo quedan sustituidos por este criterio. No traslades el gasto a otros generadores.

## Voz, profundidad y montaje

- Usá español hablado, claro y natural. Apuntá a la calidez, cadencia y dicción que el usuario valoró en el documental de construcción. Probá una voz local de profesor, con pausas y énfasis. La preferencia se evalúa escuchando una frase técnica y otra conversacional. Registrá voz, ritmo y pronunciaciones para repetirlas. No deduzcas una preferencia universal de género por una toma rechazada.
- Explicá cada término primero con un ejemplo visible, luego con su nombre y significado físico. Prepará una lectura natural de siglas, fórmulas, unidades, datos decimales e intervalos. Conservá la grafía exacta y los símbolos correctos en los subtítulos. Evitá leer rótulos uno tras otro sin enseñar su relación.
- La duración la determina lo que hay que demostrar. No impongas una meta de 29 ni de 100 minutos. Dejá observar, predecir, probar y volver. Eliminá repeticiones y viajes de cámara que no aportan conocimiento. Dividí en capítulos que se puedan localizar y reanudar.
- Conservá la pista de voz sin recortes y comprobá inteligibilidad, silencios y niveles. Cuando se enseña auscultación, dejá espacio para escuchar la señal sola y vinculala con el punto del modelo y la fase. Separá una muestra clínica de una recreación.
- Revisá **los primeros siete minutos**, los cambios de escala, los números delicados y muestras del resto y del cierre. Compará lo que ve el alumno mientras suena cada frase. Si al pausar no puede responder dónde está y qué cambió, corregí la cámara o el modelo antes de seguir renderizando. Escuchá también la salida final codificada.

## Hojas de contactos para revisar el montaje

- Conservá dos lecturas de la misma grabación. En la vista de conjunto usá seis imágenes por fila y ordená las filas por recorrido. Elegí instantes que permitan comparar la ubicación, el acercamiento, la acción y el regreso. Anotá el tiempo absoluto de cada captura. La persona debe poder reconocer qué partes del relato se repiten incluso antes de escuchar el audio.
- Para revisar de cerca, disponé cuatro columnas con un fotograma real por frase, en orden de lectura, como en la secuencia aprobada del pulmón al corazón. Escribí debajo el tiempo de la película y el número de frase. Permití consultar el texto exacto y el comando de la escena sin tapar el rótulo anatómico.
- Elegí primero el centro de la frase. Si el hecho dura poco, mirá también su inicio, el momento decisivo y el final. Una miniatura puede ocultar una válvula inmóvil, un corte de audio o un salto de orientación. Volvé al metraje y comprobalo en movimiento. Usá la duración real y conservá el código de tiempo al publicar un extracto.
- Ejemplo de continuidad que funcionó en la revisión del autor. Empezá desde la espalda, orientá los dos pulmones, seguí el bronquio, entrá en la región alveolar, cruzá la barrera, llegá a la hemoglobina y volvé a la rama venosa que lleva la sangre a la aurícula. Verificá que al salir todavía se pueda identificar el camino recorrido.

## Control de versiones y entrega

- Identificá qué atajo usa la persona y qué ejecutable abre. Mantené separado el original Body Design. Guardá una versión recuperable con fuente, mallas, materiales, configuración, datos, voz, licencias y pruebas antes de intervenciones importantes. Para binarios grandes usá el almacenamiento de versiones disponible, por ejemplo Git LFS. Comprobá la recuperación sin sobrescribir el trabajo vigente.
- Para «antes se distinguía mejor», compará lado a lado con la misma cámara, escala, exposición, capas y pose. Separá un cambio de topología de un cambio en iluminación, material, opacidad u oclusión. Mostrá las capturas, el resultado y las limitaciones. Conservá una forma de regresar.
- Vinculá compilación, índice, contrato, fotograma y voz a la misma edición. Verificá capítulos, duración, subtítulos, sincronía al saltar, reproducción continua y regreso. Antes de llamar lista a la entrega, abrí la versión distribuida desde su acceso real.
- Guardá los videos en la carpeta del usuario `Videos/chat gpt/Medicina`. Conservá las entregas previas con nombres distinguibles. Dejá allí película, capítulos, subtítulos y materiales pertinentes. Guardá las decisiones y fuentes reproducibles en la solución. Informá qué se comprobó en pantalla y qué sigue siendo una hipótesis o un objetivo.

<a id="ficha"></a>

# Ficha para una clase conectada

Elegí un problema concreto. Una ficha útil permite repetir la observación y distinguir la medida de su interpretación.

| Campo | Contenido |
|---|---|
| Pregunta | Una sola pregunta contestable y otra que quede abierta |
| Territorio | Sistema, órgano, lado, pieza del atlas, segmento o región |
| Acercamiento | Referencia visible, escala inicial, puntos de paso, escala final y regreso |
| Conexiones | Origen, vía, destino, magnitud, unidad, signo, frecuencia y límites |
| Función | Tipo celular, estructura decisiva, sustancia, dirección y transformación |
| Origen de datos | Repositorio, referencia, DOI o número de acceso, versión, sujeto sin identificar o especie y licencia |
| Instrumento | Señal física o química, plano, calibración, referencia y posible artefacto |
| Lectura | Qué señalar, cómo medir, qué operación repetir y qué inferencia se sostiene |
| Historia | Fecha, pregunta, observación, comparación, inferencia y revisión actual |
| Alteración | Lugar del cambio, causa propuesta, mecanismo, consecuencia local y efecto en otro sistema |
| Intervención | Sitio, efecto buscado, desenlace medido, comparación y limitaciones |
| Recurso | Nombre local, transformación, permisos, atribución y huella |
| Pruebas | Valores esperados, escena inicial, ampliación, regreso, pausa, voz, consulta y caso que debe quedar sin respuesta |

## Ejemplo de lectura

En el lóbulo inferior derecho de la serie s0667, distinguí el gris de la TC y el área pintada por la máscara. Señalá el plano axial 322 en el modelo. Contá los 4.136 píxeles marcados y consultá el tamaño de cada lado, 1,5 mm. Al multiplicar 4.136 por 2,25 mm², el área resulta 9.306 mm², es decir, 93,06 cm². Hacé avanzar el plano. El área cambia con el corte. Para estimar el volumen se suman las áreas ponderadas por el espaciado. La cantidad de aire que entra en una respiración se obtiene con otro tipo de observación.

Datos de [TotalSegmentator, versión 2.0.1](https://zenodo.org/records/10047292), [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Para reproducir la selección consultá `Documentacion/Evidencia/Mediciones_TC.csv`, `Mallas_TC.csv` y el capítulo `taller_mesa`.

## Guion de tres pasadas

- **Situar**. Identificar en qué parte del órgano estamos y qué entra y sale.
- **Medir**. Pedir una predicción, introducir la señal y leer el resultado con unidades. Dejar tiempo para que el alumno pruebe.
- **Relacionar**. Volver al modelo, modificar una condición y explicar qué resultado se esperaría encontrar. Separar lo observado de lo calculado y de lo que aún no se ha medido.


## Registro de correcciones del autor

Guardá la lección aprendida con una prueba observable. Incorporala al apartado temático correspondiente. Un ejemplo de consulta o una referencia visual puede servir para orientar el trabajo sin ser una especificación científica.

| Observación al estudiar | Corrección que se puede comprobar |
|---|---|
| Al acercarme pierdo la ubicación | Durante el movimiento sigo el mismo punto desde el vaso y sus vecinos hasta el grupo de células. Vuelvo al punto anterior sin reiniciar. |
| La imagen plana me resulta incomprensible | Desde el modelo puedo anticipar qué aparece a cada lado del plano y comprobar dos puntos en la imagen. |
| Me explican el filtro mientras aún veo dos riñones | La frase sobre la filtración coincide con la barrera glomerular ampliada. Puedo ver ambas rutas y rastrearlas hacia atrás. |
| No distingo los músculos como antes | Dos capturas reproducibles permiten saber si cambió la malla, la luz, la textura o la capa que la cubre. |
| Un apartado repite lo que ya existe | La consulta por significado abre el procedimiento anterior, muestra la evidencia y delimita la diferencia real. |
| Puedo ver el fármaco, pero no sé qué se comprobó | Desde la diana llego al ensayo, al desenlace y a los daños medidos. Puedo distinguir mecanismo, dato y extrapolación. |

Para un cambio nuevo, anotá fecha, versión, observación sin datos personales, criterio vigente, ruta de prueba, resultado, fotograma o medida y lo que queda pendiente. Si contradice una instrucción antigua, dejá clara la decisión actual donde se ejecuta el trabajo.

<a id="modulos"></a>

# Dónde intervenir

Las rutas de la segunda columna parten de `Source/BodyDesign`. Los datos clínicos y de imagen se leen de `Content/Datos/Astra`. El mapa de inicio del juego es `/Game/Visor/Nivel`.

| Necesidad | Entrada en C++ | Qué comprobar |
|---|---|---|
| Cuerpo y aislamiento | AstraInterfaz.cpp, AstraInventario.cpp, AstraAnclas.cpp | Selección, doble clic, rótulos, conexiones y vuelta |
| Navegación de una clase | AstraPantalla.cpp, AstraControles.cpp, AstraAtlas.cpp, AstraRutas.cpp | Posición, pausa, avance, cierre, comandos y recuperación del foco |
| Acercamientos | AstraViaPulmon.cpp, AstraViaCardio.cpp, AstraViaMusculo.cpp, AstraViaRenal.cpp | Continuidad espacial y punto de llegada |
| Imagen y reconstrucción | AstraVolumen.cpp, AstraFormas.cpp, AstraArbol.cpp, AstraMicroTC.cpp, AstraEcografia.cpp, AstraCineRM.cpp, AstraResonancia.cpp | Datos de origen, máscara, orientación, escala, umbral, incertidumbre |
| Mesa y cámara | AstraMarcador.cpp, AstraRealidad.cpp, AstraCamaraLocal.cpp, AstraMesaVisual.cpp | Tarjeta virtual, activación, pérdida y recuperación del patrón, apagado |
| Fisiología | AstraModelo.h, Circulacion.cpp, Sangre.h, AstraConexiones.cpp | Unidades, balances, realimentación retrasada y sensibilidad a cada entrada |
| Energía, transporte y fuerza | AstraKrebs.cpp, AstraRotacion.cpp, AstraMotorMiosina.cpp, AstraNutrientes.cpp, AstraHemoglobina.cpp | Estados resueltos y pasos explicativos |
| Proteína y medicamento | AstraCompararMioglobina.cpp, AstraGastrico.cpp, AstraFibrina.cpp, AstraSitio.cpp | Estructura, especie, residuo, mapa, forma de unión y límite |
| Patología y estudio | AstraClinica.cpp, AstraEstudioClinico.cpp, AstraAula.cpp, AstraTaller.cpp | Pregunta, diseño, población, comparación, resultado, cautela y retorno |
| Recuperación local | AstraConsulta.cpp, AstraBuscaTalleres.cpp, AstraIndiceTalleres.h | Acierto, respaldo de la cita, recuperación de contexto y abstención |
| Cámara documental y pruebas | AstraCine.cpp, AstraCaptura.cpp, AstraVerificacion.cpp | Cuadros, mezcla y tiempo de cada frase, resolución, foco y registro |

## Cambiar una lección sin perder los enlaces

1. Identificá el capítulo en `Guiones/atlas` y su clave en `Content/Datos/Astra/atlas.json`. Los títulos pueden cambiar. Conservá las claves referenciadas o migrá todos los enlaces.
2. Una función normal se relaciona con una alteración y un método en `Guiones/puentes_atlas.py` y `Guiones/vinculos.txt`. Vinculá el caso con sus datos de `farmacologia.json` y `estudios_clinicos.json`. El contenido de una clase de intervención usa el prefijo `fx_`.
3. Las prácticas incluyen indicaciones, eventos e instantes. Mantené en sincronía `taller_*.json` y su PCM en los datos de la app con `Documentacion/Cine/talleres.json`. El taller de estructura, cuando existe, empieza desde el caso. El de lectura de la evidencia sigue a la intervención.
4. Regenerá solo lo que cambió. `Guiones/armar_atlas.py` coteja el texto y los tiempos de `Saved/VozAtlas`. Después verificá `aula_atlas.py`, `contratos_atlas.py` y `recorridos_atlas.py`. Los identificadores de los recorridos de la película viven en `Guiones/orden_cine.py` y `Documentacion/Cine/orden_cine.py`. Conservá ambas versiones iguales. Adaptá los recuentos de control solo al introducir una ampliación deliberada.
5. Si tocaste el contenido semántico, revisá la reconstrucción de índices. El índice de lecciones es `indice.json`. El de prácticas se guarda en `indice_talleres.bin`. Revisá los paquetes de prueba y las limitaciones descritas en `Documentacion/Estudios`.
6. Comprobá cada cambio en el editor y en el juego empaquetado. Asegurá el acceso desde la vista general, el buscador, el órgano y su curso. Citá el dato que permite repetir la medición.

## Pruebas de referencia

- En el visor, buscar `infarto ya` y después `curso coagulacion`.
- Abrir `curso bronquitis`, recuperar el marco del órgano y seguir la clase sobre el calibre del bronquio hasta la guía de estructura, la intervención y el estudio.
- Pedir `guia molecular 9BWT` y cambiar el nivel del contorno. El registro incluye 17 centros de átomos distintos de hidrógeno. Los recuentos esperados son 7, 3 y 1 en los tres niveles.
- Cambiar únicamente el radio en la simulación. Seguir la respuesta durante varios ciclos y volver al valor basal. La evolución depende del tiempo del modelo.
- Volver al sistema después de cada ampliación y comprobar que la historia de navegación se mantiene.


## Ejemplo verificable en el atlas de base

- Abrí `curso oxigeno` («Del aire al músculo»). Contrastá el orden de `Content/Datos/Astra/rutas.json` con `Documentacion/Evidencia/Rutas de aprendizaje.csv` y `Practicas.csv`. La edición de base incluye 27 clases y tres prácticas en este recorrido. Los tiempos de `Documentacion/Estudios/De la respiracion al musculo.md` pertenecen a ese montaje. Localizá cada estado interactivo por su clave.
- En `c_resonancia`, paso 15, se ilustra el flujo auricular estudiado por Gaeta y colaboradores. Con Continuo activo, comprobá el paso al taller `taller_cardio`. También se accede desde `medir corazon`, `cine rm` o B → Talleres → «fracción de eyección». Esa cine-RM ventricular procede de otro estudio, de Schilling y colaboradores. Consultá `Content/Datos/Astra/cineRM/LICENCIA.txt`. Indicá el cambio de adquisición.
- Ocultá los contornos, ubicá la cavidad y la pared, recorré la pila y medí las dos fases elegidas. En el ejercicio de referencia, 134,3 − 53,5 = 80,8 mL y 80,8 / 134,3 ≈ 60,2 %. Para conocer el flujo aórtico o el aporte de oxígeno se requieren otros datos.
- En `m_balance`, paso 22, repetí el ejemplo regional independiente. Con 300 mL de sangre por minuto y contenidos de 20 y 15 mL de O₂/dL, llegan 60 mL de O₂/min y se extraen 15 mL de O₂/min. En `m_paso`, paso 24, o `mapa muscular`, seguí el capilar del sóleo. Identificá qué atraviesa la pared y qué queda dentro. Si el destino es el miocardio, elegí `c_coronarias`.
- Probá pausar, explorar y regresar. Inspeccioná el tratamiento de la cámara en `AstraAtlas.cpp`, `AstraControles.cpp` y `AstraRutas.cpp`. Una prueba aislada de acceso al taller en `AstraVerificacion.cpp` no demuestra continuidad espacial en toda la ruta.

## Localizar la ampliación de cardiología

Este mapa también sirve al comparar ediciones. Buscá primero los archivos presentes y sus referencias en el código. Una rama anterior puede carecer de estos módulos. Los nombres de la segunda columna llevan el prefijo `Astra` en `Source/BodyDesign`. Consultá las cabeceras y su implementación cuando existan.

| Trabajo | Módulos | Evidencia que buscar |
|---|---|---|
| Índice del libro y guía | LibroFocal, MandoLibro, PantallaLibro, Relato, Paseos | Ir a una frase, pausa, exploración y reanudación sin perder posición |
| Anatomía cardíaca | EstudioCorazon, MandoCorazon, PanelCorazon, CuadernoCardio, CorazonCorte | Vecinos, referencia de orientación, ostios, válvulas, tabique y corte |
| Ciclo y oxígeno | Latido, LecturaLatido, ContenidoO2 | Presiones, válvulas, dirección, volumen y distinción entre saturación y transporte |
| Músculo cardíaco | Miocardio, Microscopio, CanalCardiaco, SarcomeroCorazon, Relajacion, LecturaCaV | Fuente, tipo de preparación, escala, proteínas resueltas y estados ilustrativos |
| Registro y clínica | ECG, LectorClinico | Señal, calibración, procedencia, denominador y comparación de resultados |
| Espalda | Dorso, Interfaz | Misma cámara y capas antes y después del cambio |
| Recuperación | ConsultaCardio y carpeta de proyecto `Coordinacion` | Texto, índice y grafo de la misma edición, frase verificable y apertura interna |

Buscá bajo `Content/Datos/Astra/origenes` los datos que la edición carga. Contrastá `libro_corazon.json` con su audio `libro_corazon.pcm`. Consultá `cardiologia.json` y, cuando existan, las familias `corazon_corte`, `globulo_3d` y `relajacion`. No confundas los tiempos de ensayo con una narración terminada. Tras cambiar una sola frase, probá que la cita, la reproducción y la recuperación semántica apuntan al mismo fragmento.

En las versiones con el libro cardíaco, probá `clase corazon`, `corazon gasto`, `corazon diada`, `corazon canal`, `corazon inhibicion_xa` y la consulta con F4. Si una orden falta, confirmá la edición y el intérprete de comandos antes de anunciarla como disponible. Conservá un registro de qué se verificó en el binario distribuido.

## Preguntas para seguir trabajando sin el chat

- **¿Esta visualización ya existe?** Buscá por significado con `Coordinacion/CardioGrafo/consultar.py --preflight`. En `Documentacion/Corazon/LEEME.md` está el ejemplo completo. Anotá pregunta, identificador, procedencia, texto coincidente, fuente, límite y comando. Abrí la propuesta en la app. Aunque la similitud sea alta, comprobá si realmente muestra la acción y la escala pedidas. Extendé la pieza existente cuando corresponda.
- **¿Dónde está la escena que explica esta frase?** Consultá `Documentacion/Corazon/Guia.pdf`, `Mapa.csv` e `indice_corazon.json` en esa carpeta. El identificador estable vincula la cámara con la narración. Si cambia la duración, actualizá el reloj y las referencias de navegación. Probá, por ejemplo, el trayecto del hilio a la aurícula con `corazon hilio` y `corazon ostio`.
- **¿El corte conserva el lado?** En un órgano bilateral, seleccioná primero una pieza y después la contraria. Comprobá en ambas el rótulo de tomografía, la pieza realmente cargada, el plano, el marcador y el regreso al instante de la clase. En el riñón, `AstraPerspectiva::EnlaceTC` resuelve la correspondencia y `AstraPruebaTC.cpp` comprueba ambos lados. Explicá si la TC es de otra persona.
- **¿Se perdió el detalle?** Si el acercamiento queda vacío, comprobá geometría, material y señal de referencia por separado en la aplicación empaquetada. Para ENaC, seguí la célula epitelial, el canal y el plano experimental con `alveolar 9`, `alveolar 24` y el comparador. Un número o un rótulo correcto sobre una pantalla vacía cuenta como fallo.
- **¿Las fuentes abren el punto preciso?** Verificá la frase y la pregunta activas antes de abrir F2. Al cerrar, conservá corte, cámara y selección. Contrastá la edición que leen F2 y F4 con `Documentacion/Corazon/verificar_red.py`. Un índice anterior puede contener el mismo órgano y perder las fichas de la visita microscópica. Comprobá también el viaje inverso desde la ficha.
