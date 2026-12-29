# Ensayo del circuito frente a mediciones de tiempo de tránsito

[Texto para la clase](Clase.md) · [Ajuste](datos_ajuste.csv) · [Controles externos](datos_externos.csv) · [Resultados](resultados.csv)

**Conclusión.** Dos conductancias bastan para interpolar dos medianas de flujo en una cohorte. La pulsatilidad queda muy por debajo de la observada. En otros dos grupos, conservar las conductancias originales del circuito y adaptar solo la presión y el reloj aproxima mejor el flujo. La variante que permite al músculo expulsar volumen aproxima mejor algunos índices de pulsatilidad, aunque tampoco explica su cambio entre estados y concentra demasiado flujo hacia la diástole. El ensayo describe el alcance del modelo docente y carece de validación clínica.

## Observaciones y procedencia

Se transcribieron resúmenes publicados de flujo intraoperatorio por tiempo de tránsito (TTFM) en injertos de arteria torácica interna izquierda a descendente anterior (LIMA–LAD o ATI izquierda–DA) en cirugía sin bomba (OPCAB). Q es el caudal promedio que atraviesa el injerto, en mL/min, y PI el índice de pulsatilidad, adimensional. Para el circuito PI = (Q máxima − Q mínima) / Q media positiva. La Q del puente difiere del flujo total del territorio irrigado.

| Fuente y estado | Unidades observadas | Q, mL/min | PI | Fracción diastólica, % |
|---|---:|---:|---:|---:|
| Halfwerk, DA temporalmente ocluida | 50 personas | 30 [22–41] | 2,1 [1,7–2,5] | 73 ± 6,0 |
| Halfwerk, DA abierta | Las mismas 50 | 20 [14–30] | 3,0 [2,2–4,0] | 73 ± 6,5 |
| Leviner, REQUEST, OPCAB | 212 injertos | 26 [17–36] | 2,4 [2,0–3,1] | 74 [69–78] en 193 |
| Yuan, OPCAB arterial | 176 personas con TTFM | 25,71 ± 9,52 | 2,48 ± 0,63 | Sin dato en esa tabla |

La notación con corchetes indica mediana [percentil 25–percentil 75]. El signo ± separa media y desviación estándar (DE). Los límites de los intervalos intercuartílicos describen la dispersión de observaciones. No equivalen a incertidumbre del modelo ni a intervalos de confianza.

