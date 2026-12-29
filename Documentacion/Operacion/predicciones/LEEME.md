# F8 · Predecir un cambio y comprobarlo

**Nueve prácticas independientes de la narración.** Las siete primeras usan el laboratorio circulatorio y las dos últimas comparan hipótesis respiratorias. La persona elige una respuesta antes de ver la explicación. Cada práctica recupera sus propios mandos de partida. Un vínculo desde una frase de la guía indica una relación temática y puede llevar a condiciones iniciales distintas.

Para empezar en la aplicación, escribí `bypass practica 1`. Reemplazá el número por cualquiera del 1 al 9. También podés entrar con F8 desde el laboratorio libre o desde la lección de abdomen. Esta carpeta permite hacer las consultas docentes sin abrir la aplicación.

## Para una primera clase

1. Elegí una pregunta y pedí que se nombre la magnitud exacta y su unidad.
2. Identificá la única condición que cambia. Separá lo que calcula el modelo de lo que observa el instrumento.
3. Pedí una predicción y una razón antes de revelar el resultado.
4. Compará las dos cifras y seguí en el mapa las dependencias que realmente conectan las variables. En la pausa respiratoria compará las dos mesetas.
5. Usá R para recuperar la referencia. Preguntá qué dato faltaría para trasladar la observación a una persona concreta.

| Número global | Identificador | Entorno | Pregunta de la tarjeta |
|---|---|---|---|
| 1 | `red_1` | F5 | Si falta el registro de la sonda, ¿qué ocurre con el caudal calculado del puente? |
| 2 | `red_2` | F5 | Al reducirse el radio de un tramo del injerto, ¿qué cambia en el aporte total de la región? |
| 3 | `red_3` | F5 | Si la arteria propia ofrece otra vía más fácil, ¿qué pasa con la suma regional? |
| 4 | `red_4` | F6 | ¿Qué ocurre con el aporte de oxígeno si el ventrículo pierde fuerza? |
| 5 | `red_5` | F6 | Con el ventrículo ya debilitado, ¿cómo cambia el gasto al aumentar la resistencia sistémica? |
| 6 | `red_6` | F5 | ¿Cómo cambia la presión media pulmonar si sube la presión de la aurícula izquierda? |
| 7 | `red_7` | F5 | ¿Cómo cambia el gradiente renal estimado si sube la presión de salida? |
| 8 | `meseta_1` | F7 | Con mayor resistencia al paso del aire, ¿qué meseta se espera en la pausa? |
| 9 | `meseta_2` | F7 | Si cuesta más expandir el sistema respiratorio, ¿qué meseta se espera al mismo pico? |

En pantalla, el primer conjunto se numera del 1 al 7 y el segundo del 1 al 2. La práctica global 9 es la segunda de F7. La cifra del comando directo siempre es global. Los índices de frase, de caso local, de celda y de fila del buscador empiezan en cero.

## Consultas sin abrir Unreal

Abrí esta carpeta con Python 3.10 o posterior. Se usa la biblioteca estándar. La opción predeterminada enumera los nueve accesos. Solo `--generar` escribe el archivo de datos.

```powershell
python -B predicciones.py --listar
python -B predicciones.py --pregunta 1
python -B predicciones.py --responder 1 2
python -B predicciones.py --docente red_5
python -B predicciones.py --simular 9 --tecla 2
```

| Consulta | Contenido |
|---|---|
| `--listar` | Número, modo del ejercicio, etiqueta corta y comando de apertura. |
| `--pregunta N` | Enunciado, referencia y opciones tal como se plantean antes de responder. Se omiten la dirección correcta, el resultado y la justificación. |
| `--responder N TECLA` | Elección, coincidencia, valores inicial y final, unidad, motivo y límite. Esta consulta devuelve la comparación completa. |
| `--docente N` | Mandos, posiciones de las barras, resultados, fuentes, aristas, condiciones de reinicio y vínculos desde el buscador. |
| `--simular N` | Estado después de una secuencia de acciones. La devolución de la respuesta aparece en la fase `medido`. |
| `--resultado COMANDO` | Relación de un resultado ya recibido en F4 con una práctica. No ejecuta el buscador. |

