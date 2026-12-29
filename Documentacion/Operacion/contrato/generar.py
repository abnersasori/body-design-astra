"""Contrato docente de la ruta de bypass. Python 3.10+ sin paquetes externos."""
from __future__ import annotations

import argparse
import csv
import hashlib
import json
import math
import re
import runpy
import sys
from pathlib import Path

AQUI = Path(__file__).resolve().parent
sys.dont_write_bytecode = True
if str(AQUI) not in sys.path:
    sys.path.insert(0, str(AQUI))
import calculo_docente as modelo
import practica_docente as laboratorio
import vinculo_docente as vinculo
import abdomen_docente as abdomen
import lectura_docente as lectura
import casos_docente as evidencia
import comparacion_docente as contraste

PROYECTO = AQUI.parent
PREPARACION = (AQUI.name.casefold() == "contrato4" and PROYECTO.name.casefold() == "micro26"
               and not (PROYECTO / "guion.py").is_file())
if PREPARACION:
    PROYECTO = AQUI.parents[1] / "Puente24"
PUBLICADO = (PROYECTO.name.casefold() == "operacion" and
             PROYECTO.parent.name.casefold() == "documentacion")
RAIZ = PROYECTO.parent if PREPARACION else PROYECTO.parent.parent if PUBLICADO else PROYECTO
APP = RAIZ / "A2/Astra" if PREPARACION else RAIZ
MOTOR = APP / ("Source/BodyDesign" if PUBLICADO or PREPARACION else "motor")
ACTIVOS = APP / ("Content/Datos/Astra/operacion" if PUBLICADO or PREPARACION else "activos/operacion")
CIRCUITO = MOTOR if PUBLICADO or PREPARACION else RAIZ / "circuito"
BASE = MOTOR if PUBLICADO or PREPARACION else RAIZ / "codigo_base"
ABDOMEN = AQUI.parent / "gastrico/contraste" if PREPARACION else PROYECTO / "abdomen"
ESTUDIOS = AQUI.parent / "casos" if PREPARACION else PROYECTO / "casos"
LATIDO = BASE / "AstraLatido.h"
VERSION = "1.3.0"
ESQUEMA = AQUI / "contrato.schema.json"
DESTINO = AQUI / "pasos.json"
FLUJO = "motor/AstraOperacionFlujo.cpp"
CLINICA = "motor/AstraOperacionClinica.cpp"
ENLACE = "motor/AstraEnlaceFisiologico.h"
CALC = "circuito/AstraCircuitoPuente.h"
PRUEBA = "circuito/prueba25.txt"
ESCENAS = "motor/AstraOperacionVista.cpp"
GRAFICAS = {"lectura", "dos_vias", "registro", "origen", "competencia", "resistencia"}
SISTEMAS = {"aporte", "pulmon", "rinon"}
ECOS = {"sonda", "latido", "control", "ventana"}
CALIBRE = {"espasmo", "capa_media", "moleculas", "distension", "nitrato"}
CASOS = {"origen": 1, "competencia": 2, "resistencia": 3}


def archivo(alias):
    """Resuelve un localizador estable sin serializar la ruta de la máquina."""
    raiz, relativo = alias.split("#", 1)[0].split("/", 1)
    if raiz == "motor":
        return MOTOR / relativo
    if raiz == "codigo_base":
        return BASE / relativo
    if raiz == "circuito" and relativo == "AstraCircuitoPuente.h":
        return CIRCUITO / relativo
    if raiz == "operacion":
        return ACTIVOS / relativo
    if raiz == "abdomen":
        return ABDOMEN / relativo
    if raiz == "casos":
        return ESTUDIOS / relativo
    if raiz == "documentacion":
        return PROYECTO / relativo
    return PROYECTO / raiz / relativo


def dependencias():
    """Lista reproducible de entradas obligatorias de esta edición."""
    documentos = ("guion.py", "fuentes.json", PRUEBA, "calibracion/parametros.csv",
                  "calibracion/datos_ajuste.csv", "calibracion/datos_externos.csv",
                  "calibracion/resultados.csv")
    codigo = ("AstraEnlaceFisiologico.h", "AstraOrganosEnRed.h", "AstraOperacion.h",
              "AstraOperacion.cpp", "AstraOperacionEnlace.cpp", "AstraOperacionPractica.cpp",
              "AstraOperacionVista.cpp", "AstraOperacionClinica.cpp", "AstraOperacionFlujo.cpp",
              "AstraOperacionInterfaz.cpp", "AstraClaseVinculo.h")
    entradas = [PROYECTO / nombre for nombre in documentos]
    entradas += [MOTOR / nombre for nombre in codigo]
    entradas += [archivo(CALC), LATIDO]
    entradas += [ACTIVOS / nombre for nombre in ("recorrido.json", "laboratorio.json", "vinculo.json", "procedencia.json")]
    entradas += [ACTIVOS / nombre for nombre in sorted(leer(ACTIVOS / "procedencia.json"))]
    entradas += [archivo(alias) for alias in (*abdomen.ENTRADAS, *lectura.ENTRADAS, *evidencia.ENTRADAS,
                                              *contraste.ENTRADAS)]
    return list(dict.fromkeys(entradas))


def comprobar(condicion, mensaje):
    if not condicion:
        raise ValueError(mensaje)


def leer(ruta):
    return json.loads(ruta.read_text("utf-8-sig"))


def serializar(objeto):
    return json.dumps(objeto, ensure_ascii=False, allow_nan=False, indent=2) + "\n"


def sha(ruta):
    with ruta.open("rb") as archivo:
        h = hashlib.sha256()
        for bloque in iter(lambda: archivo.read(65536), b""):
            h.update(bloque)
        return h.hexdigest()


