"""Consultas de los nueve ensayos. La respuesta se obtiene de las condiciones del modelo."""
from __future__ import annotations

import math
from dataclasses import replace

from respaldo_f8 import (BASE, CALCULO, CIFRAS, GAS, MAESTRO, PRED, PRESION,
                         TARJETAS, exigir, g)

LIMITES = (
    "El dato interrumpido es la lectura de la sonda. La pregunta se refiere al flujo calculado de la rama.",
    "El cambio se limita al radio de un tramo ideal. La conductancia de ese tramo y la del puente completo son distintas.",
    "Las dos vías comparten el lecho. La observación de una sola rama no identifica la suma de ambas.",
    "El contenido arterial de oxígeno y la frecuencia son constantes del ejemplo. La extracción de los tejidos queda sin medir.",
    "La referencia es el ventrículo ya debilitado. El flujo de una rama no permite deducir el gasto sistémico.",
    "El ensayo independiente mantiene el gasto y la resistencia. El modelo vinculado obtiene la resistencia efectiva a partir del ciclo.",
    "La presión venosa central aproxima la salida renal. La diferencia de presiones no mide el flujo del riñón ni su filtración.",
)
PIES = (("sensor",), ("sensor","media_nativa"), ("sensor","media_nativa"),
        ("sensor","gc"), ("sensor","gc"), ("pai","rvp"), ("pam","pvc"))
UNIDADES_PIE = {"sensor": "mL/min", "media_nativa": "mL/min", "gc": "L/min",
                "pai": "mmHg", "rvp": "mmHg·min/L", "pam": "mmHg", "pvc": "mmHg"}


def rotulo(x, decimales):
    """Equivalente numérico del rótulo. La decisión usa la regla de Datos::Direccion."""
    if abs(x) < .5*10.**(-decimales):
        x = 0.
    return f"{x:.{decimales}f}".replace(".", ",")


def entero(x, decimales):
    valor = x * 10.**decimales
    parte, completo = math.modf(abs(valor))
    return int(math.copysign(completo+int(parte >= .5), valor))


def direccion(inicio, fin, decimales):
    a, b = entero(inicio, decimales), entero(fin, decimales)
    return 0 if b < a else 2 if b > a else 1


def suave(fraccion):
    u = min(1.,max(0.,fraccion))
    return u*u*(3.-2.*u)


def interpolar(inicio, fin, peso):
    exigir(set(inicio) == set(fin), "Las dos referencias pertenecen a modos diferentes")
    return {k: inicio[k]*(1.-peso)+fin[k]*peso for k in inicio}


def mismo_estado(coleccion, mandos, salidas):
    """Solo admite una referencia cuando todos los mandos y salidas concuerdan."""
    for i, fila in enumerate(coleccion):
        if g.modelo.redondear(mandos) != fila["mandos"]:
            continue
        for k, v in fila["salidas"].items():
            exigir(k in salidas and math.isclose(v, salidas[k], rel_tol=0., abs_tol=1.e-8),
                   "Desacuerdo con la guía en " + fila["id"] + " " + k)
        return i
    return None


def medir_red(fuente, dato, mandos, sin_registro, comparar=True):
    vinculado = dato["modo"] == "F6"
    u, salidas, _ = g.modelo.resolver(mandos, vinculado)
    exigir(g.modelo.redondear(mandos) == g.modelo.redondear(u), "Un mando sobrepasa el intervalo del laboratorio")
    clave = dato["clave"]
    valor = salidas[clave]
    sensor = None if sin_registro else salidas["media_puente"]
    rvp = next(x["valor"] for x in fuente.doc["calculo"]["constantes"] if x["id"] == "rvp")
    valores = {"rvp": rvp, **u, **salidas, "sensor": sensor}
    guia = "vinculo" if vinculado else "practica"
    indice = mismo_estado(fuente.doc[guia]["estados"], u, salidas) if comparar else None
    pie = [dict(id=k, valor=valores[k], unidad=UNIDADES_PIE[k]) for k in PIES[dato["caso"]]]
    # La sonda observa la media del puente. Ningún valor de la sonda alimenta el circuito.
    return dict(mandos=u, barras=g.laboratorio.barras(u), salidas=salidas,
                medicion=valor, texto=rotulo(valor, dato["decimales"]),
                sensor=sensor, sin_registro=sin_registro, indicadores=pie,
                mismo_calculo=f"{MAESTRO}#/{guia}/estados/{indice}" if indice is not None else None)