Para una conversación con un estudiante, elegí `--pregunta`. Después de su elección podés ejecutar `--responder` o recorrer el cambio con `--simular`. [El documento completo](predicciones.json) y `--docente` incluyen las soluciones. La separación protege el orden pedagógico de las consultas, sin restringir el acceso al archivo local.

### Reproducir el recorrido de los mandos

Los argumentos `--tecla`, `--accion` y `--avanzar` se ejecutan en el orden escrito. Los decimales de entrada se escriben con punto. El historial registra si se aplicó cada acción. Las sesiones son independientes. La consulta describe el estado y no envía teclas a la aplicación.

```powershell
python -B predicciones.py --simular 1 --tecla 2 --avanzar 1.2
python -B predicciones.py --simular 1 --tecla 2 --avanzar 2.4 --accion op.probar.efecto
python -B predicciones.py --simular 4 --tecla 1 --avanzar 2.4 --accion op.red.volver --avanzar 1.46
python -B predicciones.py --simular 8 --tecla 1 --accion op.red.volver --avanzar 2
python -B predicciones.py --simular 9 --tecla 2 --accion op.meseta.repetir
```

En los primeros dos ejemplos se interrumpe la señal a mitad de la animación. `sensor` pasa a `null` y el caudal calculado sigue disponible. El tercero recupera la pregunta tras la vuelta. El cuarto termina en la referencia en pausa. El quinto vuelve a formular la hipótesis y oculta las dos cifras que se van a comprobar.

### Circulación, prácticas 1 a 7

F8 en la exploración libre abre la primera práctica. Re Pág y Av Pág recorren las siete en círculo. Las teclas 1, 2 y 3 eligen «Baja», «Se mantiene» y «Sube». Los números de los identificadores `op.probar.0`, `op.probar.1` y `op.probar.2` empiezan en cero. Durante la pregunta se muestra el valor inicial. La primera elección guarda la fase, las posiciones de los trazadores y la señal. El ensayo comienza aunque estuviera en pausa.

El cambio dura 2,4 segundos de animación. Los mandos se interpolan con `u² × (3 − 2u)`. El modelo recalcula los resultados en cada estado. Se determina la respuesta comparando el valor inicial y final después de multiplicar por la potencia de diez correspondiente a la precisión de la tarjeta y redondear al entero más cercano. Los empates se alejan de cero. La elección del estudiante no cambia el cálculo.

`op.probar.foco` permite situar el origen de la pregunta. `op.probar.efecto` se habilita al terminar. El corte del corazón pertenece al foco inicial de la cuarta tarjeta. Durante la práctica se bloquean los mandos libres, el cambio de modo, la interrupción manual de la señal, el cambio de referencia, la restauración de valores generales y el acceso a una demostración. La clave `control.reproduccion` identifica la barra o acción equivalente fuera del ejercicio.

R durante el cambio o después de verlo devuelve los mandos a la referencia en 1,46 segundos. Se recuperan la fase y la señal guardadas al elegir. Se borra la elección y reaparece la pregunta. La cifra de origen queda fija si corresponde al plano que está a la vista. R antes de elegir no inicia una vuelta. F8 o Esc recuperan la sesión libre anterior a la primera tarjeta. El modelo de consulta representa el destino de esa salida, sin reconstruir el estado de una sesión real ajena al archivo.

### Mecánica respiratoria, prácticas 8 y 9

F8 en la guía o exploración libre de F7 abre la primera hipótesis. El acceso directo desde fuera del laboratorio usa las frases 17 y 20 de la lección como puntos de entrada. Si F7 ya está abierto, se conserva su contexto. Las teclas 1 y 2 eligen una de las dos mesetas posibles. Re Pág y Av Pág alternan las hipótesis.

