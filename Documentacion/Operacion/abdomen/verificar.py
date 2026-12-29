"""Contraste documental del ejemplo de F7. Python 3.10+, sin red ni bibliotecas externas."""
from __future__ import annotations

import argparse
import csv
import hashlib
import io
import json
import re
import sys
import xml.etree.ElementTree as ET
from decimal import Decimal as D
from pathlib import Path

AQUI = Path(__file__).resolve().parent
TABLA = AQUI / "grupo_c.csv"
SALIDA = AQUI / "contraste.json"
XML_LOCAL = AQUI.parent / "PMC7224081.xml"
HUELLA = "880576c1285e0ea683723a14c175f9f252baa12c862870647eacc95031d6952b"
DOI = "10.1007/s11695-020-04551-y"
ARTICULO = "https://pmc.ncbi.nlm.nih.gov/articles/PMC7224081/"
MOMENTOS = (
    ("T1", "inducción", 10, "induction"),
    ("T2", "insuflación", 10, "insufflation"),
    ("T3", "desinsuflación", 5, "desufflation"),
    ("T4", "desinsuflación", 15, "desufflation"),
)
MEDIDAS = {"PIP": (3, "cmH2O"), "Pplateau": (3, "cmH2O"), "PaCO2": (2, "mmHg")}
CAMPOS = ["momento", "evento", "min_desde_evento", "grupo", "n"] + [
    f"{k}_{dato}_{unidad}" for k, (_, unidad) in MEDIDAS.items() for dato in ("media", "DE")
]


def exigir(bien, texto):
    if not bien:
        raise ValueError(texto)


def transcribir(texto):
    """La tabla local es una transcripción independiente de las tablas publicadas."""
    lector = csv.DictReader(io.StringIO(texto))
    exigir(lector.fieldnames == CAMPOS, "Cambió el encabezado de la transcripción")
    filas = list(lector)
    exigir(len(filas) == 4, "Solo se esperan las cuatro mediciones simultáneas")
    salida = []
    for fila, (momento, evento, minutos, _) in zip(filas, MOMENTOS):
        exigir(None not in fila and all(fila.values()), "Fila incompleta o con columnas adicionales")
        exigir([fila[k] for k in CAMPOS[:5]] == [momento, evento, str(minutos), "C", "30"],
               "Momento, grupo o tamaño muestral incorrectos en " + momento)
        registro = dict(momento=momento, evento=evento, min_desde_evento=minutos)
        for clave, (_, unidad) in MEDIDAS.items():
            q = {}
            for dato in ("media", "DE"):
                celda = fila[f"{clave}_{dato}_{unidad}"]
                exigir(re.fullmatch(r"[0-9]+\.[0-9]", celda), f"Se espera un decimal para {clave} en {momento}")
                q[dato] = D(celda)
                exigir(q[dato] > 0, f"Revisar {clave} en {momento}")
            registro[clave] = q
        exigir(registro["PIP"]["media"] > registro["Pplateau"]["media"], "Revisar la relación pico y meseta")
        salida.append(registro)
    return salida


def texto(nodo):
    exigir(nodo is not None, "Falta un elemento del documento JATS")
    return " ".join("".join(nodo.itertext()).split())


def contrastar_xml(raiz, filas):
    """Lee etiquetas, unidades, cabeceras, tiempo y 24 cifras por separado. No escribe el XML."""
    def uno(secuencia, nombre):
        exigir(len(secuencia) == 1, f"Se esperaba un único elemento para {nombre}")
        return secuencia[0]

    ids = {e.get("pub-id-type"): texto(e) for e in raiz.findall("./front/article-meta/article-id")}
    exigir(ids.get("pmcid") == "PMC7224081" and ids.get("doi") == DOI, "El XML no corresponde al estudio")
    parrafos = [texto(p) for p in raiz.findall("./body//p")]
    momentos = uno([p for p in parrafos if "(T1)" in p and "(T4)" in p and "simultaneously" in p], "los tiempos")
    for momento, _, minutos, evento in MOMENTOS:
        exigir(re.search(rf"\b{minutos} min after {evento} \({momento}\)", momentos),
               "La descripción temporal del artículo difiere en " + momento)
    medidas = 0
    for clave, (numero, unidad) in MEDIDAS.items():
        tabla = uno(raiz.findall(f'.//table-wrap[@id="Tab{numero}"]'), "la tabla " + str(numero))
        exigir("mean ± standard deviation" in texto(tabla.find("table-wrap-foot")),
               "Cambió la identificación de la dispersión en la tabla " + str(numero))
        cabecera = [texto(c) for c in tabla.findall("./table/thead/tr/th") if texto(c)]
        esperado = [x[0] for x in MOMENTOS] + (["T5"] if numero == 2 else [])
        exigir(cabecera == esperado, "Cabecera temporal incorrecta en la tabla " + str(numero))
        objetivo = f"{clave} ({unidad})"
        candidatos = [[texto(e) for e in z] for z in tabla.findall("./table/tbody/tr")]
        fila = uno([z for z in candidatos if z[:2] == [objetivo, "Group C (n = 30)"]], objetivo)
        exigir(len(fila) == len(cabecera) + 2, "Observaciones incompletas en " + objetivo)
        for i, registro in enumerate(filas):
            # El superíndice de una prueba estadística pertenece a la nota de la tabla.
            par = re.fullmatch(r"(\d+(?:\.\d+)?)\s*±\s*(\d+(?:\.\d+)?)[a-z]?", fila[i+2])
            exigir(par, "Valor no reconocido en " + objetivo)
            esperado = (registro[clave]["media"], registro[clave]["DE"])
            exigir(tuple(D(n) for n in par.groups()) == esperado,
                   f"Difiere el XML en la tabla {numero}, {clave}, {registro['momento']}")
            medidas += 2
    exigir(medidas == 24, "Falta alguna de las doce medias y doce desviaciones")
    return medidas


