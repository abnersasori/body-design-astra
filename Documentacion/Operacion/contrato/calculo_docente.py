"""Reproducción numérica de Conexiones. No usa bibliotecas ni datos externos.

Los dos solvers comparten la definición de la rama coronaria. La circulación
de ocho compartimentos recibe exclusivamente pérdida y carga. Ningún resultado
coronario, señal de sensor o coordenada de la vista entra en esa función.
"""
from __future__ import annotations

import math
import re
from functools import lru_cache
from typing import NamedTuple

F5 = dict(pam=95., delta=0., gn=.15, gp=1., tono=0., vs=70., pai=8., pvc=6.)
F6 = dict(perdida=0., carga=1., delta=0., gn=.15, gp=1., tono=0.)
FC = 75.
CONTENIDO = 1.34 * 15. * .967 + .0031 * 94.
PERIODO = .8
N = 200
PASO = PERIODO / N
BASE = ()


def configurar(cabecera):
    """Obtiene las 200 muestras sintéticas de la tabla nativa F5."""
    global BASE
    texto = cabecera.read_text("utf-8-sig")
    cuerpo = re.search(r"Referencia\s+Base\s*\[\s*N\s*\]\s*=\s*\{(.*?)\};", texto, re.S)
    if cuerpo is None:
        raise ValueError("No se encuentra la tabla Base de AstraCircuitoPuente")
    serie = tuple(tuple(map(float, x.split(","))) for x in re.findall(r"\{([^{}]+)\}", cuerpo[1]))
    if len(serie) != N or any(len(x) != 3 or not all(map(math.isfinite, x)) for x in serie):
        raise ValueError("Se esperaban 200 muestras de aorta, VI y acortamiento")
    if serie != BASE:
        BASE = serie
        coronaria.cache_clear()


def cota(x, a=0., b=1.):
    return max(a, min(b, x))


def cota_mando(id_, valor, vinculado=False):
    a, b = dict(pam=(60., 115.), delta=(-45., 30.), vs=(44., 90.), pai=(8., 18.),
                pvc=(5., 18.), perdida=(0., .58), carga=(.86, 1.18)).get(id_, (0., 1.))
    base = (F6 if vinculado else F5)[id_]
    return cota(valor, a, b) if math.isfinite(valor) else base


@lru_cache(maxsize=1)
def activaciones():
    # AstraLatido::Pulso. Se conserva el mismo instante en los dos subpasos.
    def rampa(x):
        return .5 - .5 * math.cos(cota(x) * math.pi)

    def pulso(t, ini, cima, fin):
        return rampa((t - ini) / (cima - ini)) if t < cima else 1. - rampa((t - cima) / (fin - cima))

    def par(t):
        return pulso(t, .041, .147, .261), pulso(t, .167, .446, .594)

    dt = PERIODO / 3200
    return tuple((par(i * dt), par(i * dt + .5 * dt)) for i in range(3200))


class Latido(NamedTuple):
    pam: float
    pvc: float
    pai: float
    papm: float
    vs: float
    fe: float
    flujo_pulmonar: float
    rvp: float
    deriva: float
    cierre: float
    onda: tuple
    vtd: float
    vts: float
    volumen_vi: tuple

    def volumen(self, t):
        """Mismo muestreo cada 4 ms y cierre cíclico que AstraOrganosEnRed::Volumen."""
        x = (t % PERIODO) / PASO
        i = min(int(x), N - 1)
        a, b = self.volumen_vi[i], self.volumen_vi[(i + 1) % N]
        return a + (b - a) * (x - i)