def medir_meseta(fuente, z):
    """Mesa y lectura proceden del modelo de F7 distribuido con el contrato."""
    lectura = fuente.f7.lectura(z, manual=True)
    valores = lectura["calculo"]
    exigir(z.modelo and "PaCO2" not in valores and all("DE" not in d for d in valores.values()),
           "No mezclar una medición del grupo con la predicción ideal")
    salidas = {k: v["valor"] for k,v in valores.items()}
    _, m = fuente.f7.presiones(z)
    return dict(mandos=dict(mezcla=z.mezcla, aumento=z.aumento),
                barras={}, salidas=salidas, medicion=m, texto=rotulo(m, 1),
                sensor=None, sin_registro=False, indicadores=[],
                mismo_calculo=None, carga_ilustrativa=z.carga,
                reloj_visual_s=z.reloj, fase_visual=lectura["ciclo"]["fase_visual"])


def instante_meseta(fuente, caso, inicio=False):
    m = g.abdomen.Mesa(fuente.f7, fuente.f7.t[17 if caso == 0 else 20])
    m.repartir(float(caso))
    c = fuente.clock
    m.z.reloj = c["respiracion_s"]*c["fase_pausa"]
    if inicio:
        m.z = replace(m.z, aumento=0., carga=0.)
    return medir_meseta(fuente, m.z)


def opciones(fuente, caso):
    if caso["modo"] != "F7":
        return [dict(tecla=j+1, nombre=nombre, orden="op.probar."+str(j), valor=None)
                for j,nombre in enumerate(fuente.opciones)]
    return [dict(tecla=j+1, nombre=op["texto"], orden=op["comando"],
                 valor=instante_meseta(fuente,j)["medicion"])
            for j,op in enumerate(caso["controles"])]


def pregunta(fuente, numero):
    id_ = fuente.id(numero)
    caso = fuente.casos[numero-1]
    gas = caso["modo"] == "F7"
    entrada = (instante_meseta(fuente, caso["caso"], True) if gas else
               medir_red(fuente, caso, caso["inicial"], False))
    visible = None
    if gas:
        inicio = entrada["salidas"]
        pico = instante_meseta(fuente, caso["caso"])["salidas"]["PIP"]
        visible = dict(antes=inicio, nuevo_pico=pico, reservadas=["Pplateau","PIP_menos_Pplateau"])
    return dict(id=id_, numero=numero, modo=caso["modo"], indice_local=caso["caso"],
                tarjeta_local=caso["caso"]+1, nombre_f4=fuente.nombres[numero],
                abrir=f"bypass practica {numero}", titulo=caso["titulo"], accion=caso["accion"],
                pregunta=caso["pregunta"] if gas else "¿Qué pasa con "+caso["variable"]+"?",
                unidad="cmH2O" if gas else caso["unidad"], referencia=entrada["medicion"],
                rotulo_inicial=entrada["texto"], pista=caso["pista"] if gas else None,
                datos_visibles=visible, opciones=opciones(fuente, caso))


def trayecto(flechas, origen, destino):
    """Conserva solo las aristas de algún camino entre las dos puntas."""
    previos = {destino}
    siguientes = {origen}
    while True:
        antes = (len(previos), len(siguientes))
        for f in flechas:
            if f["de"] in siguientes:
                siguientes.add(f["a"])
            if f["a"] in previos:
                previos.add(f["de"])
        if antes == (len(previos),len(siguientes)):
            break
    return [f for f in flechas if f["de"] in siguientes and f["a"] in previos]


