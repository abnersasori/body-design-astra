"""Correspondencia temporal de la lección con los mandos de Conexiones."""
from __future__ import annotations

import bisect
import math
import re
from functools import lru_cache

import calculo_docente as calculo

PRACTICA = "motor/AstraOperacionPractica.cpp"
VISTA = "motor/AstraOperacionVista.cpp"
ENLACE = "motor/AstraOperacionEnlace.cpp"
OPERACION = "motor/AstraOperacion.cpp"
LABORATORIO = "operacion/laboratorio.json"

INICIO = (0, 14, 18, 27, 32)
FIN = (13, 17, 26, 31, 33)
N = 33
PASO = 1. / 60.
ESCALAS = (35.48412, 22., 48.79)
NOMBRES = ("Dos vías", "Calibre", "Cuerpo", "Pulmón", "Riñón", "Sensor")
ORDEN = (0, 5, 1, 2, 3, 4)
F5_VISTA = ("pam", "pvc", "tono", "delta", "vs", "pai", "gn", "gp")
F6_VISTA = ("perdida", "carga", "tono", "delta", "gn", "gp")
# El origen y el signo de cada mando se conservan. Las fracciones son las de la barra.
CONVERSION = {
    "pam": ("media", 60., 55.), "pvc": ("venosa", 5., 13.),
    "tono": ("radio", 1., -1.), "delta": ("diferencia", 30., -75.),
    "vs": ("sistole", 44., 46.), "pai": ("auricula", 8., 10.),
    "gn": ("nativa", 0., 1.), "gp": ("directa", 0., 1.),
    "perdida": ("perdida", 0., .58), "carga": ("carga", .86, .32)
}
# índice de frase, variable, valor al final, comienzo y fin de la transición.
CAMBIOS = {
    7: ("tono", .5 / .705, .15, .85),
    14: ("gn", 1., .15, .85),
    20: ("vs", 50., .08, .63),
    24: ("pai", 14., .12, .59),
    28: ("pvc", 16., .08, .69)
}
# Orden de declaración de las celdas de EsquemaRed. El sensor es una vista de la media.
CELDAS = (
    ("pam", "Arterial media", 0, "pam"),
    ("radio_rel", "Radio local", 1, "radio_rel"),
    ("pvc", "Venosa central", 4, "pvc"),
    ("vs", "Volumen por latido", 2, "vs"),
    ("pai", "Aurícula izquierda", 3, "pai"),
    ("media_nativa", "Coronaria nativa", 0, "media_nativa"),
    ("media_puente", "Injerto", 0, "media_puente"),
    ("resta_renal", "Entrada − salida", 4, "pam pvc"),
    ("gc", "Gasto cardíaco", 2, "gc"),
    ("condiciones_pulmonares", "Salida y resistencia", 3, "pai rvp"),
    ("media_region", "Total de la región", 0, "media_region"),
    ("sensor", "Sensor del injerto", 5, "media_puente"),
    ("gradiente", "Gradiente renal*", 4, "gradiente"),
    ("do2", "Aporte de oxígeno", 2, "do2"),
    ("papm", "Media art. pulmonar", 3, "papm")
)


def tiempos(doc):
    if doc["id"] != "laboratorio" or doc["provisional"] is not False:
        raise ValueError("Se necesita la lección definitiva del laboratorio")
    for clave in ("inicio", "frases", "fichas", "huellas"):
        if len(doc[clave]) != N:
            raise ValueError("La lección necesita 33 elementos en " + clave)
    if not all(len(f) == 2 and all(f) for f in doc["fichas"]) or not all(doc["frases"]):
        raise ValueError("Hay una ficha o frase incompleta")
    if not all(re.fullmatch(r"[a-f0-9]{64}", h or "") for h in (*doc["huellas"], doc["voz"], doc["aplicacion"])):
        raise ValueError("Faltan las huellas de la lección definitiva")
    t = (*doc["inicio"], doc["duracion"])
    if t[0] != 0. or any(not a < b for a, b in zip(t, t[1:])):
        raise ValueError("Los tiempos de la lección deben avanzar desde cero")
    if any(abs(x - round(x * 24000) / 24000) > 1.e-12 for x in t):
        raise ValueError("Las marcas no caen sobre la cuadrícula de muestras de la lección")
    if doc["duracion"] != doc["frames"] / 24.:
        raise ValueError("Duración del laboratorio incompatible con los fotogramas")
    return t


