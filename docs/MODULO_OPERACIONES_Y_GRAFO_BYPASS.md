# Módulo de Operaciones Quirúrgicas y Grafo Causal de Dependencias (`Operación · Un Puente para el Corazón`)

## 1. Arquitectura de un Procedimiento Quirúrgico Gobernado por Grafo

En **Body Design ASTRA**, una operación quirúrgica no es una animación lineal cerrada: es un **grafo dirigido de etapas clínicas y contratos fisiológicos** (`Documentacion/Operacion/contrato/pasos.json`, validado contra `contrato.schema.json` e implementado en C++ bajo `Source/BodyDesign/AstraOperacion*.cpp`, `AstraCircuitoPuente.h`, `AstraOrganosEnRed.h` y `AstraRelacionesRed.h`).

El caso insignia implementado en la edición `1.3.0` —y filmado íntegramente desde el motor en el documental **`Operación · Un puente para el corazón.mp4` (`39 min 39 s`, 45 capítulos)**— modela un **bypass coronario sin circulación extracorpórea (*off-pump CABG*)** conectando la **arteria torácica interna izquierda (`LITA` / mamaria interna)** con la **arteria coronaria descendente anterior (`DA`)** sobre un corazón que sigue latiendo.

### El Contrato Invariante de 8 Fases por Procedimiento
Siguiendo la metodología de `Guiones/skills/realidad-aumentada-por-escalas/references/paso-procedural.md`, cada etapa del grafo quirúrgico cumple ocho reglas:
1. **Ubicar**: Abre el mismo organismo en la región exacta del paso previo, mostrando lateralidad, estructuras vecinas, soportes, entradas y salidas.
2. **Definir el objetivo y guardar retorno**: Declara qué recibe de la etapa previa y apila una instantánea completa (`cámara`, `reloj`, `selección`, `parámetros` y `traza de referencia`) antes de intervenir.
3. **Animar el proceso estándar y el instrumental**: Representa en 3D la maniobra anatómica, el instrumento real (sonda transesofágica, separador esternal, estabilizador epicárdico, portaagujas y sutura vascular, sonda ultrasónica TTFM, drenaje mediastínico) y las estructuras nobles protegidas (como los nervios frénicos junto al pericardio).
4. **Medir desde el sensor físico**: Sitúa la fuente de la señal (ultrasonido ETE, tiempo de coagulación activado ACT, tiempo de tránsito ultrasónico TTFM, presión invasiva) diferenciando el **valor físico real en el vaso** de la **lectura reportada por el instrumento** (que puede quedar en estado `desconocido` si se pierde el acoplamiento acústico).
5. **Entregar al resto del organismo**: Propaga la salida local hacia los demás sistemas (corazón, circulación pulmonar, perfusión renal, oxigenación tisular) únicamente a través de vías anatómicas identificadas.
6. **Explorar desvíos opcionales (complicaciones e hipótesis)**: Desde los nodos críticos nacen **10 ramas alternativas** que permiten estudiar fallos de ventana ecográfica, pérdida de señal del sensor, competencia de flujo nativo, robo subclavio, espasmo del injerto o repercusión multiorgánica sin convertir la complicación en un paso forzoso.
7. **Rebobinar y comparar (`R`)**: Restaura el instante exacto guardado, superpone la traza alterada sobre la basal con los mismos ejes y permite variar una sola variable por ensayo.
8. **Comprobar frente a evidencia publicada (`C`) y continuar**: Contrasta el cálculo con figuras clínicas reales y cohortes quirúrgicas publicadas antes de avanzar al cierre y seguimiento postoperatorio.

---

## 2. Mapa Completo del Grafo de Navegación Quirúrgica (45 Capítulos: 26 Principales + 10 Ramas Alternativas)

