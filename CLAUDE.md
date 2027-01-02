<!-- RULE:LIMPIEZA-MEMORIA-SEGURA-WINDOWS -->
# REGLA PRINCIPAL OBLIGATORIA — HIGIENE DE MEMORIA EN DISCO + RETOMA RÁPIDA DE CONTEXTO (`limpieza-memoria-segura-windows`)

Antes de empezar cualquier tarea pesada (código, compilación, video, Unreal, simulación, CAD o agentes) y antes de cerrar la sesión, **TODO agente (Codex, Claude Code, Gemini/Antigravity) DEBE leer y cumplir** el skill **`limpieza-memoria-segura-windows`**:
- **Skill (`SKILL.md`):** `~/.gemini\config\skills\limpieza-memoria-segura-windows\SKILL.md` (copia sincronizada en `@SKILLS_HUB_ROOT@\Skills de manejo de memoria\limpieza-memoria-segura-windows\SKILL.md`, `~/.claude/skills/`, `~/.codex/skills/` y `.agents/skills/`).
- **CLI verificado (`uv run`):** `~/.gemini\config\skills\limpieza-memoria-segura-windows\scripts\limpieza_memoria.py` (`audit`, `clean-ai`, `clean-unreal`, `clean-caches`, `dedup`, `compress`, `verify-shortcuts`, `full-safe`).

