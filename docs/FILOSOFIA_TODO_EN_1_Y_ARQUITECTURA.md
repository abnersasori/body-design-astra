# Filosofía de Diseño «Todo en 1» y Arquitectura Multiescala de Body Design ASTRA

## 1. El Problema que Resuelve: Por Qué No Separar lo que en el Cuerpo Ocurre Unido

En la enseñanza biomédica y en el software científico habitual, el conocimiento sobre el ser humano suele fragmentarse en compartimentos aislados:
1. Un **atlas anatómico 3D** muestra huesos, vasos y órganos estáticos sin ecuaciones de flujo ni metabolismo.
2. Un **simulador fisiológico** resuelve ecuaciones diferenciales o circuitos de parámetros concentrados sobre diagramas abstractos desconectados de la geometría real.
3. Un **libro de patología o imagen clínica** enseña cortes histológicos, ecografías, tomografías (TC) o resonancias (RM) sin indicar desde qué coordenada exacta del órgano se adquirió el haz ni cuáles son sus límites físicos.
4. Un **compendio de farmacología** lista dosis, dianas y ensayos clínicos sin mostrar la cavidad tridimensional de la proteína ni qué cambia aguas abajo en la presión o el intercambio gaseoso del órgano.
5. Un **visor de biología celular y molecular** exhibe ribosomas, mitocondrias o cristales del *Protein Data Bank* (PDB) flotando en el vacío, desconectados del tejido que los sintetiza y del síntoma clínico que produce su alteración.

**Body Design ASTRA** nace de la tesis opuesta —**la filosofía de integración teórica «Todo en 1»**:

> *Un síntoma clínico, una imagen diagnóstica, una maniobra quirúrgica, el efecto de un fármaco y el plegamiento o síntesis de una proteína no pertenecen a mundos distintos: son lecturas a diferente escala espacial y temporal del mismo organismo físico.*

Cuando un estudiante, médico, ingeniero biomédico o agente explora cualquier estructura en **Body Design ASTRA**, debe poder responder sin cambiar de ventana ni perder su referencia espacial cinco preguntas encadenadas:
1. **¿Dónde está y qué lo sostiene?** *(Anatomía macroscópica, relaciones vecinas, lateralidad y correspondencia con TC/RM real).*
2. **¿Qué entra, qué sale y qué trabajo realiza?** *(Fisiología cuantitativa, balances de masa/energía, hemodinámica y biofísica).*
3. **¿Qué maquinaria celular y qué proteínas lo hacen posible?** *(Biología celular, expresión genética, síntesis, plegamiento, canales, bombas y motores moleculares).*
4. **¿Cómo falla y cómo se distingue esa falla de otra parecida?** *(Fisiopatología, semiología instrumental y diagnóstico diferencial).*
5. **¿Dónde interviene el tratamiento o la cirugía, y cómo se averiguó?** *(Farmacología estructural, grafos de procedimientos quirúrgicos y lectura crítica de cohortes y ensayos clínicos).*

---

## 2. El «Tesseracto» de Navegación Contextual en una Sola Ventana

En la arquitectura del software (`Source/BodyDesign/AstraPantalla.cpp`, `AstraAtlas.cpp`, `AstraControles.cpp`, `AstraRutas.cpp`), el concepto de **«Tesseracto»** define múltiples entradas ortogonales sobre **el mismo territorio anatómico activo** dentro de una única ventana nativa de Unreal Engine 5.9 (sin páginas externas ni ventanas emergentes desconectadas):

```mermaid
flowchart TD
    A["Territorio Anatómico Activo en 3D<br/>(Órgano, Vaso, Lado y Vecindad Conservados)"] --> B["Anatomía y Diagnóstico por Imagen<br/>(Cortes TC s0667, Cine-RM 3T, Ecografía, Micro-TC, OCT)"]
    A --> C["Fisiología y Biofísica Cuantitativa<br/>(Presión, Caudal Poiseuille r⁴, Difusión O₂/CO₂, pH, ECG)"]
    C --> D["Biología Celular y Síntesis de Proteínas<br/>(Transcripción → Traducción → Plegamiento → Transporte → ATP Sintasa / Miosina)"]
    A --> E["Patología y Mecanismo de Lesión<br/>(Isquemia, Trombosis, Broncoespasmo, Anemia Falciforme HbS, Reflujo, Edema)"]
    D --> F["Farmacología Molecular en Sitio Activo<br/>(Cristales PDB Rayos X / Crio-EM + Ensayos Clínicos)"]
    E --> F
    E --> G["Módulo de Operaciones por Grafo de Dependencias<br/>(45 Etapas Quirúrgicas + Laboratorio Causal Conexiones F5/F6/F7)"]
    F --> G
```