@lru_cache(maxsize=16)
def latido(perdida, carga):
    """AstraLatido::Ciclo::Resolver y AstraOrganosEnRed::Latido.

    Orden de los volúmenes en mL y de los flujos en mL/s:
    AI, VI, aorta, cavas, AD, VD, arteria pulmonar y venas pulmonares.
    El estado se actualiza simultáneamente por el método del punto medio.
    """
    dt = PERIODO / 3200
    v = (53., 106., 118., 486., 46., 113., 57., 142.)
    total = sum(v)
    em = 2.37 * (1. - perdida)
    resistencia = 1.03 * carga

    def evaluar(v, activacion):
        aur, vent = activacion
        ai = (.168 + .221 * aur) * (v[0] - 9.)
        vi = (.058 + em * vent) * (v[1] - 9.)
        ao = v[2] / 1.43
        cv = v[3] / 78.
        ad = (.107 + .142 * aur) * (v[4] - 10.)
        vd = (.035 + .438 * vent) * (v[5] - 10.)
        ap = v[6] / 3.73
        vp = v[7] / 15.2
        # Sólo las cuatro interfaces valvulares limitan el flujo a valores positivos.
        q = (max((ai - vi) / .0095, 0.), max((vi - ao) / .009, 0.),
             (ao - cv) / resistencia, (cv - ad) / .025,
             max((ad - vd) / .0075, 0.), max((vd - ap) / .007, 0.),
             (ap - vp) / .102, (vp - ai) / .026)
        return q, (ai, vi, ao, cv, ad, vd, ap, vp)

    def avanzar(v, q, h):
        return tuple(v[i] + h * (q[i - 1] - q[i]) for i in range(8))

    tabla = activaciones()
    muestras = []
    vs = deriva = vtd = 0.
    for ciclo in range(56):
        inicial = v
        for n, (primera, segunda) in enumerate(tabla):
            q, p = evaluar(v, primera)
            if ciclo == 55 and n % 4 == 0:
                muestras.append((p, q[6], v[1]))
                vtd = max(vtd, v[1])
            qm, _ = evaluar(avanzar(v, q, .5 * dt), segunda)
            v = avanzar(v, qm, dt)
            if ciclo == 55:
                vs += dt * qm[1]
                deriva = max(deriva, abs(sum(v) - total))
    cierre = max(abs(x - y) for x, y in zip(v, inicial))
    paso = 1. / 800
    pam, pvc, pai, papm = (sum(p[i] * paso for p, _, _ in muestras) for i in (2, 3, 0, 6))
    qp = sum(q * .06 * paso for _, q, _ in muestras)
    onda = tuple((p[2], p[1], cota((vtd - vi) / (vtd * .5552))) for p, _, vi in muestras[::4])
    vts = min(vi for _, _, vi in muestras)
    return Latido(pam, pvc, pai, papm, vs, 100. * vs / vtd, qp, (papm - pai) / qp,
                  deriva, cierre, onda, vtd, vts, tuple(vi for _, _, vi in muestras[::4]))


class Serie(NamedTuple):
    resumen: dict
    muestras: tuple
    onda: tuple

    def en(self, t):
        x = (t % PERIODO) / PASO
        i = min(int(x), N - 1)
        j, u = (i + 1) % N, x - i
        return tuple(a + (b - a) * u for a, b in zip(self.muestras[i], self.muestras[j]))

    def pulso(self, t, vs, vinculado):
        t %= PERIODO
        if not vinculado:
            if .174 <= t <= .261:
                return 0.
            if .452 <= t <= .573:
                return cota(vs / 70.)
        x = t / PASO
        i = min(int(x), N - 1)
        a, b = self.onda[i][2], self.onda[(i + 1) % N][2]
        return (a + (b - a) * (x - i)) * (1. if vinculado else cota(vs / 70.))


def positiva(x, y):
    if x <= 0. and y <= 0.:
        return 0.
    if x >= 0. and y >= 0.:
        return .5 * (x + y)
    return .5 * x * x / (x - y) if x > 0. else .5 * y * y / (y - x)


def antes_de(x, y, u):
    u = cota(u)
    return u * positiva(x, x + (y - x) * u)