### 1. Retoma Rápida del Contexto de la App (al iniciar cualquier chat)
1. Leer primero `AGENTS.md`, `CLAUDE.md`, `GEMINI.md` o `SKILL.md` en la raíz de la solución actual y comprobar el destino real del acceso directo `.lnk` en `~/Desktop\` para trabajar sobre el ejecutable/carpeta viva (nunca clonar la app ni crear copias paralelas).
2. Revisar qué archivos existen en `outputs\` y `scripts\` para retomar exactamente donde quedó el último avance sin rehacer trabajo ni duplicar activos.

### 2. Protocolo Obligatorio de Higiene de Disco (Cero Basura Acumulada)
1. ***Pipe* directo, cero volcado masivo:** usar `ffmpeg -i -` o salida comprimida directa; prohibido dejar miles de `.png`/`.ppm` o gigabytes de `.pcm`/`.raw`/`.npy` en `work\` o `scratch\`. Si un paso requiere intermedios, borrar ese lote apenas quede verificado el entregable en `outputs\`.
2. **Cero clones de builds o `venv` duplicados:** jamás copiar proyectos Unreal completos (`30–60 GB`) ni crear `venv` nuevos (`5–8 GB`) dentro de `work\`. Reusar `C:\Python313` / `uv` y purgar *staging* al terminar.
3. **Compresión NTFS en archivos ASCII grandes:** aplicar `compact.exe /c` a carpetas con `.oglab` (`~91%` ahorro), `.stl`, `.step`, `.f32` o `.blend`.
4. **Lista Sagrada Intocable (PROHIBIDO borrar):** historial y contexto de chats (`.claude\projects`, `.codex\sessions`, `thread_history_1.sqlite`, `.codex\generated_images`, `.gemini\antigravity\conversations`, `transcript*.jsonl`), archivos de código/texto/JSON/MD `<= 5 MB` dentro de `work\`/`scratch\`, carpetas `outputs\`, `NO_BORRAR\`, `FINAL\`, `ENTREGABLES\`, `IMAGENES_CLAVE\`, cualquier carpeta con archivo candado `.NO_BORRAR` / `NO_BORRAR.txt`, `.codex\.chatgpt-projects`, destinos de `.lnk` del Escritorio, portafolio humano (`~/Documents\proyectos`), Fusion 360, suites CAD/FEA y `C:\pagefile.sys`.
5. **Auto-limpieza al cerrar:** antes de dar por terminada una tarea pesada, purgar los binarios temporales propios (sin tocar imágenes útiles/curadas ni `outputs\`) y verificar `verify-shortcuts` (`BAD_TARGET=0 | BAD_ICON=0`).
6. **Versión final autocontenida (`FINAL\` + `MANIFEST_VIVO.json`):** al cerrar una versión funcional de una app, dejar el `.exe` junto a todos sus activos (`.glb`, `.bc7`, `datos\`, `recursos\` — prohibido leer rutas sueltas de `work\`/`taller-*`), crear `MANIFEST_VIVO.json` + `.NO_BORRAR` en esa carpeta final y nunca borrar modelos 3D/CAD (`.glb`, `.fbx`, `.blend`, `.3dm`, `.sldprt`, `.step`, `.stl`).

---

# Anatomy Astra

Para continuar dentro de esta solución, leé [AGENTS.md](AGENTS.md) y [SKILL.md](SKILL.md) en la raíz junto a `AnatomyAstra.uproject`. Ahí se conservan las decisiones del autor, los criterios de aceptación y las referencias técnicas en texto plano. Trabajá en Unreal dentro de Anatomy Astra, preservá Body Design y mantené desactivado el uso de Flow y créditos de generación.

## Operaciones, imágenes y control de variables

Usá también [realidad aumentada por escalas](Guiones/skills/realidad-aumentada-por-escalas/SKILL.md). Para **cada paso** recorré la [ficha del procedimiento](Guiones/skills/realidad-aumentada-por-escalas/references/paso-procedural.md). Conservá el proceso estándar y hacé explorables sus desviaciones, con retorno al mismo instante, lectura del sensor y consecuencias en el resto del organismo. Verificá la [regla de cálculo y evidencia](Guiones/skills/realidad-aumentada-por-escalas/references/contratos-y-reloj.md).

Para vincular una maniobra con otros órganos, seguí [acción y respuesta fisiológica](Guiones/skills/realidad-aumentada-por-escalas/references/accion-y-respuesta.md). Ante dos situaciones con una lectura parecida, mostrá qué otra observación permite distinguirlas. Anotá la relación que el simulador todavía deja abierta.

En Operación, **C** permite leer las figuras de los casos publicados y **F8** permite anticipar un cambio en Conexiones. En [la documentación del proyecto](Documentacion/Operacion/LEEME.md) revisá antes de programar los vínculos de evidencia, los controles de los ejercicios y sus límites.

Para comparar datos publicados y modelos, consultá [cómo conservar el momento y probar con otra población](Documentacion/Operacion/estudio/metodo.md). Con `bypass mediciones` y **C** se puede repetir la comparación en la app. Para ampliar una figura conservá por separado la frase, su leyenda y su fuente.

Para incorporar imágenes instrumentales, leé [del instrumento al plano y al movimiento](Guiones/skills/realidad-aumentada-por-escalas/references/accion-y-respuesta.md#de-la-posición-del-instrumento-a-la-imagen-en-movimiento). Comprobá los dos relojes en `bypass latido` y **C**. Ensayá tanto la búsqueda libre como el acceso directo mediante **F4** y **Leer las figuras**.

Al trabajar en un procedimiento abrí [Dentro del quirófano](Guiones/skills/realidad-aumentada-por-escalas/references/accion-y-respuesta.md#dentro-del-quirófano). Una operación necesita la ubicación de los equipos, su conexión con el paciente, el acceso en el modelo, el movimiento de la pieza y sus lecturas. Revisá sin locución antes de juzgarla.

Al entregar videos y materiales de estudio seguí [la organización por órgano y procedimiento](Guiones/skills/realidad-aumentada-por-escalas/references/accion-y-respuesta.md#entrega-organizada-por-órgano-y-procedimiento). Conservá agrupado todo lo que corresponda a cada procedimiento.

Antes de una tarea pesada y al cerrar, leé el skill limpieza-memoria-segura-windows de ~/.gemini/config/skills o su copia local. Al retomar, verificá la aplicación activa, los entregables y los scripts existentes. No dupliques el proyecto ni sus binarios. Cerrá con una medición física, el retiro exclusivo de tus intermedios ya verificados y verify-shortcuts.

En una maniobra, [mostrá de dónde viene cada pieza](Guiones/skills/realidad-aumentada-por-escalas/references/accion-y-respuesta.md#continuidad-de-origen-a-destino). Aplicá el [control de temporales de la producción](Guiones/skills/realidad-aumentada-por-escalas/references/accion-y-respuesta.md#disco-y-memoria-de-trabajo) en cada sesión.

## Operaciones de Anatomy Astra

Para retomar el caso del injerto, abrí la [skill de Operaciones](Guiones/skills/anatomy-astra-operaciones/SKILL.md). Identificá el origen que queda sujeto, el extremo que se libera y la conexión interior al volver al primer plano. Al retomar un paso ya visto, conservá el estado alcanzado de la sutura o la abertura. Verificá ese enlace sin sonido.

La [guía de consulta y transferencia](Guiones/skills/anatomy-astra-operaciones/references/consulta.md) explica cómo pasar a otro chat el contexto y consultar las fuentes. Los criterios editoriales enlazados por identidad de escena son independientes de la similitud de los vectores. Las fuentes clínicas de cada caso conservan su propia procedencia.
