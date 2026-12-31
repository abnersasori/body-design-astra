"""Recupera decisiones de autoría de Anatomy Astra y sus relaciones locales."""
from __future__ import annotations

import argparse
import contextlib
import hashlib
import json
import os
from pathlib import Path
import re
import sqlite3
import sys
import tempfile

sys.dont_write_bytecode = True
AQUI = Path(__file__).resolve().parent
INDICE = AQUI / "autor.sqlite3"
GUIA = Path("Guiones/skills/anatomy-astra")
MANUAL = ("Para leer los criterios sin el motor, abrí Guiones/skills/anatomy-astra/SKILL.md "
          "y seguí los enlaces de «Lectura según el trabajo».")
FORMATO = "AnatomyAstra.autoria"
ALCANCE = ("Criterios de autoría. Revisá la cita antes de aplicarla. "
           "La similitud no verifica una función instalada ni aporta evidencia clínica.")
SIN_RESPALDO = "No encontré una coincidencia suficiente. Revisá la guía o reformulá la pregunta."
ESQUEMA = """
CREATE TABLE meta(nombre TEXT PRIMARY KEY, valor TEXT NOT NULL);
CREATE TABLE cita(id INTEGER PRIMARY KEY, ruta TEXT, seccion TEXT, linea INTEGER, texto TEXT,
                  UNIQUE(ruta,linea));
CREATE TABLE miembro(tema TEXT, orden INTEGER, rol TEXT, cita INTEGER REFERENCES cita(id),
                     PRIMARY KEY(tema,orden), UNIQUE(tema,cita));
CREATE TABLE pasaje(id INTEGER PRIMARY KEY, cita INTEGER REFERENCES cita(id), origen TEXT);
CREATE VIRTUAL TABLE autor_e5 USING vec0(vector int8[384] distance_metric=cosine);
"""


def firma(texto):
    return hashlib.sha256(texto.encode("utf-8")).hexdigest()


def leer(ruta):
    return ruta.read_text(encoding="utf-8-sig")


def fuentes(base):
    """La lista de documentos se obtiene del índice editable. No se siguen URL."""
    guia = base / GUIA
    principal = guia / "SKILL.md"
    refs = sorted((guia / "references").glob("*.md"))
    documentos = {p.relative_to(base).as_posix(): leer(p) for p in [principal, *refs]}
    enlaces = set(re.findall(r"\]\(references/([^/()]+\.md)\)", next(iter(documentos.values()))))
    if not enlaces or enlaces != {p.name for p in refs}:
        raise ValueError("Revisá las referencias locales enlazadas desde SKILL.md.")
    escalas = guia.parent / "realidad-aumentada-por-escalas"
    control = [escalas / "SKILL.md", *sorted((escalas / "references").glob("*.md"))]
    if {f.name for f in control[1:]} != set(re.findall(r"\]\(references/([^/()]+\.md)\)", leer(control[0]))):
        raise ValueError("Revisá las referencias de realidad aumentada.")
    documentos.update({p.relative_to(base).as_posix(): leer(p) for p in control})
    return documentos, leer(AQUI / "relaciones.json")


def extraer(documentos, red):
    """Una fila, consigna o párrafo por cita. Las líneas empiezan en uno."""
    citas = []
    for ruta, cuerpo in documentos.items():
        seccion = ""
        lineas = cuerpo.splitlines()
        for n, original in enumerate(lineas, 1):
            texto = original.strip()
            if texto.startswith("#"):
                seccion = texto.lstrip("# ").strip()
                continue
            if not seccion or not texto or seccion in ("Lectura según el trabajo", "Referencias iniciales"):
                continue
            if "https://" in texto or "http://" in texto:
                continue
            if texto.startswith("|") and (re.fullmatch(r"[-: |]+", texto) or
                    (n < len(lineas) and re.fullmatch(r"\|[-: |]+", lineas[n]))):
                continue
            citas.append((len(citas) + 1, ruta, seccion, n, original))
    miembros = []
    for grupo in json.loads(red):
        for orden, (rol, doc, ancla) in enumerate(grupo["nodos"]):
            ids = [i for i, ruta, _, _, texto in citas if Path(ruta).stem == doc and ancla in texto]
            if len(ids) != 1:
                raise ValueError(f"Revisá relaciones.json. En {doc}.md hay {len(ids)} "
                                 f"coincidencias para «{ancla}». Se necesita una.")
            miembros.append((grupo["tema"], orden, rol, ids[0]))
    return citas, miembros


