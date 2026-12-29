"""Lección de F6. La vista depende de la frase y el cálculo depende de los mandos."""
from __future__ import annotations

import bisect
import math
import re

import calculo_docente as modelo
import practica_docente as guia

CLASE = "operacion/vinculo.json"
NATIVO = "motor/AstraClaseVinculo.h"
N = 37
# Los seis paneles conservan sus números. El 6 es el corte de Cuerpo.
FOCOS = (2, 2, 6, 6, 6, 2, 5, 5, 6, 6, 6, 2, 2, 2, 3, 3, 3, 4, 4, 4, 0, 5, 2,
         2, 6, 5, 5, 2, 2, 4, 2, 1, 0, 2, 2, 5, 2)
INICIO = (0, 31, 36)
FIN = (30, 35, N)
RAMPAS = {8: (.08, .82), 23: (.08, .79), 30: (.04, .71), 31: (.08, .78), 35: (.03, .69)}
BASE = modelo.F6
CELDAS = guia.celdas()


def tiempos(doc):
    if doc["id"] != "vinculo" or doc["provisional"] is not False:
        raise ValueError("Se necesita la edición definitiva de la lección vinculada")
    for clave in ("inicio", "frases", "fichas", "huellas", "focos"):
        if len(doc[clave]) != N:
            raise ValueError("La lección vinculada requiere 37 elementos en " + clave)
    if not all(isinstance(f, list) and len(f) == 2 and all(f) for f in doc["fichas"]) or not all(doc["frases"]):
        raise ValueError("Hay una ficha o frase del vínculo incompleta")
    if tuple(doc["focos"]) != FOCOS or any(type(x) is not int for x in doc["focos"]):
        raise ValueError("Cambió un foco de la lección vinculada")
    if not all(re.fullmatch(r"[a-f0-9]{64}", h or "") for h in (*doc["huellas"], doc["voz"], doc["aplicacion"])):
        raise ValueError("Faltan las huellas definitivas de la lección vinculada")
    t = (*doc["inicio"], doc["duracion"])
    if t[0] != 0. or not all(math.isfinite(x) for x in t) or any(not a < b for a, b in zip(t, t[1:])):
        raise ValueError("La cronología de F6 debe avanzar desde cero")
    if any(abs(x - round(x * 24000) / 24000) > 1.e-12 for x in t):
        raise ValueError("Las marcas de F6 deben corresponder a muestras enteras del original")
    if doc["duracion"] != doc["frames"] / 24.:
        raise ValueError("La duración de F6 no corresponde a los fotogramas")
    return t


def foco(i):
    return 2 if FOCOS[i] == 6 else FOCOS[i]


def vista(i):
    return "op.red.corte" if FOCOS[i] == 6 else "op.red.ver." + str(foco(i))


def encuadre(i, u):
    if FOCOS[i] == 6:
        return .5
    if foco(i) in (0, 5):
        return .49
    return u["tono"] if foco(i) == 1 else .92


def enfasis(i):
    """Equivalente a EnfasisLatido(x, y), en el orden de las quince celdas."""
    def elegir(x, y):
        if i in (7, 30, 35):
            return x == 2
        if i == 24:
            return x == 0 and y in (0, 3)
        if i in (20, 21):
            return (x == 0 and y == 0) or (x > 0 and y == 1)
        if i == 28:
            return y == 3 and x > 0
        if i in (22, 23):
            return (x == 0 and y == 0) or (x == 1 and y == 3)
        return ((y == 0 and x > 0) or (y == 1 and x == 1),
                y == 1 and x < 2,
                y == 3,
                y == 4 or (y == 3 and x == 1),
                y == 2 or (x == 0 and y == 0),
                y == 1 and x >= 1)[foco(i)]

    return [c["id"] for c in CELDAS if elegir(c["columna"], c["fila"])]


def diferencias(hoy, antes):
    """El umbral se evalúa antes de redondear. El cambio del radio se lee en puntos porcentuales."""
    resultado = []
    for celda in CELDAS:
        k, dec = celda["id"], celda["decimales_cambio"]
        if dec is None:
            continue
        delta = (hoy[k] - antes[k]) * (100. if k == "radio_rel" else 1.)
        if abs(delta) >= .5 * 10. ** -dec:
            resultado.append(dict(id=k, cambio=modelo.redondear(delta)))
    return resultado