def diferencia(fila):
    return fila["PIP"]["media"] - fila["Pplateau"]["media"]


def cambios(filas):
    origen = filas[0]
    salida = []
    for fila in filas:
        delta = {k: fila[k]["media"] - origen[k]["media"] for k in MEDIDAS}
        salto = diferencia(fila)
        aumento_salto = salto - diferencia(origen)
        exigir(delta["PIP"] == delta["Pplateau"] + aumento_salto, "No cierran las diferencias de presión")
        salida.append(dict(momento=fila["momento"], pico_menos_meseta_cmH2O=salto,
                           frente_T1=dict(PIP_cmH2O=delta["PIP"], Pplateau_cmH2O=delta["Pplateau"],
                                         PaCO2_mmHg=delta["PaCO2"], pico_menos_meseta_cmH2O=aumento_salto)))
    return salida


def extremos(filas):
    """Dos descomposiciones hipotéticas del mismo incremento. Ninguna se atribuye a una persona."""
    a, b = filas[:2]
    x = a["PIP"]["media"]
    y = b["PIP"]["media"]
    p = a["Pplateau"]["media"]
    r = diferencia(a)
    d = y - x
    exigir((x, y, p, r, d) == tuple(map(D, ("26.2", "30.3", "22.5", "3.7", "4.1"))),
           "Revisar la referencia del ejemplo")
    casos = []
    for identificador, meseta, salto in (("cambio_bajo_flujo", p, r+d), ("cambio_de_meseta", p+d, r)):
        exigir(y == meseta + salto, "La suma no reproduce el mismo pico")
        casos.append(dict(id=identificador, pico=y, meseta=meseta, componente_bajo_flujo=salto,
                          diferencia_frente_T1=dict(pico=d, meseta=meseta-p, componente_bajo_flujo=salto-r),
                          diferencia_frente_T2=dict(pico=D("0.0"), meseta=meseta-b["Pplateau"]["media"],
                                                    componente_bajo_flujo=salto-diferencia(b))))
    return casos


