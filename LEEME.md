# Anatomy Astra · Proyecto de Unreal Engine 5.9 para Windows

Esta copia local de **Anatomy Astra** contiene el proyecto editable, los modelos, la narración, los metadatos, los 58 talleres y las pruebas de referencia. La aplicación funciona dentro del visor de Unreal. Para abrir el producto compilado sin herramientas de desarrollo, usá el paquete de Windows que acompaña esta edición.

## Para asistentes y colaboradores

Los criterios de diseño del autor están en [SKILL.md](SKILL.md), junto al proyecto de Unreal. Abrí ese archivo y las referencias de la parte que vayas a cambiar. Podés leerlos directamente como texto. Para continuar sin el historial del chat, consultá [AGENTS.md](AGENTS.md).

Si vas a pasarle un único archivo a otro modelo, usá [GUIA_COMPLETA.md](GUIA_COMPLETA.md). Incluye las ocho referencias. Para buscar una decisión por su significado consultá las [instrucciones de búsqueda](Guiones/criterios/LEEME.md).

## Estudiar el corazón

Abrí la [guía ilustrada de 135 páginas](Documentacion/Corazon/Guia.pdf) para elegir una pregunta, leer los rótulos y volver a la misma vista en Unreal.

Escribí `corazon` en el buscador del atlas para explorar o `clase corazon` para iniciar la narración. La [guía con los comandos](Documentacion/Corazon/LEEME.md) permite empezar por una duda. Para seguir las 112 preguntas con sus fuentes, abrí el [índice de la clase](Documentacion/Corazon/lectura_corazon.md). El panel de la primera lección permite pasar del pulmón al alvéolo, la barrera y la hemoglobina.

El [manual de grabación del corazón](Documentacion/Corazon/LEEME.md) utiliza el mismo reloj que la voz del programa. La búsqueda funciona localmente con el modelo multilingüe, el índice vectorial y las relaciones que se encuentran en `Coordinacion`. El índice editorial y el contenido médico se consultan por separado.

### De la coronaria a un corte del vaso

Abrí el [recorrido ilustrado por la arteria, el corte y la OCT](Documentacion/Corazon/Coronaria.pdf) para practicar la lectura de una imagen publicada. Incluye una pregunta, la respuesta gráfica y la comparación con un segundo caso.

Desde la vista general escribí `infarto ya`. El aro sigue la posición del marcador sobre la arteria. El marcador está ampliado para enseñar el proceso. El tiempo de la demostración y el tamaño del marcador son ilustrativos. El escenario representa una de las posibles causas de infarto.

Pulsá **Pausa** para detener el avance del coágulo. Podés arrastrar la barra para comparar la fase inicial con la final. El corazón conserva su latido. **Seguir** reanuda el avance y **Repetir** vuelve al principio sin alejar la cámara.

Usá **Ver corte del vaso** o escribí `corte` en esa misma barra. El reloj de la demostración se detiene. Si el paso está abierto, aparece el corte explicativo de la arteria. Si ya empezó a formarse el coágulo, se abre la vista del trombo. El corte explica la etapa. Tiene escala propia y su geometría es esquemática. En el panel del corte, mové **Estado local**. El botón de OCT cambia con la etapa y mantiene el valor elegido al abrir el instrumento. Para una obstrucción avanzada ofrece **OCT · Caso real**. La referencia publicada sirve para estudiar la rotura de una placa en otro ejemplo. También podés buscar `corazon oct_real` dentro de la clase. Cerrá el atlas para recuperar el mismo instante y el estado de pausa que elegiste y después usá **Volver** para recuperar el cuerpo.