# Cuatro campos editoriales por paso. La acción describe el cambio de la
# representación. La señal y la pregunta pendiente se conservan por separado.
# El resto de cada ficha procede de los objetos contrastados con guion.py.
FICHAS = {
    "cuerpo": (
        "El tórax de frente conserva la izquierda de la persona a la derecha de la imagen.",
        "La vista pasa del cuerpo a la cara anterior del corazón entre ambos pulmones.",
        "La posición del esternón y el trayecto de la coronaria orientan la vista.",
        "El atlas permite localizar el territorio. Falta una medición de su perfusión."),
    "territorio": (
        "La descendente anterior recorre el surco interventricular anterior.",
        "El corte expone la luz residual y sitúa la región que recibe la sangre después de la estrechez.",
        "El contorno de la luz y el color del territorio son ilustraciones.",
        "La forma del vaso no aporta una medida del flujo regional."),
    "preparacion": (
        "El tórax sirve de referencia para relacionar la ventilación con la circulación.",
        "El panel distingue el ritmo, la presión y la oxigenación de partida.",
        "El electrocardiograma recoge actividad eléctrica. El monitor de presión y el oxímetro informan otras variables.",
        "Faltan lecturas individuales y una medición del conducto."),
    "via": (
        "El esófago desciende detrás de la tráquea y delante de la columna.",
        "El perfil compara los trayectos digestivo y respiratorio con el diagrama anatómico.",
        "La posición relativa de los dos conductos explica desde dónde se obtiene la imagen.",
        "El esquema no muestra una exploración individual ni resuelve si la técnica es apropiada."),
    "sonda": (
        "La pared del esófago separa el cabezal de la aurícula izquierda.",
        "La vista sigue el marcador del cabezal. El panel incorpora un ejemplo publicado de cuatro cámaras.",
        "El marcador indica posición en el modelo. El abanico aparte muestra ecos de otro estudio.",
        "Sin un plano reconocible queda sin evaluar el movimiento de la pared."),
    "plano": (
        "El vértice del sector corresponde a la posición del transductor.",
        "La marca relaciona la aurícula izquierda, la válvula mitral y el ventrículo en dos ejemplos distintos.",
        "El tiempo de retorno de los ecos ordena la profundidad desde el vértice.",
        "Las marcas señalan equivalencias anatómicas. Falta un registro espacial entre ejemplos."),
    "latido": (
        "La mitral separa la aurícula izquierda y el ventrículo izquierdo.",
        "La comparación sigue las valvas y el tamaño de la cavidad durante un ciclo.",
        "La imagen publicada y la animación tienen frecuencias independientes.",
        "Una diferencia de movimiento requiere comparar plano y fase, además de las condiciones circulatorias."),
    "linea": (
        "La escotadura yugular y el extremo inferior del esternón delimitan la línea media.",
        "Una marca relaciona la superficie cutánea con el eje del hueso.",
        "La marca es una referencia anatómica del modelo.",
        "El dibujo no aporta medidas de acceso ni describe todo el campo."),
    "incision": (
        "El tejido subcutáneo separa la piel de la cara anterior del esternón.",
        "Las capas se apartan en la ilustración y hacen visible el plano óseo.",
        "El color y la profundidad relativa distinguen las capas. La hoja identifica el instrumento.",
        "La escena omite el sangrado y no permite cuantificarlo."),
    "esternon": (
        "El esternón se encuentra delante del saco pericárdico.",
        "La transparencia muestra el plano profundo mientras se distinguen las dos mitades óseas.",
        "La sierra ilustrada identifica la etapa. La transparencia es un recurso gráfico.",
        "La posición aparente del fondo no equivale a una distancia medida."),
    "separador": (
        "Los cartílagos costales acompañan a los bordes del esternón.",
        "La separación de la pared descubre el saco que rodea el corazón.",
        "Las palas y los bordes óseos permiten seguir la apertura del modelo.",
        "La imagen carece de una medición de fuerza o tensión de los tejidos."),
    "mamaria": (
        "La torácica interna izquierda desciende desde la subclavia por la cara profunda de la pared.",
        "La vista posterior aislada conserva el lado de la persona al seguir el vaso.",
        "La continuidad del trayecto identifica el origen arterial.",
        "La representación omite ramas pequeñas y no mide caudal."),
    "pericardio": (
        "El pericardio envuelve el corazón y los frénicos descienden por sus lados.",
        "El borde del saco deja ver la superficie cardíaca móvil y las coronarias.",
        "La relación entre el borde y el latido distingue la envoltura del corazón.",
        "Las hojas del saco y las referencias laterales son aproximaciones anatómicas."),
    "conducto": (
        "La subclavia izquierda conserva la conexión con el origen de la torácica interna.",
        "El modelo relaciona el conducto movilizado con la región de la descendente anterior distal a la placa.",
        "La continuidad geométrica entre referencias indica el recorrido previsto.",
        "La dirección de una curva no establece la resistencia del trayecto."),
    "heparina": (
        "La muestra de sangre informa sobre la coagulación durante esta fase.",
        "El panel diferencia el efecto anticoagulante de su comprobación en una muestra.",
        "El tiempo de coagulación activado se expresa en segundos y depende de la prueba.",
        "No se ha incorporado un resultado individual del ensayo."),
    "estabilizador": (
        "La región de la unión está en la superficie móvil del ventrículo.",
        "La zona ilustrada se desplaza menos mientras se conserva el movimiento del conjunto.",
        "El contraste de desplazamientos representa estabilización local.",
        "Faltan mediciones simultáneas de llenado, ritmo y presión."),
    "encuentro": (
        "El extremo de la torácica interna se relaciona con la pared de la descendente anterior.",
        "La animación aproxima los contornos de ambas paredes para explicar su relación.",
        "Los bordes y la sutura ampliada identifican los tejidos que quedan en contacto.",
        "El contacto representado no determina el caudal ni la integridad de la unión."),
    "union": (
        "La unión terminolateral comunica el extremo del injerto con un lado de la coronaria.",
        "La vista distingue la continuidad de las dos luces y la localización de la placa que sigue presente.",
        "La sección hace visible la comunicación. El hilo señala el contorno.",
        "La forma de la comunicación requiere una comprobación funcional independiente."),
    "dos_vias": (
        "La coronaria nativa y el injerto confluyen antes del territorio receptor.",
        "Los trazadores relacionan el signo de cada caudal con la suma regional.",
        "La curva representa el injerto. Las cifras separan las dos ramas y la suma del modelo.",
        "Un mismo aporte del puente puede coexistir con aportes nativos distintos."),
    "sensor": (
        "La sonda exterior rodea el conducto y tiene un reflector opuesto a los emisores.",
        "El esquema distingue el recorrido acústico favorable al flujo y el opuesto.",
        "La diferencia entre tiempos de tránsito permite estimar volumen por unidad de tiempo.",
        "Faltan los tiempos acústicos reales. El contacto puede afectar el registro."),
    "lectura": (
        "La línea de cero separa el flujo hacia la coronaria de la corriente hacia el origen.",
        "La vista recorre un ciclo para comparar la media firmada y la amplitud de la onda.",
        "El eje horizontal indica segundos y el vertical expresa mL/min. El PI carece de unidad.",
        "Una traza aislada admite varias causas. El PI necesita una media positiva suficiente."),
    "control": (
        "El movimiento de la pared y el flujo del conducto pertenecen a observaciones diferentes.",
        "La vista compara el plano ecográfico con las referencias del modelo.",
        "Los ecos muestran cavidades y movimiento. La sonda externa informa el caudal local.",
        "Faltan dos estudios comparables de la misma persona."),
    "balance": (
        "La unión y el trayecto arterial se consideran junto con la coagulación.",
        "El panel agrupa la revisión de perfusión, sangrado y función del corazón.",
        "La inspección y las pruebas de coagulación responden a preguntas distintas.",
        "Faltan resultados seriados que distingan el estado circulatorio del efecto anticoagulante."),
    "cierre": (
        "El injerto queda detrás de la pared anterior del tórax.",
        "Los bordes del esternón vuelven a encontrarse y los planos superficiales recuperan su continuidad.",
        "La fijación se ilustra sobre el esternón. El drenaje es una referencia explicativa.",
        "La imagen no documenta el contenido drenado ni la consolidación posterior."),
    "vigilancia": (
        "El corazón, los pulmones y los riñones comparten conexiones arteriales y venosas.",
        "El panel pasa de una medida puntual al seguimiento de la función de varios órganos.",
        "La evolución del ritmo, la presión, la oxigenación y la orina aporta datos distintos.",
        "Sin una serie de observaciones no se establece una complicación concreta."),
    "recuperacion": (
        "La cicatriz cutánea señala el acceso previo en la línea media.",
        "La ilustración resume la evolución de la superficie y el seguimiento posterior al alta.",
        "El aspecto de la cicatriz es una señal visual ilustrada.",
        "La cicatriz no acredita la evolución del hueso, del músculo ni del injerto."),
    "ventana": (
        "La sonda está detrás de la aurícula, pero todavía falta una vista interpretable.",
        "La simulación suspende la identificación del plano y recupera después las referencias.",
        "La ausencia de una ventana útil deja desconocido el movimiento regional.",
        "La posición del cabezal por sí sola no documenta una alteración de la pared."),
    "segmento": (
        "La pared lateral del ventrículo se compara en la misma fase de dos versiones del modelo.",
        "La animación reduce la amplitud local y vuelve al desplazamiento de referencia.",
        "La curva representa acortamiento relativo en la zona marcada.",
        "El plano, la carga y el ritmo siguen siendo explicaciones que deben distinguirse."),
    "registro": (
        "La sonda exterior observa el puente mientras continúan los dos flujos del modelo.",
        "El panel oculta parte de la lectura y recupera la traza sin alterar la circulación.",
        "El intervalo ausente invalida la media y el PI mostrados mientras falta la señal.",
        "Sin otras comprobaciones no se distingue un fallo del registro de un cambio físico."),
    "origen": (
        "El conducto comunica la presión de entrada con la presión del punto de unión.",
        "La simulación reduce únicamente la presión de origen y vuelve al estado basal.",
        "La media firmada se invierte mientras la rama nativa aún contribuye a la región.",
        "La causa de una inversión observada en una persona requiere datos de presión y anatomía."),
    "competencia": (
        "Las dos fuentes comparten el territorio distal.",
        "Aumenta la conductancia de la vía nativa con las condiciones del puente constantes.",
        "La contribución nativa aumenta y la media del puente baja. La suma regional aumenta en este ensayo.",
        "La media del injerto por sí sola no permite estimar el flujo de la otra vía."),
    "resistencia": (
        "La misma unión recibe un flujo nativo y otro a través del injerto.",
        "Disminuye la conductancia del puente en el circuito con geometría fija.",
        "Baja el aporte del injerto y la vía nativa no compensa la pérdida en el ensayo.",
        "La curva no distingue una compresión de una alteración de la pared."),
    "mediciones": (
        "Las dos mediciones corresponden a las mismas cincuenta personas de la serie de Halfwerk.",
        "La comparación ajusta dos conductancias a las medianas de flujo y reserva el PI como contraste.",
        "El intervalo entre los cuartiles primero y tercero acompaña a la mediana publicada.",
        "El ajuste conserva diferencias en el PI y no estima respuestas individuales."),
    "externa": (
        "La serie independiente de REQUEST incluye 212 injertos simples sin bomba.",
        "El panel aplica el ajuste anterior a otro resumen y conserva el resultado sin recalibrar.",
        "El contraste separa mediana, cuartiles y predicciones del circuito.",
        "Faltan condiciones individuales comparables para atribuir la diferencia a una causa."),
    "inversion": (
        "En el caso de Gong la torácica y la safena pertenecen a la misma persona.",
        "La lectura compara dos trazas y relaciona sus signos con la diferencia de presión descrita.",
        "La línea de cero de la figura distingue la corriente directa de la retrógrada.",
        "El balance de una sola rama no documenta por sí solo la causa del retroceso."),
    "relectura": (
        "La unión coronaria se conserva en el segundo registro de Gong.",
        "El esquema muestra el cambio de procedencia de la sangre descrito en ese caso.",
        "Las dos medias firmadas de la torácica permiten comparar la dirección del flujo.",
        "El cambio de signo no implica que haya desaparecido el estrechamiento subclavio."),
    "espasmo": (
        "En el caso de Vyas el contraste perfila la luz del injerto de torácica interna.",
        "La vista compara el estrechamiento descrito en la angiografía y una explicación anatómica.",
        "La columna de contraste muestra el calibre aparente en esa proyección.",
        "No se midieron el diámetro ni la tensión de la pared en el recorte."),
    "capa_media": (
        "La capa media de la pared contiene músculo liso alrededor de la luz.",
        "La ampliación relaciona el cambio de tensión del músculo con la forma del conducto.",
        "La sección representa un mecanismo celular en una pared ilustrada.",
        "La angiografía del caso no identifica una célula ni permite seguirla individualmente."),
    "moleculas": (
        "ALDH2, guanilato ciclasa soluble y proteína cinasa G proceden de estructuras experimentales distintas.",
        "La animación relaciona la bioactivación y la señal del óxido nítrico con la vía del GMP cíclico.",
        "Las estructuras permiten situar sitios de interacción. La reacción y el movimiento son interpretativos.",
        "No hay una medida de GMP cíclico de la persona del caso."),
    "distension": (
        "El regreso desde la célula recupera la luz de la arteria ilustrada.",
        "El modelo muestra una pared menos tensa y una luz más amplia.",
        "La comparación es cualitativa y anticipa un posible cambio de la columna de contraste.",
        "Faltan las presiones y la resistencia del territorio para deducir el caudal."),
    "nitrato": (
        "Los alambres del esternón ayudan a reconocer el cambio de proyección en las figuras de Vyas.",
        "Las dos angiografías muestran el aspecto del conducto antes y después del cambio descrito.",
        "La imagen posterior documenta la respuesta inmediata comunicada por los autores.",
        "El cambio de proyección impide atribuir un porcentaje de dilatación a los píxeles."),
    "reevaluacion": (
        "El electrocardiograma publicado procede de las primeras horas del caso de Vyas.",
        "La cronología distingue la mejoría inicial, la reaparición de síntomas y el seguimiento posterior.",
        "El segmento ST se observa en varias derivaciones. La evolución posterior procede del relato.",
        "Falta otra angiografía para conocer el calibre del conducto al reaparecer el dolor."),
    "aporte": (
        "El volumen expulsado por el ventrículo contribuye al gasto del corazón completo.",
        "El ensayo reduce solo el volumen por latido y mantiene constantes el ritmo y el contenido arterial de oxígeno.",
        "El panel calcula el gasto y el volumen de oxígeno disponible por minuto.",
        "El aporte global no establece la distribución por órganos ni el consumo."),
    "pulmon": (
        "Las venas pulmonares desembocan en la aurícula izquierda.",
        "El ensayo aumenta la presión auricular con flujo y resistencia pulmonares constantes.",
        "La presión arterial pulmonar media calculada aumenta en la misma magnitud.",
        "El cálculo estacionario no determina si hay líquido en el tejido pulmonar."),
    "rinon": (
        "La arteria renal izquierda nace de la aorta y la vena renal desemboca en la cava inferior.",
        "El modelo aumenta la presión venosa central y mantiene fija la presión arterial media.",
        "La resta muestra el descenso de un gradiente circulatorio aproximado.",
        "Faltan datos independientes de filtración, evolución de la orina y creatinina.")
}

# El primer nodo da nombre a cada desvío. Las etapas intermedias tienen su
# propio epígrafe y conservan el mismo padre y el mismo punto de regreso.
PREGUNTAS_RAMA = {
    "ventana": "¿Se reconoce un plano antes de interpretar el movimiento?",
    "segmento": "¿Qué cambia en la misma región y fase del ciclo?",
    "registro": "¿Hay una medida disponible o un intervalo sin señal?",
    "origen": "¿La presión de entrada explica la dirección del flujo?",
    "competencia": "¿Cuánto aporta cada vía al mismo territorio?",
    "resistencia": "¿Una lectura baja identifica el lugar de la resistencia?",
    "mediciones": "¿Se reproduce también una magnitud que quedó fuera del ajuste?",
    "inversion": "¿Qué se conserva y qué cambia entre las dos mediciones de Gong?",
    "espasmo": "¿La respuesta angiográfica inmediata se sostuvo en el seguimiento de Vyas?",
    "aporte": "¿Qué supuestos adicionales permiten relacionar la circulación con otros órganos?"
}

MEDIOS = {
    "via": ["Trayecto.jpg"], "plano": ["Plano.png"],
    "inversion": ["gong_01.png", "gong_04.png"], "relectura": ["gong_01.png", "gong_04.png"],
    "espasmo": ["Vyas3.jpg"], "nitrato": ["Vyas3.jpg", "Vyas4.jpg"],
    "reevaluacion": ["Vyas2.jpg"],
    **{id_: [f"Eco{i:02d}.jpg" for i in range(4)] for id_ in ECOS},
}

# Poblaciones, figuras y escenarios son claves separadas. El sujeto de una
# imagen nunca se obtiene por herencia del paso anterior.
EVIDENCIA = {
    "via": ("esquema", "NHLBI", "Perfil anatómico de referencia"),
    "sonda": ("mixta", "Jan", "Ejemplo externo al final del recorrido"),
    "plano": ("publicada", "Torre y Pirri", "Figura 3B de un estudio independiente"),
    "latido": ("mixta", "Jan", "Tras drenaje pericárdico, en otra persona"),
    "control": ("mixta", "Jan", "El mismo video de referencia, sin par previo y posterior"),
    "ventana": ("mixta", "Jan", "Falta simulada de ventana y video independiente al recuperar una referencia"),
    "segmento": ("simulada", "Animación ventricular", "Comparación en la misma fase"),
    "mediciones": ("mixta", "Halfwerk", "Tabla 2, mediciones pareadas en una cohorte"),
    "externa": ("mixta", "Leviner · REQUEST", "Tabla 3, comparación externa"),
    "heparina": ("mixta", "PDB 1TB6 y modelo de un instrumento", "Estructura estática y detección magnética ilustrativa"),
    "inversion": ("publicada", "Gong", "Primera lectura de dos conductos en la figura 1a y esquema anatómico de la figura 4A"),
    "relectura": ("publicada", "Gong", "Esquema de la figura 4B y segunda lectura de la figura 1b. La fotografía requiere una elección aparte en C."),
    "espasmo": ("publicada", "Vyas", "Figura 3, primera angiografía"),
    "capa_media": ("esquema", "Pared arterial ilustrada", "Cambio de escala interpretativo"),
    "moleculas": ("mixta", "PDB 4FR8, 6JT2 y 4Z07", "Experimentos independientes y mecanismo ilustrado"),
    "distension": ("esquema", "Pared arterial ilustrada", "Regreso desde el modelo celular"),
    "nitrato": ("publicada", "Vyas", "Figuras 3 y 4, respuesta inmediata"),
    "reevaluacion": ("publicada", "Vyas", "Figura 2 inicial y seguimiento relatado"),
}


