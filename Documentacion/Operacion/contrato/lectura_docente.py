"""Lectura al señalar una de las quince celdas de F5 o F6.

Las aristas proceden de AstraRelacionesRed y describen el resaltado del visor.
La expresión de cada lectura se respalda en AstraExplicarCifra y en el cálculo
del laboratorio. Nada de lo que se muestra se devuelve al circuito.
"""
from __future__ import annotations

import re

MAPA = "motor/AstraRelacionesRed.h"
FICHA = "motor/AstraExplicarCifra.inl"
ENLACE = "motor/AstraOperacionEnlace.cpp"
ENTRADAS = (MAPA, FICHA)
MODOS = ("F5", "F6")
# La cifra y la cuenta de apoyo pueden leer variables distintas.
CUENTAS = {
    "origen": ("pam delta", "po", "mmHg", "Limitar la suma de pam y delta al intervalo del modelo."),
    "conductancia": ("radio_rel", "g_local", "%", "100 × radio_rel⁴ para el tramo local."),
    "renal": ("pam pvc", "gradiente", "mmHg", "pam − pvc"),
    "gasto": ("vs fc", "gc", "L/min", "vs × fc ÷ 1000"),
    "pulmon_F5": ("pai gc rvp", "papm", "mmHg", "pai + gc × rvp"),
    "pulmon_F6": ("papm pai flujo_pulmonar", "rvp", "mmHg·min/L", "(papm − pai) ÷ flujo_pulmonar"),
    "suma": ("media_nativa media_puente", "media_region", "mL/min", "media_nativa + media_puente"),
    "sensor": ("media_puente", "lectura_sensor", "mL/min", "Media de la rama del injerto."),
    "sin_senal": ("", "lectura_sensor", "mL/min", "Lectura desconocida."),
    "aporte": ("gc cao2", "do2", "mL O₂/min", "gc × 10 × cao2"),
}
CLAVES = ("origen", "conductancia", "renal", "gasto", "pulmon", "suma", "suma", "renal",
          "gasto", "pulmon", "suma", "sensor", "renal", "aporte", "pulmon")
PROCEDENCIA = ("mando", "geometria", "mando", "mando", "mando", "circuito", "circuito",
               "operandos", "calculo", "resistencia_fija", "circuito", "sensor", "calculo",
               "calculo", "calculo")
UNIDADES = {
    "pam": "mmHg", "pvc": "mmHg", "pai": "mmHg", "delta": "mmHg", "papm": "mmHg",
    "gradiente": "mmHg", "radio_rel": "1", "vs": "mL", "fc": "latidos/min", "gc": "L/min",
    "media_nativa": "mL/min", "media_puente": "mL/min", "media_region": "mL/min",
    "flujo_pulmonar": "L/min", "rvp": "mmHg·min/L", "cao2": "mL O₂/dL", "do2": "mL O₂/min",
}


def exigir(ok, mensaje):
    if not ok:
        raise ValueError("Lectura en vivo. " + mensaje)


def separar(campos):
    """Divide los cuatro argumentos de Texto, respetando literales y llamadas a Num."""
    partes, inicio, profundidad, cadena = [], 0, 0, False
    for n, c in enumerate(campos):
        if c == '"' and campos[n-1] != '\\':
            cadena = not cadena
        if cadena:
            continue
        if c == '(':
            profundidad += 1
        if c == ')':
            profundidad -= 1
        if c == ',' and profundidad == 0:
            partes.append(campos[inicio:n].strip())
            inicio = n+1
    partes.append(campos[inicio:].strip())
    exigir(len(partes) == 4 and not cadena and not profundidad, "Cambió el formato de las fichas")
    return partes


def literal(campo, acoplar, falta):
    partes = re.findall(r'TEXT\("([^"]*)"\)', campo)
    if "+origen" in campo:
        exigir(len(partes) == 1, "Cambió el título de procedencia")
        return partes[0] + ("Resultado del ciclo" if acoplar else "Entrada del modelo")
    if "falta?" in campo or "u.Acoplar?" in campo:
        condicion = falta if "falta?" in campo else acoplar
        exigir(len(partes) in (2, 3), "Revisar una condición de la ficha")
        prefijo = partes[0] if len(partes) == 3 else ""
        return prefijo + partes[-2 if condicion else -1]
    exigir(len(partes) == 1, "Cambió un literal del panel")
    return partes[0]