def documento(filas):
    return {
        "id": "abdomen_presiones", "modo": "F7", "ambito": "Ejemplo docente independiente del bypass",
        "estudio": {
            "doi": DOI, "pmcid": "PMC7224081", "grupo": "C", "n": 30,
            "poblacion": "Grupo control del estudio de gastrectomía vertical laparoscópica de Sümer y colaboradores.",
            "estadistico": "Media y desviación estándar de cada variable en cada momento.",
            "momento": "Los minutos se cuentan desde el evento indicado en cada fila. Se registraron mecánica y gasometría simultáneamente en T1 a T4. T5 solo aporta gasometría.",
            "variables": {
                "PIP": {"etiqueta": "Presión inspiratoria pico", "unidad": "cmH2O", "tabla": 3},
                "Pplateau": {"etiqueta": "Presión de meseta", "unidad": "cmH2O", "tabla": 3},
                "PaCO2": {"etiqueta": "Presión parcial de CO₂ en sangre arterial", "unidad": "mmHg", "tabla": 2}
            },
            "datos_publicados": filas
        },
        "calculo_descriptivo": {
            "regla": "Se restan medias publicadas y redondeadas. Para cada momento, la separación es la media del pico menos la media de la meseta. Los cambios son el valor del momento menos T1.",
            "limite": "Las desviaciones marginales no permiten conocer la dispersión de los cambios sin información conjunta. No se estiman desviaciones de diferencias, intervalos ni significación.",
            "datos_derivados": cambios(filas)
        },
        "ejemplo_idealizado": {
            "unidad": "cmH2O",
            "regla": "En un modelo pasivo de un compartimento, el pico al final de la inspiración con flujo constante equivale a la meseta más el componente resistivo bajo flujo.",
            "supuestos": [
                "Volumen corriente, flujo inspiratorio constante de comparación y PEEP total iguales entre ejemplos.",
                "Sin esfuerzo respiratorio activo. La pausa conserva el volumen y el flujo en la abertura de la vía aérea se anula.",
                "La meseta se lee tras la equilibración. La comparación usa la misma fase de la pausa."
            ],
            "inicio_desde_T1": dict(pico=filas[0]["PIP"]["media"], meseta=filas[0]["Pplateau"]["media"],
                                    componente_bajo_flujo=diferencia(filas[0])),
            "extremos_simulados": extremos(filas),
            "contraste_T2": dict(pico=filas[1]["PIP"]["media"], meseta=filas[1]["Pplateau"]["media"],
                                pico_menos_meseta=diferencia(filas[1])),
            "lectura": "Los dos extremos reproducen la misma presión pico. En T2 las medias publicadas se sitúan entre ambos. La diferencia entre pico y meseta es una presión. La resistencia necesitaría además un flujo conocido.",
            "limites": [
                "Los supuestos pertenecen al ejemplo. Las medias publicadas no acreditan que se mantuvieran idénticos el flujo inspiratorio y la PEEP total.",
                "La presión de la vía aérea incluye efectos del pulmón y de la pared torácica. La diferencia pico y meseta también puede reflejar relajación y redistribución de gas durante la pausa.",
                "La PaCO₂ es una medición arterial independiente. Este cálculo de presiones no la predice.",
                "La comparación no atribuye una causa individual a los cambios ni propone decisiones de tratamiento."
            ]
        },
        "fuentes": {
            "metodos": ARTICULO, "gasometria": ARTICULO + "#Tab2", "mecanica": ARTICULO + "#Tab3",
            "modelo": "https://www.merckmanuals.com/professional/critical-care-medicine/respiratory-failure-and-mechanical-ventilation/overview-of-mechanical-ventilation",
            "presion_y_flujo": "https://pmc.ncbi.nlm.nih.gov/articles/PMC8360707/",
            "duracion_pausa": "https://pubmed.ncbi.nlm.nih.gov/12528034/",
            "dispersion": "https://www.cochrane.org/authors/handbooks-and-manuals/handbook/current/chapter-06"
        }
    }


def serializar(d):
    return json.dumps(d, default=float, ensure_ascii=False, allow_nan=False, indent=2) + "\n"


def revisar(xml=None):
    datos = TABLA.read_text("utf-8-sig")
    filas = transcribir(datos)
    if xml is not None:
        contrastar_xml(ET.parse(xml).getroot(), filas)
    exigir(hashlib.sha256(datos.strip().encode("utf8")).hexdigest() == HUELLA,
           "La transcripción no coincide con la revisión registrada")
    return documento(filas)


def main():
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf8")
    parser = argparse.ArgumentParser(description=__doc__)
    g = parser.add_mutually_exclusive_group()
    g.add_argument("--xml", type=Path, help="XML JATS del artículo para contrastar las cifras")
    g.add_argument("--sin-xml", action="store_true", help="Usa solo las cifras transcritas y su huella")
    parser.add_argument("--guardar", action="store_true", help="Regenera contraste.json tras cotejar el XML")
    args = parser.parse_args()
    xml = args.xml if args.xml is not None else XML_LOCAL if XML_LOCAL.is_file() and not args.sin_xml else None
    try:
        exigir(not args.guardar or xml is not None, "Para renovar el resultado se requiere cotejo con el XML")
        contenido = serializar(revisar(xml))
        if args.guardar:
            exigir(not SALIDA.is_symlink(), "No se escribe a través de un enlace")
            SALIDA.write_text(contenido, encoding="utf8", newline="\n")
        else:
            exigir(SALIDA.read_text("utf8") == contenido, "contraste.json no coincide con la tabla")
        print("F7 · 4 momentos · grupo C · n = 30")
        print("Se contrastaron 24 cifras y 4 tiempos con el XML." if xml is not None else
              "Se verificaron la transcripción y su huella local sin consultar el artículo.")
        print("Pico 30,3 cmH₂O · extremos simulados 22,5 + 7,8 y 26,6 + 3,7 · medias T2 26,1 + 4,2.")
    except (ValueError, OSError, ET.ParseError) as error:
        parser.exit(1, f"Contraste fallido. {error}\n")


if __name__ == "__main__":
    main()