def suavizar(a, b, x):
    t = calculo.cota((x - a) / (b - a))
    return t * t * (3. - 2. * t)


def inversa(y):
    """Inversa de 3x² − 2x³ en [0, 1]."""
    return .5 - math.sin(math.asin(1. - 2. * y) / 3.)


def avance(t, i, s, u=.15, z=.85):
    return suavizar(u, z, (s - t[i]) / (t[i + 1] - t[i]))


def ejemplo(t, g, s):
    v = calculo.F5.copy()
    for i, (id_, destino, u, z) in CAMBIOS.items():
        if INICIO[g] <= i < FIN[g]:
            f = avance(t, i, s, u, z)
            v[id_] += (destino - v[id_]) * f
    return v


def barra(id_, valor):
    _, origen, escala = CONVERSION[id_]
    return calculo.cota((valor - origen) / escala)


def barras(mandos):
    return {id_: barra(id_, v) for id_, v in mandos.items()}


def foco(i, s):
    if 3 <= i <= 5 or (i == 0 and s >= 3.83):
        return 5
    if 6 <= i < 12:
        return 1
    if 18 <= i < 23:
        return 2
    if 23 <= i < 26:
        return 3
    if 26 <= i < 31:
        return 4
    return 0


def enfasis(i):
    if i <= 2:
        return ["media_nativa", "media_puente", "media_region"] + (["sensor"] if i == 0 else [])
    if i <= 5:
        return ["media_puente", "sensor"]
    if i < 12:
        return ["radio_rel", "media_puente"]
    if i < 17:
        return ["pam", "media_nativa", "media_puente", "media_region"]
    if i < 22:
        return ["vs", "gc", "do2"]
    if i < 26:
        return ["pai", "condiciones_pulmonares", "papm"]
    if i < 31:
        return ["pvc", "resta_renal", "gradiente"]
    return [id_ for id_, _, destino, _ in CELDAS if destino == foco(i, 0.)]


def encuadre(i, s, v):
    k = foco(i, s)
    if i == 0:
        if k == 5:
            return .49 * suavizar(3.83, 4.99, s)
        return .49 + .51 * suavizar(2.63, 3.83, s)
    return .49 if k in (0, 5) else v["tono"] if k == 1 else .92


def movimiento(t, i, s):
    """El extremo derecho de la última frase se puede consultar explícitamente."""
    g = bisect.bisect_right(INICIO, i) - 1
    ini, fin = t[INICIO[g]], t[FIN[g]]
    z = avance(t, i, s, .03, .57) if i == FIN[g] else 0.
    if i == FIN[g]:
        origen = ejemplo(t, g, fin)
        v = {k: x * (1. - z) + calculo.F5[k] * z for k, x in origen.items()}
        reloj = (calculo.PERIODO + math.fmod(fin - ini, calculo.PERIODO)) * (1. - z)
    else:
        v = ejemplo(t, g, s)
        reloj = max(0., s - ini)
    disponible = not ((i == 3 and avance(t, i, s) > .88) or i == 4)
    return v, reloj, z, disponible


@lru_cache(maxsize=1)
def trazadores(t):
    """Reproduce AstraExperimento::Trazadores, incluidos los intervalos parciales."""
    tabla = [(0., 0., 0.)] * (math.ceil(t[-1] / PASO) + 3)
    for primero, ultimo in zip(INICIO, FIN):
        inicio, fin = t[primero], t[ultimo]
        g = INICIO.index(primero)
        v = ejemplo(t, g, inicio)
        anterior = calculo.resolver(v)[2]
        for k in range(math.floor(inicio / PASO), math.ceil(fin / PASO)):
            s = max(inicio, k * PASO)
            d = min(fin, (k + 1) * PASO) - s
            u = ejemplo(t, g, s + .5 * d)
            if any(u[id_] != v[id_] for id_ in ("tono", "gn", "pvc")):
                anterior = calculo.resolver(u)[2]
            v = u
            dp = [0., 0., 0.]
            for j in range(5):
                m = anterior.en(s - inicio + (j + .5) * d / 5.)
                for h in range(3):
                    dp[h] += m[h] / ESCALAS[h] * (d / 5.)
            tabla[k + 1] = tuple(x + y for x, y in zip(tabla[k], dp))
    return tabla