def grafo():
    """Red de F5. Cada salida se declara una vez y después de sus insumos."""
    def mando(id_, nombre, unidad, base, a, b, orden, regla):
        return dict(id=id_, magnitud=nombre, unidad=unidad, valor=base, minimo=a, maximo=b,
                    comando="op.var." + orden, conversion=regla, fuente=ENLACE + "#Mandos")

    entradas = [
        mando("pam", "Presión arterial media", "mmHg", 95, 60, 115, "media", "60 + 55 f"),
        mando("delta", "Presión de origen menos presión aórtica", "mmHg", 0, -45, 30, "diferencia", "30 − 75 f"),
        mando("gn", "Conductancia nativa relativa", "1", .15, 0, 1, "nativa", "f"),
        mando("gp", "Conductancia basal relativa del puente", "1", 1, 0, 1, "directa", "f"),
        mando("tono", "Coordenada gráfica de estrechamiento", "1", 0, 0, 1, "radio", "1 − f"),
        mando("vs", "Volumen sistólico", "mL/latido", 70, 44, 90, "sistole", "44 + 46 f"),
        mando("pai", "Presión auricular izquierda", "mmHg", 8, 8, 18, "auricula", "8 + 10 f"),
        mando("pvc", "Presión venosa de salida", "mmHg", 6, 5, 18, "venosa", "5 + 13 f")
    ]

    def fijo(i, nombre, unidad, valor, fuente=ENLACE):
        return dict(id=i, magnitud=nombre, unidad=unidad, valor=valor, fuente=fuente)
    constantes = [
        fijo("fc", "Frecuencia del modelo", "latidos/min", 75),
        fijo("hb", "Hemoglobina", "g/dL", 15),
        fijo("sat", "Fracción arterial de saturación", "1", .967),
        fijo("pao2", "Presión parcial arterial de oxígeno", "mmHg", 94),
        fijo("rvp", "Resistencia vascular pulmonar", "mmHg·min/L", 1.5),
        fijo("fr", "Fracción basal de resistencia atribuida al tramo", "1", .10),
        fijo("gpmax", "Conductancia máxima del puente", "mL/min/mmHg", 3.6, CALC),
        fijo("gnmax", "Conductancia máxima nativa", "mL/min/mmHg", 9, CALC),
        fijo("ga", "Conductancia al reservorio", "mL/min/mmHg", 3, CALC),
        fijo("gv", "Conductancia de salida", "mL/min/mmHg", 1.45, CALC),
        fijo("c", "Distensibilidad del reservorio", "mL/mmHg", .0014, CALC),
        fijo("compresion", "Factor de compresión externa", "1", .86, CALC),
        fijo("amplitud", "Amplitud relativa de la onda de origen", "1", .83, CALC)
    ]

    def bloque(id_, insumos, productos, regla, fuente=ENLACE + "#Resolver"):
        salidas = [dict(id=i, unidad=u) for i, u in productos]
        return dict(id=id_, lee=insumos.split(), produce=salidas, regla=regla, fuente=fuente)

    bloques = [
        bloque("calibre", "tono", [("radio_rel", "1")], "Radio relativo = 1 − 0,705 × tono."),
        bloque("conductancia_local", "radio_rel", [("g_local", "1")],
               "Conductancia relativa = radio relativo elevado a la cuarta potencia en un tramo ideal."),
        bloque("equivalente", "fr g_local gp", [("gp_efectiva", "1")],
               "Conductancia relativa del puente = gp / (1 − fr + fr / g_local)."),
        bloque("presion_origen", "pam delta", [("po", "mmHg")],
               "La presión de origen es pam + delta limitada al intervalo de 0 a 135 mmHg."),
        bloque("coronaria", "po gn gp_efectiva pam pvc gpmax gnmax ga gv c compresion amplitud",
               [("q_puente", "mL/min"), ("q_nativa", "mL/min"), ("q_region", "mL/min"),
                ("q_salida", "mL/min"), ("p_distal", "mmHg"), ("p_reservorio", "mmHg")],
               "Solución conjunta del ciclo periódico con ondas sintéticas de la tabla Base. La presión del reservorio se resuelve por integración trapezoidal implícita y búsqueda de un punto fijo. q_region suma las ramas con signo. La salida puede diferir de esa entrada durante el almacenamiento.",
               CALC + "#Resolver"),
        bloque("resumen", "q_puente q_nativa q_region",
               [("media_puente", "mL/min"), ("media_nativa", "mL/min"), ("media_region", "mL/min"),
                ("pi", "1"), ("diastolica", "%"), ("retrogrado", "%"), ("error_balance", "mL/min")],
               "Media por ciclo y residuo media_puente + media_nativa − media_region. PI = (máximo − mínimo) / media si la media supera la tolerancia positiva. La fracción diastólica usa el volumen anterógrado y la retrógrada el volumen absoluto. Sin denominador válido se omite el índice.",
               CALC + "#Serie"),
        bloque("oxigeno", "hb sat pao2", [("cao2", "mL O₂/dL")],
               "Contenido arterial = 1,34 × hb × sat + 0,0031 × pao2."),
        bloque("bomba", "fc vs", [("gc", "L/min")], "Gasto cardíaco = vs × fc / 1000."),
        bloque("transporte", "gc cao2", [("do2", "mL O₂/min")], "Aporte global = gc × 10 × cao2."),
        bloque("presion_pulmonar", "pai gc rvp", [("papm", "mmHg")],
               "Presión arterial pulmonar media = pai + gc × rvp. Se supone igualdad de gastos medios."),
        bloque("gradiente_renal", "pam pvc", [("gradiente", "mmHg")],
               "Gradiente aproximado = pam − pvc. Se desconoce la filtración.")
    ]
    return dict(alcance="Conexiones es un ensayo opcional. Las entradas de sus mandos son supuestos docentes. Las presiones y las conductancias de una persona no se deducen de una traza.",
                entrada_normalizada="Cada mando usa f entre 0 y 1. La etiqueta Aorta menos origen invierte el signo de delta y refleja el valor tras aplicar el límite.",
                entradas=entradas, constantes=constantes, bloques=bloques,
                memoria="El estado periódico se resuelve dentro de coronaria. La traza guardada, la posición de los trazadores y la disponibilidad del sensor pertenecen a la vista. Ninguna salida del sensor regula el circuito.",
                medida="Cuando falta el registro se ocultan el caudal y los índices del sensor. La simulación de las dos ramas continúa. En Curvas, además de PIValido, la media debe alcanzar 1 mL/min y el 2,5 % del mayor extremo absoluto para mostrar el PI. Es un criterio gráfico.",
                referencias=re.findall(r'TEXT\("(https://[^"]+)"\)', (MOTOR / "AstraOperacionEnlace.cpp").read_text("utf8")))


def estado():
    return {
        "alcance": "Memoria de la sesión. El contrato describe los campos y omite los valores de los relojes de narración y reproducción.",
        "registro": ["Id", "Tiempo", "Pausa", "Giro", "Elev", "Zoom", "Reloj", "U", "Manual", "Fijo",
                     "Mandos", "Viaje", "Parte", "NombrePieza", "FaltaRegistro", "Organo", "Pieza", "Posicion",
                     "Comparar", "Traza"],
        "guardar": "La entrada por op.ir. desde o hacia una rama conserva la vista en Pila, con capacidad para 18 registros. Un salto entre dos principales limpia la pila.",
        "volver": "op.volver cierra primero un panel abierto. Después recupera la última entrada de Pila. Sin pila, una rama abre su padre al inicio y un paso principal abre la portada.",
        "visitar": "op.fisio y op.atlas. guardan Contexto. op.retorno restaura ese registro.",
        "conexion": "op.red guarda Regreso al entrar. op.red.guardar conserva el ensayo, la fase, los trazadores y el estado del sensor. op.red.volver repone esa referencia en modo libre. op.red.cerrar sale a la vista previa una vez cerradas las notas.",
        "repetir": "op.rebobinar vuelve al inicio de la vista o a la base del ensayo manual. La traza previa sirve para comparar. op.reanudar retoma la narración.",
        "fuente": "motor/AstraOperacion.cpp#Guardar,Restaurar,Derivar,Regresar y motor/AstraOperacionEnlace.cpp#OrdenRed"
    }


def ensayo(id_):
    if id_ in GRAFICAS:
        return (5 if id_ == "registro" else 0), "Copia la presión de origen y ambas conductancias activas. El circuito del paso usa un mando directo de presión de 50 a 125 mmHg."
    if id_ in CALIBRE:
        return 1, "El tono inicial procede de la fase de la ilustración. Su valor no es una dosis ni una medición angiográfica."
    if id_ == "pulmon":
        return 3, "La referencia toma 5 L/min de gasto y la presión auricular del ensayo."
    if id_ == "rinon":
        return 4, "La referencia toma 85 mmHg de presión arterial y la presión venosa del ensayo."
    if id_ == "aporte":
        return 2, "La referencia toma el volumen sistólico del ensayo."
    return (2 if id_ in ("cuerpo", "vigilancia") else 5 if id_ == "sensor" else 0), "La red arranca con sus supuestos de referencia, sin importar datos clínicos."


def controles(id_):
    if id_ in evidencia.LECTURAS:
        return ["op.estudio.abrir"]
    if id_ in GRAFICAS:
        return ["op.var.presion", "op.var.nativa", "op.var.puente", "op.var.fase", "op.senal",
                "op.caso.0", "op.memoria", "op.comparar", "op.desvios"]
    if id_ in SISTEMAS:
        return ["op.var.sistema"]
    if id_ == "segmento":
        return ["op.var.normal", "op.var.menor", "op.var.fase"]
    if id_ in ECOS:
        return ["op.var.video"]
    if id_ == "plano":
        return [f"op.parte.{n}" for n in range(4)]
    return []