def lectura(i, campos, modo, falta):
    vinculado = modo == "F6"
    cuenta = CLAVES[i]
    if cuenta == "pulmon":
        cuenta += "_"+modo
    if falta and i == 11:
        cuenta = "sin_senal"
    fuente = PROCEDENCIA[i]
    if vinculado and i in (0, 2, 3, 4, 14):
        fuente = "ciclo"
    if vinculado and i == 9:
        fuente = "resistencia_efectiva"
    if falta and i == 11:
        fuente = "desconocido"
    return dict(modo=modo, falta_registro=falta, procedencia=fuente, cuenta=cuenta,
                variable=literal(campos[0], vinculado, falta),
                significado=literal(campos[1], vinculado, falta),
                alcance=literal(campos[3], vinculado, falta))


def aristas(texto, modo, falta, ids):
    """Selecciona las variantes declaradas en la cabecera y comprueba su cierre transitivo."""
    cuerpo = texto.split("explicit Mapa(", 1)[1].split("for(int k=", 1)[0]
    cuerpo = re.sub(r"//[^\n]*", "", cuerpo)
    cuerpo = re.sub(r"\s+", "", cuerpo)
    variante = re.search(r"if\(latido\)(Poner\([^;]+;)\s*else\{([^}]+)\}", cuerpo)
    exigir(variante, "No se reconoce la selección de la fila pulmonar")
    cuerpo = cuerpo[:variante.start()] + variante[1 if modo == "F6" else 2] + cuerpo[variante.end():]
    rama = "if(!perdida)Poner(6,11,C);"
    exigir(rama in cuerpo, "Revisar el vínculo de la sonda")
    cuerpo = cuerpo.replace(rama, "" if falta else "Poner(6,11,C);")
    lista = []
    despues = {k: set() for k in ids}
    for de, a, tono, auxiliar in re.findall(
            r"Poner\((\d+),(\d+),([ABC])(?:,[0-9.]+)?(,true)?\);", cuerpo):
        origen, destino = ids[int(de)], ids[int(a)]
        despues[origen].add(destino)
        lista.append(dict(de=origen, a=destino, auxiliar=bool(auxiliar),
                          grupo={"A": "arterial", "B": "injerto", "C": "sensor"}[tono]))
    exigir(len(lista) == cuerpo.count("Poner(") == 17-int(modo == "F6")-int(falta),
           "Cambió el número de enlaces de la red")
    for k in ids:
        for i in ids:
            if k in despues[i]:
                despues[i].update(despues[k])
    exigir(all(i not in despues[i] for i in ids), "La red de resaltado tiene un ciclo")
    return dict(modo=modo, falta_registro=falta, flechas=lista)


def desplazar(indice, dc, df):
    if indice < 0 or indice >= 15:
        return 0
    columna, fila = divmod(indice, 5)
    columna, fila = columna+dc, fila+df
    return columna*5 + fila if 0 <= columna < 3 and 0 <= fila < 5 else indice