def viaje(t, i, s, reloj):
    tabla = trazadores(t)

    def en(seg):
        k = calculo.cota(seg / PASO, 0., len(tabla) - 2.)
        j = int(k)
        return tuple(a + (b - a) * (k - j) for a, b in zip(tabla[j], tabla[j + 1]))

    g = bisect.bisect_right(INICIO, i) - 1
    t0 = t[INICIO[g]]
    if i == FIN[g]:
        fin = t[FIN[g]]
        base = fin - (calculo.PERIODO + math.fmod(fin - t0, calculo.PERIODO))
        resto = 1. - avance(t, i, s, .03, .57)
        return [a - b + resto * math.remainder(b - c, .336 / v)
                for a, b, c, v in zip(en(base + reloj), en(base), en(t0), (1.35, 1.12, 1.35))]
    return [a - b for a, b in zip(en(s), en(t0))]


def resolver_instante(t, s, i=None):
    if not math.isfinite(s) or not 0. <= s <= t[-1]:
        raise ValueError("Instante fuera del laboratorio")
    if i is None:
        i = min(N - 1, bisect.bisect_right(t, s) - 1)
    if not (0 <= i < N and t[i] <= s <= t[i + 1]):
        raise ValueError("El instante no corresponde a esta frase")
    v, reloj, z, disponible = movimiento(t, i, s)
    v, q, curva = calculo.resolver(v)
    k = foco(i, s)
    datos = dict(foco=k, vista="op.red.ver." + str(k), u_guia=encuadre(i, s, v),
                 u_manual=encuadre(i, s, v), reloj_s=reloj,
                 fase_s=reloj - .8 * math.floor(reloj / .8),
                 viaje=viaje(t, i, s, reloj), pulso_visual=curva.pulso(reloj, v["vs"], False),
                 sensor_mL_min=q["media_puente"] if disponible else None,
                 en_retorno=.001 < z < .999, comparando_con_ensayo=z >= .999,
                 estado=dict(mandos=v, barras=barras(v), salidas=q),
                 muestras=dict(zip(calculo.INSTANTANEAS, curva.en(reloj))))
    return dict(indice=i, tiempo_s=s, **calculo.redondear(datos))


def hito(t, i, f):
    return t[i] + (t[i + 1] - t[i]) * f


def cambios(t, i):
    """Transiciones de mandos. Durante un retorno se resuelve de nuevo cada valor."""
    if i not in CAMBIOS and i not in FIN:
        return []
    if i in CAMBIOS:
        _, _, a, b = CAMBIOS[i]
    else:
        a, b = .03, .57
    v0 = movimiento(t, i, t[i])[0]
    v1 = movimiento(t, i, t[i + 1])[0]
    return [dict(id=k, comando="op.var." + CONVERSION[k][0], inicio_s=hito(t, i, a),
                 fin_s=hito(t, i, b), desde=v0[k], hasta=v1[k],
                 f_desde=barra(k, v0[k]), f_hasta=barra(k, v1[k]))
            for k in F5_VISTA if v0[k] != v1[k]]


def camaras(t, i):
    if i == 0:
        return [
            dict(inicio_s=t[i], fin_s=3.83, foco=0, vista="op.red.ver.0"),
            dict(inicio_s=3.83, fin_s=t[i + 1], foco=5, vista="op.red.ver.5")
        ]
    k = foco(i, t[i])
    return [dict(inicio_s=t[i], fin_s=t[i + 1], foco=k, vista="op.red.ver." + str(k))]


