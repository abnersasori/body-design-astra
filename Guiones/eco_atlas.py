"""Prepara el suplemento 2 de Yuan et al. (2014), CC BY 2.0, para el visor nativo.

Dependencias para preparar el recurso: Python, NumPy y FFmpeg. La aplicación
consume el resultado local sin acceso a red ni decodificadores de vídeo.
Solo se guarda el sector de la ecografía. La cabecera de la consola, los datos
administrativos, las marcas de tiempo de adquisición y los metadatos del MOV
no se incorporan a ningún recurso distribuido.
"""
import argparse
import hashlib
import json
import struct
import subprocess
import urllib.request
import zlib
from pathlib import Path

import numpy as np

ORIGEN = "https://pmc-oa-opendata.s3.amazonaws.com/PMC4016487.1/1476-7120-12-7-S2.mov"
HASH = "106920fbc72f031cccfaa0452b063ca9052829b884ccb9b30f4fd2e389f389d4"
DESTINO = Path(__file__).resolve().parents[1] / "Content/Datos/Astra/eco"
X0, Y0, W, H = 4, 30, 404, 412
N = 74
X_GRAF = np.arange(448, 750)
FUENTES = {
    "titulo": "Normal and shear strains of the left ventricle in healthy human subjects measured by two-dimensional speckle tracking echocardiography",
    "autores": "Li-Jun Yuan, Katsu Takenaka, Kansei Uno, Aya Ebihara, Kazuno Sasaki, Takako Komuro, Makoto Sonoda y Ryozo Nagai",
    "publicacion": "Cardiovascular Ultrasound 12, 7 (2014). Material suplementario 2, figura 2 y tabla 2.",
    "copyright": "© 2014 Yuan et al. Licenciataria original BioMed Central Ltd.",
    "articulo": "https://doi.org/10.1186/1476-7120-12-7",
    "registro": "https://pmc.ncbi.nlm.nih.gov/articles/PMC4016487/",
    "suplemento": ORIGEN,
    "licencia_del_video": "https://commons.wikimedia.org/wiki/File:Normal-and-shear-strains-of-the-left-ventricle-in-healthy-human-subjects-measured-by-two-1476-7120-12-7-S2.ogv",
    "licencia": "Creative Commons Atribución 2.0 Genérica",
    "terminos": "https://creativecommons.org/licenses/by/2.0/",
    "tabla": "https://cardiovascularultrasound.biomedcentral.com/articles/10.1186/1476-7120-12-7/tables/2",
    "cambios": "Recorte del sector ecográfico, conversión a BGRA y compresión sin pérdida. Se conserva el orden de los fotogramas. El visor ralentiza el cine, sigue las marcas de la consola y redibuja las curvas a partir del gráfico publicado.",
    "alcance": "Las curvas siguen el gráfico del ejemplo y son aproximadas. Las cifras del grupo proceden de la tabla 2, zona media del eje largo paraesternal. La película y las curvas no permiten reconstruir un volumen individual.",
    "aviso": "Las adaptaciones son responsabilidad de Anatomy Astra. Los autores originales no patrocinan ni avalan esta versión.",
}


def leer(ruta):
    if ruta:
        contenido = ruta.read_bytes()
    else:
        with urllib.request.urlopen(ORIGEN, timeout=60) as response:
            contenido = response.read(3000000)
    if hashlib.sha256(contenido).hexdigest() != HASH:
        raise ValueError("La fuente no coincide con el suplemento verificado")
    # El MOV publicado guarda el índice al final y requiere acceso con búsqueda.
    nombre = str(ruta) if ruta else "cache:pipe:0"
    entrada = None if ruta else contenido
    desc = ["-v", "error", "-i", nombre, "-select_streams", "v:0",
            "-show_entries", "stream=width,height,time_base:frame=best_effort_timestamp,duration",
            "-of", "json"]
    datos = json.loads(subprocess.check_output(["ffprobe", *desc], input=entrada))
    stream = datos["streams"][0]
    assert (stream["width"], stream["height"], stream["time_base"]) == (772, 540, "1/600")
    assert len(datos["frames"]) == N
    tiempos = [f["best_effort_timestamp"] for f in datos["frames"]]
    assert tiempos[0] == 0 and tiempos[-1] == 512 and all(6 <= dt <= 8 for dt in np.diff(tiempos))
    assert tiempos[-1] + datos["frames"][-1]["duration"] == 518
    cmd = ["ffmpeg", "-v", "error", "-i", nombre, "-map", "0:v:0",
           "-fps_mode", "passthrough", "-pix_fmt", "bgra", "-f", "rawvideo", "pipe:1"]
    salida = subprocess.check_output(cmd, input=entrada)
    return np.frombuffer(salida, dtype="u1").reshape(N, 540, 772, 4), tiempos