def camino_visual(fuente, caso, sin_registro):
    redes = fuente.doc["conexiones"]["puntero"]["redes"]
    indice, red = next((k, q) for k,q in enumerate(redes) if
                       q["modo"] == caso["modo"] and q["falta_registro"] == sin_registro)
    a = fuente.celdas[caso["celda"]]["id"]
    b = fuente.celdas[caso["desenlace"]]["id"]
    flechas = red["flechas"]
    directo, inverso = trayecto(flechas, a, b), trayecto(flechas, b, a)
    exigir(not (directo and inverso), "El grafo visual tiene un ciclo")
    return dict(tipologia="mapa_de_cifras", origen=a, desenlace=b,
                sentido="origen_a_resultado" if directo else "resultado_a_origen" if inverso else "sin_camino",
                aristas=directo or inverso, fuente=f"{MAESTRO}#/conexiones/puntero/redes/{indice}")


def dependencia_fisica(fuente, caso):
    """Separar los bloques del cálculo de la ruta dibujada evita invertir la sonda."""
    if caso["modo"] == "F7":
        bloques = fuente.doc["abdomen"]["calculo"]["bloques"]
        aristas = [dict(de=de, a=b["id"]) for b in bloques for de in b["depende"]]
        ruta = trayecto(aristas, "mando", "presiones")
        # El selector registro/ensayo toma solo el ensayo. La fase del cursor no alimenta la meseta.
        ruta = [f for f in ruta if f["de"] != "registro" and f["a"] != "registro"]
        exigir(ruta, "Falta la rama de cálculo de presiones")
        return dict(entrada="mezcla", salida="Pplateau", aristas=ruta,
                    fuente=MAESTRO+"#/abdomen/calculo/bloques")
    rama = "calculo_f6" if caso["modo"] == "F6" else "calculo"
    bloques = fuente.doc[rama]["bloques"]
    aristas = [dict(de=de, a=z["id"], bloque=b["id"]) for b in bloques for de in b["lee"] for z in b["produce"]
               if not (b["id"] == "resumen" and z["id"].startswith("media_") and
                       de != z["id"].replace("media_", "q_"))]
    camino = trayecto(aristas, caso["cambio"], caso["clave"])
    if caso["pierde"]:
        exigir(not camino, "Una pérdida de señal no puede cambiar el caudal")
    else:
        exigir(camino, "El mando no llega a la magnitud preguntada")
    return dict(entrada=caso["cambio"], salida=caso["clave"], aristas=camino,
                fuente=f"{MAESTRO}#/{rama}/bloques")


def foco(fuente, id_celda):
    if id_celda is None:
        return None
    celda = fuente.celdas[id_celda]
    return dict(indice=id_celda, id=celda["id"], plano=celda["foco"], nombre=celda["etiqueta"])


def cambio(fuente, caso):
    if caso["modo"] == "F7":
        return dict(id="mezcla", significado="Reparto del incremento de pico", unidad="1",
                    origen="hipotesis", reproduccion="op.gas.aire" if caso["caso"] == 0 else "op.gas.carga",
                    disponible_en_practica=False)
    if caso["pierde"]:
        return dict(id="registro", significado="Disponibilidad de la sonda", unidad="estado",
                    origen="observacion", reproduccion="op.red.senal", disponible_en_practica=False)
    rama = "calculo_f6" if caso["modo"] == "F6" else "calculo"
    entrada = next(x for x in fuente.doc[rama]["entradas"] if x["id"] == caso["cambio"])
    return dict(id=entrada["id"], significado=entrada["magnitud"], unidad=entrada["unidad"],
                origen="mando", reproduccion=entrada["comando"], disponible_en_practica=False)