def movimiento(t, i, s):
    """Mismo orden de operaciones que AstraClaseVinculo::En, incluido el reloj de retorno."""
    def avance(j):
        return guia.avance(t, j, s, *RAMPAS[j])

    grupo = bisect.bisect_right(INICIO, i) - 1
    u = BASE.copy()
    if grupo == 0:
        u["perdida"] = .58 * avance(8)
        u["carga"] = 1. + .18 * avance(23)
    elif grupo == 1:
        u["tono"] = .5 / .705 * avance(31)
    t0 = t[INICIO[grupo]]
    r = 0.
    previos = BASE.copy()
    if i == FIN[grupo]:
        r = avance(i)
        previos = u
        u = {k: x * (1. - r) + BASE[k] * r for k, x in previos.items()}
        reloj = (modelo.PERIODO + math.fmod(t[i] - t0, modelo.PERIODO)) * (1. - r)
    else:
        reloj = s - t0
    return u, reloj, r, previos


def viaje(serie, reloj):
    """Primitiva exacta por tramos de las tres curvas lineales del equilibrio vigente."""
    t = max(0., reloj)
    completos = math.floor(t / modelo.PERIODO) * modelo.PERIODO
    resto = t - completos
    delta = [completos * serie.resumen[k] for k in ("media_puente", "media_nativa", "media_region")]
    for i in range(modelo.N):
        inicio = i * modelo.PASO
        if inicio >= resto:
            break
        paso = min(modelo.PASO, resto - inicio)
        punto = serie.en(inicio + .5 * paso)
        for j in range(3):
            delta[j] += paso * punto[j]
    return [x / escala for x, escala in zip(delta, guia.ESCALAS)]


def regreso_sonda(serie_previa, reloj, largo):
    """Sólo las marcas de la sonda vuelven por el ensayo anterior. Los valores usan la mezcla."""
    tramo = modelo.PERIODO + math.fmod(largo, modelo.PERIODO)
    origen = viaje(serie_previa, largo - tramo)
    actual = viaje(serie_previa, reloj)
    return [r + reloj / tramo * math.remainder(a, .336 / v)
            for a, r, v in zip(origen, actual, (1.35, 1.12, 1.35))]


def estado(u):
    """Las cotas distinguen los pequeños residuos numéricos de un cero físico."""
    datos = modelo.ejemplo_f6("estado", u)
    datos.pop("id")
    datos["barras"] = guia.barras(datos["mandos"])
    datos["fuerza_activa_pct"] = 100. * (1. - datos["mandos"]["perdida"])
    datos["curva_vi_mL"] = modelo.latido(u["perdida"], u["carga"]).volumen_vi
    return modelo.redondear(datos)


def resolver_instante(t, s, i=None):
    """Sin índice se aplica el cambio de frase. Con índice se admite su límite izquierdo en fin_s."""
    if not math.isfinite(s) or not 0. <= s <= t[-1]:
        raise ValueError("Instante fuera de la lección vinculada")
    if i is None:
        i = min(N - 1, bisect.bisect_right(t, s) - 1)
    if not (0 <= i < N and t[i] <= s <= t[i + 1]):
        raise ValueError("El instante no corresponde a esta frase del vínculo")
    mandos, reloj, z, previos = movimiento(t, i, s)
    u, q, serie = modelo.resolver(mandos, True)
    referencia = previos if z >= 1. else BASE
    _, antes, _ = modelo.resolver(referencia, True)
    camara = encuadre(i, u)
    volumen = modelo.latido(u["perdida"], u["carga"]).volumen(reloj)
    marcas = (regreso_sonda(modelo.resolver(previos, True)[2], reloj, t[35] - t[31])
              if i == 35 else viaje(serie, reloj))
    datos = dict(seleccion=FOCOS[i], foco=foco(i), corte=FOCOS[i] == 6, vista=vista(i),
                 u_guia=camara, u_manual=camara, reloj_s=reloj,
                 fase_s=reloj - modelo.PERIODO * math.floor(reloj / modelo.PERIODO),
                 viaje=marcas, pulso_visual=serie.pulso(reloj, q["vs"], True),
                 volumen_vi_mL=volumen, rotulo_vi_mL=math.floor(volumen + .5),
                 sensor_mL_min=q["media_puente"], en_retorno=0. < z < 1.,
                 comparando_con_ensayo=z >= 1., estado=estado(u), referencia=estado(referencia),
                 diferencias_visibles=diferencias(q, antes), muestras=dict(zip(modelo.INSTANTANEAS, serie.en(reloj))))
    return dict(indice=i, tiempo_s=s, **modelo.redondear(datos))


