# F7 · Dos explicaciones para una misma presión pico

En los datos del grupo C, la presión inspiratoria pico media sube de 26,2 a 30,3 cmH₂O. ¿Alcanza ese dato para distinguir entre un aumento de la presión necesaria para mantener el flujo y un aumento de la presión que persiste al detenerse el flujo? Este ejemplo de abdomen compara dos repartos posibles y después vuelve a las mediciones de la publicación. Es independiente de los 45 pasos del bypass.

## Qué se midió

Sümer y colaboradores estudiaron a personas sometidas a gastrectomía vertical laparoscópica. La [tabla transcrita](grupo_c.csv) contiene las mediciones del grupo control C, con 30 participantes. Cada cifra expresa **media ± desviación estándar**. Los minutos parten del evento indicado en cada fila. Los tiempos proceden de [Métodos del estudio original](https://pmc.ncbi.nlm.nih.gov/articles/PMC7224081/) y las cifras provienen de sus tablas [2, de gasometría](https://pmc.ncbi.nlm.nih.gov/articles/PMC7224081/#Tab2) y [3, de mecánica respiratoria](https://pmc.ncbi.nlm.nih.gov/articles/PMC7224081/#Tab3).

| Momento | Referencia temporal | Pico en cmH₂O | Meseta en cmH₂O | PaCO₂ en mmHg |
|---|---|---:|---:|---:|
| T1 | 10 min después de la inducción | 26,2 ± 4,5 | 22,5 ± 4,7 | 40,8 ± 5,9 |
| T2 | 10 min después de la insuflación | 30,3 ± 3,8 | 26,1 ± 5,6 | 44,6 ± 4,8 |
| T3 | 5 min después de la desinsuflación | 24,5 ± 3,3 | 21,3 ± 3,0 | 42,7 ± 4,9 |
| T4 | 15 min después de la desinsuflación | 25,0 ± 3,3 | 21,8 ± 3,2 | 40,4 ± 5,7 |

Las presiones de la vía aérea y la gasometría se registraron en los mismos cuatro momentos. El estudio incluye otra gasometría en T5 sin una pareja de presiones mecánicas simultáneas. Por eso la comparación termina en T4. La PaCO₂ representa la presión parcial de dióxido de carbono en sangre arterial. Se mide de forma independiente y se expresa en mmHg.

## Qué se obtiene al restar las medias

La separación de cada fila es la presión pico media menos la meseta media. Las demás columnas expresan el valor del momento menos el de T1. En T2 el pico aumenta 4,1 cmH₂O. De ese cambio, 3,6 cmH₂O corresponden al cambio de la meseta y 0,5 cmH₂O al de la separación.

| Momento | Pico − meseta en cmH₂O | Cambio de pico en cmH₂O | Cambio de meseta en cmH₂O | Cambio de separación en cmH₂O | Cambio de PaCO₂ en mmHg |
|---|---:|---:|---:|---:|---:|
| T1 | 3,7 | 0,0 | 0,0 | 0,0 | 0,0 |
| T2 | 4,2 | +4,1 | +3,6 | +0,5 | +3,8 |
| T3 | 3,2 | −1,7 | −1,2 | −0,5 | +1,9 |
| T4 | 3,2 | −1,2 | −0,7 | −0,5 | −0,4 |

Las restas utilizan las medias redondeadas de las tablas. La dispersión de una diferencia depende también de cómo varían juntas las dos mediciones en cada participante. Las desviaciones estándar marginales son insuficientes para calcularla. El [manual Cochrane, capítulo 6](https://www.cochrane.org/authors/handbooks-and-manuals/handbook/current/chapter-06) explica esa dependencia. Aquí se omiten las desviaciones de diferencias, los intervalos y las pruebas de significación.

## El mismo pico en dos ejemplos idealizados

La representación usa un solo compartimento pasivo. Supone igual volumen corriente, igual flujo inspiratorio constante durante la comparación y la misma presión positiva total al final de la espiración, o PEEP total. En el instante del pico todavía hay flujo. En la pausa de fin de inspiración el volumen se mantiene, el flujo en la abertura de la vía aérea cae a cero y la presión se equilibra. La musculatura respiratoria permanece relajada. La meseta se compara en el mismo momento de esa pausa. Estas relaciones se explican en el [Manual MSD para profesionales](https://www.msdmanuals.com/es/professional/cuidados-cr%C3%ADticos/insuficiencia-respiratoria-y-ventilaci%C3%B3n-mec%C3%A1nica/generalidades-sobre-la-ventilaci%C3%B3n-mec%C3%A1nica) y en la revisión [Respiratory Mechanics](https://pmc.ncbi.nlm.nih.gov/articles/PMC8360707/).

**Presión pico = presión de meseta + componente resistivo bajo flujo.** En el modelo, el componente resistivo es el producto de la resistencia por el flujo. La meseta reúne la PEEP total y el aporte elástico del sistema respiratorio. Cero flujo durante la pausa no implica presión cero.

| Origen de la fila | Pico en cmH₂O | Meseta en cmH₂O | Separación en cmH₂O |
|---|---:|---:|---:|
| Medias de T1 | 26,2 | 22,5 | 3,7 |
| Simulación A, todo el aumento bajo flujo | 30,3 | 22,5 | 7,8 |
| Simulación B, todo el aumento en la meseta | 30,3 | 26,6 | 3,7 |
| Medias de T2 | 30,3 | 26,1 | 4,2 |

En A sube la separación en 4,1 cmH₂O mientras la meseta queda en 22,5. En B la separación permanece en 3,7 y la meseta sube a 26,6. Las medias de T2 quedan entre ambos extremos. La suma reproduce 30,3 cmH₂O en los tres casos, de modo que conocer solo el pico deja abierto el reparto.

## Límites de la lectura

- La separación tiene unidades de presión. Para obtener una resistencia haría falta conocer también el flujo inspiratorio. El dato de flujo de gas fresco del estudio no proporciona por sí solo ese flujo.
- La vía aérea refleja efectos del pulmón y de la pared torácica. Durante la pausa pueden intervenir la relajación del tejido y la redistribución del gas. Un [estudio fisiológico sobre la duración de la pausa](https://pubmed.ncbi.nlm.nih.gov/12528034/) documenta que el instante de lectura influye en la meseta.
- Las condiciones fijadas para los dos ejemplos son supuestos. Las tablas agregadas no demuestran igualdad de flujo inspiratorio, volumen corriente y PEEP total entre momentos. Tampoco permiten identificar trayectorias individuales ni atribuir los cambios a una causa única.
- La simulación no predice la PaCO₂ ni propone ajustes de tratamiento. Los dos extremos son descomposiciones aritméticas del mismo aumento de presión.

## Reproducir la verificación

[El verificador](verificar.py) usa Python 3.10 o posterior y la biblioteca estándar. [El resultado](contraste.json) separa `estudio.datos_publicados`, `calculo_descriptivo.datos_derivados` y `ejemplo_idealizado.extremos_simulados`. Las operaciones se realizan con decimales antes de escribir el JSON. El campo `diferencia_frente_T2` resta las medias de T2 a cada valor simulado.

```powershell
python -B verificar.py
python -B verificar.py --sin-xml
python -B pruebas.py
```

La primera orden compara la tabla y el resultado con la edición revisada. Si hay un documento JATS en `../PMC7224081.xml`, comprueba además el DOI, el identificador de PubMed Central, las etiquetas, los cuatro tiempos, las unidades, el grupo, las doce medias y las doce desviaciones. La segunda permite comprobar la integridad de la transcripción y de los cálculos cuando el documento no está presente. [Las pruebas](pruebas.py) también alteran datos en memoria para comprobar que se detecten transcripciones incorrectas.

Se puede indicar una copia local del artículo mediante `--xml RUTA`. Solo `--guardar` regenera `contraste.json` y requiere ese cotejo. El paquete consta de siete archivos. El artículo completo queda fuera de la distribución.

## Cotejo de la lección y el motor

El [informe de relojes](relojes.json) separa tres escalas de tiempo. Los minutos de la publicación indican cuándo se midieron los datos. Los 328,875 segundos del relato fijan los inicios de las 32 frases. Cada ciclo visual de 4,5 segundos ilustra una respiración. Tanto el perfil de presión durante la pausa como la expansión y la posición del diafragma son esquemas. Las cuatro parejas de medias se presentan como mediciones discretas.

El [cotejo externo](cotejar_motor.py) lee los literales de `abdomen.py` sin ejecutarlo, comprueba el guion, las fichas, los focos y la duración de `abdomen.json` y compara las 24 cifras de `AstraPresionAbdominal.h` con la transcripción. También verifica las referencias temporales, las unidades y los enlaces de las dos tablas en `AstraOperacionAbdomen.cpp`. Si existen las 32 tomas individuales y las pistas del relato y de la aplicación, comprueba sus huellas y el número de muestras. La edición definitiva suma 7.893 cuadros a 24 por segundo, con 24.000 muestras por segundo en el original y 22.050 en la aplicación.

```powershell
python -B cotejar_motor.py
python -B cotejar_motor.py --nativo
```

La segunda orden compila en una carpeta temporal las funciones de cálculo y el manejo de los mandos. Requiere `g++` o `clang++` con C++17. Sustituye las operaciones de ventana y audio por objetos de prueba. Contrasta 17 campos en 8.053 instantes, incluidos todos los cuadros y las fronteras de frase. También verifica 10.201 repartos de presión y 64 pruebas de toma de control y regreso. El índice 16 inicia el reloj del experimento en otro plano. Tras el retorno del índice 19 el segundo ensayo comienza en fase cero, y en 22 el paso a T2 conserva la fase respiratoria. Las pruebas comprueban las fórmulas y la continuidad temporal. La revisión visual del renderizado se realiza aparte.

En la publicación se puede indicar la raíz del proyecto con `--raiz RUTA`. Las rutas previstas son `Documentacion/Operacion/abdomen.py`, `Content/Datos/Astra/operacion/abdomen.json` y los dos archivos de código en `Source/BodyDesign`. Se comprueba `Content/Datos/Astra/by_abdomen.pcm` si está disponible. Es optativo incluir `pistas/abdomen.s16le` y las tomas de `locucion/` en el directorio de la documentación. El modo `--guardar` de este segundo programa solo renueva `relojes.json` cuando pasa el contraste nativo.

Fuente primaria de los datos de F7, Sümer y colaboradores, *Obesity Surgery* 30 (2020), [doi:10.1007/s11695-020-04551-y](https://doi.org/10.1007/s11695-020-04551-y).