def version(datos, fondo):
    documentos, red = datos
    archivos = {ruta: firma(txt) for ruta, txt in documentos.items()}
    archivos["relaciones.json"] = firma(red)
    return {"formato": FORMATO, "revision": "11", "fuentes": fondo.cadena(archivos),
            "modelo": fondo.cadena(fondo.MODELOS["busqueda"]),
            "codificador": firma(leer(Path(fondo.__file__))),
            "vectores": "E5 int8 L2 384 coseno", "huella": fondo.huella(archivos)}


def validar(db, esperado, citas, miembros, fondo):
    meta = fondo.meta(db)
    if meta.get("formato") != FORMATO:
        raise ValueError("El archivo autor.sqlite3 no es un índice de autoría de Anatomy Astra.")
    cambios = [k for k, v in esperado.items() if meta.get(k) != v]
    if cambios:
        antes = json.loads(meta.get("fuentes", "{}"))
        ahora = json.loads(esperado["fuentes"])
        rutas = sorted(k for k in antes.keys() | ahora.keys() if antes.get(k) != ahora.get(k))
        raise ValueError("Cambió " + ", ".join(rutas or cambios) + ". Ejecutá --regenerar.")
    total = int(meta["pasajes"])
    if not (db.execute("PRAGMA quick_check").fetchone()[0] == "ok"
            and db.execute("PRAGMA foreign_key_check").fetchone() is None
            and list(map(tuple, db.execute("SELECT * FROM cita ORDER BY id"))) == citas
            and sorted(map(tuple, db.execute("SELECT * FROM miembro"))) == sorted(miembros)
            and db.execute("SELECT count(*) FROM autor_e5").fetchone()[0] == total >= len(citas)
            and db.execute("SELECT count(DISTINCT cita) FROM pasaje").fetchone()[0] == len(citas)
            and db.execute("SELECT count(*) FROM pasaje p JOIN autor_e5 v ON v.rowid=p.id").fetchone()[0] == total):
        raise ValueError("El índice está incompleto. Ejecutá --regenerar.")
    return {"documentos": len(json.loads(meta["fuentes"])) - 1, "citas": len(citas),
            "temas": len({m[0] for m in miembros}), "vectores": total, "huella": meta["huella"]}


def codificar(db, citas, miembros, motor):
    # Las preguntas temáticas solo ayudan a recuperar la cita principal.
    # Nunca se presentan como palabras del autor.
    entradas = [(i, "texto", seccion + ". " + texto.strip(" |").replace(" | ", ". "))
                for i, _, seccion, _, texto in citas]
    entradas.extend((i, "tema", tema) for tema, orden, _, i in miembros if orden == 0)
    casos = {g["tema"]: g.get("caso", "") for g in json.loads(leer(AQUI / "relaciones.json"))}
    entradas.extend((i, "caso", casos[tema]) for tema, orden, _, i in miembros
                    if orden == 0 and casos[tema].strip())
    partes = [(i, origen, parte) for i, origen, txt in entradas
              for parte in motor.ventanas(txt, "passage: ")]
    vectores = motor.pasajes([p[2] for p in partes])
    for k, ((i, origen, _), vector) in enumerate(zip(partes, vectores, strict=True), 1):
        db.execute("INSERT INTO pasaje VALUES(?,?,?)", (k, i, origen))
        db.execute("INSERT INTO autor_e5(rowid,vector) VALUES(?,vec_int8(?))", (k, vector))
    return len(partes)


def regenerar(base, esperado, citas, miembros, fondo):
    if INDICE.is_symlink():
        raise ValueError("El índice de autoría debe ser un archivo local.")
    if INDICE.exists():
        with fondo.abrir(INDICE) as db:
            if fondo.meta(db).get("formato") != FORMATO:
                raise ValueError("El destino contiene otro documento. Se conserva sin cambios.")
            try:
                return {"estado": "Sin cambios", **validar(db, esperado, citas, miembros, fondo)}
            except ValueError:
                pass
    import sqlite_vec
    motor = fondo.Codificador("busqueda")
    with tempfile.NamedTemporaryFile(prefix=".autor_", dir=AQUI, delete=False) as nuevo:
        temporal = Path(nuevo.name)
    try:
        with contextlib.closing(sqlite3.connect(temporal)) as db:
            db.execute("PRAGMA temp_store=MEMORY")
            db.execute("PRAGMA foreign_keys=ON")
            db.enable_load_extension(True)
            try:
                sqlite_vec.load(db)
            finally:
                db.enable_load_extension(False)
            db.executescript(ESQUEMA)
            with db:
                db.executemany("INSERT INTO cita VALUES(?,?,?,?,?)", citas)
                db.executemany("INSERT INTO miembro VALUES(?,?,?,?)", miembros)
                total = codificar(db, citas, miembros, motor)
                db.executemany("INSERT INTO meta VALUES(?,?)", {**esperado, "pasajes": str(total)}.items())
        with fondo.abrir(temporal) as db:
            informe = validar(db, esperado, citas, miembros, fondo)
        if version(fuentes(base), fondo) != esperado:
            raise ValueError("Los documentos cambiaron durante la actualización. Repetí --regenerar.")
        os.replace(temporal, INDICE)
        return {"estado": "Regenerado", **informe}
    finally:
        temporal.unlink(missing_ok=True)


