# Puente torácica interna izquierda a descendente anterior

El objetivo es seguir, en un mismo latido, el aporte de dos vías al mismo territorio. Una columna de presión impulsa la sangre desde la aorta por la coronaria nativa. Otra alimenta el injerto desde la subclavia. Ambas vías se reúnen en la anastomosis y encuentran un lecho coronario que se comprime durante la contracción del ventrículo izquierdo. El modelo sintetiza curvas para comparar mecanismos. No predice la permeabilidad individual, el flujo de un paciente ni una indicación de revisión del puente.

## Integración

El único archivo de producción es `AstraCircuitoPuente.h`. Requiere C++17 y la biblioteca estándar. Recalcular la serie al cambiar un mando y consultar por tiempo en cada cuadro.

```cpp
namespace AP = AstraCircuitoPuente;
AP::Entrada entrada = AP::Casos[0];
auto previo = AP::Resolver({entrada.Presion, entrada.Nativa, 0.});
auto actual = AP::Resolver(entrada);
auto punto = actual.En(segundos);
bool enDiastole = AP::EsDiastole(segundos);
```

Hay 200 muestras cada 4 ms en `P[0..199]`. Para el extremo derecho de la curva, repetir el valor de la primera muestra en 0,8 s. `En(t)` interpola a través del cierre del ciclo, incluso al retroceder. `PI` es una macro de Unreal. El campo válido de la serie se llama `IndicePI`. Usar las banderas de validez para mostrar un guion cuando falta denominador.

| Entrada | Intervalo | Significado |
|---|---|---|
| Presion | 0 a 135 mmHg | Presión media del origen torácico del injerto, independiente de la presión aórtica de referencia de 95 mmHg |
| Nativa | 0 a 1 | Conductancia relativa de la coronaria nativa |
| Puente | 0 a 1 | Conductancia relativa del injerto, nula para el estado previo o el cierre completo |

Los intervalos son límites de exploración y admiten pruebas extremas. Una conductancia menor a igualdad de presión implica más resistencia. Los valores relativos no son porcentajes angiográficos. Con ambas vías cerradas el caudal es cero. Sin injerto, variar su presión de origen carece de efecto sobre el lecho. El valor inicial corresponde a un ejemplo con aporte importante del puente y conductancia nativa reducida.

## Grafo de cálculo

1. El reloj fija la presión aórtica `Aorta` y la presión del VI. La señal `Origen` sigue la onda aórtica con 14 ms de retraso, amplitud pulsátil atenuada y la media elegida. La contrapresión efectiva `Externa` es el mayor valor entre 6 mmHg y 0,86 veces la presión ventricular. Estos coeficientes son supuestos ilustrativos. La onda de origen no procede de un Doppler.
2. Las conductancias del injerto y de la arteria nativa son Gp = 3,6 × Puente y Gn = 9 × Nativa, en (mL/min)/mmHg. Ga = 3 conecta la unión con el compartimento arterial distensible de presión X, campo `Reservorio`. Gv = 1,45 conecta el reservorio con la salida comprimible. La distensibilidad C se fija en 0,0014 mL/mmHg.
3. En la unión sin almacenamiento, Pd = (Gp × Origen + Gn × Aorta + Ga × X) / (Gp + Gn + Ga). El campo `Distal` contiene Pd. `QPuente` = Gp × (Origen − Pd) y `QNativa` = Gn × (Aorta − Pd). El signo positivo indica avance hacia la unión. Puede invertirse el sentido en cualquiera de las dos vías.
4. `QLecho` = QPuente + QNativa = Ga × (Pd − X). Mide la entrada neta al territorio. El eflujo del reservorio `QSalida` = Gv × máximo(X − Externa, 0) respeta el cierre de salida por compresión. En un instante los caudales de entrada y salida pueden diferir porque el lecho almacena volumen. Al promediar el ciclo periódico coinciden.
5. La ecuación 60 C dX/dt = QLecho − QSalida usa segundos y caudales en mL/min. La integración trapezoidal implícita trata los dos estados de la salida. Una bisección fija la condición periódica X(0) = X(0,8). Cada comparación parte de su propio ciclo estable. En el grafo, X en el siguiente paso vuelve al nudo, a través de la reserva de volumen.

