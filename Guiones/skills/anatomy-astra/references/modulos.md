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