def datos_fisicos():
    """Magnitudes con origen explícito. Las cohortes se leen de sus tablas."""
    datos = {k: [] for k in FICHAS}

    def poner(k, id_, unidad, valor, tipo, condicion, fuente, intervalo=None):
        datos[k].append(dict(id=id_, unidad=unidad, valor=valor, tipo=tipo, condicion=condicion,
                             fuente=fuente, intervalo=intervalo))

    # La escala manual de una gráfica local y el dominio de la red son distintos.
    texto = archivo(CALC).read_text("utf-8-sig")
    ensayos = texto.split("Entrada Casos[4]=", 1)[1].split(";", 1)[0]
    casos = [[float(v) for v in q.split(",")] for q in re.findall(r"\{([^{}]+)\}", ensayos)]
    tabla = (PROYECTO / PRUEBA).read_text("utf8").splitlines()[1:5]
    comprobar(len(casos) == len(tabla) == 4, "Ha cambiado la tabla de casos del circuito")
    for k in GRAFICAS | {"sensor"}:
        idx = CASOS.get(k, 0)
        ids = [0, idx] if idx else [0]
        if k == "registro":
            poner(k, "caudal_sensor", "mL/min", None, "desconocido", "Sin registro durante el hueco", FLUJO + "#Curvas")
        for j in ids:
            estado = "Referencia" if j == 0 else "Cambio aislado antes de volver"
            for v, unidad, valor in zip(["po", "gn", "gp_efectiva"], ["mmHg", "1", "1"], casos[j]):
                poner(k, v, unidad, valor, "supuesto", estado, CALC + f"#Casos[{j}]")
            if k == "sensor":
                poner(k, "tiempo_transito", "s", None, "desconocido", "La posición de la sonda es ilustrativa", "medida")
                continue
            campos = tabla[j].split()
            comprobar(int(campos[0]) == j and len(campos) == 11, f"Resultados del circuito, caso {j}")
            for pos, v in ((1, "media_puente"), (7, "media_nativa"), (8, "media_region"), (4, "pi")):
                valor = float(campos[pos]) if campos[pos] != "--" else None
                poner(k, v, "1" if v == "pi" else "mL/min", valor,
                      "calculado" if valor is not None else "indefinido",
                      estado + (" con PI sin denominador positivo válido" if valor is None else ""),
                      PRUEBA + f"#caso {j}")
        poner(k, "pam", "mmHg", 95, "supuesto", "Presión aórtica del circuito local", CALC + "#Resolver")
        poner(k, "pvc", "mmHg", 6, "supuesto", "Presión de salida del circuito local", CALC + "#Resolver")

    for k in ECOS:
        poner(k, "fc", "latidos/min", 75, "supuesto", "Modelo independiente", CLINICA + "#Instrumentos")
        poner(k, "fc_estudio", "latidos/min", 104, "publicado", "Pantalla del video 2 de Jan", "jan")
    poner("segmento", "amplitud_relativa", "%", 100, "supuesto", "Máximo de la referencia", CLINICA + "#Instrumentos")
    poner("segmento", "amplitud_relativa", "%", 12, "supuesto", "Centro del segmento alterado", CLINICA + "#Instrumentos")
    poner("heparina", "tiempo_coagulacion_activado", "s", None, "desconocido", "Se explica el ensayo sin informar un resultado", "hep")

    for k in ("inversion", "relectura"):
        poner(k, "media_puente", "mL/min", -15, "publicado", "Gong, torácica en la primera medición", "gong")
    poner("inversion", "media_safena", "mL/min", 107, "publicado", "Gong, otro conducto en la primera medición", "gong")
    poner("inversion", "diferencia_central_radial", "mmHg", None, "publicado", "Gong, presión central menos radial izquierda, intervalo aproximado", "gong",
          dict(tipo="aproximado", inferior=30, superior=40))
    poner("relectura", "media_puente", "mL/min", 49, "publicado", "Gong, torácica con nuevo origen", "gong")
    poner("relectura", "media_safena", "mL/min", 72, "publicado", "Gong, safena tras el cambio de origen, lectura en C", "gong")
    poner("reevaluacion", "alta_tras_segunda_operacion", "días", 9, "publicado", "Desenlace que describen los autores para esta persona", "spasmo")

    def filas(nombre):
        with (PROYECTO / "calibracion" / nombre).open(encoding="utf-8-sig", newline="") as f:
            return list(csv.DictReader(f))
    resultados = {(x["modelo"], x["serie"]): x for x in filas("resultados.csv")}
    parametros = {x["modelo"]: x for x in filas("parametros.csv")}["ajuste"]
    for k, fuente, tabla, series in (
        ("mediciones", "half", "datos_ajuste.csv", ["halfwerk_ocluida", "halfwerk_abierta"]),
        ("externa", "reserva", "datos_externos.csv", ["leviner_request"])
    ):
        poblacion = "personas" if k == "mediciones" else "injertos"
        tabla_datos = {x["serie"]: x for x in filas(tabla)}
        poner(k, "muestra", poblacion, int(tabla_datos[series[0]]["n"]), "publicado", "Unidad de análisis de la tabla", fuente)
        for var, campo, unidad in (("pam", "PAM_mmHg", "mmHg"), ("fc", "FC_lpm", "latidos/min")):
            poner(k, var, unidad, float(parametros[campo]), "supuesto", "Condiciones del ensayo ajustado a Halfwerk", "calibracion/parametros.csv#ajuste")
        for serie in series:
            fila = tabla_datos[serie]
            detalle = "Vía nativa " + fila["situacion"] if k == "mediciones" else "Serie externa REQUEST"
            for var, campo, prefijo, unidad in (("media_puente", "Q_mL_min", "Q", "mL/min"), ("pi", "PI_adim", "PI", "1")):
                q1, q3 = [float(fila[prefijo + sufijo]) for sufijo in ("_p25", "_p75")]
                poner(k, var, unidad, float(fila[campo]), "publicado", detalle + ", mediana", fuente,
                      dict(tipo="cuartiles", inferior=q1, superior=q3))
                resultado = resultados["ajuste", serie]
                poner(k, var, unidad, round(float(resultado[prefijo + "_simulado" + ("_mL_min" if prefijo == "Q" else "")]), 2),
                      "calculado", detalle + ", ajuste a dos medianas de Halfwerk", f"calibracion/resultados.csv#ajuste/{serie}")
        if k == "externa":
            valor = resultados["condiciones", "leviner_request"]["Q_simulado_mL_min"]
            poner(k, "media_puente", "mL/min", round(float(valor), 2), "calculado", "Conductancias originales con las condiciones de la prueba",
                  "calibracion/resultados.csv#condiciones/leviner_request")

    def sistema(k, variable, unidad, valor, condicion="Fijo en este ensayo", tipo="supuesto"):
        poner(k, variable, unidad, valor, tipo, condicion, FLUJO + "#Sistemas")
    for var, unidad, valor in (("fc", "latidos/min", 75), ("hb", "g/dL", 15), ("sat", "1", .967), ("pao2", "mmHg", 94)):
        sistema("aporte", var, unidad, valor)
    contenido = 1.34 * 15 * .967 + .0031 * 94
    sistema("aporte", "cao2", "mL O₂/dL", round(contenido, 5), tipo="calculado")
    sistema("pulmon", "gc", "L/min", 5)
    sistema("pulmon", "rvp", "mmHg·min/L", 1.5)
    sistema("rinon", "pam", "mmHg", 85)
    for condicion, vs, pai, pvc in (("Referencia", 70, 8, 5), ("Cambio aislado", 44, 18, 18)):
        gc = vs * 75 / 1000
        sistema("aporte", "vs", "mL/latido", vs, condicion)
        sistema("aporte", "gc", "L/min", gc, condicion, "calculado")
        sistema("aporte", "do2", "mL O₂/min", round(gc * 10 * contenido, 5), condicion, "calculado")
        sistema("pulmon", "pai", "mmHg", pai, condicion)
        sistema("pulmon", "papm", "mmHg", pai + 5 * 1.5, condicion, "calculado")
        sistema("rinon", "pvc", "mmHg", pvc, condicion)
        sistema("rinon", "gradiente", "mmHg", 85 - pvc, condicion, "calculado")
    return datos


def entradas(id_):
    """Las entradas cuantitativas corresponden al paso, nunca al paciente."""
    def campo(estado="desconocido", variables="", indicacion="Esta vista no calcula esa entrada."):
        return dict(estado=estado, variables=variables.split(), alcance=indicacion)
    local, sistema = campo(), campo()
    bloques = []
    if id_ in GRAFICAS or id_ == "sensor":
        local = campo("simulado", "po gn gp_efectiva", "Condiciones del circuito local de las dos ramas.")
        sistema = campo("supuesto", "pam pvc", "Condiciones de contorno del circuito. Se desconoce el gasto de la persona.")
        bloques = ["coronaria", "resumen"]
    elif id_ == "segmento":
        local = campo("simulado", "amplitud_relativa", "Desplazamiento programado respecto de la referencia.")
    elif id_ == "aporte":
        sistema = campo("supuesto", "vs fc hb sat pao2", "El volumen sistólico cambia por hipótesis independiente.")
        bloques = ["oxigeno", "bomba", "transporte"]
    elif id_ == "pulmon":
        local = campo("supuesto", "pai rvp", "Presión de salida variable y resistencia pulmonar fija.")
        sistema = campo("supuesto", "gc", "El gasto medio se mantiene fijo en la vista.")
        bloques = ["presion_pulmonar"]
    elif id_ == "rinon":
        sistema = campo("supuesto", "pam pvc", "La presión venosa central aproxima la presión de salida del riñón.")
        bloques = ["gradiente_renal"]
    elif id_ in ("mediciones", "externa"):
        sistema = campo("supuesto", "pam fc", "Contexto de la comparación de grupos. El circuito interactivo usa otra referencia.")
    return local, sistema, bloques


def descripcion(id_):
    if id_ in GRAFICAS:
        return ("simulada", "Circuito docente de dos ramas", "Comparación con el ciclo de referencia")
    if id_ in SISTEMAS:
        return ("simulada", "Ejemplo sistémico independiente", "Referencia y cambio de una entrada")
    return EVIDENCIA.get(id_, ("esquema", "Atlas y caso docente de bypass", "Etapa de la variante sin bomba"))


def desvio(seq, por):
    primero = por[seq[0]]
    padre = por[primero["origen"]]
    return dict(ruta=primero["ruta"], nombre=primero["rama"], desde=padre["id"], entrada=seq[0],
                pasos=seq, pregunta=PREGUNTAS_RAMA[seq[0]], abrir="op.ir." + seq[0],
                regresar="op.volver", regreso_directo=padre["id"], continuar=padre["siguiente"])


def ficha(n, por, fuentes, valores):
    id_ = n["id"]
    ref, accion, senal, falta = FICHAS[id_]
    tipo, sujeto, momento = descripcion(id_)
    local, sistema, bloques = entradas(id_)
    indice, transferencia = ensayo(id_)
    original = n["origen"] or id_
    padre = por[original]
    modos = {"resistencia": [3], "segmento": [10, 11], "reevaluacion": [16]}.get(id_, [n["fase"]])
    anclas = [dict(id=int(num), nombre=nombre, abrir=f"op.atlas.{i}") for i, (num, nombre)
              in enumerate(zip(n["ancla"].split(), n["nombres_piezas"], strict=True))]
    opciones = [dict(id=q, abrir="op.ir." + q, pregunta=PREGUNTAS_RAMA[q]) for q in padre["ramas"]]
    mandos = controles(id_)
    if opciones and "op.desvios" not in mandos:
        mandos.append("op.desvios")
    enlaces = [dict(id=fuentes[titulo], titulo=titulo, url=url, copiar=f"op.fuente.{j}")
               for j, (titulo, url) in enumerate(n["fuentes"])]
    if id_ == "heparina":
        enlaces = evidencia.fuentes_adicionales(archivo, enlaces)
    return {
        "id": id_, "orden": n["orden"], "grupo": n["grupo"], "etapa": n["etapa"],
        "titulo": n["titulo"], "pregunta": n["pregunta"], "comando": n["comando"],
        "escena": dict(capitulo="by_" + id_, modelo=n["modelo"], fase=n["fase"], modos_visibles=modos,
                       panel=n["panel"], anclas=anclas),
        "referencia": ref, "entrada": dict(contexto=n["entrada"], local=local, sistemica=sistema),
        "accion": accion, "instrumento": dict(nombre=n["instrumento"], senal=senal),
        "observacion": dict(tipo=tipo, sujeto=sujeto, momento=momento, caso=n["caso"] or None,
                            lectura=n["resultado"], medios=MEDIOS.get(id_, [])),
        "limite": n["limite"], "pendiente": falta,
        "vinculo": dict(destino=n["vinculo"], abrir="op.fisio", volver="op.retorno"),
        "datos_fisicos": valores, "bloques_calculo": bloques,
        "navegacion": dict(ruta=n["ruta"], posicion=n["local"], tramo=n["rama"] or None,
                           anterior=n["anterior"] or None, siguiente=n["siguiente"] or None,
                           origen=n["origen"] or None, opciones=opciones,
                           al_terminar="siguiente" if n["siguiente"] else "mapa" if n["principal"] else "volver",
                           abrir="op.ir." + id_, controles=mandos),
        "estado_guardado": dict(vista=id_, referencia=original, volver="op.volver",
                                sin_historial=n["origen"] or "inicio", rebobinar="op.rebobinar"),
        "conexiones": dict(abrir="op.red", panel=f"op.red.ver.{indice}", entrada=transferencia),
        "fuentes": enlaces
    }