```mermaid
flowchart LR
    subgraph G1["1. Localizar y Examinar (01–09)"]
        P01["01–03: Territorio DA y Monitoreo"] --> P04["04–05: Esófago y Sonda ETE"]
        P04 -. "Desvío 01" .-> A01["06: Plano sin identificar"]
        A01 -.-> P07["07–08: Haz ETE y Contracción"]
        P04 --> P07
        P07 -. "Desvío 02" .-> A02["09: Hipocinesia regional"]
    end

    subgraph G2["2. Acceder y Reconectar (10–21)"]
        P07 --> P10["10–13: Esternotomía y Separador"]
        P10 --> P14["14–16: Movilización LITA y Pericardio"]
        P14 --> P17["17: Heparina, ACT y Cristal PDB 1TB6"]
        P17 --> P18["18–21: Estabilizador, Anastomosis LITA→DA y Dos Vías"]
    end

    subgraph G3["3. Comprobar Caudal y Evidencia (22–33)"]
        P18 --> P22["22: Sonda Ultrasónica TTFM"]
        P22 -. "Desvío 03" .-> A03["23: Sensor pierde señal (estado desconocido)"]
        P22 --> P24["24: Lectura Pulsátil del Injerto"]
        P24 -. "Desvío 04" .-> A04["25: Caída de presión e inversión"]
        P24 -. "Desvío 05" .-> A05["26: Competencia con coronaria nativa"]
        P24 -. "Desvío 06" .-> A06["27: Resistencia elevada en puente"]
        P24 -. "Desvío 07" .-> A07["28–29: Cohortes Halfwerk (n=50) y REQUEST (n=212)"]
        P24 -. "Desvío 08" .-> A08["30–31: Caso Gong (robo subclavio -15 → +49 mL/min)"]
        P24 --> P32["32–33: Reevaluación ETE y Balance/Protamina"]
    end

    subgraph G4["4. Recuperar, Farmacología y Multiórgano (34–45)"]
        P32 --> P34["34–35: Cierre Esternal, Drenaje y UCI"]
        P34 -. "Desvío 09 (Vyas + PDB)" .-> A09["36–41: Espasmo LITA → Músculo Liso → NO/sGC (6JT2)/PKG → Angiografía"]
        P34 -. "Desvío 10 (Sistémico)" .-> A10["42–44: Gasto Cardíaco → Venas Pulmonares → Perfusión Renal"]
        P34 --> P45["45: Seguimiento Ambulatorio"]
    end
```

---

## 3. El Grafo Causal Interactivo de 15 Cifras (`Laboratorio de Conexiones`: `F5`, `F6`, `F7` y `F8`)

Desde cualquier etapa del bypass, pulsar **`F5`** abre el **Laboratorio de Conexiones** (`AstraRelacionesRed.h`, `AstraExplicarCifra.inl`, `AstraCircuitoPuente.h`, `AstraOrganosEnRed.h`), donde el estudiante inspecciona y manipula en tiempo real el grafo matemático que gobierna el injerto y la circulación sistémica:

![Exploración interactiva del grafo de 15 cifras y ley de Poiseuille en el injerto](imagenes/07_grafo_dependencias_conexiones_poiseuille.png)

### Inspección Topológica Instantánea por Colores
Al pasar el cursor o fijar cualquiera de las **15 celdas cuantitativas** del tablero:
- **Ámbar**: Magnitud seleccionada actualmente (mostrando al pie su ecuación exacta, unidades y límites de validez).
- **Azul**: Variables aguas arriba que alimentan directamente su cálculo (*entradas causales*).
- **Verde**: Variables aguas abajo que cambiarán como consecuencia (*dependientes causales*).

### Dos Modos Físicos Contrastables Sin Ciclos Algebraicos Artificiales
1. **Modo de Variables Independientes (`F5`)**:
   - Permite aislar un efecto local manteniendo fijas la presión arterial media ($95\text{ mmHg}$), la presión venosa central ($6,0\text{ mmHg}$) y el volumen sistólico ($70\text{ mL}$).
   - Al reducir el radio del conducto al $50\%$, el grafo aplica la conductancia laminar relativa $(r / r_0)^4$ (ley de Hagen-Poiseuille), mostrando cómo cae el caudal del injerto ($35,5 \to 22,5\text{ mL/min}$) mientras la vía coronaria nativa compensa parcialmente ($13,3 \to 21,1\text{ mL/min}$) y qué informa el sensor TTFM si el acoplamiento acústico está activo o interrumpido.
2. **Modo de Circulación Cerrada Vinculada al Latido en 8 Compartimentos (`F6` — `AstraOrganosEnRed.h`)**:
   - Conecta el ventrículo izquierdo elastante con ocho compartimentos vasculares en lazo cerrado.
   - **Resolución causal estricta**: Dentro de cada paso temporal $\Delta t$, el grafo se evalúa en orden topológico usando estados ya comprometidos, y la realimentación venosa/pulmonar entra en el estado acumulado de $\Delta t_{k+1}$, eliminando dependencias circulares instantáneas.
   - Al reducir la contractilidad ventricular, las presiones arteriales, el volumen expulsado, el retorno por las venas pulmonares (`Media art. pulmonar`), la entrega global de $\text{O}_2$ (`mL/min`) y el gradiente de presión renal emergen como resultados acoplados del cálculo.
   - Además, la dirección causal de la última fila se invierte de forma explícita: mientras en `F5` se fija la resistencia pulmonar en unidades Wood (`UW`) para deducir la presión pulmonar, en `F6` la simulación obtiene presiones y gasto pulmonar del latido y estima a partir de ellos la resistencia efectiva.