Las dos usan el mismo aumento del pico y parten de la misma referencia. Se suponen ventilación pasiva, igual volumen, igual flujo de comparación e igual presión total al final de la espiración. La pausa conserva el volumen y cesa el flujo en la abertura de la vía aérea. El modelo permite comparar el componente que desaparece al cesar el flujo con el que sostiene la expansión.

Antes de responder se ve el nuevo pico y se ocultan la meseta y la separación. Las dos opciones son cifras candidatas. Al elegir se fija la fase 0,51 del ciclo ilustrativo de 4,5 segundos, equivalente a 2,295 segundos. Se usa la misma posición para comparar ambas mesetas. La práctica considera aumento cuando la meseta supera la referencia en más de 0,01 cmH₂O. Este margen es una regla del visor.

R vuelve en dos segundos a la referencia simulada y deja la respiración en pausa. `op.meseta.repetir` restablece la hipótesis completa, limpia la elección, pone el reloj en cero y vuelve a ocultar la respuesta. R desde la referencia también permite repetir. `op.meseta.otra` cambia de hipótesis. F8 o Esc recuperan la guía o la exploración anterior de F7. El cuadro de fuentes congela el ejercicio y se cierra antes de salir.

## Cómo leer una respuesta

Los números principales se obtienen de los mandos de `AstraPrediccion.h` y los cálculos existentes de F5 y F6. Para las mesetas se utiliza el modelo de F7 del contrato, contrastado con `AstraPresionAbdominal.h` y los extremos de `abdomen/contraste.json`. Las dos hipótesis educativas carecen de una gasometría o desviación estándar propias. La comparación sirve para explicar mecánica y límites de inferencia.

| Campo de `practicas[i]` | Interpretación |
|---|---|
| `antes` y `despues` | Referencia de la comparación y resultado del ensayo. En F7 ambos se comparan en la misma pausa. El reloj de la escena al abrir o repetir empieza en cero. |
| `mandos` y `barras` | Valor físico o normalizado de cada entrada y posición de su control. Las barras se expresan entre 0 y 1. |
| `salidas` | Magnitudes que produce el modelo. Las unidades, roles y fuentes se consultan en `magnitudes` de la raíz. |
| `medicion` y `texto` | Valor que se pregunta, con hasta nueve decimales en el archivo, y rótulo a la precisión visible. El cálculo interno conserva doble precisión. |
| `sensor` y `sin_registro` | Lectura de una rama y condición de señal. En F7 el sensor circulatorio no interviene y su valor queda en `null`. |
| `mismo_calculo` | Ruta a una referencia de F5 o F6 si coinciden todos los mandos y las salidas. La disponibilidad de la señal se consulta por separado. |
| `respuesta` | Opción correcta, tecla, criterio, cambio con signo, explicación y límite. |
| `grafo` | Caminos visibles entre las dos celdas, con aristas auxiliares incluidas. En F7 se usa una curva y estas rutas quedan vacías. |
| `calculo` | Dependencias entre entradas y salidas del modelo. En F7 los extremos de las aristas nombran los bloques del cálculo. |
| `fuentes` | Archivo local y nombre de la función, o ruta JSON tras `#/`. |

**Tres detalles para orientar la lectura.** En la práctica 1 la flecha va del caudal a la sonda y desaparece al perder la señal. En la 5 el gasto y el sensor comparten el ciclo como antecedente. Una lectura del sensor no determina el gasto. En la 6 se fija la resistencia pulmonar del modo independiente. En el modo vinculado la resistencia efectiva se deduce del ciclo. La referencia de la tarjeta 6 y el ejemplo de la frase 24 de F5 tienen distinto volumen por latido.

## Usar un resultado de F4