def medios(procedencia):
    salida = []
    for nombre, c in sorted(procedencia.items()):
        comprobar(Path(nombre).name == nombre and sha(ACTIVOS / nombre) == c["sha256"],
                  "Archivo distinto del publicado en procedencia.json " + nombre)
        nodos = [k for k in FICHAS if nombre in MEDIOS.get(k, [])]
        salida.append(dict(archivo=nombre, nodos=nodos, autor=c["autor"], caso=c["caso"], figura=c["figura"],
                           licencia=c["licencia"], condiciones=c["condiciones"], url=c["url"],
                           original=c["fuente"], huella_original=c["original"], cambio=c["cambio"],
                           sha256=c["sha256"], recurso=c.get("recurso")))
    return salida


def contrastar(r, guion):
    """Solo compara datos de autoría estables. El reloj es responsabilidad del montaje."""
    ns = r["nodos"]
    comprobar(len(ns) == len(guion["nodos"]) == 45, "Se esperaban 45 etapas")
    comprobar([n["id"] for n in ns] == list(FICHAS), "Orden o identidad de las 45 fichas")
    for n, g in zip(ns, guion["nodos"], strict=True):
        for clave, original in g.items():
            if clave == "marcas":
                continue
            comprobar(n[clave] == json.loads(json.dumps(original)),
                      f"{n['id']}.{clave} difiere de guion.py")
    comprobar(r["orden_pelicula"] == guion["pelicula"], "Orden documental distinto de guion.py")


def cargar():
    r = leer(ACTIVOS / "recorrido.json")
    guion = runpy.run_path(str(PROYECTO / "guion.py"))
    contrastar(r, guion)
    return r, guion, leer(ACTIVOS / "procedencia.json")


def conexiones():
    manual = laboratorio.manual()
    manual["puntero"] = lectura.contrato(archivo, manual["celdas"])
    return manual


def generar(r, guion, procedencia, leccion=None):
    contrastar(r, guion)
    modelo.configurar(archivo(CALC))
    f5 = grafo()
    por = {n["id"]: n for n in r["nodos"]}
    catalogo = {v: k for k, v in guion["fuente"].items()}
    valores = datos_fisicos()
    secuencias = guion["ramas"]
    return {
        "$schema": "./contrato.schema.json", "version": VERSION, "revision_recorrido": r["version"],
        "procedimiento": "bypass",
        "variante": "Torácica interna izquierda a descendente anterior con el corazón latiendo y sin circulación extracorpórea.",
        "alcance": "Guía del modelo docente y sus límites. Los casos publicados, los ajustes de grupo y las simulaciones son independientes.",
        "navegacion": {
            "principal": guion["principal"],
            "desvios": [desvio(seq, por) for seq in secuencias],
            "orden_documental": r["orden_pelicula"],
            "siguiente": "op.sig", "anterior": "op.ant", "mapa": "op.mapa",
            "buscar": "op.buscar", "referencias": "op.fuentes", "atlas": "op.anatomia",
            "estado": estado()
        },
        "calculo": f5,
        "calculo_f6": modelo.grafo_f6(f5),
        "conexiones": conexiones(),
        "practica": laboratorio.contrato(leer(ACTIVOS / "laboratorio.json")),
        "vinculo": vinculo.contrato(leer(ACTIVOS / "vinculo.json")),
        "abdomen": abdomen.contrato(leccion or abdomen.Leccion(archivo)),
        "casos": evidencia.contrato(archivo, r),
        "comparacion": contraste.contrato(archivo, r),
        "medios": medios(procedencia),
        "pasos": [ficha(n, por, catalogo, valores[n["id"]]) for n in r["nodos"]]
    }


def validar_forma(documento, esquema=None):
    """Comprueba el vocabulario usado aquí. No requiere descargar metadatos."""
    raiz = leer(ESQUEMA) if esquema is None else esquema
    tipos = {
        "integer": lambda x: type(x) is int,
        "boolean": lambda x: type(x) is bool,
        "number": lambda x: type(x) in (int, float) and math.isfinite(x),
        "string": lambda x: isinstance(x, str), "array": lambda x: isinstance(x, list),
        "object": lambda x: isinstance(x, dict), "null": lambda x: x is None,
    }

    def admite(v, regla):
        try:
            visitar(v, regla, "$")
        except ValueError:
            return False
        return True

    def visitar(v, s, ruta):
        if "$ref" in s:
            visitar(v, raiz["$defs"][s["$ref"].removeprefix("#/$defs/")], ruta)
        if "type" in s:
            comprobar(tipos[s["type"]](v), ruta + " requiere " + s["type"])
        if "const" in s:
            comprobar(v == s["const"], ruta + " valor fijo distinto")
        if "enum" in s:
            comprobar(v in s["enum"], ruta + " valor fuera del vocabulario")
        if "anyOf" in s:
            comprobar(any(admite(v, q) for q in s["anyOf"]), ruta + " valor no admitido")
        for condicion in s.get("allOf", []):
            visitar(v, condicion, ruta)
        if "if" in s:
            visitar(v, s.get("then", {}) if admite(v, s["if"]) else s.get("else", {}), ruta)
        if isinstance(v, dict):
            campos = s.get("properties", {})
            faltan = set(s.get("required", [])) - v.keys()
            comprobar(not faltan, f"{ruta} faltan {sorted(faltan)}")
            if s.get("additionalProperties") is False:
                extra = v.keys() - campos.keys()
                comprobar(not extra, f"{ruta} sobran {sorted(extra)}")
            for k, regla in campos.items():
                if k in v:
                    visitar(v[k], regla, ruta + "." + k)
        elif isinstance(v, list):
            comprobar(s.get("minItems", 0) <= len(v) <= s.get("maxItems", math.inf), ruta + " longitud incorrecta")
            if s.get("uniqueItems"):
                firmas = {json.dumps(x, sort_keys=True, ensure_ascii=False) for x in v}
                comprobar(len(v) == len(firmas), ruta + " valores repetidos")
            if "items" in s:
                for i, item in enumerate(v):
                    visitar(item, s["items"], f"{ruta}[{i}]")
        elif isinstance(v, str):
            comprobar(len(v) >= s.get("minLength", 0), ruta + " texto vacío")
            if "pattern" in s:
                comprobar(re.search(s["pattern"], v), ruta + " formato incorrecto")
        elif type(v) in (int, float):
            comprobar(s.get("minimum", -math.inf) <= v <= s.get("maximum", math.inf), ruta + " fuera de rango")
    visitar(documento, raiz, "$")


def validar_red(calculo, vinculado=False):
    """Cada variable se resuelve una sola vez, antes de ser leída."""
    unidades, padres, bloques = {}, {}, set()
    for x in calculo["entradas"] + calculo["constantes"]:
        i = x["id"]
        comprobar(i not in unidades, f"Entrada de cálculo repetida {i}")
        unidades[i] = x["unidad"]
        padres[i] = {i}
        if "minimo" in x:
            comprobar(x["minimo"] <= x["valor"] <= x["maximo"], f"Valor inicial de {i}")
    for b in calculo["bloques"]:
        i = b["id"]
        comprobar(i not in bloques, "Bloque repetido " + i)
        bloques.add(i)
        comprobar(set(b["lee"]) <= unidades.keys(), f"Insumo ausente, adelantado o circular en {i}")
        raices = set().union(*(padres[x] for x in b["lee"]))
        for y in b["produce"]:
            comprobar(y["id"] not in unidades, "Doble productor " + y["id"])
            unidades[y["id"]] = y["unidad"]
            padres[y["id"]] = raices
    dependencias = {
        "gc": {"fc", "vs"}, "do2": {"fc", "vs", "hb", "sat", "pao2"},
        "papm": {"fc", "vs", "pai", "rvp"}, "gradiente": {"pam", "pvc"}
    }
    referencia = grafo()
    if vinculado:
        globales = {"fc", "perdida", "carga"}
        dependencias = {k: globales for k in ("pam", "pvc", "vs", "pai", "papm", "flujo_pulmonar",
                                               "rvp", "gc", "fe", "gradiente", "onda_ao", "onda_vi",
                                               "acortamiento", "vtd", "vts", "volumen_vi", "deriva", "cierre")}
        dependencias["do2"] = globales | {"hb", "sat", "pao2"}
        comprobar(globales | {"tono", "delta", "gn", "gp"} <= padres.get("media_region", set()),
                  "Acoplamiento coronario incompleto en F6")
        referencia = modelo.grafo_f6(referencia)
    for salida, insumos in dependencias.items():
        comprobar(padres.get(salida) == insumos, "Dependencia sistémica indebida en " + salida)
    for campo in referencia:
        comprobar(calculo[campo] == referencia[campo], "El cálculo difiere de la edición en " + campo)
    return bloques, unidades


def validar_practica(d):
    """Cruza la cuadrícula, sus destinos y los relojes con la lección definitiva."""
    clase = leer(ACTIVOS / "laboratorio.json")
    pcm = ACTIVOS.parent / "by_laboratorio.pcm"
    if pcm.is_file():
        comprobar(sha(pcm) == clase["aplicacion"], "No coincide la voz de la aplicación")
    modelo.configurar(archivo(CALC))
    manual = d["conexiones"]
    comprobar(manual == conexiones(), "Cambió la correspondencia con el modo manual")
    etapas_con_cambio = [k for r in manual["entrada_f5"]["reglas"] for k in r["etapas"]]
    comprobar(len(etapas_con_cambio) == len(set(etapas_con_cambio)) and
              set(etapas_con_cambio) == GRAFICAS | SISTEMAS | CALIBRE,
              "Las reglas de importación de F5 no cubren las etapas previstas")
    celdas = {x["id"]: x for x in manual["celdas"]}
    vistas = {x["foco"]: x["vista"] for x in manual["vistas"]}
    for modo, orden in (("calculo", "orden_f5"), ("calculo_f6", "orden_f6")):
        red = d[modo]
        unidades = {x["id"] for x in red["entradas"] + red["constantes"]}
        unidades.update(x["id"] for b in red["bloques"] for x in b["produce"])
        comprobar({x["id"] for x in red["entradas"]} == set(manual[orden]), "Faltan mandos en " + modo)
        for celda in celdas.values():
            comprobar(set(celda["lee"]) <= unidades and vistas[celda["foco"]] == celda["vista"],
                      "Celda sin productor o destino en " + modo)
    p = d["practica"]
    original = laboratorio.contrato(clase)
    for i, (fila, esperada) in enumerate(zip(p["pasos"], original["pasos"])):
        comprobar(fila == esperada, f"La frase {i} difiere de la lección o del motor")
        comprobar(set(fila["resaltadas"]) <= celdas.keys(), f"Celdas ausentes en la frase {i}")
        for punto in fila["puntos"]:
            comprobar(vistas[punto["foco"]] == punto["vista"], f"Foco sin destino en la frase {i}")
    for clave in original:
        comprobar(p[clave] == original[clave], "Datos de la práctica incoherentes en " + clave)