La inspiración es la representación de resistencia, capacidad y compresión intramiocárdica en [modelos coronarios de parámetros concentrados](https://pmc.ncbi.nlm.nih.gov/articles/PMC9983828/). Aquí se simplifica a un compartimento. No se resuelven la geometría de la anastomosis, la autorregulación, los colaterales, el desplazamiento de la sonda, la viscosidad variable, el consumo del músculo ni el brazo como circuito independiente. Una caída de presión en el origen puede invertir el flujo del injerto, como ilustra el mecanismo de [robo coronario subclavio](https://pmc.ncbi.nlm.nih.gov/articles/PMC4333941/). Una breve inversión aislada no determina su causa.

## Lecturas

La [revisión de técnicas de medición intraoperatoria](https://pmc.ncbi.nlm.nih.gov/articles/PMC5422662/) describe el caudal medio, el índice de pulsatilidad y las fracciones de flujo. La [revisión sistemática y consenso de Circulation](https://www.ahajournals.org/doi/10.1161/CIRCULATIONAHA.121.054311) destaca que la interpretación depende de las condiciones de medición y de la anatomía. El circuito no reproduce el algoritmo de un dispositivo de medición por tiempo de tránsito (TTFM) ni asigna umbrales diagnósticos.

| Campo | Lectura |
|---|---|
| Media, MediaNativa, MediaLecho | Caudal medio con signo en el puente, la vía nativa y la entrada al territorio, en mL/min |
| MediaDistal | Presión media de la unión, en mmHg |
| Minimo, Maximo | Extremos de la curva del injerto, en mL/min |
| IndicePI | (Máximo − mínimo) / media del injerto, adimensional. Se oculta si PIValido es falso, en particular con media nula o negativa |
| Diastolica | Porcentaje del volumen anterógrado del puente que cruza en diástole. Requiere DiastolicaValida |
| Retrogrado | Porcentaje del volumen absoluto del puente que se mueve hacia el origen. Requiere RetrogradoValido |

Para las dos fracciones se integran las áreas positiva y negativa separando los cruces por cero. La diástole empieza al cierre aórtico y termina al cierre mitral siguiente. La definición explícita de volumen anterógrado evita dividir por una media neta pequeña o negativa. Cerca del equilibrio, el índice de pulsatilidad puede crecer mucho porque el denominador es pequeño. La tolerancia numérica de división no tiene interpretación clínica.

## Escenarios reproducibles

| Casos | Presión, nativa, puente | Media del injerto | Media regional previa | Media regional con puente | PI |
|---|---|---:|---:|---:|---:|
| 0 · Referencia | 95 / 0,15 / 1 | 35,48 | 35,11 | 48,79 | 1,34 |
| 1 · Presión de origen baja | 62 / 0,15 / 1 | −8,13 | 35,11 | 33,37 | — |
| 2 · Competencia nativa | 95 / 1 / 1 | 15,37 | 52,34 | 53,79 | 2,06 |
| 3 · Resistencia elevada del puente | 95 / 0,15 / 0,08 | 6,61 | 35,11 | 37,57 | 1,27 |

En el segundo escenario hay intervalos de avance aunque la media neta es retrógrada. Comparar los dos últimos muestra por qué dos curvas de bajo aporte del injerto pueden acompañarse de aportes regionales distintos. Las vías comparten el destino y se reparten el flujo según la resistencia y la presión de ambas, un fenómeno descrito en esta [revisión de competencia de flujo](https://pmc.ncbi.nlm.nih.gov/articles/PMC7826159/).

## Reloj y pruebas

La tabla autónoma proviene del ciclo basal sintético de `AstraLatido.h`, sin lecturas de pacientes. En un período de 0,8 s se verifican cierre mitral a 0,174 s, apertura aórtica a 0,261 s, cierre aórtico a 0,452 s y apertura mitral a 0,573 s. `Contraccion(t)` usa el volumen normalizado entre fin de llenado y fin de eyección. El archivo `reloj.cpp` contrasta las 200 filas y las marcas con el modelo original de 1 ms. Solo esa prueba necesita el archivo de referencia del curso.

La prueba de consola `prueba.cpp` recorre 3416 configuraciones, comprueba los signos y el cierre, la conservación en el nudo y el lecho, la periodicidad, la interpolación, valores no finitos y las banderas de los índices. El error máximo de balance medio observado fue inferior a 5 × 10⁻¹³ mL/min. Los resultados reproducibles están en `prueba.txt` y `reloj.txt`.

```powershell
g++ -std=c++17 -O2 -Wall -Wextra -Wshadow -pedantic '-DPI=3.14159265f' prueba.cpp -o prueba.exe
./prueba.exe
g++ -std=c++17 -O2 reloj.cpp -o reloj.exe
./reloj.exe
```