@lru_cache(maxsize=32)
def coronaria(po, gn_rel, gp_rel, pam, pvc, onda_f6=None):
    """AstraCircuitoPuente::Resolver en mL/min y mmHg, con cierre periódico."""
    onda = BASE if onda_f6 is None else onda_f6
    if len(onda) != N:
        raise ValueError("Hace falta configurar la onda de referencia del circuito")
    normalizar = 95. / (sum(x[0] for x in onda) / N)
    pam, pvc = cota(pam, 40., 155.), cota(pvc, 0., 30.)
    gp, gn, ga, gv = 3.6 * gp_rel, 9. * gn_rel, 3., 1.45
    g = gn + gp
    ge = ga * g / (ga + g)
    h = PASO / (120. * .0014)
    den = 1. + h * ge
    entradas = []
    for i, (aorta, vi, _) in enumerate(onda):
        retrasada = .5 * (onda[i - 4][0] + onda[i - 3][0])
        if onda_f6 is None:
            aorta *= normalizar
            aorta *= pam / 95.
            relacion = retrasada * normalizar / 95.
        else:
            relacion = retrasada / pam
        origen = po * (1. + .83 * (relacion - 1.))
        externa = max(pvc, .86 * vi)
        aporte = (gn * aorta + gp * origen) * ga / (ga + g)
        entradas.append((aorta, origen, externa, aporte))
    transiciones = [(e[2], e[3], j[2], j[3]) for e, j in zip(entradas, entradas[1:] + entradas[:1])]

    def paso(x, par):
        ext1, a1, ext2, a2 = par
        salida = gv * max(x - ext1, 0.)
        b = x + h * (a1 - ge * x - salida + a2)
        return b / den if b <= den * ext2 else (b + h * gv * ext2) / (den + h * gv)

    x = pvc
    if g > 0.:
        inf = 0.
        sup = max(max(po if gp > 0. else 0., ao if gn > 0. else 0.) for ao, po, _, _ in entradas)
        for _ in range(48):
            inicio = fin = .5 * (inf + sup)
            for par in transiciones:
                fin = paso(fin, par)
            if fin > inicio:
                inf = inicio
            else:
                sup = inicio
        x = .5 * (inf + sup)

    serie = []
    for (ao, origen, ext, _), par in zip(entradas, transiciones):
        pd = (gn * ao + gp * origen + ga * x) / (ga + g)
        qp = gp * (origen - pd) if gp > 0. else 0.
        qn = gn * (ao - pd) if gn > 0. else 0.
        serie.append((qp, qn, qp + qn, gv * max(x - ext, 0.), pd, x))
        x = paso(x, par)
    mq, mn, mr = (sum(v[i] for v in serie) / N for i in range(3))
    q = [v[0] for v in serie]
    mayor, menor = max(q), min(q)
    directo = inverso = diast = 0.
    for i, a in enumerate(q):
        b = q[(i + 1) % N]
        pos = positiva(a, b)
        directo += pos
        inverso += positiva(-a, -b)
        diast += antes_de(a, b, .174 / PASO - i) + (pos - antes_de(a, b, .452 / PASO - i))
    eps = 1.e-8
    resumen = dict(media_puente=mq, media_nativa=mn, media_region=mr,
                   pi=(mayor - menor) / mq if mq > eps * max(1., mayor, -menor) else None,
                   diastolica=cota(100. * diast / directo, 0., 100.) if directo > eps * N else None,
                   retrogrado=cota(100. * inverso / (directo + inverso), 0., 100.)
                   if directo + inverso > eps * N else None,
                   error_balance=mq + mn - mr)
    return Serie(resumen, tuple(serie), onda)


INSTANTANEAS = ("q_puente", "q_nativa", "q_region", "q_salida", "p_distal", "p_reservorio")


def resolver(mandos, vinculado=False):
    """Devuelve las entradas admitidas, los resultados y la onda de un ciclo."""
    base = F6 if vinculado else F5
    if set(mandos) - base.keys():
        raise ValueError("Mando incompatible con el modo elegido")
    u = {k: cota_mando(k, mandos.get(k, valor), vinculado) for k, valor in base.items()}
    if vinculado:
        z = latido(u["perdida"], u["carga"])
        # Las salidas de F6 no pasan por los topes de los mandos de F5.
        pam, pvc, vs = z.pam, z.pvc, z.vs
        s = dict(pam=pam, pvc=pvc, pai=z.pai, vs=vs, papm=z.papm, fe=z.fe, vtd=z.vtd, vts=z.vts,
                 flujo_pulmonar=z.flujo_pulmonar, rvp=z.rvp, deriva=z.deriva, cierre=z.cierre)
        onda = z.onda
    else:
        pam, pvc, vs = u["pam"], u["pvc"], u["vs"]
        s = dict(papm=u["pai"] + 1.5 * (vs * FC / 1000.))
        onda = None
    radio = 1. - .705 * u["tono"]
    g_local = (radio * radio) * (radio * radio)
    gp_eff = u["gp"] * (1. / (.9 + .1 / g_local))
    po = cota(pam + u["delta"], 0., 135.)
    gc = vs * FC / 1000.
    s.update(radio_rel=radio, g_local=g_local, gp_efectiva=gp_eff, po=po,
             cao2=CONTENIDO, gc=gc, do2=gc * 10. * CONTENIDO, gradiente=pam - pvc)
    serie = coronaria(po, u["gn"], gp_eff, pam, pvc, onda)
    s.update(serie.resumen)
    return u, s, serie