def validar_vinculo(d):
    """Comprueba el enlace al modelo, los estados y los 37 límites de frase."""
    clase = leer(archivo(vinculo.CLASE))
    pcm = ACTIVOS.parent / "by_vinculo.pcm"
    if pcm.is_file():
        comprobar(sha(pcm) == clase["aplicacion"], "No coincide la voz de la lección vinculada")
    v = d["vinculo"]
    original = vinculo.contrato(clase)
    vistas = {x["foco"]: x["vista"] for x in d["conexiones"]["vistas"]}
    celdas = {x["id"] for x in d["conexiones"]["celdas"]}
    estados = {x["id"]: x for x in v["estados"]}
    base = estados[v["referencia"]["estado"]]
    comprobar(base["mandos"] == modelo.F6, "La referencia inicial no usa los mandos de F6")
    for i, (frase, esperada) in enumerate(zip(v["pasos"], original["pasos"])):
        comprobar(frase == esperada, f"La frase vinculada {i} difiere del guion o del motor")
        comando = v["corte"]["vista"] if frase["corte"] else vistas[frase["foco"]]
        comprobar(frase["vista"] == comando and set(frase["resaltadas"]) <= celdas,
                  f"Destino o celda incorrectos en F6, frase {i}")
        for punto in frase["puntos"]:
            actual = estados[punto["estado"]]
            comprobar(punto["referencia"] in estados and actual["salidas"]["media_puente"] == punto["sensor_mL_min"],
                      f"Referencia o señal incorrectas en F6, frase {i}")
            comprobar(punto["u_guia"] == punto["u_manual"], f"Cambio de encuadre al explorar F6, frase {i}")
    for clave in original:
        comprobar(v[clave] == original[clave], "Datos de la lección vinculada incoherentes en " + clave)


def validar(d, leccion=None):
    validar_forma(d)
    bloques, unidades = validar_red(d["calculo"])
    validar_red(d["calculo_f6"], vinculado=True)
    validar_practica(d)
    validar_vinculo(d)
    abdomen.validar(d["abdomen"], leccion or abdomen.Leccion(archivo))
    comprobar(d["casos"] == evidencia.contrato(archivo, leer(ACTIVOS / "recorrido.json")),
              "Los casos no se corresponden con los materiales, el lector o las cifras publicadas")
    comprobar(d["comparacion"] == contraste.contrato(archivo, leer(ACTIVOS / "recorrido.json")),
              "La comparación no se corresponde con las publicaciones o los ciclos verificados")
    por = {n["id"]: n for n in d["pasos"]}
    comprobar(list(por) == list(FICHAS), "Orden incorrecto o identificador repetido")
    nav = d["navegacion"]
    principal, des = nav["principal"], nav["desvios"]
    todas = principal + [q for b in des for q in b["pasos"]]
    comprobar(todas == list(por), "Partición de la ruta y sus ramas")
    comprobar(set(x["entrada"] for x in des) == set(PREGUNTAS_RAMA), "Grupos de desvío incoherentes")
    comprobar(nav["orden_documental"] == [q for k in principal for q in
              ([k] + [s for b in des if b["desde"] == k for s in b["pasos"]])],
              "El orden documental debe visitar cada desvío tras su paso de origen")
    for idx, b in enumerate(des, 1):
        k = b["desde"]
        comprobar(k in principal and b["ruta"] == idx, f"Origen o número de rama incorrecto {idx}")
        primero = b["entrada"]
        comprobar(primero == b["pasos"][0] and b["nombre"] == por[primero]["navegacion"]["tramo"] and
                  b["pregunta"] == PREGUNTAS_RAMA[primero] and b["abrir"] == "op.ir." + primero and
                  b["regreso_directo"] == k and b["continuar"] == por[k]["navegacion"]["siguiente"],
                  "Rama sin retorno coherente " + primero)
    for ruta, seq in enumerate([principal] + [b["pasos"] for b in des]):
        for j, i in enumerate(seq):
            n = por[i]
            v = n["navegacion"]
            padre = des[ruta - 1]["desde"] if ruta else None
            comprobar((v["ruta"], v["posicion"], v["origen"]) == (ruta, j, padre), "Ubicación incoherente " + i)
            comprobar(v["anterior"] == (seq[j-1] if j else None), "Anterior incorrecto " + i)
            comprobar(v["siguiente"] == (seq[j+1] if j+1 < len(seq) else None), "Siguiente incorrecto " + i)
            final = "siguiente" if j+1 < len(seq) else "volver" if ruta else "mapa"
            comprobar(v["al_terminar"] == final, "Final incorrecto " + i)
            opciones = [d0["entrada"] for d0 in des if d0["desde"] == (padre or i)]
            comprobar(opciones == [o["id"] for o in v["opciones"]], "Opciones incorrectas " + i)
            comprobar(all(o["abrir"] == "op.ir." + o["id"] for o in v["opciones"]), "Comando de rama incorrecto " + i)
            e = n["estado_guardado"]
            comprobar((e["vista"], e["referencia"], e["sin_historial"]) ==
                      (i, padre or i, padre or "inicio"), "Referencia de vuelta incorrecta " + i)
    medios_por_archivo = {m["archivo"]: m for m in d["medios"]}
    comprobar(len(medios_por_archivo) == len(d["medios"]), "Archivo repetido")
    valores = datos_fisicos()
    for orden, (i, n) in enumerate(por.items()):
        escena = n["escena"]
        comprobar(n["orden"] == orden and n["comando"] == "bypass " + i and
                  escena["capitulo"] == "by_" + i and n["navegacion"]["abrir"] == "op.ir." + i,
                  "Identidad nativa incorrecta " + i)
        mandos = controles(i)
        panel, origen = ensayo(i)
        comprobar(n["conexiones"] == dict(abrir="op.red", panel=f"op.red.ver.{panel}", entrada=origen),
                  "Entrada al laboratorio incoherente en " + i)
        if n["navegacion"]["opciones"] and "op.desvios" not in mandos:
            mandos.append("op.desvios")
        comprobar(n["navegacion"]["controles"] == mandos, "Mandos del panel " + i)
        for j, ancla in enumerate(escena["anclas"]):
            comprobar(ancla["abrir"] == f"op.atlas.{j}", "Índice local del atlas " + i)
        for j, fuente in enumerate(n["fuentes"]):
            comprobar(fuente["copiar"] == f"op.fuente.{j}", "Índice local de fuentes " + i)
        if i == "heparina":
            recoger = next(q for q in leer(ACTIVOS / "recorrido.json")["nodos"] if q["id"] == i)
            iniciales = n["fuentes"][:len(recoger["fuentes"])]
            comprobar(evidencia.fuentes_adicionales(archivo, iniciales) == n["fuentes"],
                      "Faltan las fuentes de la estructura o del detector")
        if i in ("heparina", "inversion", "relectura"):
            comprobar(tuple(n["observacion"][k] for k in ("tipo", "sujeto", "momento")) == descripcion(i),
                      "Origen de la observación " + i)
        comprobar(n["observacion"]["medios"] == MEDIOS.get(i, []), "Medios incorrectos " + i)
        comprobar(n["observacion"]["medios"] == [a for a, m in medios_por_archivo.items() if i in m["nodos"]],
                  "Índice inverso de medios incorrecto " + i)
        comprobar(set(n["bloques_calculo"]) <= bloques, "Bloque desconocido " + i)
        local, sistema, pasos = entradas(i)
        comprobar((local, sistema, pasos) == (n["entrada"]["local"], n["entrada"]["sistemica"], n["bloques_calculo"]),
                  "Alcance de la simulación incorrecto " + i)
        items = n["datos_fisicos"]
        for nombre in ("local", "sistemica"):
            comprobar(set(n["entrada"][nombre]["variables"]) <= {x["id"] for x in items if x["valor"] is not None},
                      "Falta una entrada cuantitativa " + i)
        for x in items:
            comprobar(unidades.get(x["id"], x["unidad"]) == x["unidad"], "Unidad incorrecta " + i)
            if "/" not in x["fuente"]:
                comprobar(x["fuente"] in {f["id"] for f in n["fuentes"]}, "Falta la fuente " + i)
            if x["intervalo"]:
                limites = x["intervalo"]
                comprobar(limites["inferior"] <= limites["superior"], "Intervalo invertido " + i)
                if limites["tipo"] == "cuartiles":
                    comprobar(x["valor"] is not None and limites["inferior"] <= x["valor"] <= limites["superior"],
                              "Mediana fuera de sus cuartiles " + i)
        comprobar(items == valores[i], "Magnitudes, unidades o procedencia incoherentes " + i)