def pasos(doc):
    """Agrupa estados idénticos y conserva las muestras temporales de cada frase."""
    t = tiempos(doc)
    estados, filas = [], []

    def muestra(i, s):
        datos = resolver_instante(t, s, i)
        datos.pop("indice")
        estado = datos.pop("estado")
        if estado not in estados:
            estados.append(estado)
        datos["estado"] = "e" + str(estados.index(estado))
        return datos

    for i in range(N):
        g = bisect.bisect_right(INICIO, i) - 1
        a, b = t[i], t[i + 1]
        m0, m1 = round(a * 24000), round(b * 24000)
        curva = cambios(t, i)
        # Cada modificación conserva sus extremos y el centro real del intervalo activo.
        puntos = [a, b]
        if curva:
            ini = curva[0]["inicio_s"]
            fin = curva[0]["fin_s"]
            puntos[1:1] = [(ini + fin) / 2.]
        elif i == 0:
            puntos[1:1] = [2.63, 3.83, 4.99]
        elif i == 3:
            puntos[1:1] = [hito(t, i, .85)]
        filas.append(dict(indice=i, numero=i + 1, grupo=g, titulo=doc["fichas"][i][0],
                          pista=doc["fichas"][i][1], locucion=doc["frases"][i],
                          huella=doc["huellas"][i], inicio_s=a, fin_s=b,
                          muestra_inicio=m0, muestra_fin=m1,
                          cuadro_inicio=(m0 + 999) // 1000, cuadro_fin=(m1 + 999) // 1000,
                          vistas=camaras(t, i), resaltadas=enfasis(i),
                          retorno=i == FIN[g], cambios=curva, puntos=[muestra(i, s) for s in puntos]))
    return filas, [dict(id="e" + str(i), **u) for i, u in enumerate(estados)]


def paneles():
    escenas = ("AstraInjerto::Caudal", "AstraInjerto::Calibre", "AstraOrganosBypass::Construir")
    return [dict(foco=k, nombre=NOMBRES[k], vista="op.red.ver." + str(k),
                 modelo=escenas[0] if k in (0, 5) else escenas[1] if k == 1 else escenas[2],
                 fase={0: 3, 5: 4, 1: None, 2: 0, 3: 1, 4: 2}[k],
                 u="0,49" if k in (0, 5) else "tono" if k == 1 else "0,92")
            for k in ORDEN]


def celdas():
    return [dict(id=id_, etiqueta=titulo, columna=j // 5, fila=j % 5,
                 foco=k, vista="op.red.ver." + str(k), lee=variables.split(),
                 decimales_cambio=None if id_ in ("resta_renal", "condiciones_pulmonares", "sensor")
                 else 2 if id_ == "gc" else 0 if id_ == "do2" else 1)
            for j, (id_, titulo, k, variables) in enumerate(CELDAS)]


def entrada_f5():
    """Las reglas se aplican sobre los valores iniciales sin usar tiempos de los 45 capítulos."""
    def regla(ids, **cambios):
        return dict(etapas=ids.split(), asignaciones=[dict(id=id_, expresion=formula)
                                                      for id_, formula in cambios.items()])
    return {
        "fuente": ENLACE + "#IniciarRed",
        "base": "Se parte de los valores iniciales de calculo.entradas. Las etapas ausentes de reglas conservan los ocho valores. La selección de vista se toma de la ficha correspondiente.",
        "coordenadas": "U y EstadoOrgano son las posiciones normalizadas de la animación y del ensayo sistémico del paso. S(a,b,U) aplica la interpolación suavizada del laboratorio sobre el intervalo de a a b.",
        "reglas": [
            regla("dos_vias lectura registro origen competencia resistencia",
                  delta="Ajuste.Presion − pam", gn="Ajuste.Nativa", gp="Ajuste.Puente"),
            regla("espasmo", tono="S(0, 0.5, U)"),
            regla("capa_media moleculas", tono="1"),
            regla("distension", tono="1 − U"),
            regla("nitrato", tono="1 − S(0.2, 0.69, U)"),
            regla("aporte", vs="70 − 26 × EstadoOrgano"),
            regla("pulmon", vs="5000 / 75", pai="8 + 10 × EstadoOrgano"),
            regla("rinon", pam="85", pvc="5 + 13 × EstadoOrgano")
        ],
        "referencia": "Se toma la señal de FaltaRegistro en la vista manual y de Oculto en la narrada. La referencia inicial contiene esos mandos, la señal, el reloj y los trazadores de la etapa. La primera entrada en F6 conserva el reloj y los trazadores y crea sus propios mandos."
    }