La correspondencia procede exclusivamente de `AstraRutasPractica.h` y `OP::PracticaDe`. En una guía se compara el comando con `Comando` y el índice con `FraseOperacion`. Los límites se incluyen. En una etapa basta el comando. Si falta la asociación, `practica` y `abrir_practica` quedan en `null`. Las frases sin relación permanecen así, sin inferir otro destino por palabras del enunciado.

```powershell
python -B predicciones.py --resultado "bypass laboratorio" --frase 4 --fila 0
python -B predicciones.py --resultado "bypass abdomen" --frase 20 --fila 2
python -B predicciones.py --resultado "bypass abdomen" --frase 25 --fila 2
python -B predicciones.py --resultado "bypass registro" --fila 3
```

La segunda consulta conserva `op.hallado.2` para abrir el relato. La tarjeta relacionada se abre con `op.practicar.2` porque el resultado se encuentra en la tercera fila. Su comando directo es `bypass practica 9`. En la tercera consulta la frase de gasometría mantiene el acceso al relato y queda sin tarjeta. Los identificadores de fila solo tienen sentido mientras permanecen los mismos resultados en pantalla.

Se cuentan 82 frases relacionadas y 20 sin asociación entre las tres guías. También hay nueve etapas con tarjeta entre las 45 del bypass. Los intervalos y las etapas constan en `relaciones_f4`. Este paquete se mantiene en la documentación, fuera del índice de búsqueda. Las consultas no envían texto, no asignan nuevas puntuaciones y conservan el resultado original.

## Verificación y transporte

```powershell
python -B predicciones.py --comprobar
python -B pruebas.py
python -B pruebas.py --traslado
```

[El generador](predicciones.py) usa [las declaraciones del visor](respaldo_f8.py), [los cálculos y las aristas](estado_f8.py) y [los mandos de sesión](sesion_f8.py). Solo la opción `--generar` renueva [los datos](predicciones.json) tras comprobarlos con [el esquema local](predicciones.schema.json). Las respuestas se recalculan a partir de la referencia y del cambio. La lista de signos del ensayo C++ sirve como comprobación externa cuando está disponible, sin compilar ni modificar esa prueba.

[Los ensayos de Python](pruebas.py) revisan las 25 elecciones, la restauración, la señal, las fases, las unidades, los caminos del grafo y los vínculos de las guías. `--traslado` crea una copia temporal bajo esta misma carpeta. Genera los datos en el árbol de publicación y comprueba que se obtengan los mismos bytes. Las pruebas no operan la ventana ni verifican los píxeles, la voz o la posición exacta de los trazadores.

| Componente | En preparación | En una publicación |
|---|---|---|
| Este paquete | `Micro26/predicciones4` | `Documentacion/Operacion/predicciones` |
| Contrato 1.3 del que proceden los cálculos | `Micro26/contrato4` | `Documentacion/Operacion/contrato` |
| Tabla y comprobación de F7 | `Micro26/gastrico/contraste` | `Documentacion/Operacion/abdomen` |
| Guion de F7 | `Puente24/abdomen.py` | `Documentacion/Operacion/abdomen.py` |
| Prueba externa de las siete tarjetas | `Micro26/probarPrediccion28.cpp` | `Documentacion/Operacion/circuito/pruebaPrediccion.cpp` |
| Código de la aplicación | `A2/Astra/Source/BodyDesign` | `Source/BodyDesign` |
| Datos y guías | `A2/Astra/Content/Datos/Astra/operacion` | `Content/Datos/Astra/operacion` |

La publicación se resuelve a partir de la ubicación de esta carpeta. Los nombres de archivo exigidos se conservan en `fuentes.verificaciones` y las huellas de las fuentes principales en `fuentes.archivos`. Si una referencia cambió, comprobá primero el contrato de Operación 1.3. Luego regenerá las prácticas de este paquete y repetí la verificación. Las prácticas son material de estudio y conservan los límites de los modelos de origen.
