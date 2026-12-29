# Un mismo caudal admite pulsos distintos

En Operación, escribí `bypass mediciones` o `bypass externa` en la barra del cuerpo. Pulsá **C** para comparar, **D** para cambiar entre la unión y la sonda y **C** de nuevo para recuperar tu instante. Las dos primeras condiciones son mediciones sucesivas de un grupo. La última cambia de población y conserva el cálculo de la segunda.

## Qué se puede comprobar

Abrí la segunda condición y elegí **Ajuste de caudal**. En la tabla seleccioná primero el caudal y después la pulsatilidad. El modelo reproduce dos cifras usadas al elegir sus resistencias. Si la onda fuera un rectángulo plano con el mismo promedio, el caudal seguiría coincidiendo, pero la pulsatilidad sería cero. Por eso hace falta otra medición.

Con **Otro grupo** se mantiene la curva calculada y cambia la referencia. Compará **Ajuste de caudal** con **Con compresión**. La última versión permite que la presión del músculo también desplace el volumen almacenado en los vasos pequeños. El ámbar bajo el cero señala una inversión transitoria del flujo en el ejemplo. Una inversión breve admite varias causas.

| En la comparación con REQUEST | Mediana del grupo | Ajuste de caudal | Con compresión |
|---|---:|---:|---:|
| Caudal medio del injerto en mL/min | 26 | 20,00 | 19,75 |
| Índice de pulsatilidad | 2,4 | 1,39 | 2,37 |
| Fracción diastólica | 74 % | 81,5 % | 90,0 % |

Con compresión disminuye la diferencia de pulsatilidad, pero aumenta la de fracción diastólica. Los algoritmos que separan las fases y cuentan el volumen pueden diferir del usado por el instrumento. La tabla compara resúmenes y cálculos didácticos, sin inferir el riesgo ni el tratamiento de una persona.

## De la medición a la curva calculada

1. La [tabla 2 de Halfwerk y colaboradores](https://doi.org/10.1111/jocs.16103) informa el caudal medio por ciclo y el índice de pulsatilidad mediante medianas e intervalos intercuartílicos. Para la fracción diastólica informa media y desviación estándar. Participaron 50 personas. El cálculo mantuvo la misma referencia de presión y frecuencia en las dos condiciones.
2. La [tabla 3 de Leviner y colaboradores](https://doi.org/10.1016/j.xjtc.2022.05.002) informa medianas e intervalos intercuartílicos para injertos individuales de torácica interna izquierda a descendente anterior. La aplicación usa la columna de operaciones sin bomba. Se dispone de 212 mediciones de caudal y pulsatilidad y de 193 de fracción diastólica.
3. La [revisión sobre interacción entre el miocardio y la circulación coronaria](https://doi.org/10.1152/physrev.00029.2005) explica la hipótesis de bomba intramiocárdica. La variante de Astra ensaya un único cambio matemático sobre el compartimento distensible. La [descripción del ensayo](../calibracion/LEEME.md) expone las ecuaciones y las decisiones propias.
4. La [tabla de resultados](../calibracion/resultados.csv) y las [ondas calculadas](../calibracion/ciclos_simulados.csv) permiten repetir la lectura. No se interpolaron ondas de pacientes a partir de medianas. La variante llamada «Sin ajuste» conserva la referencia del grupo de 66 mmHg y 63 latidos/min, con resistencias iniciales. F5 tiene sus propias condiciones.

## Relojes y controles

El eje horizontal abarca un ciclo simulado de 60/63 segundos. La cámara lo presenta a un sexto de velocidad. La fase fraccionaria alimenta de manera simultánea el movimiento cardíaco, el cursor y la muestra. La posición de los trazadores integra el caudal con signo. Un punto luminoso no representa un volumen calibrado ni la velocidad absoluta de un eritrocito. Los cambios de variante muestran estados periódicos independientes. No se estima el transitorio fisiológico de un paciente.

En la narración de las mediciones, la vía pasa de interrumpida a abierta en la pausa de la segunda frase. Los cálculos y las imágenes del capítulo continúan aunque cierres el estudio libre. **R** rebobina dentro de la comparación y deja el reloj en pausa. **F5** lleva a un experimento separado.

## Cómo repetir la prueba

Desde la carpeta de esta guía usá los siguientes comandos en PowerShell con Python 3 y GNU C++. El primero comprueba que los datos que recibe Unreal se corresponden con el circuito y las tablas. El segundo compila una comprobación sin Unreal. El tercero recorre los estados y verifica, entre otras cosas, que la derivada del avance de los trazadores coincide con la señal.

~~~powershell
python -B -X utf8 incorporar.py
g++ -std=c++17 -O2 -I../../../Source/BodyDesign prueba.cpp -o "$env:TEMP/astra-contraste.exe"
& "$env:TEMP/astra-contraste.exe"
~~~

El [motor de comparación](../../../Source/BodyDesign/AstraCompararCaudal.h) y la [vista en Unreal](../../../Source/BodyDesign/AstraOperacionEstudio.cpp) usan el [ensayo compilado](../../../Source/BodyDesign/AstraPulsoCalibrado.h). Al actualizar las tablas, confirmá las nuevas unidades y fuentes antes de regenerar el encabezado con la opción `--generar`. La edición de referencia conserva la configuración y los resultados de cada variante.