def ficha(fuente, numero):
    caso = fuente.casos[numero-1]
    gas = caso["modo"] == "F7"
    cara = pregunta(fuente, numero)
    control = cambio(fuente, caso)
    if gas:
        inicial = instante_meseta(fuente, caso["caso"], True)
        final = instante_meseta(fuente, caso["caso"])
        umbral = fuente.clock["umbral_meseta_cmH2O"]
        seleccion = int(final["medicion"] > inicial["medicion"] + umbral)
        exigir(math.isclose(cara["opciones"][seleccion]["valor"], final["medicion"], abs_tol=1.e-9),
               "La opción de meseta no reproduce la hipótesis")
        visual = dict(inicio=None, fin=None,
                      lectura="Se comparan el pico y la meseta en la curva de presión. El mapa de quince celdas pertenece a F5 y F6.")
        criterio = "La opción de aumento corresponde a una meseta mayor que la referencia más el umbral del visor."
        referencia = g.abdomen.DATOS+f"#/ejemplo_idealizado/extremos_simulados/{caso['caso']}"
        limite = caso["limite"]+" No se extrapola a la PaCO₂ ni a personas concretas."
        respaldo = [GAS+"#MesetaEnPantalla", PRESION+"#Hipotesis", referencia,
                    MAESTRO+"#/abdomen/calculo"]
    else:
        inicial = medir_red(fuente, caso, caso["inicial"], False)
        final = medir_red(fuente, caso, caso["final"], caso["pierde"])
        seleccion = direccion(inicial["medicion"], final["medicion"], caso["decimales"])
        texto = ("La flecha del caudal a la sonda desaparece cuando se interrumpe el registro."
                 if caso["pierde"] else
                 "La sonda y el gasto son salidas diferentes. El mando de resistencia actúa sobre el ciclo común."
                 if caso["celda"] == 11 else
                 "Los enlaces se leen en el sentido de las flechas, incluidos los secundarios al destacar una ruta.")
        visual = dict(inicio=camino_visual(fuente,caso,False), fin=camino_visual(fuente,caso,caso["pierde"]),
                      lectura=texto)
        criterio = "Comparar los dos valores escalados al número de decimales del panel y redondeados al entero más próximo, con los empates alejados de cero."
        limite = LIMITES[caso["caso"]]
        respaldo = [PRED+"#Experimento", PRED+"#Datos::Direccion", TARJETAS+"#Casos",
                    CIFRAS+"#Mapa", BASE+"#Resolver"]
        if caso["modo"] == "F6":
            respaldo.append(CALCULO+"#Resolver")
    opcion = cara["opciones"][seleccion]
    respuesta = dict(criterio=criterio, tecla=opcion["tecla"], indice=seleccion, orden=opcion["orden"],
                     sentido=opcion["nombre"], decimales=1 if gas else caso["decimales"],
                     diferencia=final["medicion"]-inicial["medicion"],
                     motivo=caso["motivo"], limite=limite)
    foco_inicial = None if gas else foco(fuente,caso["celda"])
    foco_final = None if gas else foco(fuente,caso["desenlace"])
    return dict(**cara, control=control, antes=inicial, despues=final, respuesta=respuesta,
                vista=dict(origen=foco_inicial, efecto=foco_final, corte_inicial=numero == 4,
                           plano_inicial=3 if gas else foco_inicial["plano"]),
                grafo=visual, calculo=dependencia_fisica(fuente,caso),
                reinicio="meseta" if gas else "red", fuentes=respaldo)


def resolver(fuente, numero, tecla):
    f = ficha(fuente, numero)
    exigir(type(tecla) is int and 1 <= tecla <= len(f["opciones"]), "Respuesta fuera de las opciones admitidas")
    return dict(id=f["id"], numero=numero, eleccion=f["opciones"][tecla-1],
                coincide=tecla == f["respuesta"]["tecla"], respuesta=f["respuesta"],
                antes=f["antes"]["medicion"], despues=f["despues"]["medicion"], unidad=f["unidad"],
                indicadores=f["despues"]["indicadores"], fuentes=f["fuentes"])