### Reglas de Invariancia del Tesseracto
- **Conservación del territorio**: Al alternar entre *Anatomía*, *Funcionamiento*, *Diagnóstico*, *Patologías*, *Farmacología* u *Operación*, el sistema conserva el órgano, el lado (izquierdo/derecho), la orientación del paciente y la pila de retorno (`F2` / `Esc` / `R`).
- **Continuidad de escala tipo *Google Earth* por anclas reales (`AstraAnclas.cpp`, `AstraViaPulmon.cpp`, `AstraViaCardio.cpp`, `AstraViaMusculo.cpp`, `AstraViaRenal.cpp`)**:
  - Primero se sitúa el órgano en su vecindad.
  - Al aislarlo, se conserva **su misma malla 3D** con sus vasos de entrada y salida visibles.
  - Se marca explícitamente la línea de corte sobre ese volumen y la cámara desciende manteniendo un ancla visual al pasar de **órgano → fascículo/lobulillo → lecho capilar → endotelio/intersticio/membrana celular → organelo (mitocondria, sarcómero, ribosoma) → estructura atómica de la proteína**.
  - Cuando cambia la procedencia geométrica (por ejemplo, de una malla segmentada por TC a una criomicroscopía electrónica resuelta a `3,8 Å`), la interfaz declara explícitamente el salto de escala y la técnica experimental, sin fingir continuidad celular individual donde la ciencia no la midió.
- **Sincronía estricta voz-fenómeno («ver lo que se escucha cuando se escucha»)**: Si la explicación dice *«se abre la válvula»*, la cámara enfoca las valvas separándose junto a las curvas de presión pertinentes; si dice *«aquí se une el oxígeno»*, llega hasta el átomo de hierro ($\text{Fe}^{2+}$) del grupo hemo (`1,83 Å` en mioglobina `1MBO`).

---

## 3. Las Cinco Capas Científicas Enlazadas en Código C++

### Capa 1 — Anatomía Macroscópica e Imagen Médica Cuantitativa
- **Módulos C++**: `AstraInventario.cpp`, `AstraVolumen.cpp`, `AstraFormas.cpp`, `AstraMicroTC.cpp`, `AstraEcografia.cpp`, `AstraCineRM.cpp`, `AstraResonancia.cpp`.
- **Qué integra**: Más de dos mil estructuras anatómicas (`BodyParts3D` + `HuBMAP`) contrastadas directamente en pantalla contra adquisiciones clínicas reales (`TotalSegmentator` TC `s0667`/`s0187` con cálculo en vivo de **coeficiente de Dice** y distancia superficial percentil 95, cine-RM cardíaca bSSFP 3T de 25 fases para medir fracción de eyección ventricular, micro-TC alveolar humana y ecografía con posición 3D del transductor).

![Comparación cuantitativa entre el atlas anatómico y la segmentación de tomografía computarizada](imagenes/16_anatomia_comparacion_atlas_vs_tc_dice.png)

### Capa 2 — Fisiología de Sistemas y Biofísica
- **Módulos C++**: `AstraModelo.h`, `Circulacion.cpp`, `Sangre.h`, `AstraLatido.cpp`, `AstraContenidoO2.cpp`, `AstraBohr.h`, `AstraBicarbonato.h`, `AstraContraccion.cpp`.
- **Qué integra**: Impulso eléctrico cardíaco, acoplamiento excitación-contracción ($\text{Ca}^{2+}$ en la díada y el sarcómero), curvas presión-volumen, transporte convectivo vs. difusivo de $\text{O}_2$, efecto Bohr, regulación ácido-base acoplada entre pulmón y riñón ($\text{CO}_2 / \text{HCO}_3^-$), filtración glomerular a través de podocitos y cinemática musculoesquelética con costo metabólico de marcha (`Caminar/`).