3. **Acoplamiento Toraco-Abdominal (`F7`) y Prácticas Predictivas (`F8`)**:
   - `F7` extiende exactamente el mismo contrato causal a una cirugía laparoscópica abdominal con neumoperitoneo, permitiendo contrastar cómo la presión intraabdominal desplaza el diafragma y modifica las presiones pico y meseta del ventilador mecánico.
   - `F8` presenta **9 ejercicios de predicción a ciegas** (`bypass practica 1..9`): el usuario debe anticipar si una magnitud subirá, se mantendrá o bajará —o discriminar entre fallo de sensor y obstrucción real— antes de ejecutar el paso de simulación.

![Acoplamiento del retorno venoso pulmonar, gasto cardíaco, entrega de oxígeno y gradiente renal](imagenes/08_grafo_dependencias_pulmon_corazon_rinon.png)

---

## 4. Puente Directo entre Quirófano, Biología Molecular y Evidencia Clínica Publicada

Lo que hace único al módulo quirúrgico de **Body Design ASTRA** es que **no detiene la explicación en la tubería hidráulica**:

1. **Anticoagulación Intraoperatoria → Cristal `PDB 1TB6` (`Cap. 17 · bypass heparina`)**:
   - Pasa del monitor quirúrgico de Tiempo de Coagulación Activado (ACT, detector magnético) directamente a la estructura cristalográfica por difracción de rayos X a `2,5 Å` (`Li et al., 2004, PDB 1TB6`), mostrando cómo la cadena oligosacárida acerca la **antitrombina** a la **trombina** e indicando con rigor que el factor Xa es otra diana clave fuera de ese cristal.
2. **Espasmo Postoperatorio de la Mamaria → Célula Muscular Lisa → Vía `NO → sGC → cGMP → PKG` (`Caps. 36–41 · bypass espasmo / bypass moleculas`)**:
   - Parte del caso angiográfico real de **Vyas et al.** (espasmo difuso del injerto LITA), corta la pared arterial para exponer la túnica media de músculo liso, entra a la bioactivación de la nitroglicerina (`ALDH2`, `PDB 4FR8`), enfoca la entrada del óxido nítrico al hierro del grupo hemo en la **guanilato ciclasa soluble humana (`PDB 6JT2`, crio-EM `3,80 Å`)** y la activación de `PKG` (`PDB 4Z07`), y regresa a la angiografía de control tras vasodilatación.
3. **Validación Honesta Frente a Cohortes Reales (`Caps. 28–31 · Halfwerk, REQUEST y Gong`)**:
   - En `bypass mediciones` (**Halfwerk et al.**, $n = 50$ mediciones pareadas con vía nativa abierta vs. pinzada), el circuito reproduce exactamente las medianas de caudal ($20$ y $30\text{ mL/min}$), pero **muestra abiertamente dónde discrepa**: el índice de pulsatilidad (`PI`) del modelo básico es $1,39$ frente a la mediana clínica de $3,0$, enseñando cómo la compresión sistólica intramiocárdica explica el tramo negativo diastólico/sistólico.
   - En `bypass externa` (**registro multicéntrico REQUEST**, $n = 212$ injertos), somete el ajuste anterior sin re-calibrar a otra población independiente ($20\text{ mL/min}$ calculados vs. $26\text{ mL/min}$ publicados), enseñando la diferencia entre ajuste (*fitting*) y validación externa.
   - En `bypass inversion` y `bypass relectura` (**Gong et al.**), reconstruye un robo coronario-subclavio real con flujo medio invertido de $-15\text{ mL/min}$ en la mamaria restaurado a $+49\text{ mL/min}$ tras revascularización con injerto en `Y` de vena safena.

---

## 5. Películas Incluidas en `body-design-astra-video-operacion-bypass.zip`

Al ejecutar `.\Preparar.cmd`, quedan descargadas y verificadas por `SHA-256` en `Videos/Bypass_Coronario/` las tres películas completas grabadas nativamente desde Unreal Engine 5.9 junto con sus subtítulos `.srt`, guía visual PDF de 52 MB y tablas CSV/JSON de control cuadro a cuadro:

1. **`Operacion_Un_puente_para_el_corazon.mp4`** (`39:39`, `713.8 MB`): Recorrido quirúrgico integral por los 45 capítulos y los 10 desvíos clínicos/moleculares.
2. **`Conexiones_Un_experimento_en_el_corazon.mp4`** (`71.8 MB`): Demostración guiada del grafo causal de 15 cifras, competencia entre vías y ley de cuarta potencia del radio.
3. **`Conexiones_Una_lectura_dos_estados_del_corazon.mp4`** (`61.4 MB`): Circulación cerrada vinculada al latido (`F6`) y respuesta hemodinámica en pulmón y riñón.
