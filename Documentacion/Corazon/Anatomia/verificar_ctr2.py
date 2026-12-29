"""Comprobación independiente del corte de CTR2. Sólo requiere NumPy."""
from pathlib import Path
import hashlib
import json
import struct
import sys

import numpy as np


def verificar(archivo):
    informe = json.loads(archivo.with_suffix(".json").read_text(encoding="utf8"))
    with archivo.open("rb") as f:
        assert hashlib.file_digest(f, "sha256").hexdigest() == informe["sha256_binario"]
        f.seek(0)
        marca, nv, nt, lado, ancho, n, paso, original, umbral = struct.unpack("<4s5i3f", f.read(36))
        assert (marca, nv, nt, lado, ancho, n) == (b"ACN1", 58432, 121954, 208, 416, 64)
        np.testing.assert_allclose([paso, original, umbral], [2.6, .65, 2.704])
        vertices = np.fromfile(f, "<f4", nv * 7).reshape(nv, 7)
        indices = np.fromfile(f, "<i4", nt * 3).reshape(nt, 3)
        grises = np.fromfile(f, "u1", n * ancho * ancho).reshape(n, ancho, ancho)
        mascaras = np.fromfile(f, "u1", n * lado * lado).reshape(n, lado, lado)
        assert not f.read(1)

    k, col, luz, tejido = 44, 67, 99, 111
    # El bloque local incluye cuatro planos a partir de z=606, con origen
    # (540, 300). El recorte interno empieza en el punto (564, 344).
    bruto = Path(__file__).resolve().parent / "z606.raw"
    if bruto.is_file():
        bloque = np.fromfile(bruto, "<f4").reshape(4, 900, 900)
        senal = -1000. * bloque[1:3, 44:876, 24:856]
        medias = senal.reshape(2, ancho, 2, ancho, 2).mean((0, 2, 4))
        reconstruida = np.clip(np.rint((medias - 2.19) * 212.), 0, 255).astype("u1")
        np.testing.assert_array_equal(reconstruida, grises[k])
        print(f"Planos 607 y 608 del RAW. Coinciden los {reconstruida.size} píxeles del corte 45.")
    else:
        print("Bloque RAW opcional ausente. Se comprueban el archivo ACN1, la máscara y la superficie.")
    mascara = mascaras[k]
    assert not mascara[81, 66]
    assert np.all(mascaras[k:, 70, 39]) and np.all(mascaras[k:, 126, 124])
    assert np.all(mascara[86:88, col]) and not np.any(mascara[88:111, col])
    assert np.all(mascara[111:118, col]) and not np.any(mascara[118:136, col])
    for fila, esperado in [(luz, 84.25), (110, 83.25), (tejido, 197.75)]:
        muestra = grises[k, 2*fila:2*fila+2, 2*col:2*col+2]
        assert muestra.mean() == esperado
        print(f"Fila {fila} | gris {muestra.ravel().tolist()} | media {muestra.mean()} | máscara {mascara[fila, col]}")

    # Identificar los triángulos sin dar por supuesta la cara seleccionada.
    xy = (np.array([col, k]) - [(lado-1)/2, (n-1)/2]) * 2.6
    triangulos = vertices[indices, :3].astype("f8")
    candidatos = ((triangulos[:, :, :2].min(1) <= xy) & (xy <= triangulos[:, :, :2].max(1))).all(1)
    cruces = []
    for cara in np.flatnonzero(candidatos):
        a = triangulos[cara]
        matriz = np.vstack([a[:, :2].T, np.ones(3)])
        if abs(np.linalg.det(matriz)) < 1e-10:
            continue
        pesos = np.linalg.solve(matriz, [*xy, 1.])
        if pesos.min() < 0.:
            continue
        xyz = pesos @ a
        fila = (lado-1)/2 - xyz[2]/2.6
        if 85 < fila < 118:
            cruces.append((fila, int(cara), xyz))
    cruces.sort()
    assert len(cruces) == 4
    for fila, cara, xyz in cruces:
        print(f"Cara {cara} | fila {fila:.5f} | XYZ {xyz.round(5).tolist()} µm")
    fila, cara, xyz = cruces[2]
    assert cara == 89063 and abs(fila - (tejido - .5)) < .5
    np.testing.assert_allclose(xyz, [-94.9, 32.5, -18.9365633], atol=1e-6)
    for r in range(85, 119):
        dentro = sum(fr < r for fr, _, _ in cruces) % 2
        assert dentro == mascara[r, col]
    print(f"Distancia entre borde de máscara y superficie {(fila - (tejido - .5))*2.6:.5f} µm.")
    print("Coincidencia en los 34 centros de la columna estudiada.")


if __name__ == "__main__":
    predeterminado = Path(__file__).resolve().parents[3] / "Content/Datos/Astra/microtomografia.astra"
    verificar(Path(sys.argv[1]) if len(sys.argv) > 1 else predeterminado)
