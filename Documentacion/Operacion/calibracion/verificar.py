"""Python 3.9+ y g++ o clang++. No requiere el proyecto, módulos externos ni acceso a la red."""
import csv
import math
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
from collections import defaultdict
from statistics import fmean

sys.dont_write_bytecode = True
from preparar import generar, AQUI


def prueba(ok, detalle):
    if not ok:
        raise RuntimeError(detalle)


def tabla(nombre):
    with (AQUI / nombre).open(encoding="utf-8-sig", newline="") as f:
        return list(csv.DictReader(f))


def comprobar_csv():
    resultados = tabla("resultados.csv")
    fuente = {r["serie"]: r for r in tabla("datos_ajuste.csv") + tabla("datos_externos.csv")}
    prueba(len(resultados) == 16 and len(fuente) == 4, "Revisar el tamaño de las tablas")
    ciclos = defaultdict(list)
    for p in tabla("ciclos_simulados.csv"):
        ciclos[(p["modelo"], p["DA"])].append(p)
    prueba(len(ciclos) == 8, "Falta una forma de onda")
    for modelo, parametros in ((p["modelo"], p) for p in tabla("parametros.csv")):
        for estado in ("ocluida", "abierta"):
            ondas = ciclos[modelo, estado]
            prueba(len(ondas) == 200, "Ciclo incompleto")
            tiempo = 60 / float(parametros["FC_lpm"])
            for i, p in enumerate(ondas):
                prueba(abs(float(p["t_s"]) - tiempo * i / 200) < 1e-10, "Reloj")
                prueba(abs(float(p["Q_injerto_mL_min"]) + float(p["Q_nativa_mL_min"]) -
                           float(p["Q_lecho_mL_min"])) < 1e-8, "Balance instantáneo")
            for campo in ("P_aorta_mmHg", "P_origen_mmHg"):
                prueba(abs(fmean(float(p[campo]) for p in ondas) - float(parametros["PAM_mmHg"])) < 1e-8,
                       "Media de las presiones de entrada")
    for r in resultados:
        origen = fuente[r["serie"]]
        estado = "ocluida" if origen["situacion"] == "ocluida" else "abierta"
        q = [float(p["Q_injerto_mL_min"]) for p in ciclos[r["modelo"], estado]]
        media = fmean(q)
        pulsatilidad = (max(q)-min(q))/media
        for magnitud, sufijo, obs, sim in (("Q", "_mL_min", float(origen["Q_mL_min"]), media),
                                            ("PI", "", float(origen["PI_adim"]), pulsatilidad)):
            medidas = {magnitud + "_publicado" + sufijo: obs,
                       magnitud + "_simulado" + sufijo: sim,
                       magnitud + "_error" + sufijo: sim - obs,
                       magnitud + "_error_abs" + sufijo: abs(sim - obs),
                       magnitud + "_error_pct": 100 * (sim - obs) / obs}
            for campo, valor in medidas.items():
                prueba(math.isclose(valor, float(r[campo]), abs_tol=1e-8), f'Diferencia en {campo}')
    barrido = tabla("sensibilidad.csv")
    prueba(len(barrido) == 28 and len({(r["modelo"], r["perturbacion"], r["DA"]) for r in barrido}) == 28,
           "Barrido incompleto")
    for r in barrido:
        prueba(all(math.isfinite(float(r[n])) for n in ("Q_mL_min", "PI_adim", "DF_modelo_pct", "retrogrado_modelo_pct")),
               "Campo no finito en sensibilidad")
    diferencias = tabla("cambios.csv")
    prueba(len(diferencias) == 4, "Falta una diferencia")
    for fila in diferencias:
        por_serie = {r["serie"]: r for r in resultados if r["modelo"] == fila["modelo"]}
        for mag, sufijo in (("Q", "_mL_min"), ("PI", "")):
            for medida in ("publicado", "simulado", "error"):
                clave = mag + "_" + medida + sufijo
                delta = float(por_serie["halfwerk_ocluida"][clave]) - float(por_serie["halfwerk_abierta"][clave])
                prueba(abs(float(fila["d" + clave]) - delta) < 1e-8, "Signo de la diferencia")


def ejecutar():
    generar()
    cxx = os.environ.get("CXX") or shutil.which("g++") or shutil.which("clang++")
    prueba(cxx, "Falta un compilador de C++17")
    with tempfile.TemporaryDirectory(dir=AQUI, prefix="control_") as d:
        temporal = Path(d)
        entorno = dict(os.environ, TEMP=d, TMP=d, TMPDIR=d)
        exe = temporal / ("ensayo.exe" if os.name == "nt" else "ensayo")
        opciones = ["-std=c++17", "-O2", "-Wall", "-Wextra", "-Wshadow", "-pedantic", "-DPI=3.14159265f"]
        subprocess.run([cxx, *opciones, "ajuste.cpp", "-o", exe], check=True, cwd=AQUI, env=entorno)
        # Solo Q, PAM, FC y los nombres de las dos filas. Sin PI, sin DF, sin los otros artículos.
        for archivo, nombres in (("datos_ajuste.csv", ["serie", "Q_mL_min"]),
                                  ("contexto.csv", ["serie", "PAM_media_mmHg", "FC_mediana_lpm"])):
            with (temporal / archivo).open("w", encoding="utf-8", newline="") as f:
                writer = csv.DictWriter(f, fieldnames=nombres, extrasaction="ignore")
                writer.writeheader()
                writer.writerows(tabla(archivo))
        subprocess.run([exe, "--solo-ajuste"], check=True, cwd=temporal, env=entorno)
        prueba(not (temporal / "datos_externos.csv").exists(), "Datos externos en el ajuste reducido")
        reducido = (temporal / "parametros.csv").read_bytes()
        ensayo = subprocess.run([exe], check=True, cwd=AQUI, env=entorno, text=True, capture_output=True)
        prueba(reducido == (AQUI / "parametros.csv").read_bytes(), "Cambios al introducir controles")
        comprobar_csv()
        informe = ensayo.stdout + (
            "Mismos parámetros al retirar PI, DF y los dos estudios externos antes del ajuste.\n"
            "Se verificaron 8 curvas de 200 muestras, 16 comparaciones con dos índices, 4 diferencias y 28 escenarios.\n")
        (AQUI / "control.txt").write_bytes(informe.encode("utf-8"))
        print(informe, end="")


if __name__ == "__main__":
    ejecutar()