def contexto(db, motor, pregunta, pasajes):
    """Combina los vectores de cada tema y su vecindad sin cambiar el índice."""
    np = motor.np
    def unidad(v):
        return v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1.e-8)
    def vector(v):
        return np.frombuffer(v, dtype=np.int8).astype(np.float32)
    grupos = {}
    for tema, i, orden in db.execute("SELECT tema,cita,orden FROM miembro ORDER BY orden,tema"):
        grupos.setdefault(tema, []).append(i)
    if len(grupos) < 2:
        return []
    bloques = {}
    for k, v in db.execute("SELECT rowid,vector FROM autor_e5 ORDER BY rowid"):
        bloques.setdefault(pasajes[k], []).append(unidad(vector(v)))
    def media(i, tipo):
        return np.mean(bloques[(i, tipo)], axis=0)
    matriz = []
    for ids in grupos.values():
        # Una voz por cita, independientemente del largo del pasaje.
        vecindad = unidad(np.mean([media(i, "texto") for i in ids], axis=0))
        mas = 0.5 * media(ids[0], "caso") if (ids[0], "caso") in bloques else 0.
        matriz.append(unidad(vecindad + 0.5 * media(ids[0], "tema") + mas))
    matriz = np.stack(matriz)
    # Restar lo común a todas las rutas antes de medir qué tema distingue la pregunta.
    centro = matriz.mean(axis=0)
    afinidad = unidad(matriz - centro) @ unidad(unidad(vector(pregunta)) - centro)
    return sorted([(round(float(s), 5), ids[0], tema) for s, (tema, ids) in
                   zip(afinidad, grupos.items(), strict=True)], reverse=True)


def buscar(db, motor, pregunta, limite, enlaces):
    # Búsqueda vectorial exhaustiva en este corpus pequeño. Cada cita larga
    # conserva la mejor de sus ventanas. La pregunta nunca interviene en SQL.
    pasajes = {k: (i, origen) for k, i, origen in db.execute("SELECT * FROM pasaje")}
    consulta = "SELECT rowid,distance FROM autor_e5 WHERE vector MATCH vec_int8(?) AND k=? ORDER BY distance"
    mejores = {}
    vector = motor.pregunta(pregunta)
    for k, distancia in db.execute(consulta, (vector, len(pasajes))):
        i, origen = pasajes[k]
        mejores.setdefault(i, (round(1 - distancia, 5), origen))
    # Umbrales orientativos para este modelo y corpus, no probabilidades.
    pico = next(iter(mejores.values()))[0]
    rutas = contexto(db, motor, vector, pasajes)
    fuerza = rutas[0][0] if rutas else 0.
    if pico < 0.85 and not (pico >= 0.83 and fuerza >= 0.25):
        return []
    umbral = max(0.81, pico - 0.025)
    orden, motivos = [], {}
    if rutas and fuerza >= 0.11:
        for s, i, tema in rutas[:2]:
            if s < max(0.105, fuerza - 0.035):
                break
            orden.append(i)
            motivos[i] = (tema, s)
    orden.extend(i for i, (sim, _) in mejores.items() if sim >= umbral and i not in motivos)
    citas = {fila["id"]: dict(fila) for fila in db.execute("SELECT * FROM cita")}
    resultados, vistos = [], set()
    for i in orden:
        similitud, origen = mejores[i]
        if i in vistos:
            continue
        vistos.add(i)
        relacionadas = []
        vecinas = db.execute("""
            SELECT b.cita,b.rol,b.orden FROM miembro a JOIN miembro b ON b.tema=a.tema
            WHERE a.cita=? AND b.cita<>a.cita
        """, (i,))
        for j, rol, orden in sorted(vecinas, key=lambda r: (r[2] != 0, -mejores[r[0]][0], r[2])):
            if len(relacionadas) >= enlaces:
                break
            if j not in vistos:
                relacionadas.append({"relacion": rol, **citas[j]})
                vistos.add(j)
        extra = {}
        if i in motivos:
            origen = "tema y relaciones"
            extra = {"tema": motivos[i][0], "afinidad_tematica": motivos[i][1]}
        resultados.append({**citas[i], "similitud": similitud, "coincidencia": origen, **extra,
                           "relaciones": relacionadas})
        if len(resultados) == limite:
            break
    return resultados


