"""F8 de Anatomy Astra. Preguntas, resultados, controles y relaciones con las guías."""
from __future__ import annotations

import argparse
import json
import math
import sys
from pathlib import Path

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
from respaldo_f8 import (AQUI, ACCIONES, ENLACE, GAS, PRED, PRESION, TARJETAS, Fuente,
                         exigir, fuentes, g, relacion, signos_de_prueba)
from estado_f8 import ficha, pregunta, resolver
from sesion_f8 import BLOQUEADOS_RED, ensayo

VERSION = "1.0.0"
ARCHIVO = AQUI / "predicciones.json"
ESQUEMA = AQUI / "predicciones.schema.json"


def serializar(objeto):
    return json.dumps(g.modelo.redondear(objeto), ensure_ascii=False, indent=2, allow_nan=False)+"\n"


def listado(f):
    return [dict(id=f.id(i), numero=i, nombre=f.nombres[i], modo=caso["modo"],
                 abrir=f"bypass practica {i}")
            for i, caso in enumerate(f.casos, 1)]


def reinicios(f):
    t = f.clock
    return dict(
        red=dict(
            acceso="F8 en la exploración libre de F5 o F6. No entra durante un retorno ni con las notas abiertas.",
            abrir="op.experimento", numero_inicial=1,
            estados=["pregunta","avance","medido","retorno"],
            respuesta="Teclas 1, 2 y 3 para baja, se mantiene o sube. Solo se acepta la primera elección en pregunta.",
            regla="Empieza en los mandos propios de la tarjeta. La elección guarda el reloj, las posiciones de los trazadores y la señal en ese instante. La respuesta no cambia el resultado.",
            avance_s=t["avance_s"], umbral_desconexion=t["desconexion_u"],
            interpolacion="El mando cambia con peso u² × (3 − 2u). Las salidas se calculan de nuevo. El tiempo de la animación carece de significado clínico.",
            repetir="op.red.volver", duracion_vuelta_s=t["regreso_red_s"],
            vuelta="R durante el cambio o al terminar recupera los mandos de inicio, la fase y la señal al elegir. Al terminar la vuelta se borra la elección y vuelve la pregunta. R antes de elegir no inicia un cambio.",
            camara="Rebobinar no fuerza el plano de partida. Solo se fija la cifra de origen si coincide con el plano que está a la vista.",
            pausa="op.red.pausa", notas="op.red.info", foco="op.probar.foco", efecto="op.probar.efecto",
            recorrido=["op.probar.anterior","op.probar.siguiente"],
            cambio_de_tarjeta="Se recorren las siete tarjetas en círculo. Cambiar de tarjeta restablece sus mandos y deja intacta la copia anterior al ejercicio.",
            bloqueados=[*BLOQUEADOS_RED,"op.var.*"],
            al_salir="Se recuperan el modo previo, sus mandos, la comparación, la otra memoria, la señal, los tiempos, los trazadores, el corte, la cifra y la cámara. F7 restaura primero el ensayo y luego visita abdomen.",
            fuentes=[PRED+"#Laboratorio", TARJETAS+"#ConfigurarPrediccion", TARJETAS+"#MandarPrediccion",
                     TARJETAS+"#AnimarPrediccion", TARJETAS+"#SalirPrediccion", ENLACE+"#AvanzarRed"]),
        meseta=dict(
            acceso="F8 en la guía o la exploración de F7, con el cuadro de fuentes cerrado.",
            abrir="op.meseta", numero_inicial=8, estados=["pregunta","medido","retorno","referencia"],
            respuesta="Teclas 1 y 2 para la meseta inicial o la meseta aumentada. La pausa se revela con el mismo reloj en ambas hipótesis.",
            regla="Se usa la hipótesis del caso con el aumento completo. Antes de contestar se ocultan su meseta y su separación bajo flujo.",
            periodo_visual_s=t["respiracion_s"], fase_revelada=t["fase_pausa"],
            pausa_en_s=t["respiracion_s"]*t["fase_pausa"], umbral_cmH2O=t["umbral_meseta_cmH2O"],
            repetir="op.meseta.repetir", rebobinar="op.red.volver", duracion_vuelta_s=t["regreso_meseta_s"],
            vuelta="R borra la respuesta y lleva la carga y el aumento a cero. Queda en pausa la referencia simulada. Repetir hipótesis recupera el aumento completo con el reloj en cero y una pregunta sin responder. R desde la referencia también permite repetir.",
            pausa="op.red.pausa", notas="op.gas.fuentes",
            recorrido=["op.meseta.otra","op.red.anterior","op.red.siguiente"],
            cambio_de_tarjeta="Alterna entre las dos hipótesis y limpia la elección sin pasar a las siete tarjetas de circulación.",
            al_salir="F8 o Esc recupera la guía o la exploración de F7 y su cámara. Si la voz estaba en marcha en la guía, continúa. La visita al laboratorio anterior sigue guardada.",
            fuentes=[GAS+"#PreguntarEnAbdomen", GAS+"#MesetaEnPantalla", PRESION+"#Mesa", PRESION+"#Hipotesis"]),
        comun=dict(salir=["op.volver","op.red.cerrar","atras"],
                   inicio="op.inicio",
                   observacion="El cuadro de fuentes congela el ensayo. Al volver se cierra primero el cuadro. Inicio abandona el ejercicio.",
                   teclas="F8 o Esc para salir del ejercicio, R para rebobinar, Espacio para pausar y Re Pág o Av Pág para cambiar de tarjeta.",
                   origen=ACCIONES+"#Tecla"))