def redondear(x):
    """Nueve decimales en los ejemplos. El cálculo conserva doble precisión."""
    if type(x) is float:
        return round(x, 9) or 0.
    if isinstance(x, dict):
        return {k: redondear(v) for k, v in x.items()}
    if isinstance(x, (list, tuple)):
        return [redondear(v) for v in x]
    return x


LOCAL = "circuito/AstraCircuitoPuente.h"
SISTEMA = "codigo_base/AstraLatido.h"
RED = "motor/AstraOrganosEnRed.h"
MANDOS = "motor/AstraEnlaceFisiologico.h"
MOTOR = "motor/AstraOperacionEnlace.cpp"

EJEMPLOS = (
    ("referencia", {}),
    ("mitad_perdida", {"perdida": .29}),
    ("maximo_perdida", {"perdida": .58}),
    ("maximo_carga", {"carga": 1.18}),
    ("solo_nativa", {"gn": 1.})
)


def ejemplo_f6(id_, ajustes):
    v, s, _ = resolver(ajustes, True)
    # Se dan cotas para no presentar los errores numéricos como ceros exactos.
    limites = {"deriva": 1.e-8, "cierre": 1.e-8, "error_balance": 1.e-8}
    for k, tolerancia in limites.items():
        if abs(s[k]) >= tolerancia:
            raise ValueError("No cierra el ejemplo vinculado " + id_ + " en " + k)
    return dict(id=id_, mandos=v, salidas=redondear({k: x for k, x in s.items() if k not in limites}),
                residuos_menores_que=limites)