def contrato(archivo, celdas):
    mapa, texto, enlace = [archivo(nombre).read_text("utf-8-sig") for nombre in (MAPA, FICHA, ENLACE)]
    exigir("int N=15" in mapa and "return 5*i+j" in mapa, "Cambió la numeración del puntero")
    planos = re.search(r"constexpr int ruta\[\]\s*=\s*\{([^}]+)\}", mapa)
    exigir(planos and [int(k) for k in planos[1].split(",")] == [z["foco"] for z in celdas],
           "El plano de una cifra es distinto al de la celda")
    for termino in ("if(cifra<0||cifra>=N)return 0;", "(c<0||c>2||f<0||f>4)?cifra:(5*c+f)"):
        exigir(termino in mapa, "Revisar la navegación con flechas")
    for termino in ("if(Enlace!=destino)Seleccionar(a,destino)", "CifraFija=id",
                    'TEXT("op.red.cifra.")', 'TEXT("op.red.soltar")',
                    'if(elegido==o.CifraFija)o.CifraFija=-1', "AstraRelacionesRed::Desplazar(actual,dx,dy)",
                    "CifraFija>=0&&tecla==EKeys::Escape", "CifraBajoCursor>=0?CifraBajoCursor:0",
                    "if(AstraRelacionesRed::Plano(o.CifraFija)!=2)o.CifraFija=-1",
                    "fijada>=0?fijada:CifraBajoCursor"):
        exigir(termino in enlace, "Revisar la fijación de cifras y las teclas")
    exigir("AR::Ver(v.Acoplar,FaltaRegistro)" in enlace and "LecturaDeCifra::Explicar(" in enlace
           and "cine||NotasRed||VueltaRed>=0.?-1:" in enlace
           and "arista.Auxiliar&&!papelRuta" in enlace, "Revisar las condiciones del puntero")
    for termino in ("u.Acoplar?r.FlujoPulmonar:r.Gasto", "u.Acoplar?resistencia:presion",
                    "Resultado del ciclo", "Entrada del modelo", "Num(r.ResistenciaPulmonar,2)",
                    "Num(r.Pulmonar,2)", "Num(u.Auricula,2)", "Num(c.MediaLecho,2)",
                    "Num(100.*r.ConductanciaLocal,2)", "Num(r.Gradiente,2)", "Num(r.Gasto,2)",
                    "Num(r.Aporte,0)", "Num(r.Rama.Presion,2)", 'TEXT(") ÷ ")'):
        exigir(termino in texto, "Cambió la cuenta de " + termino)
    exigir("v.Acoplar?Vivo.FlujoPulmonar:Vivo.Gasto" in enlace and
           'cuenta=v.Acoplar?TEXT("(")+Num(Vivo.Pulmonar,2)' in enlace,
           "Revisar el pie de la circulación pulmonar en F6")
    secciones = re.findall(r"case\s+(\d+):\s*return\s*\{(.*?)\};", texto, re.S)
    exigir([int(k) for k, _ in secciones] == list(range(15)) and len(celdas) == 15,
           "Las 15 explicaciones deben coincidir con el panel")
    ids = [x["id"] for x in celdas]
    cifras = []
    for indice, texto_cifra in secciones:
        i = int(indice)
        exigir(5*celdas[i]["columna"] + celdas[i]["fila"] == i, "Revisar fila y columna de " + ids[i])
        campos = separar(texto_cifra)
        opciones = [lectura(i, campos, modo, falta) for modo in MODOS
                    for falta in ((False, True) if i in (6, 11) else (False,))]
        limites = dict(izquierda=desplazar(i, -1, 0), derecha=desplazar(i, 1, 0),
                       arriba=desplazar(i, 0, -1), abajo=desplazar(i, 0, 1))
        cifras.append(dict(indice=i, id=ids[i], fijar="op.red.cifra."+indice, plano=celdas[i]["foco"],
                           mover=limites, opciones=opciones, respaldo=FICHA+"#case"+indice))
    cuentas = [dict(id=k, opera=variables.split(), resultado=salida, unidad=unidad, expresion=expresion)
               for k, (variables, salida, unidad, expresion) in CUENTAS.items()]
    return dict(fuentes=[MAPA, FICHA, ENLACE+"#EsquemaRed", ENLACE+"#Red",
                         "motor/AstraEnlaceFisiologico.h", "motor/AstraOrganosEnRed.h"],
                uso="En exploración libre se señala una celda para leerla. En cine, en la guía, con notas o durante el retorno no se activa.",
                alcance="Las flechas explican dependencias entre celdas visibles. La cuenta puede requerir cifras adicionales. Señalar no cambia el cálculo ni la cámara.",
                pulmon="En F5 la resistencia es fija. En F6 la resistencia efectiva sale de dos presiones y del flujo pulmonar del ciclo. Este flujo carece de celda propia.",
                sensor="Al perder el registro desaparece solo la flecha de la sonda. El flujo calculado permanece y el dato observado es desconocido.",
                colores=dict(cifra="ámbar", antecedentes="azul", consecuencias="agua"),
                seleccion=dict(soltar="op.red.soltar", primera=0,
                               raton="Un clic fija la cifra y un segundo clic sobre ella la libera. Al fijarla prevalece sobre el puntero.",
                               teclado="Enter fija la cifra señalada o la primera si no hay ninguna. Enter o Esc liberan la selección fija.",
                               flechas="Las flechas parten de la cifra fija o de la señalada. Sin selección se elige la primera. El borde conserva la celda.",
                               camara="Se cambia de plano solo al elegir otro foco. En el mismo se conserva el acercamiento o corte actual.",
                               vistas="Elegir una pestaña con op.red.ver.N libera la cifra. El corte en F6 conserva solo las que llevan al plano 2.",
                               modos="Se conserva la cifra al alternar F5 y F6. Una visita a F7 la guarda y la restaura al regresar."),
                redes=[aristas(mapa, modo, falta, ids) for modo in MODOS for falta in (False, True)],
                cuentas=cuentas, cifras=cifras)