### Capa 3 — Biología Celular, Bioenergética y Síntesis/Forma de las Proteínas
- **Módulos C++**: `AstraBiologia.h`, `AstraKrebs.cpp`, `AstraRotacion.cpp`, `AstraCicloATPasa.cpp`, `AstraMotorMiosina.cpp`, `AstraNutrientes.cpp`, `AstraHemoglobina.cpp`, `AstraCompararMioglobina.cpp`, `AstraCanalCardiaco.cpp`, `AstraCanalENaC.inl`, `AstraXenium.cpp`.
- **Qué integra**:
  - **De la información genética a la proteína funcional**: Al estudiar cualquier canal, enzima, receptor o transportador (`GLUT4`, `ENaC`, `OCT1`, hemoglobina A vs. hemoglobina S falciforme, bomba $\text{H}^+/\text{K}^+$-ATPasa, miosina, factor Xa, antitrombina), el sistema ubica la célula que la sintetiza, la ruta **transcripción → traducción → plegamiento tridimensional → ensamblaje de subunidades y cofactores (como el grupo hemo) → transporte a membrana o citosol**.
  - **Contraste riguroso entre estructura experimental y predicción (`AlphaFold`)**: El módulo `AstraCompararMioglobina.cpp` superpone cristales de difracción de rayos X (`PDB 1MBO` con grupo hemo y $\text{O}_2$ resuelto) frente a predicciones de secuencia sola, mostrando qué cofactores faltan en la predicción *apo* y separando protonación reversible por pH, cambios alostéricos de afinidad y desnaturalización térmica.
  - **Motores moleculares y conversión de energía**: En la fibra muscular y el cardiomiocito, sigue el piruvato y el ciclo de Krebs en la matriz mitocondrial, la cadena respiratoria, el gradiente electroquímico de protones y la rotación mecánica del anillo $c$ de la **ATP sintasa (`PDB 8H9V / 8H9U`)**, conectando ese ATP recién sintetizado con el golpe de fuerza del brazo de palanca de la miosina y la bomba SERCA de calcio.

![Ruta integrada de forma, síntesis y estabilidad de proteínas](imagenes/15_ruta_forma_y_sintesis_de_proteinas.png)

![Rotor molecular de la ATP sintasa mitocondrial](imagenes/11_biologia_celular_rotor_atp_sintasa_8H9V.png)

### Capa 4 — Patología y Farmacología Molecular Vinculadas a Evidencia Clínica
- **Módulos C++**: `AstraClinica.cpp`, `AstraEstudioClinico.cpp`, `AstraSitio.cpp`, `AstraGastrico.cpp`, `AstraFibrina.cpp`, `AstraLectorClinico.cpp`.
- **Qué integra**: Cada clase fisiológica se enlaza mediante `Guiones/puentes_atlas.py` y `vinculos.txt` con su alteración patológica (`fx_*`), el sitio atómico del fármaco y la lectura crítica de los ensayos clínicos:
  - **Secreción ácida y reflujo**: Célula parietal → bomba de protones $\text{H}^+/\text{K}^+$-ATPasa (`PDB 6JXH`) → activación ácida del **omeprazol** y enlace covalente en `Cys813 / Cys892` → registro de impedancia-pH de 24 horas.
  - **Trombosis, infarto y embolia pulmonar**: Rotura de placa coronaria vista por **OCT intravascular real** → cascada de trombina y malla de fibrina → inhibición selectiva de la cavidad del **Factor Xa humano por apixabán (`PDB 2P16`)** o potenciación de **antitrombina por heparina (`PDB 1TB6`)** → contraste entre inhibir el crecimiento del trombo y disolver uno existente.
  - **Vía aérea y broncoespasmo**: Epitelio bronquial, moco e inflamación → receptor $\beta_2$-adrenérgico y **salbutamol** → distinción explícita entre relajar el músculo liso bronquial y resolver el tapón mucoso o el edema en bronquitis aguda.
  - **Nefrona y hemodinámica renal**: Arteriolas aferente/eferente, barrera podocitaria, proteinuria, glucosuria y acción del **losartán**.

### Capa 5 — Honestidad Epistemológica e Inteligencia Semántica Local (`Coordinacion/`)
- **Separación estricta entre dato medido y cálculo**: La interfaz divide sistemáticamente la pantalla entre el modelo 3D (izquierda) y la observación o gráfica (derecha), etiquetando siempre procedencia, tamaño muestral ($n$), unidades, incertidumbre y **límites de la evidencia** (qué partes son cristal experimental, cuáles interpolación didáctica y qué preguntas clínicas quedan abiertas).
- **Motor Semántico y GraphRAG 100% Local (`Coordinacion/`)**:
  - Incluye un entorno Python portable (`Coordinacion/motor/python.exe`), tres modelos **ONNX cuantizados AVX2** (`modelo/model_quint8_avx2.onnx`, `busqueda/pesos.onnx`, `cruce/pesos.onnx`) y dos grafos relacionales en SQLite (`atlas.sqlite3` y `CardioGrafo/cardio.sqlite3`).
  - Permite consultar con `F4` en lenguaje natural por significado biomédico (no por simple coincidencia de palabras), recuperar la cita exacta con su capítulo, abrir la escena 3D en el segundo preciso de la narración y evitar duplicaciones cuando nuevos autores o agentes amplían el sistema.