def contrato(doc):
    t = tiempos(doc)
    detalle, estados = pasos(doc)
    return {
        "id": doc["id"], "titulo": doc["titulo"], "capitulo": "by_laboratorio",
        "comando": "bypass laboratorio", "modo": "F5", "provisional": False,
        "fuentes": [LABORATORIO, OPERACION + "#Cargar,Preparar,Derivar", PRACTICA + "#Practica,MandoPractica",
                    ENLACE + "#EsquemaRed", VISTA + "#Enlace"],
        "reloj": {
            "duracion_s": doc["duracion"], "cuadros": doc["frames"], "cuadros_s": 24,
            "muestras_s": 24000, "muestras_s_aplicacion": 22050, "voz": doc["voz"],
            "aplicacion": doc["aplicacion"],
            "intervalo": "Índices desde cero. Cada frase abarca desde inicio_s incluido hasta fin_s excluido. La última admite la consulta del extremo final. Los cuadros son los que comienzan dentro del intervalo a 24 por segundo. muestra_fin y cuadro_fin son exclusivos.",
            "puntos": "Cada fila incluye los dos extremos evaluados con la vista de esa frase. El último muestra el límite por la izquierda. En un cambio de mandos se agrega el centro de la rampa. Las salidas de ciclo y las muestras instantáneas se redondean a nueve decimales.",
            "interpolacion": "Para cada cambio, x es la fracción de su intervalo limitada a [0, 1]. La mezcla va de desde a hasta con peso x² × (3 − 2x). El circuito se resuelve con esos mandos en cada instante. f_desde y f_hasta son las posiciones de las barras.",
            "fase": "En cada grupo, el reloj avanza desde cero. La fase es el resto del reloj al dividir por 0,8 s. En el retorno se multiplica la suma de 0,8 s y la fase de entrada por uno menos el peso de retorno.",
            "trayectoria": "Viaje contiene las coordenadas visuales de injerto, nativa y región. Se integran los caudales con signo divididos por 35,48412, 22 y 48,79 mL/min. La tabla a 60 intervalos por segundo usa cinco puntos medios por intervalo. El retorno recorre como máximo los dos últimos ciclos y ajusta cada marca hasta la posición inicial por el camino más corto entre repeticiones.",
        },
        "grupos": [
            dict(grupo=g, primero=a, ultimo=b if b < N else N - 1,
                 retorno=b if b < N else None, inicio_s=t[a], fin_avance_s=t[b])
            for g, (a, b) in enumerate(zip(INICIO, FIN))
        ],
        "sensor": {
            "frase_cambio": 3, "umbral": .88, "intervalo_desde_s": hito(t, 3, .15),
            "intervalo_hasta_s": hito(t, 3, .85), "sin_senal_despues_s": hito(t, 3, .15 + .70 * inversa(.88)),
            "vuelve_s": t[5],
            "regla": "Se pierde la señal cuando el avance suavizado de la frase de índice 3 supera 0,88. Falta en toda la frase siguiente y reaparece al comenzar la de índice 5. sensor_mL_min es la media del puente o null. Los valores instantáneos y la celda Injerto siguen calculándose."
        },
        "encuadre_inicial": {
            "desde_s": 2.63, "cambio_s": 3.83, "hasta_s": 4.99,
            "regla": "En la primera frase, Dos vías avanza de u = 0,49 a 1. A los 3,83 s comienza Sensor de u = 0 a 0,49. Los dos tramos usan la misma interpolación suavizada. MantenerEncuadre conserva la posición al explorar el instante hasta seleccionar una vista."
        },
        "retorno": {
            "fraccion_inicio": .03, "fraccion_fin": .57, "umbral_en_retorno": .001,
            "umbral_comparacion": .999,
            "regla": "El retorno combina el ensayo del final del grupo con los mandos iniciales. EnRetorno se activa por encima de 0,001 y por debajo de 0,999. Desde 0,999 se compara con el ensayo abandonado. En la siguiente frase la comparación vuelve a la base."
        },
        "referencia": "La frase de índice 3 describe la referencia de inicio. La aplicación la prepara al entrar en la lección con reloj y trazadores en cero. La frase no guarda de nuevo la fase.",
        "estados": estados, "pasos": detalle
    }


