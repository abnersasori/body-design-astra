# Body Design ASTRA (`abnersasori/body-design-astra`)

> **Repositorio Público** · Ecosistema Público: [**Skills Hub (`abnersasori/skills-hub`)**](https://github.com/abnersasori/skills-hub) · [**Body Design Unreal (`abnersasori/body-design-unreal`)**](https://github.com/abnersasori/body-design-unreal) · Categoría: [**Mega Proyectos**](https://github.com/abnersasori/mega-proyecto) · Motor: **Unreal Engine 5.9 (C++17 / DirectX 12 / Shader Model 6)** + **Motor Semántico y GraphRAG Local (`Coordinacion/`)**

**Body Design ASTRA** (*Anatomy Astra*) es una plataforma interactiva de simulación biomédica multiescala y cirugía guiada por grafos causales en tiempo real. A diferencia de los atlas anatómicos tradicionales —que separan la geometría macroscópica de la fisiología matemática, la patología, la farmacología molecular, la biología celular y la práctica quirúrgica—, **Body Design ASTRA** unifica todas estas ramas teóricas y experimentales **dentro de una sola ventana nativa en Unreal Engine 5.9**, sobre el mismo organismo, conservando la continuidad espacial, los contratos físicos y la trazabilidad científica desde el cuerpo completo hasta el átomo del sitio activo de una proteína.

![Grafo causal de dependencias en el Laboratorio de Conexiones del Bypass Coronario](docs/imagenes/07_grafo_dependencias_conexiones_poiseuille.png)

---

## Documentación Principal del Proyecto

1. [**Filosofía de Diseño «Todo en 1» y Arquitectura Multiescala**](docs/FILOSOFIA_TODO_EN_1_Y_ARQUITECTURA.md): Cómo el software enlaza **Anatomía → Fisiología → Diagnóstico por Imagen → Patología → Farmacología → Biología Celular, Bioenergética y Síntesis de Proteínas** mediante navegación contextual (*Tesseracto*), acercamiento continuo tipo *Google Earth* con anclas espaciales, honestidad epistemológica y búsqueda vectorial GraphRAG 100% offline.
2. [**Módulo de Operaciones Quirúrgicas y Grafo de Dependencias (Bypass Coronario)**](docs/MODULO_OPERACIONES_Y_GRAFO_BYPASS.md): Arquitectura completa del procedimiento **«Un puente para el corazón»** (bypass coronario *off-pump* de arteria torácica interna izquierda `LITA` a descendente anterior `DA` con corazón latiendo): **45 capítulos** (`26` etapas principales + `10` ramas clínicas/fisiológicas alternativas), animación 3D paso a paso del instrumental y la anastomosis, **grafo interactivo de 15 nodos causales (`Conexiones`)** y validación frente a cohortes clínicas publicadas (*Halfwerk*, *REQUEST*, *Gong*, *Vyas*).
3. [**Skills de Autoría e Ingeniería para Agentes y Desarrolladores (`SKILL.md` / `GUIA_COMPLETA.md`)**](SKILL.md): Reglas operativas completas (`anatomy-astra`, [`anatomy-astra-operaciones`](Guiones/skills/anatomy-astra-operaciones/SKILL.md) con grafo vectorial portátil E5 `384-D` de `3,492` vectores verificados por `SHA-256`, y [`realidad-aumentada-por-escalas`](Guiones/skills/realidad-aumentada-por-escalas/SKILL.md)) para que cualquier persona o modelo de IA pueda auditar, reconstruir, filmar documentales nativos o ampliar capítulos sin depender del historial de conversación original.

---

## Galería Visual de la Plataforma Integrada («Todo en 1»)

### 1. Módulo de Operaciones Basado en Grafo de Dependencias — *Bypass Coronario Sin Bomba (`LITA → DA`)*

Cada etapa quirúrgica parte de una ficha contractual verificable (`Documentacion/Operacion/contrato/pasos.json`) que anima la anatomía, el instrumental 3D, los sensores intraoperatorios y su acoplamiento hemodinámico con el resto del organismo:

| Localización de la Estenosis y Territorio en Riesgo | Ecografía Transesofágica (`Sonda ETE` → Abanico Clínico) |
|---|---|
| ![Estenosis de la descendente anterior y territorio miocárdico](docs/imagenes/01_bypass_territorio_coronario.png) | ![Sonda transesofágica 3D acoplada al plano ecográfico real](docs/imagenes/02_bypass_ecografia_transesofagica.png) |
| **Movilización de la Arteria Mamaria Interna (`LITA`)** | **Anastomosis Terminolateral (`Injerto → DA Distal`)** |
| ![Trayecto de la arteria torácica interna desde la subclavia izquierda](docs/imagenes/03_bypass_arteria_mamaria_interna.png) | ![Corte longitudinal 3D de la anastomosis con sutura vascular](docs/imagenes/05_bypass_anastomosis_mamaria_DA.png) |
| **Medición Ultrasónica de Flujo (`TTFM`) en Vivo** | **Grafo Sistémico Acoplado: Corazón, Pulmón y Riñón** |
| ![Sensor ultrasónico de tiempo de tránsito midiendo caudal pulsátil](docs/imagenes/06_bypass_sensor_caudal_ttfm.png) | ![Grafo de 15 cifras acoplando retorno pulmonar, gasto y gradiente renal](docs/imagenes/08_grafo_dependencias_pulmon_corazon_rinon.png) |
| **Contraste Cuantitativo con Cohorte Clínica (*Halfwerk, n = 50*)** | **Del Espasmo Vascular al Hierro del Hemo (`sGC · PDB 6JT2`)** |
| ![Comparación de medianas de caudal e índice de pulsatilidad](docs/imagenes/09_bypass_validacion_cohorte_halfwerk.png) | ![Acción molecular de nitroglicerina y óxido nítrico sobre guanilato ciclasa](docs/imagenes/10_bypass_tono_vascular_guanilato_ciclasa_6JT2.png) |


### Ampliación Multiescala `2026-12-31`: *De la Piel y la Pared Torácica al Corazón (`Capítulos 41–43`)*
- **Continuidad física desde la superficie antes de abrir el tórax**: nuevos módulos en C++17 (`AstraOperacionPiel.cpp`, `AstraParedVascular.h`, `AstraPielTorax.inl`, `AstraAtlasPared.inl`, `AstraPreguntas.cpp`, `AstraVerificacion.cpp`) y bases `CardioGrafo` (`piel.sqlite3`, `borde.sqlite3`, `pared.sqlite3`).
- **Nuevas películas quirúrgicas incluidas en `Release v1.0.0`**:
  - *Bypass coronario · Del tórax al corazón* (edición completa con continuidad desde pared torácica y arteria mamaria interna).
  - *Piel y hemostasia · Por qué sangra al abrir el pecho*.
  - *Bypass coronario · De la incisión al capilar*.
  - *Bypass coronario · Las arterias de la pared torácica*.
- **Ampliación `2027-01-02` (`Capítulos 44–46`: Campo Quirúrgico, Contraste Instrumental, Estudio 4D y Atlas Visual de Disecciones)**: integración de `Coordinacion/Laminas/laminas.sqlite3`, `Content/Astra/M_AstraCampo.uasset`, `Astra44..46` (`Astra46_disecciones.md`, `Astra45_campo.md`), estudio 4D del Caso 9 / Wang 2025, película *Bypass coronario · La arteria entre los tejidos*, `Atlas visual de disecciones.pdf` y paquete `anatomy-astra-operaciones` con `92` archivos verificados por `SHA-256` (`verificar_vinculos.py`).
- **Skill portátil `anatomy-astra-operaciones` v2** (`Guiones/skills/anatomy-astra-operaciones/`): grafo E5 `384-D` ampliado con vectores verificados por `SHA-256` para `operacion`, `criterios`, `piel`, `borde` y `pared`.

---

### 2. Integración Vertical «Todo en 1»: Fisiología, Patología, Farmacología, Biología Celular y Síntesis de Proteínas

En **Body Design ASTRA**, seleccionar un órgano o una patología no abre diapositivas aisladas: acerca la cámara de forma continua desde la tomografía y el órgano hasta el capilar, la membrana celular, el rotor mitocondrial, la síntesis/plegamiento de proteínas y el bolsillo atómico donde actúa cada fármaco:

| Fidelidad Anatómica: Atlas 3D vs. Tomografía Real (`Dice 0,99988`) | Bioenergética Celular: Rotor de la ATP Sintasa (`PDB 8H9V / 8H9U`) |
|---|---|
| ![Superposición cuantitativa entre atlas genérico y malla de TC s0667](docs/imagenes/16_anatomia_comparacion_atlas_vs_tc_dice.png) | ![Gradiente de protones y rotación del anillo c en la membrana mitocondrial](docs/imagenes/11_biologia_celular_rotor_atp_sintasa_8H9V.png) |
| **Currículo Integrado: Forma, Síntesis y Desnaturalización Proteica** | **Cristal Experimental (`1MBO`, Hemo + $\text{O}_2$) vs. Predicción de Cadena** |
| ![Ruta guiada de 14 clases conectando síntesis, plegamiento, pH y clínica](docs/imagenes/15_ruta_forma_y_sintesis_de_proteinas.png) | ![Comparación estructural entre difracción con grupo hemo y predicción apo](docs/imagenes/14_estructura_proteica_experimental_vs_prediccion.png) |
| **Farmacología Covalente: Omeprazol en Bomba $\text{H}^+/\text{K}^+$ (`PDB 6JXH`)** | **Anticoagulación en Quirófano y Clínica (`PDB 1TB6` y `PDB 2P16`)** |
| ![Unión covalente en Cys813/Cys892 de la ATPasa gástrica](docs/imagenes/12_farmacologia_bomba_protones_omeprazol_6JXH.png) | ![Apixabán inhibiendo la cavidad activa del Factor Xa humano](docs/imagenes/13_farmacologia_factor_xa_apixaban_2P16.png) |

![Complejo ternario Antitrombina-Trombina sobre cadena mimética de heparina PDB 1TB6 durante el bypass](docs/imagenes/04_bypass_heparina_antitrombina_1TB6.png)

---

## Instalación y Ejecución en 1 Clic (Windows 10/11 x64 — 100% Público)

Tanto este repositorio como todos sus paquetes binarios, modelos ONNX, motor Python embebido, proyecto editable de Unreal Engine 5.9 y películas quirúrgicas en `Release v1.0.0` son **100% públicos** (no requieren token ni cuenta):

```powershell
git clone https://github.com/abnersasori/body-design-astra.git
cd body-design-astra
.\Preparar.cmd
.\Abrir_Body_Design_ASTRA.cmd
```

- **Requisitos mínimos para ejecutar la aplicación compilada (`Salida_Astra3\Windows\AnatomyAstra.exe`)**: Windows 10/11 de 64 bits, GPU compatible con **DirectX 12 (Shader Model 6)** y Python 3.10+ en `PATH` únicamente para que `Preparar.cmd` descargue, verifique por `SHA-256` y ensamble los paquetes del Release. No requiere tener instalado Unreal Engine ni Visual Studio.
- Si en un equipo limpio falta el runtime de C++ de Microsoft (`VCRUNTIME140.dll`), `Preparar.cmd` deja listo el instalador oficial firmado en `1_instalador\vc_redist.x64.exe`.
- Para instalar también las dependencias de Python de reconstrucción y análisis (`requirements.txt`), ejecuta:
  ```powershell
  .\Instalar_Dependencias.cmd
  ```

---

## Paquetes Públicos Auto-Contenidos (`ASSETS_MANIFEST.json` — `Release v1.0.0`)

Todos los paquetes están dimensionados por debajo del límite de GitHub Releases (`< 1.4 GB` por archivo) y se verifican criptográficamente por `SHA-256` al ejecutar `Preparar.cmd`:

| Paquete en Release `v1.0.0` | Contenido Exacto | Propósito |
|---|---|---|
| `body-design-astra-win64-app-part1.zip` y `part2.zip` | Ejecutable nativo DirectX 12 (`Salida_Astra3/Windows/AnatomyAstra.exe`), binarios Shipping y archivos `.pak`/`.ucas`/`.utoc` (reensamblados y verificados automáticamente por `SHA-256`) | Usar la aplicación completa de inmediato sin instalar Unreal Engine |
| `body-design-astra-dependencias-coordinacion.zip` | Carpeta `Coordinacion/` completa: **motor Python embebido (`Coordinacion/motor/python.exe`)**, modelos **ONNX offline** (`modelo/model_quint8_avx2.onnx`, `busqueda/pesos.onnx`, `cruce/pesos.onnx`), bases **`atlas.sqlite3`** y **`CardioGrafo/cardio.sqlite3`**, más `1_instalador/vc_redist.x64.exe` | Búsqueda semántica local, GraphRAG y ejecución 100% sin conexión ni cachés externos |
| `body-design-astra-unreal-content-part1..N.zip` | `Content/` completo (`.uasset`, `.umap`, volúmenes TC `s0667.vox`, cine-RM, PDB, voces `.pcm`), `Fuente/*.glb`, `Binaries/Win64`, `Grafo/`, `Organos/` y `Saved/VozAtlas` | Abrir, editar, recompilar y volver a filmar todo el proyecto en **Unreal Engine 5.9** |
| `body-design-astra-documentacion-guias.zip` | Libros y cuadernos PDF ilustrados: `Operacion/Guia.pdf`, `Conexiones.pdf`, `Practicas.pdf`, `LatidoRespiracion.pdf`, `Evidencia.pdf`, `Corazon/Guia.pdf` (135 págs.), `Moleculas y medicamentos.pdf`, `Patologia y farmacologia.pdf`, `Guia de Anatomy Astra.pdf` | Material docente completo y trazabilidad bibliográfica |
| `body-design-astra-video-operacion-bypass.zip` | **Película completa del bypass coronario** `Operacion_Un_puente_para_el_corazon.mp4` (`39 min 39 s`, 45 capítulos), más `Conexiones_Un_experimento_en_el_corazon.mp4`, `Conexiones_Una_lectura_dos_estados_del_corazon.mp4`, subtítulos `.srt`, guía visual PDF y tablas CSV/JSON de verificación | Demostración integral del módulo quirúrgico y su laboratorio causal |

---

## Cómo Reconstruir, Verificar y Extender la Solución Completa (Personas o Modelos de IA)

### 1. Verificar integridad de datos, contratos quirúrgicos y ecuaciones C++17
Sin necesidad de abrir el editor de Unreal, cualquier desarrollador o agente puede comprobar todas las huellas, el esquema JSON de las 45 etapas quirúrgicas y los solucionadores hemodinámicos en C++17:

```powershell
# 1. Comprobar integridad general de la distribución y sincronía de skills
python -X utf8 -B Verificar.py --datos
python -B Guiones/sincronizar_criterios.py
python Guiones/skills/anatomy-astra-operaciones/scripts/consultar.py --verificar

# 2. Consultar decisiones de diseño y el grafo médico con el motor Python + ONNX incluido
& ".\Coordinacion\motor\python.exe" -I -B ".\Guiones\criterios\consultar.py" "¿Cómo se acopla el latido al caudal del injerto coronario?" --json
& ".\Coordinacion\motor\python.exe" -I -B ".\Coordinacion\CardioGrafo\consultar.py" --preflight "espasmo de arteria mamaria y guanilato ciclasa"

# 3. Validar contratos de las 45 etapas de Operación y pruebas físicas C++17
pushd Documentacion\Operacion
python -B -X utf8 contrato/generar.py --comprobar
python -B -X utf8 contrato/pruebas.py
python -B -X utf8 predicciones/pruebas.py --traslado
python -B -X utf8 cox/verificar.py
python -B -X utf8 antitrombina/verificar.py
popd
```

### 2. Compilar y Empaquetar desde Cero en Unreal Engine 5.9
Con **Unreal Engine 5.9** (con plugins *OpenCV* y *Procedural Mesh Component* activos) y **Visual Studio 2022** (*Desarrollo de juegos con C++*, MSVC v143 + Windows 10/11 SDK):

```powershell
$env:ASTRA_UE = "C:\Program Files\Epic Games\UE_5.9"   # Ajusta a tu ruta de UE 5.9
.\Construir.ps1 Entorno
.\Construir.ps1 Editor
.\Construir.ps1 Prueba
.\Construir.ps1 Paquete -Carpeta SalidaNueva
```
`Construir.ps1` compila los objetivos `AnatomyAstraEditor` y `AnatomyAstra`, cocina `/Game/Visor/Nivel` con IoStore/Pak DirectX 12 y copia verificando cada `SHA-256` los modelos ONNX, bases SQLite y el motor Python de `Coordinacion/`.

### 3. Comandos Directos Dentro de la Barra de Body Design ASTRA
Al abrir `Abrir_Body_Design_ASTRA.cmd` podés elegir las puertas **Fisiología** u **Operación**, o escribir directamente en el buscador integrado:
- **Operación de Bypass y Grafo de Conexiones**: `operacion`, `bypass`, `conexiones`, `latido vinculado`, `conexiones abdomen`, `bypass sonda`, `bypass mamaria`, `bypass heparina`, `bypass union`, `bypass lectura`, `bypass mediciones`, `bypass externa`, `bypass inversion`, `bypass espasmo`, `bypass moleculas`, `bypass practica 1`..`9`.
- **Fisiología, Patología, Farmacología y Proteínas**: `clase corazon`, `infarto ya`, `corazon oct_real`, `curso oxigeno`, `curso bronquitis`, `curso coagulacion`, `cine rm`, `guia molecular 9BWT`, `alveolar 9`, `curso documental`.

---

## Alcance Educativo, Créditos y Licencias de Datos Científicos

**Alcance educativo**: Todas las simulaciones hemodinámicas, curvas farmacológicas y etapas quirúrgicas tienen finalidad estrictamente educativa y científica para comprender mecanismos causales y contrastar modelos con literatura publicada. No constituyen dispositivos médicos ni guían decisiones clínicas individuales.

Las mallas anatómicas, volúmenes tomográficos, registros fisiológicos y estructuras cristalográficas conservan las licencias abiertas de sus autores originales (detalladas íntegramente en [`Documentacion/Creditos y licencias.txt`](Documentacion/Creditos%20y%20licencias.txt)):
- **BodyParts3D** (© DBCLS, *CC BY 4.0*), **Human Reference Atlas / HuBMAP** (*CC BY 4.0*), **TotalSegmentator 2.0.1** (Wasserthal et al., *CC BY 4.0*), **Modelo Estadístico Cardíaco** (Rodero et al., *CC BY 4.0*), **Micro-TC Pulmonar** (Salditt, Frohn et al., *CC BY 4.0*), **Cine-RM Ventricular 3T** (Schilling, Uecker et al., *CC BY 4.0*), **PTB-XL ECG** (Wagner et al., *CC BY 4.0*), **HLS-CMDS Auscultación** (Torabi et al., *CC BY 4.0*), **RCSB Protein Data Bank** (*CC0 1.0*: `1MBO`, `1TB6`, `2P16`, `4FR8`, `6JT2`, `4Z07`, `6JXH`, `8H9V`, `8H9U`, `9BWT`) y figuras clínicas abiertas bajo licencia Creative Commons citadas en cada ficha.