def verificar_conexiones(motor):
    """Compara los mandos, el reloj y la selección de vistas con los fuentes locales."""
    partes = {
        "AstraOperacion.h": ["struct EstadoRed", "PruebaManual=false,MantenerEncuadre=false",
                             "ClaseLatido=false,CorteRed=false", "Existe=false,Corte=false"],
        "AstraOperacion.cpp": [
            't.Id="by_laboratorio"', 'leccion->GetArrayField("inicio")', 't.Frases.Num()!=33',
            'k==EKeys::F6)return c("op.red.modo")', 'k==EKeys::F5)return c("op.red")',
            'if(Demostracion)Practica(a)', 'RelojRed=0.;Seleccionar(a,ClaseLatido?2:0)',
            't.Id="by_vinculo"', 'segunda->GetArrayField("focos")', 'num!=AstraClaseVinculo::Total',
            'ClaseLatido=a.Cap().Id=="by_vinculo"', 'inicial.Acoplar=ClaseLatido',
            'Recalcular(inicial);Comparacion=Alterado=Vivo',
            'leccion.Inicio.IsValidIndex(frase)?leccion.Inicio[frase]:0.'
        ],
        "AstraOperacionEnlace.cpp": [
            "MantenerEncuadre=false;CorteRed=false;Enlace=FMath::Clamp(indice,0,5)",
            'c=="op.red.corte"&&o.Vivo.U.Acoplar', 'const bool mostrar=!o.CorteRed',
            'o.Seleccionar(a,2);o.CorteRed=mostrar', 'vinculo?"bypass vinculo":"bypass laboratorio"',
            'o.PruebaManual?o.ClaseLatido:o.Vivo.U.Acoplar&&a.Indice.Contains("by_vinculo")',
            'CorteRed=Enlace==2&&anterior.Corte&&Vivo.U.Acoplar',
            'Demostracion&&ClaseLatido?EnfasisLatido(ix,iy):Demostracion?',
            'const auto& antes=RedGuardada?Alterado:Comparacion',
            'FMath::Abs(cambio)>=.5*FMath::Pow(10.,-dec)',
            "v.Diferencia=Ajuste.Presion-v.Aorta", "v.Nativa=Ajuste.Nativa;v.Directa=Ajuste.Puente",
            "v.Aorta=85.;v.Venosa=5.+13.*EstadoOrgano", "v.Sistole=5000./75.;v.Auricula=8.+10.*EstadoOrgano",
            "v.Sistole=70.-26.*EstadoOrgano", "v.Tono=FMath::SmoothStep(0.,.5,U)",
            "v.Tono=1.-FMath::SmoothStep(.2,.69,U)", 'v.Tono=Es("distension")?1.-U:1.',
            "if(!Manual)FaltaRegistro=Oculto", "SenalAntes=FaltaRegistro", "RelojRed=Reloj;AntesDeVolver=Viaje",
            'calibre?1:Es("sensor")||Es("registro")?5:Es("pulmon")?3:Es("rinon")?4:',
            'Es("aporte")||Es("cuerpo")||Es("vigilancia")?2:0',
            "orden[]={0,5,1,2,3,4}", "Vivo=AstraOrganosEnRed::Resolver(valor,ResultadoCiclo)",
            'if(accion=="perdida"&&v.Acoplar)v.Perdida=.58*k',
            'if(accion=="carga"&&v.Acoplar)v.Carga=.86+.32*k',
            'if(accion=="media"&&!v.Acoplar)v.Aorta=60.+55.*k',
            'if(accion=="venosa")v.Venosa=5.+13.*k', 'if(accion=="radio")v.Tono=1.-k',
            'if(accion=="sistole")v.Sistole=44.+46.*k', 'if(accion=="auricula")v.Auricula=8.+10.*k',
            'if(accion=="nativa")v.Nativa=k', 'if(accion=="directa")v.Directa=k',
            "Comparacion=Vivo;Alterado=Vivo", 'if(o.Demostracion)return o.MandoPractica(a,c,f)',
            'o.PruebaManual?o.Frase:0', 'VueltaRed+dt/1.46', 'FaltaRegistro=SenalAntes',
            'FMath::Abs(largo)>2.*periodo', 'Reloj=RelojRed+tramo*(1.-k)',
            'AstraClaseVinculo::Posicion(Alterado.Ciclo,t)', 'Viaje=FMath::Lerp(Posicion,AntesDeVolver,k)',
            "Alternativa={Vivo.U,Comparacion.U,Alterado.U,Reloj,RelojRed,Viaje,AntesDeVolver,RedGuardada,FaltaRegistro,SenalAntes,true,CorteRed}",
            "anterior.U.Acoplar=!Vivo.U.Acoplar", "anterior.Tiempo=anterior.Marca=Reloj",
            "anterior.Viaje=anterior.Guardado=Viaje", "FaltaRegistro=anterior.Sinal",
            "Frase<=2?((iy==0&&ix>0)||(iy==1&&ix==1)||(Frase==0&&ix==2&&iy==1))",
            "Frase<=5?(ix==2&&iy==1)||(ix==1&&iy==1)", "Frase<12?(iy==1&&ix<2)",
            "Frase<17?(iy==0||(iy==1&&ix==1))", "Frase<22?iy==3:Frase<26?iy==4:Frase<31?iy==2:Enlace==destino"
        ],
        "AstraOperacionPractica.cpp": [
            "Inicio[]={0,14,18,27,32}", "Fin[]={13,17,26,31,33}", "Paso=1./60.",
            "double u=.15,double z=.85", "FMath::SmoothStep(u,z,(t-cap.Inicio[i])/(fin-cap.Inicio[i]))",
            "v.Tono=Avance(cap,t,7)*.5/.705", "v.Nativa=FMath::Lerp(.15,1.,Avance(cap,t,14))",
            "v.Sistole=70.-20.*Avance(cap,t,20,.08,.63)", "v.Auricula=8.+6.*Avance(cap,t,24,.12,.59)",
            "v.Venosa=6.+10.*Avance(cap,t,28,.08,.69)", "m.QPuente/35.48412,m.QNativa/22.,m.QLecho/48.79",
            "t-inicio+(j+.5)*d/5.", "Frase<32&&a.Tiempo>=c.Inicio[Frase+1]",
            "Frase<14?0:Frase<18?1:Frase<27?2:Frase<32?3:4",
            "((Frase>=3&&Frase<=5)||(Frase==0&&a.Tiempo>=3.83))?5:Frase>=6&&Frase<12?1:Frase>=18&&Frase<23?2:Frase>=23&&Frase<26?3:Frase>=26&&Frase<31?4:0",
            "FaltaRegistro=(Frase==3&&AE::Avance(c,a.Tiempo,3)>.88)||Frase==4",
            "AE::Avance(c,a.Tiempo,Frase,.03,.57)", "RedGuardada=z>=.999", "EnRetorno=z>.001&&!RedGuardada",
            "tramo=periodo+FMath::Fmod(tFin-tIni,periodo)", "Reloj=tramo*(1.-z)",
            "AE::En(PracticaPulso,base+Reloj)-AE::En(PracticaPulso,base)",
            "std::remainder(d,.336/v)", "fase(dif.X,1.35),fase(dif.Y,1.12),fase(dif.Z,1.35)",
            "PruebaManual=true;MantenerEncuadre=!ClaseLatido&&Frase==0", "RelojRed=0.;RedPausa=true",
            "if(ClaseLatido){PracticaLatido(a);return;}", "AstraClaseVinculo::En(a.Tiempo,c.Inicio.GetData(),c.Duracion)",
            "foco=seleccionado==6?2:seleccionado", "CorteRed=seleccionado==6;FaltaRegistro=false",
            "RedGuardada=d.Guardado;EnRetorno=d.Regresa", "Alterado=AstraOrganosEnRed::Resolver(d.Previos,anterior)",
            "AstraClaseVinculo::Posicion(Vivo.Ciclo,Reloj)", "Viaje=FVector(p.injerto,p.nativa,p.distal)",
            "Frase==35?AstraClaseVinculo::RegresoSonda(",
            "Resolver(d.Previos,ResultadoCiclo).Ciclo,Reloj,c.Inicio[35]-c.Inicio[31]",
            "a.MoverTiempo(f*a.Cap().Duracion)", 'c=="op.red.tomar"'
        ],
        "AstraOperacionVista.cpp": [
            "AstraOrganosEnRed::Pulso(ResultadoCiclo,Reloj)", "FMath::Clamp(Vivo.U.Sistole/70.,0.,1.)",
            "if((Demostracion||MantenerEncuadre)&&!ClaseLatido&&Frase==0)",
            "if(CorteRed&&Enlace==2&&Vivo.U.Acoplar)", "AstraInjerto::Caudal(e,10,.5,Reloj",
            ".49*FMath::SmoothStep(3.83,4.99,a.Tiempo)", ".49+.51*FMath::SmoothStep(2.63,3.83,a.Tiempo)",
            "AstraInjerto::Caudal(e,sensor?4:3,u,Reloj", "AstraInjerto::Calibre(e,Vivo.U.Tono,Reloj",
            "AstraOrganosBypass::Construir(e,Enlace-2,.92,Reloj"
        ],
        "AstraClaseVinculo.h": [
            "Total=37", "v.Acoplar=true;d.Previos.Acoplar=true",
            "while(i<Total-1&&tiempo>=inicio[i+1])i++", "Rampa((tiempo-inicio[j])/(fin-inicio[j]),a,z)",
            "i<=30", "k=primero?30:35", "t0=primero?0.:inicio[31]",
            "v.Perdida=.58*avance(8,.08,.82)", "v.Carga=1.+.18*avance(23,.08,.79)",
            "v.Tono=.5/.705*avance(31,.08,.78)", "primero?avance(30,.04,.71):avance(35,.03,.69)",
            "d.Reloj=(f+std::fmod(inicio[k]-t0,f))*(1.-r)", "d.Reloj=tiempo-(i==36?inicio[36]:t0)",
            "d.Regresa=r>0.&&r<1.;d.Guardado=r>=1.", "completos=std::floor(t/C::Periodo)*C::Periodo",
            "serie.En(n*C::Paso+.5*paso)", "delta.injerto/35.48412,delta.nativa/22.,delta.distal/48.79",
            "tramo=f+std::fmod(largo,f)", "k=reloj/tramo",
            "r.injerto+=k*std::remainder(a.injerto,.336/1.35)",
            "r.nativa+=k*std::remainder(a.nativa,.336/1.12)",
            "r.distal+=k*std::remainder(a.distal,.336/1.35)"
        ],
        "AstraEnlaceFisiologico.h": [
            "x.Perdida=Cota(x.Perdida,0.,.58,0.)", "x.Carga=Cota(x.Carga,.86,1.18,1.)",
            "FC=75.,Hb=15.,Sat=.967,PaO2=94.,RVP=1.5", "Contenido=1.34*Hb*Sat+.0031*PaO2"
        ],
        "AstraLatido.h": [
            "Resolucion=800", "Periodo=.8", "em=2.37*(1.-U.Deterioro)", "1.03*U.Resistencia",
            "v{53.,106.,118.,486.+e.VolumenExtra,46.,113.,57.,142.}",
            "R.VolSistolico+=Dt*mid.Q[VI]", "R.FE=100.*R.VolSistolico/R.VTD",
            "R.VTD=std::max(R.VTD,z.V[VI]);R.VTS=std::min(R.VTS,z.V[VI])"
        ],
        "AstraOrganosEnRed.h": [
            "entrada.Deterioro=perdida;entrada.Resistencia=carga", "c->Resolver(entrada,56)",
            "i%4==0", "c->R.VTD*.5552", "r.Qp+=s.Q[L::AP]*.06*paso", "r.R=(r.AP-r.AI)/r.Qp",
            "r.VolumenVI[i/4]=s.V[L::VI]", "r.VTD=c->R.VTD;r.VTS=c->R.VTS",
            "Interpolar(r.VolumenVI[p.I],r.VolumenVI[p.J],p.U)",
            "if(!v.Acoplar)return r", "memoria=Latido(v.Perdida,v.Carga)",
            "v.Aorta=z.PA;v.Venosa=z.PC;v.Sistole=z.VS;v.Auricula=z.AI",
            "r.Gasto=z.VS*F::FC/1000.", "r.Aporte=10.*r.Gasto*F::Contenido",
            "r.FlujoPulmonar=z.Qp;r.Pulmonar=z.AP", "r.Gradiente=v.Aorta-v.Venosa",
            "r.Ciclo=F::Flujo::Resolver(r.Rama,v.Aorta,v.Venosa,z.Onda)"
        ]
    }
    for nombre, items in partes.items():
        contenido = re.sub(r'TEXT\((".*?")\)', r'\1', motor[nombre])
        compacto = "".join(contenido.split())
        for item in items:
            comprobar("".join(item.split()) in compacto, f"Revisar {nombre}. Cambió {item}")
    interfaz = motor["AstraOperacionEnlace.cpp"]
    for celda in laboratorio.celdas():
        inicio = f'celda({celda["columna"]},{celda["fila"]},TEXT("{celda["etiqueta"]}"),'
        linea = next((x for x in interfaz.splitlines() if inicio in x), "")
        comprobar(re.search(r'\b(?:azul|agua|ambar|papel),' + str(celda["foco"]) + r'[,)]', linea),
                  "Celda o foco distinto en " + celda["id"])
    for k, nombre in enumerate(laboratorio.NOMBRES):
        comprobar(f'TEXT("{nombre}")' in interfaz, f"Falta el foco {k} en Conexiones")
    for x in laboratorio.manual()["guiada"] + laboratorio.manual()["libre"]:
        comprobar(any(f'"{x["comando"]}"' in motor[m] for m in
                      ("AstraOperacion.cpp", "AstraOperacionEnlace.cpp", "AstraOperacionPractica.cpp")),
                  "Comando de laboratorio ausente " + x["comando"])


def verificar_motor():
    """Falla si alguna de las convenciones de esta edición cambia en el visor."""
    motor = {x.name: x.read_text("utf-8-sig") for x in dependencias() if x.suffix in {".cpp", ".h"}}
    partes = {
        "AstraOperacion.cpp": ["op.ir.", "op.red", "op.fisio", "op.volver", "op.retorno", "op.atlas.",
                               "op.fuente.", "op.sig", "op.ant", "op.rebobinar", "Pila.Num()>18",
                               "Ajuste.Presion=50.+75.*z", "o.Es(TEXT(\"dos_vias\"))"],
        "AstraOperacionInterfaz.cpp": ["op.anatomia", "op.fisio", "op.detalle", "op.red", "op.desvios", "par.Ramas"],
        "AstraOperacionVista.cpp": ["modo=Evaluacion>.46?11:10", "modo=16", "if(Caso==3)modo=3"],
        "AstraOperacionClinica.cpp": ["Trayecto.jpg", "Plano.png", "gong_01.png", "gong_04.png", "Vyas3.jpg",
                                     "Vyas4.jpg", "Vyas2.jpg", "op.var.video", "op.parte."],
        "AstraOperacionFlujo.cpp": ["op.var.sistema", "op.senal", "op.memoria", "op.comparar",
                                    "70.-26.*f", "8.+10.*f", "5.+13.*f", "1.34*15.*.967+.0031*94.",
                                    "Serie.PIValido&&Serie.Media>=1.&&Serie.Media>=.025*"],
        "AstraOperacionEnlace.cpp": ["op.red.guardar", "op.red.volver", "op.red.cerrar", "op.red.ver.",
                                     "op.red.senal", "op.red.base", "v.Diferencia=30.-75.*k"],
        "AstraEnlaceFisiologico.h": ["r.Radio=1.-.705*x.Tono", "r.Gasto=x.Sistole*FC/1000.",
                                     "r.Gradiente=x.Aorta-x.Venosa", "r.Pulmonar=x.Auricula+RVP*r.Gasto",
                                     "r.Aporte=r.Gasto*10.*Contenido", "FraccionResistencia=.10"],
        "AstraCircuitoPuente.h": ["M.QLecho=M.QPuente+M.QNativa", "GpMax=3.6,GnMax=9.",
                                  "S.PIValido=S.Media>Epsilon*Pico", "Distensibilidad=.0014"]
    }
    for nombre, elementos in partes.items():
        contenido = "".join(motor[nombre].split())
        for item in elementos:
            comprobar(item in contenido, f"Revisar el contrato. Cambió {nombre} en {item}")
    verificar_conexiones(motor)
    codigo = motor["AstraOperacion.cpp"]
    guardado = codigo.split("OP::Registro OP::Guardar(", 1)[1].split("return r;", 1)[0]
    comprobar(set(re.findall(r"\br\.(\w+)\s*=", guardado)) == set(estado()["registro"]),
              "Han cambiado los campos de OP::Guardar")
    evidencia.comprobar_codigo(archivo)