def accesos():
    return dict(comando="bypass practica N", numeros=[1,2,3,4,5,6,7,8,9],
                aviso="La práctica tiene su propia referencia. El enlace del resultado no copia el estado del relato.",
                red="Si hace falta se abre el laboratorio desde lectura. Una práctica activa conserva la referencia libre previa al primer caso.",
                meseta="Al entrar directamente fuera del laboratorio se inicia la guía de abdomen en la frase de apoyo. Desde Conexiones se visita F7. En una sesión de F7 se aprovecha la visita abierta.",
                frases_abdomen=[dict(numero=8, indice=17), dict(numero=9, indice=20)],
                fuentes=[ACCIONES+"#Abrir", TARJETAS+"#AbrirPractica"])


def magnitudes(f):
    """Un mismo identificador puede ser entrada en F5 y salida en F6."""
    nombres = {
        "g_local": "Conductancia relativa del tramo", "gp_efectiva": "Conductancia relativa del puente",
        "po": "Presión de origen del puente", "pi": "Índice de pulsatilidad",
        "diastolica": "Fracción diastólica del volumen anterógrado", "retrogrado": "Fracción retrógrada",
        "error_balance": "Residuo de la suma regional", "cao2": "Contenido arterial de oxígeno",
        "fe": "Fracción de eyección", "vtd": "Volumen telediastólico", "vts": "Volumen telesistólico",
        "flujo_pulmonar": "Flujo medio pulmonar", "deriva": "Deriva máxima del modelo",
        "cierre": "Diferencia al cerrar el ciclo", "rvp": "Resistencia vascular pulmonar",
    }
    nombres.update({c["id"]:c["etiqueta"] for c in f.celdas})
    filas = {}
    for modo, rama in (("F5","calculo"),("F6","calculo_f6")):
        q = f.doc[rama]
        for i, k in enumerate(q["entradas"]):
            filas.setdefault(k["id"], dict(id=k["id"], nombre=k["magnitud"], unidad=k["unidad"],
                                            roles=[]))["roles"].append(
                dict(modo=modo, uso="mando", orden=k["comando"], fuente=f"contrato/pasos.json#/{rama}/entradas/{i}"))
        for i, bloque in enumerate(q["bloques"]):
            for k in bloque["produce"]:
                if k["id"] in nombres:
                    filas.setdefault(k["id"], dict(id=k["id"], nombre=nombres[k["id"]], unidad=k["unidad"],
                                                    roles=[]))["roles"].append(
                        dict(modo=modo, uso="salida", orden=None, fuente=f"contrato/pasos.json#/{rama}/bloques/{i}"))
    fijo = next(k for k in f.doc["calculo"]["constantes"] if k["id"] == "rvp")
    filas["rvp"]["roles"].append(dict(modo="F5", uso="constante", orden=None, fuente=fijo["fuente"]))
    for k in f.doc["abdomen"]["tabla"]["variables"]:
        if k["id"] == "PaCO2":
            continue
        filas[k["id"]] = dict(id=k["id"], nombre=k["etiqueta"], unidad=k["unidad"],
                              roles=[dict(modo="F7", uso="salida", orden=None, fuente=PRESION+"#Hipotesis")])
    for k, nombre in (("mezcla","Fracción del cambio atribuida a la meseta"),
                      ("aumento","Fracción del incremento máximo del pico")):
        filas[k] = dict(id=k, nombre=nombre, unidad="1",
                        roles=[dict(modo="F7", uso="parametro", orden=None, fuente=PRESION+"#Mesa")])
    return list(filas.values())


def documento(f):
    doc = {"$schema": "./predicciones.schema.json", "version": VERSION, "atajo": "F8",
           "finalidad": "Predecir y comprobar cambios en modelos educativos. No se evalúan pacientes ni se indican tratamientos.",
           "lectura": "El número global empieza en 1. Los índices de celda, caso local y frase empiezan en 0. La tecla de respuesta empieza en 1.",
           "accesos": accesos(), "relaciones_f4": f.rutas, "reinicio": reinicios(f), "magnitudes": magnitudes(f),
           "practicas": [ficha(f, i) for i in range(1, len(f.casos)+1)], "fuentes": fuentes()}
    return g.modelo.redondear(doc)