def cambios(t, i):
    if i not in RAMPAS:
        return []
    a, z = RAMPAS[i]
    inicio = movimiento(t, i, t[i])[0]
    fin = movimiento(t, i, t[i + 1])[0]
    return [dict(id=k, comando="op.var." + guia.CONVERSION[k][0],
                 fraccion_inicio=a, fraccion_fin=z, inicio_s=guia.hito(t, i, a), fin_s=guia.hito(t, i, z),
                 desde=inicio[k], hasta=fin[k], f_desde=guia.barra(k, inicio[k]), f_hasta=guia.barra(k, fin[k]))
            for k in guia.F6_VISTA if inicio[k] != fin[k]]


def pasos(doc):
    t = tiempos(doc)
    estados, filas = [], []

    def registrar(datos):
        if datos not in estados:
            estados.append(datos)
        return "v" + str(estados.index(datos))

    def punto(i, s):
        p = resolver_instante(t, s, i)
        p.pop("indice")
        for campo in ("estado", "referencia"):
            p[campo] = registrar(p[campo])
        return p

    for i in range(N):
        a, b = t[i], t[i + 1]
        grupo = bisect.bisect_right(INICIO, i) - 1
        m0, m1 = round(a * 24000), round(b * 24000)
        curva = cambios(t, i)
        muestras = [a, b]
        if curva:
            x, y = RAMPAS[i]
            muestras[1:1] = [guia.hito(t, i, f) for f in (x, .5 * (x + y), y)]
        filas.append(dict(indice=i, numero=i + 1, grupo=grupo, titulo=doc["fichas"][i][0],
                          pista=doc["fichas"][i][1], locucion=doc["frases"][i],
                          huella=doc["huellas"][i], inicio_s=a, fin_s=b,
                          muestra_inicio=m0, muestra_fin=m1,
                          cuadro_inicio=(m0 + 999) // 1000, cuadro_fin=(m1 + 999) // 1000,
                          seleccion=FOCOS[i], foco=foco(i), corte=FOCOS[i] == 6, vista=vista(i),
                          resaltadas=enfasis(i), retorno=i == FIN[grupo], cambios=curva,
                          puntos=[punto(i, s) for s in muestras]))
    return filas, [dict(id="v" + str(i), **u) for i, u in enumerate(estados)]