def consultar(puntero, celdas, manual, constantes, id_cifra, falta=False):
    """Consulta el estado ya resuelto. Nunca introduce el valor redondeado en una fórmula."""
    modo = manual["modo"]
    ids = [c["id"] for c in celdas]
    if isinstance(id_cifra, str) and id_cifra in map(str, range(len(ids))):
        id_cifra = ids[int(id_cifra)]
    exigir(id_cifra in ids, "Identificador desconocido " + id_cifra)
    i = ids.index(id_cifra)
    objetivo = puntero["cifras"][i]
    detalle = next(x for x in objetivo["opciones"] if x["modo"] == modo and
                   x["falta_registro"] == (falta and i in (6, 11)))
    cuenta = next(x for x in puntero["cuentas"] if x["id"] == detalle["cuenta"])
    flechas = next(x["flechas"] for x in puntero["redes"] if x["modo"] == modo and x["falta_registro"] == falta)
    antes, despues = {id_cifra}, {id_cifra}
    for _ in range(len(ids)):
        for f in flechas:
            if f["de"] in despues:
                despues.add(f["a"])
            if f["a"] in antes:
                antes.add(f["de"])
    camino = [f for f in flechas if f["de"] in despues or f["a"] in antes]
    valores = {e["id"]: e["valor"] for e in constantes if e["id"] in ("fc", "rvp")}
    valores.update(manual["mandos"])
    valores.update(manual["salidas"])
    valores["lectura_sensor"] = None if falta else valores["media_puente"]

    def variable(k):
        if k == "lectura_sensor":
            return dict(id=k, valor=valores[k], unidad="mL/min")
        return dict(id=k, valor=valores[k], unidad=UNIDADES[k])

    medida = valores[cuenta["resultado"]]
    if cuenta["id"] == "conductancia":
        medida = round(100.*medida, 7)
    leidos = ["lectura_sensor"] if i == 11 else celdas[i]["lee"]
    return dict(modo=modo, falta_registro=falta, id=id_cifra, indice=i,
                origen=detalle["procedencia"], titulo=detalle["variable"], significado=detalle["significado"],
                celda=[variable(k) for k in leidos], cuenta=cuenta["expresion"],
                operandos=[variable(k) for k in cuenta["opera"]], resultado=cuenta["resultado"],
                valor=medida, unidad=cuenta["unidad"], limite=detalle["alcance"],
                antecedentes=[k for k in ids if k != id_cifra and k in antes],
                consecuencias=[k for k in ids if k != id_cifra and k in despues],
                flechas=camino, mover=objetivo["mover"], fijar=objetivo["fijar"],
                soltar=puntero["seleccion"]["soltar"], plano=objetivo["plano"],
                vista_equivalente=celdas[i]["vista"], fuente=objetivo["respaldo"])