1. **Datos de ajuste.** [Halfwerk et al., J Card Surg, DOI 10.1111/jocs.16103](https://doi.org/10.1111/jocs.16103), [tabla 2 y apartado 2.2, manuscrito abierto](https://ris.utwente.nl/ws/portalfiles/portal/267401895/Halfwerk_2021_Intraoperative_transit_time_flow_me.pdf#page=6). Cohorte prospectiva de un centro en Enschede, Países Bajos, en 2016–2017. Se midió primero con oclusión temporal de la vía nativa proximal a la unión y luego con esa vía abierta, en condiciones estables. La tabla presenta las columnas en el orden inverso. Catorce injertos eran secuenciales y quince personas tenían estenosis del tronco coronario izquierdo. Las ramas adicionales de un injerto en Y con radial se excluyeron temporalmente del aporte durante la medición. Solo se usaron las dos medianas de Q como objetivos. La presión arterial media (PAM) y la frecuencia cardíaca (FC) de [contexto.csv](contexto.csv) fijan el entorno del ensayo.
2. **Comprobación externa principal.** [Leviner et al., JTCVS Techniques, DOI 10.1016/j.xjtc.2022.05.002](https://doi.org/10.1016/j.xjtc.2022.05.002), [tabla 3](https://pmc.ncbi.nlm.nih.gov/articles/PMC9579515/). Fila LIMA to LAD, columna OPCAB después del emparejamiento por propensión. Se incluyen injertos simples, medidos tras la reversión de la anticoagulación y, si hubo revisión, después de la revisión. Se excluyeron injertos secuenciales y compuestos Y/T. Los siete centros de [REQUEST, NCT02385344](https://clinicaltrials.gov/study/NCT02385344) no incluyen el de Halfwerk. Se reservó esta tabla antes de ajustar el circuito. Los resúmenes externos fueron visibles al plantear la variante mecánica, cuya comparación con REQUEST es exploratoria.
3. **Comprobación adicional.** [Yuan et al., Chin Med J, DOI 10.4103/0366-6999.240796](https://doi.org/10.4103/0366-6999.240796), [tabla 2](https://pmc.ncbi.nlm.nih.gov/articles/PMC6144839/). Estudio retrospectivo en China. De 508 personas con cirugía sin bomba exclusivamente arterial, 176 tuvieron TTFM una vez estabilizada la circulación y antes del cierre torácico. Aquí se usa únicamente la fila LIMA to LAD. Se consultaron las cifras de esta tabla después de fijar las dos versiones. Sus medias se comparan por separado sin mezclarlas con medianas.

Los controles externos describen condiciones habituales de medición del injerto. Para el modelo se mantiene disponible la vía nativa, sin imponer una oclusión experimental. Los informes externos no aportan simultáneamente PAM, FC, anatomía, conductancia nativa y curva de presión para cada observación de esa fila. Se mantuvieron los valores del estudio de ajuste. El contraste es de escala y dirección entre resúmenes de grupos, sin posibilidad de estimar errores individuales.

## Qué se ajustó

La copia local [AstraCircuitoPuente_base.h](AstraCircuitoPuente_base.h) conserva el circuito original del proyecto. [preparar.py](preparar.py) verifica su huella y genera [CircuitoEnsayo.h](CircuitoEnsayo.h) a partir de su función de resolución, con cambios explícitos. El programa [ajuste.cpp](ajuste.cpp) compara cuatro escenarios.

| Escenario | PAM / FC | Puente relativo | Nativa abierta relativa | Almacenamiento |
|---|---|---:|---:|---|
| original | 95 / 75 | 1 | 0,15 | Presión interna del reservorio |
| condiciones | 66 / 63 | 1 | 0,15 | Igual al original |
| ajuste | 66 / 63 | 0,829433 | 0,214783 | Igual al original |
| transmural | 66 / 63 | 0,829433 | 0,214783 | Presión interna menos presión externa |

Para representar la DA temporalmente ocluida, su conductancia se fija en cero en los cuatro escenarios. Los mandos relativos carecen de equivalencia directa con el diámetro, la gravedad de una estenosis o una lesión de una persona. Las cifras decimales de [parametros.csv](parametros.csv) permiten reproducir el cálculo.

En las filas de Halfwerk, la PAM media es 66 mmHg en ambos estados y la FC mediana es 63 latidos por minuto. Se conserva la forma normalizada de las señales originales del circuito, con escala de presión 66 / 95 para aorta y ventrículo izquierdo y media de 66 mmHg para el origen del injerto. Cambiar únicamente la presión del origen dejaría una diferencia media de 29 mmHg respecto de la aorta sin sustento en estos datos. El reloj de las 200 muestras pasa de 0,8 a 60 / 63 s. Se conservan las fases relativas de los eventos cardíacos, el desfase de 3,5 muestras, la atenuación de la onda torácica, el mínimo de 6 mmHg para la contrapresión y el resto de los coeficientes.

Este escalado no reconstruye una onda clínica. En el circuito adaptado la aorta oscila entre 52,74 y 78,17 mmHg. El estudio informa 51 mmHg de presión diastólica media y 101 mmHg de presión sistólica mediana. La amplitud del pulso y el escalado de la compresión ventricular siguen siendo fuentes de incertidumbre.

La rutina recibe únicamente los dos objetivos de Q y las condiciones de presión y frecuencia. Dos bisecciones en el intervalo de 0 a 1 resuelven primero la conductancia relativa del puente para obtener 30 mL/min con la DA ocluida y después la de la arteria nativa abierta para obtener 20 mL/min. Se comprueba que el objetivo esté entre los extremos y que haya monotonía en 64 subintervalos. Las conductancias efectivas resultan 2,986 y 1,933 (mL/min)/mmHg respectivamente. Estos dos objetivos y dos parámetros dejan cero grados de libertad para medir error residual en Q dentro del ajuste. Otros supuestos del lecho o de la presión podrían llevar a otras conductancias.

## Variante mecánica exploratoria

El circuito de base reduce la salida al comprimir el miocardio. La versión alternativa representa además el cambio de volumen de los vasos intramusculares cuando su presión externa varía. En ambos modelos la salida es proporcional a la parte positiva de X − E. X es la presión dentro del reservorio y E la mayor entre 6 mmHg y 0,86 veces la presión sintética del ventrículo izquierdo. Se fija C en 0,0014 mL/mmHg.

- El original usa 60 C dX/dt = Q de entrada al lecho − Q de salida.
- La variante usa 60 C d(X − E)/dt = Q de entrada al lecho − Q de salida.

El factor 60 convierte segundos en minutos para el balance. La variante suma el incremento E siguiente − E actual en la ecuación trapezoidal de X. La distensibilidad pasa a depender de la diferencia a través de la pared. El cambio no introduce un coeficiente ajustable. Usar una única presión externa para el compartimento y para el cierre de la salida es una simplificación propia. [Kim et al.](https://doi.org/10.1007/s10439-010-0083-6) modelan el acoplamiento del lecho coronario con la presión intramiocárdica y [Seo et al.](https://doi.org/10.1002/cnm.3351) estudian la incertidumbre introducida por su derivada temporal. Sus redes son más completas que el compartimento aquí ensayado.

## Resultados internos

| Versión | Q abierta | Q ocluida | Diferencia en Q | PI abierta | PI ocluida | Diferencia en PI |
|---|---:|---:|---:|---:|---:|---:|
| Medianas de Halfwerk | 20 | 30 | +10 | 3,00 | 2,10 | −0,90 |
| original | 35,48 | 46,21 | +10,73 | 1,34 | 1,28 | −0,07 |
| condiciones | 23,99 | 31,22 | +7,23 | 1,36 | 1,29 | −0,06 |
| ajuste | 20,00 | 30,00 | +10,00 | 1,39 | 1,29 | −0,10 |
| transmural | 19,75 | 29,39 | +9,63 | 2,37 | 2,26 | −0,11 |

La diferencia se calcula como ocluida menos abierta, a partir de los valores sin redondear. Es una comparación entre las dos medianas publicadas. Los datos agregados no permiten deducir la mediana de los cambios individuales ni su dispersión. El modelo principal subestima el PI en 1,61 con DA abierta y 0,81 con DA ocluida. La versión transmural cambia esos errores a −0,63 y +0,16. Ninguna variante reproduce el cambio completo de PI.

## Resultados externos con parámetros fijos

Cada celda informa el error con signo, simulación menos valor publicado. El porcentaje entre paréntesis divide ese error por el valor publicado. Se conserva la unidad de mL/min para Q y la escala adimensional para PI.

| Versión | REQUEST ΔQ | REQUEST ΔPI | Yuan ΔQ | Yuan ΔPI |
|---|---:|---:|---:|---:|
| original | +9,48 (+36,5 %) | −1,06 (−44,1 %) | +9,77 (+38,0 %) | −1,14 (−45,9 %) |
| condiciones | −2,01 (−7,7 %) | −1,04 (−43,4 %) | −1,72 (−6,7 %) | −1,12 (−45,2 %) |
| ajuste | −6,00 (−23,1 %) | −1,01 (−42,2 %) | −5,71 (−22,2 %) | −1,09 (−44,1 %) |
| transmural | −6,25 (−24,0 %) | −0,035 (−1,5 %) | −5,96 (−23,2 %) | −0,115 (−4,6 %) |

La Q del ajuste cae entre los cuartiles de REQUEST y su PI queda por debajo del primer cuartil. Que una simulación caiga entre dos cuartiles no demuestra concordancia individual. La variante transmural aproxima el PI de ambas series, pero la fracción de volumen anterógrado en diástole sube a 89,97 % con DA abierta. Halfwerk publica una media del 73 % y REQUEST una mediana del 74 %. La definición del modelo usa únicamente volumen anterógrado y fija la diástole entre el cierre aórtico y el siguiente cierre mitral. El filtrado, los intervalos y los denominadores de las sondas pueden diferir. Por ese motivo se muestra la fracción diastólica como contexto. El código tampoco reproduce la distensibilidad distribuida del propio injerto ni el efecto de la posición de la sonda analizado en [Understanding coronary artery bypass transit time flow curves](https://doi.org/10.1093/icvts/ivt457).

## Sensibilidad y verificación

En [sensibilidad.csv](sensibilidad.csv) se cambia una condición por vez con los mandos congelados, además de volver al par PAM y FC original. Con DA abierta, variar la PAM en una DE publicada, de 57,5 a 74,5 mmHg, mueve la Q del ajuste entre 17,22 y 22,77 mL/min. Variar la FC entre los cuartiles publicados de 56 y 78 latidos por minuto da 19,95 y 20,11 mL/min. Dejar la presión ventricular en su amplitud previa mientras se reduce la media arterial cambia el PI transmural de 2,37 a 3,69. Son perturbaciones de un sistema idealizado. No expresan probabilidades ni rangos individuales.

Ejecutar desde esta carpeta con Python 3.9 o posterior y g++ o clang++ con C++17.

```powershell
python -B verificar.py
```

[verificar.py](verificar.py) compila en una carpeta temporal local y permite reproducir los CSV incluso sin el proyecto. Primero ejecuta el ajuste en una carpeta que solo contiene las dos filas de Q, PAM y FC. Luego compara byte a byte los parámetros con la ejecución completa. La copia de base coincide con el archivo de origen en el momento de la captura, SHA-256 `910a1dd1ffbcde42cae6af27b99f328c8851f52e3521f0982f6fbdd4998bf79d`. Se acepta el mismo contenido con finales de línea LF.

- [resultados.csv](resultados.csv) incluye las 16 comparaciones y sus errores con signo, absolutos y relativos. [cambios.csv](cambios.csv) registra las diferencias entre estados.
- [ciclos_simulados.csv](ciclos_simulados.csv) ofrece las 200 muestras de cada uno de los ocho ciclos sintéticos, con tiempo en segundos, presiones en mmHg y caudales en mL/min. Para cerrar la curva se repite el inicio en 60 / FC segundos.
- [control.txt](control.txt) conserva las comprobaciones del balance, período y concordancia con las cuatro configuraciones originales. Una segunda lectura recalcula Q y PI a partir de las curvas y revisa los errores, las diferencias y los 28 escenarios de sensibilidad.

Los archivos del ensayo son independientes del motor. La reproducción de una mediana en este contexto no autoriza trasladar estos mandos a otra PAM o FC ni sacar conclusiones sobre una persona.