def puntos(imagen):
    azul, verde, rojo = imagen[:, :, :3].astype("i2").transpose(2, 0, 1)
    # La marca temporal verde de la consola se mide aparte del tiempo de presentación del MOV.
    recta = verde[52:321, 438:755] - rojo[52:321, 438:755]
    columnas = np.nonzero((recta > 26).sum(axis=0) > 210)[0] + 438
    assert 1 <= len(columnas) <= 6
    fraccion = np.clip((columnas.mean() - X_GRAF[0]) / (len(X_GRAF) - 1.), 0., 1.)
    amarillo = (rojo - azul > 68) & (rojo > 211) & (verde > 190)

    def localiza(ix, iy):
        # Los dos discos señalados por el equipo se separan de la línea fina y de la letra.
        yy, xx = np.nonzero(amarillo[iy:iy+100, ix:ix+70])
        pixeles = np.c_[xx + ix, yy + iy]
        marcas = []
        for _ in range(2):
            vecinos = np.linalg.norm(pixeles[:, None] - pixeles[None, :], axis=2) <= 3.1
            centro = pixeles[vecinos[vecinos.sum(axis=1).argmax()]].mean(axis=0)
            marcas.append(centro)
            pixeles = pixeles[np.linalg.norm(pixeles - centro, axis=1) > 11.]
        extremos = np.array(sorted(marcas, key=lambda a: a[1]))
        return ((extremos - [X0, Y0] + .5) / [W, H]).flatten()

    valores = np.r_[fraccion, localiza(33, 220), localiza(110, 110)]
    assert np.all(np.isfinite(valores)) and np.all((valores >= 0) & (valores <= 1))
    return valores


def curvas(imagenes):
    # Mediana temporal para excluir el cursor móvil. Lectura del centro de cada línea por color.
    z = np.median(imagenes[::10, 42:344, 448:750, :3], axis=0)
    azul, verde, rojo = z.transpose(2, 0, 1)
    series = []
    huecos = []
    for canal in (rojo - azul, azul - verde):
        peso = np.where(canal > 50., canal, 0.)
        y = np.arange(42, 344)[:, None]
        suma = peso.sum(axis=0)
        valido = suma > 5.
        altura = (peso * y).sum(axis=0) / np.maximum(suma, 1.e-6)
        huecos.append(X_GRAF[~valido].tolist())
        # Se interpola solo donde la otra línea o una marca tapa el gráfico, nunca el cine.
        altura = np.interp(X_GRAF, X_GRAF[valido], altura[valido])
        # Dos ticks de la gráfica de origen: fila 318 = 0 %, fila 84 = 43,46 %.
        series.append(43.46 * (318. - altura) / (318. - 84.))
    assert np.argmax(series[1]) < np.argmax(series[0])
    assert 46. < max(series[0]) < 50. and 24. < max(series[1]) < 27.
    return np.stack(series, axis=1), huecos


def construir(archivo):
    imagenes, tiempos = leer(archivo)
    registro, huecos = curvas(imagenes)
    marcas = np.array([puntos(f) for f in imagenes])
    assert np.all(np.diff(marcas[:, 0]) >= -.001)
    desplazamiento = np.abs(np.diff(marcas[:, 1:], axis=0)) * np.tile([W, H], 4)
    assert desplazamiento.max() < 15.
    # ECO1, ancho, alto, número de imágenes, puntos de curva y duración total en segundos como fracción.
    salida = bytearray(struct.pack("<4s6I", b"ECO1", W, H, N, len(registro), 518, 600))
    salida.extend(registro.astype("<f4").tobytes())
    for i, frame in enumerate(imagenes):
        sector = frame[Y0:Y0+H, X0:X0+W]
        assert sector.shape == (H, W, 4)
        datos = zlib.compress(sector.tobytes(), 3)
        assert zlib.decompress(datos) == sector.tobytes()
        salida.extend(struct.pack("<I9fI", tiempos[i], *marcas[i], len(datos)))
        salida.extend(datos)
    assert len(salida) < 50000000
    meta = dict(FUENTES, sha256_mov=HASH, sha256_cine=hashlib.sha256(salida).hexdigest(),
                recorte_xywh=[X0, Y0, W, H], fotogramas=N, duracion_mov="518/600 s", tiempos_en_seiscientosavos=tiempos,
                ejes="A = pared posterior, B = tabique. El tiempo en la gráfica sigue el cursor del vídeo.",
                grafica="Líneas muestreadas por color de x=448 a 749. Eje vertical de 0 % en fila 318 a 43,46 % en fila 84.",
                columnas_interpoladas_AB=huecos,
                tabla2={"n": 30, "media_y_desviacion_porcentaje_A": [50, 16],
                        "media_y_desviacion_porcentaje_B": [35, 15],
                        "media_y_desviacion_ms_A": [384, 38],
                        "media_y_desviacion_ms_B": [333, 25]})
    DESTINO.mkdir(parents=True, exist_ok=True)
    (DESTINO / "latido.astra").write_bytes(salida)
    (DESTINO / "origen.json").write_text(json.dumps(meta, ensure_ascii=False, indent=2), encoding="utf8")
    (DESTINO / "LICENCIA.txt").write_text("\n".join(FUENTES.values()) + "\n", encoding="utf8")
    print("ECO1", len(salida), "bytes", N, "imágenes", len(registro), "pares de valores")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--fuente", type=Path, help="copia local del MOV original, si existe")
    construir(parser.parse_args().fuente)

