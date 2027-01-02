# Probar el bypass en otro chat

La aplicación de referencia es **Anatomy Astra · astra-corazon-07**. El método y los ejemplos se guardaron por separado en **astra-skill-operaciones-08**. Conservá la versión del ejecutable para repetir las pruebas. El paquete portátil incluye datos y referencias parciales de código. Para producir imágenes nuevas de toda la operación hace falta la solución Unreal.

[Abrir la skill](../../Guiones/skills/anatomy-astra-operaciones/SKILL.md) · [Comparar los dos puntos de vista](../../Guiones/skills/anatomy-astra-operaciones/references/atlas-visual.md) · [Ver los 22 planos](../../Guiones/skills/anatomy-astra-operaciones/references/planos-y-tiempos.md) · [Reproducir la geometría](../../Guiones/skills/anatomy-astra-operaciones/references/reconstruir-en-unreal.md)

## Cómo compartir

En la aplicación Skills entrá en **Medicina → Operaciones → Anatomy Astra · Bypass coronario**. Copiá el ZIP de la skill completa para conservar las rutas. La otra copia para compartir está en [Operaciones y contexto](<../../../../Videos/chat gpt/Medicina/Colección/Realidad aumentada/Guías de producción/Anatomy Astra · Operaciones y contexto.zip>). En otro chat, adjuntá el ZIP con una pregunta y sin el historial de esta conversación. La carpeta del proyecto y las conversaciones no forman parte de la entrega.

> Usá la skill adjunta para mostrarme de dónde viene el vaso del recuadro y qué extremo cambia de lugar. Decime cómo verificarlo en Del tórax al corazón y en la clase corta, y qué no se puede inferir de la imagen.

## Qué se comparó

En el caso 07 la subclavia 1291 y la torácica interna 893 pertenecen al lado izquierdo del paciente. El plano anterior de la vista 22 coloca el nacimiento de 893 a la derecha del eje anatómico aunque esté casi en el centro del recuadro. El plano 2 mira hacia la cara interna de la pared. La prueba utiliza la posición proyectada de la raíz y el eje del paciente en la misma cámara. El catálogo, la geometría y el control contralateral determinan el lado.

Se compararon 12.159 posiciones y radios del trayecto sin redondear en Python y C++17, a partir de las funciones de `AstraInjerto.inl` y un adaptador de vectores y contenedores. La desviación máxima del centro fue inferior a 10⁻⁹ cm en ese conjunto. Se verificaron los 75 puntos del eje en reposo contra la superficie 1081. El resultado describe el cálculo, sin validar caudal, estanqueidad ni efecto clínico.

Otros tres agentes probaron independientemente la recuperación del plano desde un recorte, la exportación del trayecto y la lección del sangrado del borde del esternón. El [informe de transferencia](../../Guiones/skills/anatomy-astra-operaciones/references/contrato-y-pruebas.md) recoge sus resultados, los problemas y las correcciones. Los [controles numéricos](Astra44_control.json) identifican el paquete y sus pruebas. En caso de duda, compará los archivos actuales con las huellas.

## Repetir el control en la solución

Desde la carpeta que contiene `AnatomyAstra.uproject` ejecutá

~~~powershell
$metodo = 'Guiones/skills/anatomy-astra-operaciones'
python -I -B -X utf8 "$metodo/scripts/ensayo.py"
python -I -B -X utf8 "$metodo/scripts/anatomia.py" --proyecto . --verificar
python -I -B -X utf8 "$metodo/scripts/consultar.py" --verificar
python -I -B -X utf8 "$metodo/scripts/consultar.py" --tiempo 21:44 --edicion completa
python -I -B -X utf8 "$metodo/scripts/recorrido.py" --verificar --videos "$HOME/Videos/chat gpt/Medicina/Corazón/Bypass coronario"
& ".\Coordinacion\motor\python.exe" -I -B -X utf8 ".\Guiones\criterios\consultar.py" --verificar
python -I -B -X utf8 "Documentacion/Operacion/Astra32_verificar.py" --completo --acceso --json
~~~

El ZIP incorpora una copia compacta del grafo y 4.011 vectores de pasajes y criterios, además de las preguntas de aula previamente preparadas. La base viva de criterios del autor es [autor.sqlite3](../../Guiones/criterios/autor.sqlite3). La red académica se mantiene en la carpeta `Coordinacion/CardioGrafo` del proyecto y la instalación. Los pesos para vectorizar consultas nuevas permanecen en la instalación local. Es posible recorrer los enlaces y buscar por escena, criterio, minuto o semejanza entre pasajes existentes sin descargarlos.

Al continuar, actualizá la fuente dentro de la solución, reconstruí el registro de cambios y comprobá todas las ediciones que se van a compartir. No uses una coincidencia de texto como prueba de que un recurso esté instalado ni un video como única fuente de lateralidad.
