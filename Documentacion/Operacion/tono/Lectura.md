# Espasmo de la mamaria y relajación del músculo liso

## Integración

Copiar únicamente `AstraTonoVascular.h` y `AstraTonoVascular.cpp` al módulo BodyDesign. El archivo de implementación contiene las coordenadas extraídas de tres depósitos experimentales. El ejecutable funciona sin esos depósitos, sin scripts de preparación y sin conexión.

```cpp
// El anfitrión ya hizo E.Inicia().
AstraTonoVascular::Construir(E, Fase, U, Segundos,
    cam.Punto, cam.Alto, cam.Giro, cam.Elev);
```

El argumento `U` recorre [0, 1] en **cada fase** y se puede arrastrar o repetir. `Segundos` solo altera ligeramente la textura de la sangre. El tono, la posición de la cámara y el estado de la vía se recuperan de U. Las vistas moleculares cambian por corte en 0,24 y 0,72. Conservar esos cortes y evitar interpolar la cámara de un depósito al siguiente. Cámara en centímetros y grados para el panel izquierdo de proporción 1,15 a 1. El anfitrión proyecta los rótulos y realiza la ampliación microscópica habitual de `CEstudio`.

## Recorrido y voz sugerida

| Fase | U | Referencia visual | Texto para la voz |
|---|---|---|---|
| 0 | 0–0,21 | Extremo del injerto en sección. Interior rojo, pared gruesa y adventicia periférica. | La arteria mamaria tiene una abertura por la que pasa la sangre. Esta abertura se llama luz. En un espasmo se estrecha porque se contrae la pared. |
| 0 | 0,21–0,40 | La cámara se acerca a la parte superior del anillo. | Entre el revestimiento interno y la cubierta externa se encuentra la capa media. |
| 0 | 0,40–0,74 | Células rosadas en dirección circunferencial. Banda elástica entre la íntima y la media. | Las células de músculo liso rodean la luz. Cuando se contraen, reducen el espacio que queda para la sangre. |
| 0 | 0,74–1 | Célula destacada en ámbar. Núcleo central morado. | Mirá una de esas células. Es alargada, tiene el núcleo en el centro y puede cambiar de tensión. |
| 1 | 0–0,24 | Nitroglicerina dentro del sitio de unión de ALDH2. | La célula transforma la nitroglicerina. Una de las enzimas que participa se llama ALDH2. Este proceso puede generar una señal de óxido nítrico. |
| 1 | 0,24–0,34 | Vista amplia de la guanilato ciclasa soluble y acercamiento al hemo. | Una segunda enzima recibe la señal. Es la guanilato ciclasa soluble. |
| 1 | 0,34–0,46 | Dos esferas representan al NO que se acerca al hierro del hemo. | El óxido nítrico, o NO, se une al hierro de un grupo llamado hemo. Así se activa la enzima. |
| 1 | 0,46–0,55 | Retroceso hasta reconocer la misma proteína y su otro extremo. | La señal llega a una región de la misma enzima donde se fabrica un mensajero. |
| 1 | 0,55–0,72 | Análogo del GTP y magnesio en el sitio catalítico. | Allí, la enzima convierte el GTP en GMP cíclico, o GMPc. Para estudiar ese sitio, los investigadores usaron una molécula parecida al GTP. |
| 1 | 0,72–0,79 | GMPc ligado a una región reguladora de la proteína cinasa G. | El GMPc se une a otra proteína, la cinasa G, también llamada PKG. |
| 1 | 0,79–1 | Dos dominios de unión al GMPc en el mismo fragmento regulador. | Al activarse, la PKG favorece la relajación del músculo liso. |
| 2 | 0–0,19 | Regreso a la misma célula ámbar que empieza a alargarse. | Volvamos a la pared. Al disminuir la tensión muscular, esta célula puede alargarse. |
| 2 | 0,19–0,32 | La cámara se aleja de la célula y su núcleo. | El cambio ocurre en muchas células dispuestas alrededor del vaso. |
| 2 | 0,32–0,58 | Se distingue de nuevo el borde interno de la media. | La pared se distiende y aumenta el espacio por el que puede pasar la sangre. |
| 2 | 0,58–0,73 | Vuelta al corte oblicuo inicial. | En este esquema se ve cómo se ensancha la luz del injerto. |
| 2 | 0,73–1 | Misma perspectiva y escala que al comienzo. | En el caso que publicaron Vyas y sus colaboradores, el alivio fue temporal. El espasmo reapareció. |

La segunda vista requiere tiempo para distinguir los extremos de la ciclasa. Si se usa un control por frases, conviene mapear cada frase a su intervalo de U en vez de asignar el mismo tiempo a todas. El guion es opcional y no modifica la narración de la aplicación.