def contrato(doc):
    t = tiempos(doc)
    detalle, estados = pasos(doc)
    return {
        "id": doc["id"], "titulo": doc["titulo"], "capitulo": "by_vinculo",
        "comando": "bypass vinculo", "modo": "F6", "acoplar": True, "provisional": False,
        "fuentes": [CLASE, NATIVO + "#En,Posicion,RegresoSonda", guia.OPERACION + "#Cargar,Preparar,Derivar",
                    guia.PRACTICA + "#PracticaLatido,EnfasisLatido,MandoPractica",
                    guia.ENLACE + "#EsquemaRed,OrdenRed,Seleccionar,AlternarModo", guia.VISTA + "#Enlace",
                    modelo.RED + "#Resolver,Pulso,Volumen", modelo.MANDOS + "#Entre", modelo.LOCAL + "#Serie"],
        "volumen": {
            "unidad": "mL", "periodo_s": modelo.PERIODO, "muestras": modelo.N, "paso_s": modelo.PASO,
            "origen": "La curva del ventrículo izquierdo procede del mismo ciclo resuelto que las presiones y la eyección. VTD y VTS corresponden a los volúmenes telediastólico y telesistólico calculados en la serie de 800 muestras.",
            "lectura": "curva_vi_mL guarda 200 muestras de ese ciclo desde fase cero. Se interpola linealmente entre vecinas y de la última a la primera. volumen_vi_mL conserva la lectura y rotulo_vi_mL su redondeo al entero más próximo. El acortamiento visual se interpola aparte."
        },
        "reloj": {
            "duracion_s": doc["duracion"], "cuadros": doc["frames"], "cuadros_s": 24,
            "muestras_s": 24000, "muestras_s_aplicacion": 22050,
            "voz": doc["voz"], "aplicacion": doc["aplicacion"],
            "intervalo": "Índices desde cero y números de pantalla desde uno. inicio_s incluido, fin_s excluido salvo el extremo final consultable. Las muestras corresponden al original. Los cuadros comienzan dentro de la frase. muestra_fin y cuadro_fin son exclusivos.",
            "puntos": "Los dos extremos se evalúan desde la frase de la fila. El último punto es su límite por la izquierda. La consulta en esa frontera elige la frase entrante. En las rampas se agregan el inicio, el centro y el fin del intervalo activo. Las lecturas se redondean a nueve decimales.",
            "interpolacion": "Se calcula primero la fracción de frase. Para cada cambio se normaliza entre fraccion_inicio y fraccion_fin, limitada a [0, 1]. El peso es x² × (3 − 2x). Se mezclan los mandos y se resuelven los dos circuitos en cada instante. f_desde y f_hasta son fracciones de las barras manuales.",
            "fase": "El reloj arranca en cero al iniciar cada grupo. La fase es el resto del reloj al dividir por 0,8 s. En el retorno se parte de 0,8 s más la fase de entrada y se multiplica por uno menos el peso. Así se mantiene la fase al comenzar y se llega al instante guardado sin reproducir toda la lección hacia atrás.",
            "trayectoria": "Viaje marca la dirección del flujo del injerto, la vía nativa y la región. Se integra con signo la curva lineal por tramos del equilibrio actual hasta reloj_s, dividida por 35,48412, 22 y 48,79 mL/min respectivamente. Los ciclos completos usan la media. Solo en la frase de índice 35 las marcas vuelven por la curva del ensayo anterior con corrección de fase. Las lecturas siguen los mandos actuales. Las marcas no identifican células."
        },
        "grupos": [
            dict(grupo=g, primero=a, ultimo=min(b, N - 1), retorno=b if b < N else None,
                 inicio_s=t[a], fin_avance_s=t[b]) for g, (a, b) in enumerate(zip(INICIO, FIN))
        ],
        "corte": {
            "seleccion": 6, "foco": 2, "vista": "op.red.corte", "salir": "op.red.ver.2",
            "modelo": "AstraInjerto::Caudal", "fase": 10, "u": .5,
            "indices": [i for i in range(N) if FOCOS[i] == 6],
            "regla": "La selección 6 de la lección representa el corte del ventrículo en el foco Cuerpo. Mantiene el mismo pulso vinculado y los mismos cálculos. En modo libre op.red.corte alterna el corte y Cuerpo. Las seis acciones op.red.ver.0 a op.red.ver.5 desactivan el corte al elegir panel."
        },
        "referencia": {
            "estado": detalle[0]["puntos"][0]["estado"], "reloj_s": 0., "viaje": [0., 0., 0.],
            "sensor_disponible": True,
            "regla": "La referencia guardada al entrar es la de los mandos de F6 en el instante cero. El sensor muestra la media del puente en toda la lección. Los valores instantáneos cambian con el latido.",
            "comparacion": "Mientras 0 < peso < 1 en los retornos se muestra Rebobinando. Se compara con el inicio hasta el peso 1. Solo entonces, durante el resto de esa frase, se compara con el ensayo abandonado. La referencia guardada sigue siendo la inicial.",
            "diferencias": "Cada punto enlaza su estado y el de referencia para las diferencias en ámbar. Se calcula actual menos referencia antes de redondear y se aplica decimales_cambio de cada celda. El radio se expresa en puntos porcentuales. Las celdas resaltadas por el relato se indican por separado."
        },
        "manual": {
            "abrir": "op.red.demo", "explorar": "op.red.tomar", "alternar": "op.red.modo",
            "entrada": "En F6 libre, la práctica abre la lección vinculada si está disponible. Al regresar desde Explorar este instante se vuelve al comienzo de la frase de la lección de origen. Los controles de navegación guiada son los mismos que en F5.",
            "pausa": "Explorar este instante pausa voz y latido, conserva los mandos, el reloj, la imagen con su corte, los trazadores y la señal. Detiene el retorno guiado. La referencia del inicio permanece disponible hasta guardar otra.",
            "memoria": "Al cambiar de modo se conserva también Corte por separado en la memoria de cada ensayo. Al regresar solo se restituye el corte si el foco compartido sigue en Cuerpo y el modo es F6.",
            "limite": "La pérdida y la carga alimentan el ciclo de ocho compartimentos. El tono local actúa sobre la rama coronaria. Las lecturas del sensor, el foco y la rama coronaria no modifican la circulación general. Estas comparaciones del modelo no son mediciones de un paciente."
        },
        "estados": estados, "pasos": detalle
    }