def manual():
    datos = {
        "abrir": "op.red", "alternar": "op.red.modo", "reproducir": "op.red.demo",
        "entrada_f5": entrada_f5(),
        "explorar": "op.red.tomar", "orden_f5": list(F5_VISTA), "orden_f6": list(F6_VISTA),
        "vistas": paneles(), "celdas": celdas(),
        "lectura": "Índices de columna y fila desde cero. El radio se presenta en porcentaje. La resta y la pareja de presión y resistencia muestran los operandos. La columna de cambios redondea diferencias frente a la referencia. No marca los cambios menores que media unidad del último decimal.",
        "pulso": "En Dos vías, Sensor, Cuerpo, Pulmón y Riñón se usa el acortamiento del VI. En F5 se pondera la contracción basal por vs / 70 limitado a [0, 1]. En F6 se interpola el acortamiento del último ciclo vinculado. Calibre recibe el tono y el reloj.",
        "libre": [
            ("op.red", "F5 abre el ensayo desde una etapa y guarda su vista. Cada etapa tiene su propio punto de entrada en conexiones."),
            ("op.red.modo", "F6 alterna entre las variables independientes y la circulación vinculada. Se completa primero cualquier retorno en curso. El foco y la pausa se comparten."),
            ("op.red.pausa", "Alterna la pausa del latido sin cambiar los mandos."),
            ("op.red.guardar", "Guarda el ensayo actual, su reloj, sus trazadores y la disponibilidad de la señal. Cancela un retorno en curso."),
            ("op.red.volver", "R interpola los mandos, el reloj y los trazadores hasta la referencia. Al finalizar restaura el sensor y compara con el ensayo abandonado."),
            ("op.red.senal", "Oculta o repone la señal del sensor. El cálculo continúa."),
            ("op.red.base", "Repone los valores iniciales del modo actual y la señal. Conserva la referencia, el reloj y los trazadores."),
            ("op.red.info", "Abre o cierra los supuestos y fuentes. Mientras se ven, el ensayo se detiene."),
            ("op.red.demo", "Abre la guía correspondiente a F5 o F6 al principio. Tras explorar un instante, vuelve al comienzo de aquella frase en la lección de origen y prepara de nuevo el ejemplo."),
            ("op.red.cerrar", "F5 cierra primero las notas si están abiertas. Después recupera Regreso. Si falta, abre lectura.")
        ],
        "guiada": [
            ("op.red.anterior", "Lleva al inicio de la frase anterior, con límite en la primera."),
            ("op.red.siguiente", "Lleva al inicio de la siguiente, con límite en la última."),
            ("op.red.pausa", "Pausa o continúa la lección. En los últimos 0,05 s vuelve al principio y reproduce."),
            ("op.red.volver", "R lleva al segundo cero de la lección."),
            ("op.var.guia", "Busca el instante f × duración de la lección."),
            ("op.red.tomar", "Pausa la voz y el latido. Conserva el foco, el corte si lo hay, los mandos, la fase, la señal y los trazadores del modo actual. Mantiene la referencia del inicio. Para sustituirla se usa Guardar referencia."),
            ("op.red.cerrar", "F5 recupera la vista anterior o abre lectura si no hay un paso de origen.")
        ],
        "alternancia": {
            "inicio": "La guía de F5 se reproduce con entradas independientes y la de F6 con circulación vinculada. Se puede alternar el modo después de Explorar este instante. La primera entrada en el otro modo crea sus mandos iniciales y el sensor disponible. Copia el reloj y los trazadores actuales como origen de la nueva referencia.",
            "marcas": ["U", "Copia", "Anterior", "Tiempo", "Marca", "Viaje", "Guardado",
                       "Comparando", "Sinal", "Antes", "Existe", "Corte"],
            "memoria": "Las siguientes alternancias recuperan en cada modo los mandos, referencia, comparación, tiempo y trazadores actuales y guardados, y ambos estados de señal. Esta memoria pertenece al ensayo abierto.",
            "duracion_retorno_s": 1.46,
            "avance": "En modo libre se integran los caudales con signo en el punto medio de subintervalos de hasta 0,004 s. En una vuelta de hasta 1,6 s de reloj se interpolan los trazadores en línea recta. En vueltas más largas se conserva el sentido y la fase de uno a dos ciclos del ensayo abandonado y se corrige cada marca por la distancia más corta entre repeticiones."
        },
        "fuentes": [OPERACION + "#Preparar,Derivar", ENLACE + "#IniciarRed,AlternarModo,Asignar,OrdenRed,AvanzarRed",
                    ENLACE + "#EsquemaRed,Red", PRACTICA + "#MandoPractica", VISTA + "#Enlace"]
    }
    for k in ("libre", "guiada"):
        datos[k] = [dict(comando=c, efecto=e) for c, e in datos[k]]
    return datos