def ejecutar(args):
    base = args.proyecto.resolve()
    carpeta = base / "Coordinacion/CardioGrafo"
    if not (carpeta / "fondo.py").is_file():
        raise ValueError("Falta Coordinacion/CardioGrafo/fondo.py en la raíz seleccionada.")
    sys.path.insert(0, str(carpeta))
    import fondo
    fondo.bajo_consumo()
    datos = fuentes(base)
    esperado = version(datos, fondo)
    citas, miembros = extraer(*datos)
    if args.regenerar:
        return regenerar(base, esperado, citas, miembros, fondo)
    if not INDICE.is_file():
        raise ValueError("Falta autor.sqlite3. Ejecutá --regenerar.")
    with fondo.abrir(INDICE) as db:
        informe = validar(db, esperado, citas, miembros, fondo)
        if args.verificar:
            fondo.ruta_modelo("busqueda")
            return {"estado": "Verificado", **informe}
        resultados = buscar(db, fondo.Codificador("busqueda"), args.pregunta, args.limite, args.enlaces)
        return {"alcance": ALCANCE if resultados else SIN_RESPALDO, "pregunta": args.pregunta,
                "huella": informe["huella"], "resultados": resultados}


def mostrar(datos):
    if "estado" in datos:
        print(f'{datos["estado"]} · {datos["documentos"]} documentos · {datos["citas"]} citas · '
              f'{datos["temas"]} temas · {datos["vectores"]} vectores')
        print("Huella de las fuentes", datos["huella"])
        return
    print(datos["alcance"])
    for n, resultado in enumerate(datos["resultados"], 1):
        print(f'\n{n}. Similitud {resultado["similitud"]:.3f} · {resultado["coincidencia"]}')
        for c in [resultado, *resultado["relaciones"]]:
            prefijo = "  " + c["relacion"] + " · " if "relacion" in c else ""
            print(f'{prefijo}{c["ruta"]}:{c["linea"]} · {c["seccion"]}')
            print("  " + c["texto"].strip(" |").replace(" | ", " → "))


def main():
    for canal in (sys.stdout, sys.stderr):
        canal.reconfigure(encoding="utf-8")
    p = argparse.ArgumentParser(description=__doc__, epilog=MANUAL, add_help=False,
                                usage="%(prog)s [pregunta | --regenerar | --verificar] [opciones]")
    p.add_argument("-h", "--help", "--ayuda", action="help", help="Mostrar esta ayuda")
    p.add_argument("pregunta", nargs="?", help="Consulta en español entre comillas")
    modo = p.add_mutually_exclusive_group()
    modo.add_argument("--regenerar", action="store_true", help="Actualizar solo si cambió el contenido")
    modo.add_argument("--verificar", action="store_true", help="Verificar fuentes, índice y modelo local")
    p.add_argument("--limite", type=int, choices=range(1, 11), default=3, help="Cantidad de resultados")
    p.add_argument("--enlaces", type=int, choices=range(7), default=2, help="Relaciones por resultado")
    p.add_argument("--json", action="store_true", help="Emitir JSON en UTF-8 por la salida estándar")
    p.add_argument("--proyecto", type=Path, default=AQUI.parents[1], help="Raíz de Anatomy Astra")
    args = p.parse_args()
    try:
        if args.regenerar or args.verificar:
            if args.pregunta is not None:
                raise ValueError("Usá la pregunta y los comandos de mantenimiento por separado.")
        elif not args.pregunta or not 1 <= len(args.pregunta.strip()) <= 2000:
            raise ValueError("Escribí una pregunta de 1 a 2000 caracteres entre comillas.")
        datos = ejecutar(args)
    except Exception as exc:
        mensaje = str(exc)
        if isinstance(exc, ImportError):
            mensaje = "Usá Coordinacion/motor/python.exe con los módulos incluidos en la edición."
        if args.json:
            print(json.dumps({"error": mensaje, "lectura_directa": MANUAL}, ensure_ascii=False))
        else:
            print(mensaje, MANUAL, file=sys.stderr)
        return 1
    if args.json:
        print(json.dumps(datos, ensure_ascii=False))
    else:
        mostrar(datos)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