En **Caso real** elegí **1 Sonda**, **2 Borde** y **3 Cavidad** para ampliar cada detalle. Pulsá otra vez el detalle activo para volver al campo completo. La flecha blanca y el asterisco pertenecen a la figura original de [Sheng y colaboradores, figura 1C](https://doi.org/10.1186/s12933-019-0944-8), [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Los aros de colores son ayudas de lectura que dibuja Astra sobre el recorte. El ejemplo de OCT pertenece a otra arteria y su orientación es independiente de la vista virtual. Los tres hitos viven en el panel C del JPEG original. No se proyectan como coordenadas clínicas sobre la malla.

En el buscador de la clase, `infarto ya` lleva directamente al trombo. Los atajos `corazon arteria`, `corazon placa`, `corazon rotura` y `corazon trombo` permiten comparar las fases por separado.

El [contrato de la coronaria](Documentacion/Corazon/Coronaria.json) relaciona los controles, las etapas, las vistas, los tiempos, el origen de la figura y los puntos de la guía. Desde la raíz del proyecto, comprobá las referencias con Python. Después de compilar, ejecutá también la prueba del visor.

```powershell
python -B Documentacion/Corazon/comprobar_coronaria.py
.\Documentacion\Cine\nativa.ps1 -Vaso -Build editor -X 1600 -Y 900
```

En un paquete de Windows sustituí `editor` por el nombre de la carpeta de salida del paquete. La prueba genera doce capturas y un informe en `Saved/ComprobacionVaso`. Comprueba con el mismo motor la proyección del centro del marcador, la barra, las dos fases del corte, la ida al registro óptico, la pausa y el regreso. La carpeta de datos guardados de un paquete puede ubicarse en `%LOCALAPPDATA%/AnatomyAstra`. El recorrido de cine se mantiene libre de botones y clics.

## Antes de editar

Descomprimí la carpeta entera en una ruta corta con permiso de escritura y sin apóstrofos. Conservá una copia limpia. Desde PowerShell, situado junto a `AnatomyAstra.uproject`, verificá la distribución con Python 3.11 o posterior. El control de datos necesita espacio temporal para los archivos de voz.

```powershell
python -X utf8 -B Verificar.py --datos
```

Se comparan todas las huellas SHA-256. Las cinco herramientas de autoría vuelven a generar nueve archivos en una carpeta temporal y los comparan con los entregados. Después de editar, las diferencias de huella son esperables. El control de sincronía puede repetirse de manera independiente.

## Compilar y arrancar

Usá Unreal Engine 5.9 con sus complementos OpenCV y Procedural Mesh Component, Visual Studio 2022 con C++ para juegos y el SDK de Windows. El proyecto emplea DirectX 12 y Shader Model 6. Se probó en Win64. La carpeta de instalación de Unreal es la que contiene `Engine`. Cambiá el primer valor si está en otro lugar.

```powershell
$env:ASTRA_UE = Join-Path $HOME 'Epic Games/UE_5.9'
.\Construir.ps1 Entorno
.\Construir.ps1 Editor
.\Construir.ps1 Prueba
.\Construir.ps1 Panel -X 1920 -Y 1080
```

Para editar, abrí `AnatomyAstra.uproject` y cargá `/Game/Visor/Nivel`. El mapa que se abre al iniciar el editor es `Vacio`. La aplicación utiliza `Nivel`. Para probar directamente el mapa del juego en una ventana, usá este comando.

```powershell
$proyecto = (Resolve-Path .\AnatomyAstra.uproject).Path
& "$env:ASTRA_UE/Engine/Binaries/Win64/UnrealEditor.exe" $proyecto -game -ddc=BodyGraph -NoLiveCoding
```

Cerrá esa sesión antes de compilar otra revisión. Para crear la versión independiente, usá una carpeta de salida nueva. `Paquete` compila Editor y Shipping, cocina los recursos y archiva el juego.

```powershell
.\Construir.ps1 Paquete -Carpeta SalidaA
.\Construir.ps1 PruebaWindows -Carpeta SalidaA
.\Construir.ps1 PanelWindows -Carpeta SalidaA -X 1920 -Y 1080
& .\SalidaA\Windows\AnatomyAstra.exe
```

Las pruebas de contenido y de interacción se ejecutan sin ventana y generan `PruebaNativa.txt` y capturas. El script indica la ruta y exige una ejecución reciente con cero fallos. El panel automatizado usa la tarjeta virtual. No se inicia la cámara del usuario. La opción de cámara necesita una decisión explícita en la ventana del juego.

## Exportar una clase o el documental general del atlas

El editor compilado, Python 3.11 o posterior, FFmpeg con libx264 y AAC, y FFprobe accesibles desde la consola permiten volver a filmar. Los capítulos llevan la voz en español preparada. Para el montaje completo se recomienda prever varias decenas de GB libres y varias horas de procesado. Los controles previos y la generación de una lista de planos son rápidos.

```powershell
$curso = 'Documentacion/Cine/cine.py'
python -X utf8 -B $curso verificar
python -X utf8 -B $curso listar
python -X utf8 -B $curso planear p_malpighi p_rana
python -X utf8 -B $curso completo p_malpighi p_rana --nombre 'Las dos observaciones'
```

Para trabajar por etapas podés filmar primero y unir después. Los argumentos deben conservar el orden. Este ejemplo sigue un caso desde el bronquio hasta la lectura de la evidencia.

```powershell
$caso = @('p_bronquio','taller_molecula_p_bronquio','fx_p_bronquio','taller_estudio_p_bronquio')
python -X utf8 -B $curso filmar @caso
python -X utf8 -B $curso unir @caso --nombre 'El bronquio y el estudio'
```

Para el recorrido general del atlas ejecutá `python -X utf8 -B Documentacion/Cine/cine.py completo`. La salida aparece en `Documentacion/outputs`. El montaje conserva los fotogramas de Unreal e incorpora voz, marcadores, un índice, una tabla CSV y subtítulos SRT independientes. El documental general reúne 289 secciones, a 24 fotogramas por segundo. En el visor, `curso documental` recorre 203 clases y 58 guías. Las 28 transiciones y créditos pertenecen a esa edición previa. Las 112 vistas narradas del libro del corazón tienen su propio montaje continuo.

Repetí el comando si se corta una filmación. Se reutilizan las tomas cuya duración, resolución y conteo coinciden. La carpeta de la revisión depende de los archivos de autoría y los datos. Si cambiás de motor, configuración de ejecución o compilación sin editar esos archivos, elegí otra etiqueta con `--revision segunda` y otro nombre de salida. Los vídeos de trabajo y las listas de planos contienen rutas locales, por eso se generan en tu equipo.

## Ampliar el proyecto

- [Guía para autores](Documentacion/Autores.md) y [skill del proyecto](Guiones/skills/anatomy-astra/SKILL.md).
- [Guía del visor](Documentacion/Guia%20de%20Anatomy%20Astra.pdf), [casos](Documentacion/Patologia%20y%20farmacologia.pdf), [estructuras moleculares](Documentacion/Moleculas%20y%20medicamentos.pdf) y [tarjeta de la mesa](Documentacion/Tarjeta%20de%20realidad%20aumentada.pdf).
- [Créditos y licencias](Documentacion/Creditos%20y%20licencias.txt), [técnicas de reconstrucción](Documentacion/De%20la%20imagen%20al%20organo.md) y [tabla de fuentes](Documentacion/Evidencia/Bibliografia%20por%20capitulo.csv).

El módulo se sigue llamando `BodyDesign` para conservar las referencias de los recursos y las clases de Unreal. El proyecto, los destinos de compilación y el ejecutable se llaman `AnatomyAstra`. En el archivo de distribución se excluyeron cachés, binarios de Unreal, rutas del equipo de producción, ajustes de transferencia a dispositivos Android y el ejecutor heredado de guiones al iniciar el editor. La voz del curso y el codificador de búsqueda están incluidos. Para grabar nueva narración se necesita la fuente de voz correspondiente. Revisá las condiciones de cada activo antes de redistribuirlo. El carácter docente del modelo, sus medidas y sus ejemplos clínicos limita su uso.