## Base y límites de la representación

- [Vyas y colaboradores, Cureus, 2020](https://doi.org/10.7759/cureus.7045) describen espasmo del injerto de mamaria izquierda y alivio temporal tras nitroglicerina. El corte arterial es un esquema independiente del caso. No utiliza dimensiones del paciente, dosis, estimaciones de caudal ni predicciones sobre la duración de la respuesta.
- La [histología de la arteria mamaria interna](https://pmc.ncbi.nlm.nih.gov/articles/PMC13323918/) incluye músculo liso y láminas elásticas. Se exagera el relieve de células y núcleos para poder leerlos sobre la sección. Cada estrato del modelo conserva su área transversal por unidad de longitud al distenderse. Es una simplificación geométrica. La superficie roja representa sangre en la luz y conserva el borde abierto.
- [4FR8, RCSB PDB](https://www.rcsb.org/structure/4FR8) aporta una subunidad A de una variante experimental de ALDH2 humana, con tres mutaciones y nitroglicerina TNG en el sitio activo. La [bioactivación de la nitroglicerina](https://pmc.ncbi.nlm.nih.gov/articles/PMC2440601/) se resume como una vía que contribuye a la señal de NO. No se presupone una conversión directa, exclusiva ni estequiométrica de nitroglicerina a NO.
- [6JT2, RCSB PDB](https://www.rcsb.org/structure/6JT2) aporta las cadenas alfa y beta de la guanilato ciclasa soluble humana activada, el grupo hemo, el análogo de GTP G2P y dos iones magnesio. Se abre una ventana de observación en las cintas que tapan los sitios de interés. El par de esferas azul y roja que se acerca al hierro es una ilustración de la [señal de NO y activación de la ciclasa](https://pubmed.ncbi.nlm.nih.gov/11937497/). El depósito carece de coordenadas para ese NO. La animación omite la transición conformacional completa.
- [4Z07, RCSB PDB](https://www.rcsb.org/structure/4Z07) aporta la cadena A del fragmento regulador de PKG I beta con dos sitios de unión ocupados por GMPc. Se presenta el producto en un experimento distinto. [La vía GMPc y PKG](https://pubmed.ncbi.nlm.nih.gov/21755266/) favorece la relajación del músculo liso vascular. Se omiten los efectores situados aguas abajo.
- Las cintas se interpolan sobre la traza de carbonos alfa y se interrumpen entre cadenas y donde faltan residuos. Las moléculas pequeñas usan los átomos y enlaces del depósito, con radios gráficos, sin hidrógenos explícitos. Los colores distinguen carbono en crema, nitrógeno en azul, oxígeno en rojo, fósforo en ámbar, hierro en naranja y magnesio en verde. Los tres depósitos tienen encuadres independientes. La sucesión explica relaciones entre estructuras y carece de una escala temporal experimental.

## Control

`control/prueba.cpp` usa un sustituto de dibujo local y una proyección de inspección, sin Unreal. En 303 estados de las tres fases se comprobaron los índices de caras, los vectores normales, la finitud de los vértices, la escala, los márgenes y la separación de 851 anclas. La distancia mínima a un borde fue del 8,71 % de la dimensión correspondiente. La distancia mínima entre anclas fue del 8,21 % en coordenadas normalizadas. El control radial barrió 101 estados, 360 ángulos y diez estratos. `control/anclas.cpp` repite la proyección de las anclas moleculares con tres combinaciones de focal y desplazamiento lateral y comprueba su profundidad frente a la superficie visible.

Las hojas `control/revision0.png`, `control/revision1.png` y `control/revision2.png` muestran el marcado de control. El texto en el margen es la leyenda de los puntos de verificación. La iluminación y la tipografía finales dependen del anfitrión y quedan pendientes de revisión en Unreal.

```powershell
g++ -Icontrol -std=c++17 -O2 -Wall -Wextra -Wshadow -pedantic '-DPI=3.14159265f' control/prueba.cpp -o control/prueba.exe
.\control\prueba.exe todo | Set-Content -Encoding utf8 control/registro.txt
python -B control/hojas.py
g++ -Icontrol -std=c++17 -O2 -Wall -Wextra -Wshadow -pedantic '-DPI=3.14159265f' control/anclas.cpp -o control/anclas.exe
.\control\anclas.exe
```

`control/preparar.py` regenera los datos PDB embebidos con NumPy. Puede leer las copias locales o descargarlas de RCSB si faltan. `control/fuentes.txt` registra la huella SHA-256 de las entradas usadas. La regeneración es opcional y no se ejecuta al compilar.