def preparar():
    verificar_motor()
    leccion = abdomen.Leccion(archivo)
    abdomen.verificar(leccion, PROYECTO, ACTIVOS.parent)
    doc = generar(*cargar(), leccion=leccion)
    validar(doc, leccion)
    return doc


def vista_manual(modo, ajustes, reloj):
    """Consulta estática de la misma barra normalizada que se dibuja en la vista."""
    vinculado = modo == "F6"
    base = modelo.F6 if vinculado else modelo.F5
    comandos = {"op.var." + laboratorio.CONVERSION[k][0]: k for k in base}
    cambios = {}
    for ajuste in ajustes:
        control, igual, texto = ajuste.partition("=")
        comprobar(igual and control in comandos, f"Barra incompatible con {modo} o sin valor {control}")
        f = float(texto)
        comprobar(math.isfinite(f) and 0. <= f <= 1., "La barra requiere una fracción entre 0 y 1")
        k = comandos[control]
        _, origen, escala = laboratorio.CONVERSION[k]
        cambios[k] = origen + escala * f
    comprobar(math.isfinite(reloj) and reloj >= 0., "El reloj debe ser finito y no negativo")
    u, s, ciclo = modelo.resolver(cambios, vinculado)
    medidas = dict(zip(modelo.INSTANTANEAS, ciclo.en(reloj)))
    if vinculado:
        medidas["volumen_vi_mL"] = modelo.latido(u["perdida"], u["carga"]).volumen(reloj)
    return modelo.redondear(dict(modo=modo, reloj_s=reloj, fase_s=reloj % modelo.PERIODO,
                                mandos=u, barras=laboratorio.barras(u), salidas=s, muestras=medidas,
                                pulso_visual=ciclo.pulso(reloj, s["vs"] if vinculado else u["vs"], vinculado)))


def rutas():
    return dict(distribucion="publicacion" if PUBLICADO else "trabajo",
                entradas=[x.relative_to(RAIZ).as_posix() for x in dependencias()],
                voz_opcional=(ACTIVOS.parent / "by_laboratorio.pcm").relative_to(RAIZ).as_posix(),
                voz_vinculo_opcional=(ACTIVOS.parent / "by_vinculo.pcm").relative_to(RAIZ).as_posix(),
                voz_abdomen_opcional=(ACTIVOS.parent / "by_abdomen.pcm").relative_to(RAIZ).as_posix())


def main():
    # También al canalizar una ficha hacia un consumidor JSON en Windows.
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")
    parser = argparse.ArgumentParser(description=__doc__)
    grupo = parser.add_mutually_exclusive_group()
    grupo.add_argument("--comprobar", action="store_true", help="Verifica la edición sin escribir archivos")
    grupo.add_argument("--paso", metavar="ID", help="Imprime una sola ficha JSON y no escribe archivos")
    grupo.add_argument("--caso", metavar="ID", help="Entrada y vistas de C o evidencia de heparina")
    grupo.add_argument("--comparar", choices=("mediciones", "externa"),
                       help="Abrir el contraste de grupos en el paso indicado y reproducir acciones de C")
    grupo.add_argument("--narrado", choices=("mediciones", "externa"),
                       help="Grupo, variante, plano y medida de la narración principal en --reloj segundos")
    grupo.add_argument("--epigrafe", metavar="ID", help="Fragmento de casos/fuentes.json con su localizador")
    grupo.add_argument("--columna", nargs=2, type=int, metavar=("PASO", "K"),
                       help="Trazo de Gong. Paso del lector 0 a 3 y columna 0 a 756")
    grupo.add_argument("--practica", metavar="INDICE", type=int, help="Frase de laboratorio entre 0 y 32")
    grupo.add_argument("--instante", metavar="SEGUNDOS", type=float, help="Estado de la guía al tomar el control")
    grupo.add_argument("--vinculo", metavar="INDICE", type=int, help="Frase vinculada entre 0 y 36")
    grupo.add_argument("--instante-vinculo", metavar="SEGUNDOS", type=float, help="Estado al explorar el instante de F6")
    grupo.add_argument("--abdomen", metavar="INDICE", type=int, help="Frase abdominal entre 0 y 31")
    grupo.add_argument("--instante-abdomen", metavar="SEGUNDOS", type=float, help="Estado al explorar el instante de F7")
    grupo.add_argument("--rutas", action="store_true", help="Ubicaciones de las entradas relativas a la raíz")
    grupo.add_argument("--manual", choices=("F5", "F6", "F7"), help="Consulta de la exploración libre")
    parser.add_argument("--barra", metavar="ORDEN=F", action="append", dest="secuencia", type=lambda x: ("barra", x),
                        help="Mando de una vista manual o el reloj de la comparación, por ejemplo op.var.secuencia=0.5")
    parser.add_argument("--accion", metavar="ORDEN", action="append", dest="secuencia", type=lambda x: ("accion", x),
                        help="Acción del contraste de grupos o de F7, por ejemplo op.estudio.paso.2")
    parser.add_argument("--avanzar", metavar="SEGUNDOS", action="append", dest="secuencia",
                        type=lambda x: ("avanzar", float(x)), help="Segundos de pantalla en la comparación o en F7")
    parser.add_argument("--reloj", metavar="SEGUNDOS", type=float,
                        help="Instante del pulso en F5/F6 o de la guía al explorar en F7")
    parser.add_argument("--cifra", metavar="ID", help="Celda que se señala en F5 o F6, por ejemplo papm")
    parser.add_argument("--sin-registro", action="store_true", help="Consultar la celda con la sonda sin señal")
    args = parser.parse_args()
    try:
        secuencia = args.secuencia or []
        comprobar(args.manual or args.comparar or not secuencia, "Las barras y acciones requieren --manual o --comparar")
        comprobar(args.manual or args.narrado or args.reloj is None, "Usá --reloj con --manual o --narrado")
        comprobar(args.comparar or args.manual == "F7" or all(k == "barra" for k, _ in secuencia),
                  "Las acciones y avances requieren --manual F7 o --comparar")
        comprobar(args.cifra is None or args.manual in ("F5", "F6"), "La consulta de cifra requiere --manual F5 o F6")
        comprobar(not args.sin_registro or args.cifra is not None, "--sin-registro requiere --cifra")
        if args.rutas:
            print(serializar(rutas()), end="")
            return
        if args.comparar:
            resultado = contraste.consultar(archivo, leer(ACTIVOS / "recorrido.json"), args.comparar, secuencia)
            print(serializar(resultado), end="")
            return
        if args.narrado:
            resultado = contraste.narrado(archivo, leer(ACTIVOS / "recorrido.json"), args.narrado, args.reloj or 0.)
            print(serializar(resultado), end="")
            return
        if args.caso is not None or args.epigrafe is not None or args.columna is not None:
            e = evidencia.contrato(archivo, leer(ACTIVOS / "recorrido.json"))
            if args.columna is not None:
                resultado = evidencia.columna(archivo, *args.columna)
            elif args.epigrafe is not None:
                resultado = evidencia.epigrafe(archivo, e, args.epigrafe)
            else:
                resultado = evidencia.consultar(e, args.caso)
            print(serializar(resultado), end="")
            return
        if args.abdomen is not None or args.instante_abdomen is not None or args.manual == "F7":
            leccion = abdomen.Leccion(archivo)
            if args.abdomen is not None:
                respuesta = abdomen.consultar_frase(leccion, args.abdomen)
            elif args.instante_abdomen is not None:
                respuesta = abdomen.instante(leccion, args.instante_abdomen)
            else:
                respuesta = abdomen.manual(leccion, args.reloj, secuencia)
            print(serializar(respuesta), end="")
            return
        if args.manual:
            verificar_motor()
            modelo.configurar(archivo(CALC))
            estado = vista_manual(args.manual, [v for _, v in secuencia], args.reloj or 0.)
            if args.cifra is not None:
                red = conexiones()
                estado["lectura"] = lectura.consultar(red["puntero"], red["celdas"], estado, grafo()["constantes"],
                                                       args.cifra, args.sin_registro)
            print(serializar(estado), end="")
            return
        if args.instante_vinculo is not None:
            verificar_motor()
            modelo.configurar(archivo(CALC))
            clase = leer(archivo(vinculo.CLASE))
            punto = vinculo.resolver_instante(vinculo.tiempos(clase), args.instante_vinculo)
            punto["titulo"] = clase["fichas"][punto["indice"]][0]
            punto["resaltadas"] = vinculo.enfasis(punto["indice"])
            print(serializar(punto), end="")
            return
        if args.instante is not None:
            verificar_motor()
            modelo.configurar(archivo(CALC))
            clase = leer(ACTIVOS / "laboratorio.json")
            punto = laboratorio.resolver_instante(laboratorio.tiempos(clase), args.instante)
            punto["titulo"] = clase["fichas"][punto["indice"]][0]
            punto["resaltadas"] = laboratorio.enfasis(punto["indice"])
            print(serializar(punto), end="")
            return
        d = preparar()
        if args.vinculo is not None:
            comprobar(0 <= args.vinculo < vinculo.N, "El índice del vínculo va de 0 a 36")
            fila = d["vinculo"]["pasos"][args.vinculo]
            estados = {x[k] for x in fila["puntos"] for k in ("estado", "referencia")}
            print(serializar(dict(frase=fila, estados=[x for x in d["vinculo"]["estados"]
                                                     if x["id"] in estados])), end="")
            return
        if args.practica is not None:
            comprobar(0 <= args.practica < laboratorio.N, "El índice de frase va de 0 a 32")
            fila = d["practica"]["pasos"][args.practica]
            estados = {x["estado"] for x in fila["puntos"]}
            print(serializar(dict(frase=fila, estados=[x for x in d["practica"]["estados"]
                                                     if x["id"] in estados])), end="")
            return
        if args.paso is not None:
            comprobar(args.paso in FICHAS, "Identificador desconocido " + args.paso)
            print(serializar(next(x for x in d["pasos"] if x["id"] == args.paso)), end="")
            return
        texto = serializar(d)
        if args.comprobar:
            comprobar(DESTINO.read_text("utf8") == texto, "pasos.json no coincide con sus fuentes")
        else:
            DESTINO.write_text(texto, encoding="utf8", newline="\n")
        print(f"{DESTINO.name} · {len(d['pasos'])} pasos · {len(d['navegacion']['principal'])} principales · "
              f"{len(d['navegacion']['desvios'])} desvíos · {len(d['practica']['pasos'])} frases F5 · "
              f"{len(d['vinculo']['pasos'])} frases F6 · "
              f"{len(d['abdomen']['pasos'])} frases F7 · "
              f"{len(d['calculo']['bloques'])} bloques F5 y {len(d['calculo_f6']['bloques'])} bloques F6 · "
              f"{len(d['medios'])} medios principales · {len(d['casos']['epigrafes'])} epígrafes · "
              f"{len(d['comparacion']['resultados'])} contrastes de grupo")
    except (ValueError, KeyError, OSError, AssertionError) as error:
        parser.exit(1, f"Contrato no verificado. {error}\n")


if __name__ == "__main__":
    main()