def verificar(doc, f):
    g.validar_forma(doc, g.leer(ESQUEMA))
    vistos = set()
    for i, registro in enumerate(doc["practicas"], 1):
        exigir(i == registro["numero"] and registro["id"] == f.id(i), "Orden o identificador incorrectos")
        exigir(registro["id"] not in vistos, "Identificador duplicado")
        vistos.add(registro["id"])
        esperado = g.modelo.redondear(ficha(f, i))
        exigir(registro == esperado, "La práctica no reproduce el motor en " + str(i))
        a = registro["antes"]["medicion"]
        b = registro["despues"]["medicion"]
        exigir(math.isclose(b-a, registro["respuesta"]["diferencia"], rel_tol=0., abs_tol=2.e-9),
               "La diferencia no está expresada en la unidad del resultado")
    exigir(doc["relaciones_f4"] == f.rutas and doc["reinicio"] == reinicios(f) and
           doc["accesos"] == accesos() and doc["fuentes"] == fuentes() and
           doc["magnitudes"] == magnitudes(f), "Las referencias han cambiado")
    claves = {k["id"] for k in doc["magnitudes"]}
    for caso in doc["practicas"]:
        for bloque in ("mandos","salidas"):
            exigir(set(caso["antes"][bloque]) <= claves, "Falta una unidad de " + bloque)
    signos = signos_de_prueba()
    if signos is not None:
        exigir(signos == [x["respuesta"]["indice"] for x in doc["practicas"] if x["modo"] != "F7"],
               "Los signos calculados no concuerdan con el ensayo C++ independiente")
    return signos is not None


def exportar(verifica):
    f = Fuente()
    doc = documento(f)
    contrastado = verificar(doc, f)
    datos = serializar(doc)
    if verifica:
        exigir(ARCHIVO.read_text("utf8") == datos, "La edición ya no coincide con las fuentes")
    else:
        exigir(not ARCHIVO.is_symlink(), "No se escribirá sobre un enlace")
        ARCHIVO.write_text(datos, encoding="utf8", newline="\n")
    r = f.rutas
    frases = sum(x["hasta"]-x["desde"]+1 for x in r["intervalos"])
    print(f"F8 · {len(doc['practicas'])} prácticas · {frases} frases y {len(r['etapas'])} etapas con acceso relacionado.")
    print("Los siete signos coinciden con los previstos en la fuente C++ de circuito." if contrastado else
          "El archivo C++ opcional de circuito no se encuentra en esta distribución.")


def consulta(args):
    f = Fuente()
    if args.resultado is not None:
        return relacion(f.rutas, args.resultado, args.frase, args.fila)
    if args.pregunta is not None:
        return pregunta(f, f.numero(args.pregunta))
    if args.docente is not None:
        n = f.numero(args.docente)
        registro = ficha(f, n)
        ids = set(registro["antes"]["mandos"]) | set(registro["antes"]["salidas"])
        return dict(practica=registro, reinicio=reinicios(f)[registro["reinicio"]],
                    magnitudes=[k for k in magnitudes(f) if k["id"] in ids],
                    relaciones_f4=[z for z in f.rutas["etapas"]+f.rutas["intervalos"] if z["practica"]==n])
    if args.responder is not None:
        clave, opcion = args.responder
        return resolver(f, f.numero(clave), int(opcion))
    if args.simular is not None:
        return ensayo(f, f.numero(args.simular), args.serie or [])
    return listado(f)


def main():
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")
    parser = argparse.ArgumentParser(description=__doc__)
    grupo = parser.add_mutually_exclusive_group()
    grupo.add_argument("--generar", action="store_true", help="Recrear solo predicciones.json")
    grupo.add_argument("--comprobar", action="store_true", help="Verificar el archivo en memoria")
    grupo.add_argument("--listar", action="store_true", help="Mostrar entradas sin soluciones")
    grupo.add_argument("--pregunta", metavar="N", help="Ver la pregunta sin su solución")
    grupo.add_argument("--docente", metavar="N", help="Ver el caso, las cuentas, la solución y sus límites")
    grupo.add_argument("--responder", nargs=2, metavar=("N","TECLA"), help="Comprobar una respuesta")
    grupo.add_argument("--simular", metavar="N", help="Reproducir una secuencia de acciones")
    grupo.add_argument("--resultado", metavar="COMANDO", help="Resolver la relación de un resultado existente de F4")
    parser.add_argument("--frase", type=int, help="Índice de frase desde cero en la guía de un resultado")
    parser.add_argument("--fila", type=int, help="Posición del resultado en F4 desde cero")
    parser.add_argument("--tecla", action="append", dest="serie", type=lambda x: ("tecla",int(x)),
                        help="Número de la respuesta en el teclado")
    parser.add_argument("--accion", action="append", dest="serie", type=lambda x: ("accion",x),
                        help="Identificador de acción del visor")
    parser.add_argument("--avanzar", action="append", dest="serie", type=lambda x: ("avanzar",float(x)),
                        help="Segundos de animación desde la acción anterior")
    args = parser.parse_args()
    try:
        exigir(args.resultado is not None or args.frase is None and args.fila is None,
               "--frase y --fila requieren --resultado")
        exigir(args.simular is not None or not args.serie, "La secuencia necesita --simular")
        if args.generar or args.comprobar:
            exportar(args.comprobar)
        else:
            print(serializar(consulta(args)), end="")
    except (ValueError, KeyError, AssertionError, IndexError, OSError, TypeError) as ex:
        parser.exit(1, f"Consulta no verificada. {ex}\n")


if __name__ == "__main__":
    main()