def grafo_f6(f5):
    """Explicita qué controles se sustituyen y quién produce cada salida."""
    mandos = {x["id"]: x for x in f5["entradas"]}
    entradas = [
        dict(id="perdida", magnitud="Pérdida relativa de elastancia activa del VI",
             unidad="1", valor=0., minimo=0., maximo=.58, comando="op.var.perdida",
             conversion="0,58 f", fuente=MANDOS + "#Limitar"),
        dict(id="carga", magnitud="Factor de resistencia sistémica",
             unidad="1", valor=1., minimo=.86, maximo=1.18, comando="op.var.carga",
             conversion="0,86 + 0,32 f", fuente=MANDOS + "#Limitar")
    ] + [dict(mandos[k]) for k in ("tono", "delta", "gn", "gp")]
    constantes = [dict(c) for c in f5["constantes"] if c["id"] != "rvp"]

    def bloque(id_, insumos, productos, regla, fuente):
        return dict(id=id_, lee=insumos.split(), produce=[dict(id=k, unidad=u) for k, u in productos],
                    regla=regla, fuente=fuente)

    # El lazo físico queda encapsulado. El orden entre bloques sigue siendo acíclico.
    bloques = [
        bloque("circulacion", "perdida carga fc",
               [("pam", "mmHg"), ("pvc", "mmHg"), ("pai", "mmHg"), ("papm", "mmHg"),
                ("vs", "mL/latido"), ("fe", "%"), ("vtd", "mL"), ("vts", "mL"), ("volumen_vi", "mL"),
                ("flujo_pulmonar", "L/min"),
                ("onda_ao", "mmHg"), ("onda_vi", "mmHg"), ("acortamiento", "1"),
                ("deriva", "mL"), ("cierre", "mL")],
               "En el último ciclo se promedian las presiones de aorta, cavas, aurícula izquierda y arteria pulmonar. Se integra la eyección izquierda para vs. La fracción de eyección es 100 × vs / volumen telediastólico. El flujo pulmonar procede de la salida del compartimento arterial pulmonar.",
               RED + "#Latido"),
        bloque("resistencia_pulmonar", "papm pai flujo_pulmonar", [("rvp", "mmHg·min/L")],
               "Resistencia efectiva = (papm − pai) / flujo_pulmonar. La presión arterial pulmonar es una salida de la circulación.",
               RED + "#Latido")
    ]
    for b in f5["bloques"]:
        if b["id"] == "presion_pulmonar":
            continue
        if b["id"] == "coronaria":
            b = dict(b, lee=b["lee"] + ["onda_ao", "onda_vi"],
                     regla="El mismo solver coronario recibe 200 muestras de presión aórtica y del VI del último ciclo. La onda del origen se retrasa 14 ms y se amortigua. La presión externa es el máximo entre pvc y la presión del VI por el factor de compresión. La unión suma ambas entradas con signo.",
                     fuente=LOCAL + "#Resolver")
        elif b["id"] == "gradiente_renal":
            b = dict(b, regla="Gradiente aproximado = presión aórtica media menos presión media de las cavas. No calcula filtración ni flujo renal.",
                     fuente=RED + "#Resolver")
        elif b["id"] in ("bomba", "transporte", "presion_origen"):
            b = dict(b, fuente=RED + "#Resolver")
        bloques.append(b)
    return {
        "alcance": "F6 vincula el ensayo manual al latido. Dos mandos alimentan la circulación de ocho compartimentos. Los otros cuatro actúan en la rama coronaria.",
        "entrada_normalizada": "Cada mando admite f entre 0 y 1. La pérdida se presenta en porcentaje. La resistencia sistémica se presenta como un factor. Aorta menos origen muestra pam − po después del límite.",
        "entradas": entradas, "constantes": constantes, "bloques": bloques,
        "acoplamiento": {
            "sentido": "circulacion_a_coronaria",
            "mandos_globales": ["perdida", "carga"],
            "mandos_locales": ["tono", "delta", "gn", "gp"],
            "antes_editables": ["pam", "pvc", "vs", "pai"],
            "transferencia": ["pam", "pvc", "onda_ao", "onda_vi"],
            "retorno": [],
            "limite": "El caudal del injerto no se vuelve a sumar al gasto. La rama coronaria y la disponibilidad del sensor no alteran los volúmenes de la circulación. La solución se conserva mientras pérdida y carga sigan iguales.",
            "presiones": "El modo vinculado usa las presiones y el volumen sistólico resueltos, sin aplicarles los topes de las barras de F5. La presión media del origen conserva el límite de 0 a 135 mmHg.",
            "oxigeno": "Se conserva el contenido arterial de Conexiones calculado con hb, sat y pao2. La lectura procede de AstraOrganosEnRed y usa 19,7281 mL O₂/dL."
        },
        "integracion": {
            "compartimentos": ["AI", "VI", "Aorta", "Cavas", "AD", "VD", "AP", "VP"],
            "volumen_inicial_mL": [53., 106., 118., 486., 46., 113., 57., 142.],
            "salidas_valvulares": ["AI", "VI", "AD", "VD"],
            "periodo_s": PERIODO, "ciclos": 56, "paso_s": PERIODO / 3200,
            "muestras_ciclo": 800, "muestras_onda": N, "paso_onda_s": PASO,
            "metodo": "Cada compartimento recibe el flujo del anterior y entrega al siguiente. Las venas pulmonares cierran el circuito hacia la aurícula izquierda. Las cuatro salidas valvulares sólo permiten flujo hacia delante. Los ocho balances se actualizan juntos por punto medio.",
            "control": "Pérdida multiplica el término activo del VI por 1 − perdida. Carga multiplica la resistencia sistémica. El resto de parámetros conserva los valores de AstraLatido.",
            "onda": "VTD y VTS son el máximo y el mínimo de las 800 muestras del volumen del VI. Se conserva una de cada cuatro para interpolar el volumen, las dos presiones y el acortamiento visual. Este último se calcula como (VTD − volumen del VI) / (VTD × 0,5552) limitado a [0, 1].",
            "errores": "Deriva es el máximo cambio absoluto del volumen total respecto del inicio. Cierre es la mayor diferencia absoluta de volumen de un compartimento entre los extremos del último ciclo. Los límites de residuos de los ejemplos son numéricos."
        },
        "ejemplos": [ejemplo_f6(i, v) for i, v in EJEMPLOS],
        "fuentes": [SISTEMA + "#Ciclo::Evaluar,Ciclo::Resolver", RED + "#Latido,Pulso,Volumen,Resolver",
                    MANDOS + "#Limitar,Resolver", LOCAL + "#Resolver", MOTOR + "#Asignar,AlternarModo,Red"],
        "referencias": f5["referencias"]
    }
