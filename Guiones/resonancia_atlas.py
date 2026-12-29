"""Reconstrucción de un par de resonancias reales para Anatomy Astra.

Ejemplo desde la raíz del proyecto:
  python Guiones/resonancia_atlas.py --cache C:/ruta/a/un/directorio/de/trabajo
Se necesitan NumPy, NiBabel, SciPy, scikit-image y manifold3d. Solo usa CPU.
Las tres entradas de OpenNeuro son derivadas, sin rostro, y se verifican
antes de leerlas. El juego no consulta la red ni requiere Python.
"""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import struct
from urllib.request import urlopen

import manifold3d
import nibabel as nib
import numpy as np
from scipy import ndimage as ndi
from skimage.measure import marching_cubes


ROOT = Path(__file__).resolve().parents[1]
BUCKET = "https://s3.amazonaws.com/openneuro.org/ds007045/derivatives/"
PRE = "processing_MNI152_skull-stripped_N4/" * 2 + "sub-BA2/sub-BA2_"
SOURCES = {
    "T1ce": (PRE + "t1ce_MNI152_brain_n4.nii.gz",
             "f47086bbe3664c77167f3eaa5082eb915a66688bd8d8270ca5695867d257cd32"),
    "FLAIR": (PRE + "flair_MNI152_brain_n4.nii.gz",
              "6929f6e41424bf8e9765a82b7ec77d8815f59c7c66af1116b9d106a71e7feb05"),
    "etiquetas": ("segmentation/sub-BA2/sub-BA2_MNI152_tumor-mask.nii.gz",
                  "63c2814a167bc9d64813a13da1d2c7279717b23868d8dc37699d8cd228843170"),
}
SHAPE = (182, 218, 182)
# En esta serie X crece hacia la izquierda anatómica, Y hacia delante y Z hacia arriba.
# Conservar LAS facilita comparar el eje del modelo con la presentación radiológica.
AFFINE = np.array([[-1., 0, 0, 90], [0, 1., 0, -126], [0, 0, 1., -72], [0, 0, 0, 1.]])
MAGIC = 0x41524D31


def obtener(cache: Path, key: str) -> np.ndarray:
    rel, checksum = SOURCES[key]
    local = cache / Path(rel).name
    if local.exists():
        blob = local.read_bytes()
    else:
        with urlopen(BUCKET + rel, timeout=120) as remote:
            blob = remote.read(12_000_000)
    if hashlib.sha256(blob).hexdigest() != checksum:
        raise ValueError(f"{key}: el fichero difiere del estudiado en la versión 3.0.0")
    if not local.exists():
        local.write_bytes(blob)
    volume = nib.load(local)
    if (volume.shape != SHAPE or volume.header.get_xyzt_units()[0] != "mm"
            or not np.allclose(volume.affine, AFFINE, rtol=0., atol=1.e-6)):
        raise ValueError(f"{key}: dimensiones, unidades o transformación inesperadas")
    data = volume.get_fdata(dtype=np.float32)
    if not np.isfinite(data).all() or data.min() < 0:
        raise ValueError(f"{key}: datos no válidos")
    return data


def gris(im: np.ndarray, low: int, high: int) -> np.ndarray:
    """Una ventana fija por serie para poder comparar los cortes entre sí."""
    g = np.clip((im - low) * (235. / (high - low)), 0., 235.)
    return np.where(im > 0, np.rint(g + 20.), 0).astype(np.uint8)


def superficie(f, nombre, binary, sigma, tolerance):
    """Suavizar solo la superficie ilustrativa. El recuento usa la máscara intacta."""
    softened = ndi.gaussian_filter(binary.astype(np.float32), sigma)
    points, faces, _, _ = marching_cubes(softened, 0.5, allow_degenerate=False,
                                          gradient_direction="ascent")
    solid = manifold3d.Manifold(manifold3d.Mesh(
        np.ascontiguousarray(points), np.ascontiguousarray(faces, dtype=np.uint32)))
    if solid.status() != manifold3d.Error.NoError:
        raise ValueError(f"{nombre}: malla original abierta o degenerada")
    obj = solid.simplify(tolerance)
    if obj.status() != manifold3d.Error.NoError:
        raise ValueError(f"{nombre}: simplificación inválida")
    mesh = obj.to_mesh()
    verts = np.ascontiguousarray(mesh.vert_properties[:, :3], dtype="<f4")
    tris = np.ascontiguousarray(mesh.tri_verts, dtype="<i4")
    # Verificar la malla final ya cuantizada, incluida la orientación de los triángulos.
    a, b, c = verts.astype(np.float64)[tris].transpose(1, 0, 2)
    signed_mm3 = float(np.einsum("ij,ij->", a, np.cross(b, c)) / 6.)
    count = int(binary.sum())
    delta = 100 * (signed_mm3 / count - 1.)
    edges = np.concatenate([tris[:, [0, 1]], tris[:, [1, 2]], tris[:, [2, 0]]])
    directed = edges[:, 0].astype(np.int64) * len(verts) + edges[:, 1]
    reversed_edges = edges[:, 1].astype(np.int64) * len(verts) + edges[:, 0]
    if (abs(delta) > 1. or len(np.unique(directed)) != len(directed) or
            not np.array_equal(np.sort(directed), np.sort(reversed_edges))):
        raise ValueError(f"{nombre}: revisar orientación, aristas o volumen")
    f.write(struct.pack("<ii", len(verts), len(tris)))
    f.write(verts.tobytes())
    f.write(tris.tobytes())
    return dict(superficie=nombre, vertices=len(verts), triangulos=len(tris),
                sigma_mm=sigma, tolerancia_local_mm=tolerance,
                ml_voxeles=count / 1000, ml_malla=round(signed_mm3 / 1000, 4),
                diferencia_porcentual=round(delta, 4))


def generar(cache: Path, out: Path):
    cache.mkdir(parents=True, exist_ok=True)
    out.mkdir(parents=True, exist_ok=True)
    t1, flair, labels = (obtener(cache, k) for k in SOURCES)
    if not np.array_equal(np.unique(labels), [0, 1, 2, 3]):
        raise ValueError("Las etiquetas no son las de la edición estudiada")
    retained = t1 > 0
    marked = labels > 0
    if np.any(marked & ~retained) or not np.array_equal(retained, flair > 0):
        raise ValueError("El soporte de ambas resonancias o el de las etiquetas no coinciden")
    six = ndi.generate_binary_structure(3, 1)
    expanded = ndi.binary_dilation(marked, structure=six, iterations=1)
    planar = ndi.generate_binary_structure(2, 1)[:, :, None]
    edge = marked & ~ndi.binary_erosion(marked, structure=planar)
    flags = (marked.astype(np.uint8) + 2 * (expanded & ~marked).astype(np.uint8)
             + 4 * edge.astype(np.uint8))
    counts = marked.sum(axis=(0, 1))
    nonzero = np.flatnonzero(retained.any(axis=(0, 1)))
    first, last = int(nonzero[0]), int(nonzero[-1])
    focus = int(counts.argmax())
    original, extended = int(marked.sum()), int(expanded.sum())
    if (int(retained.sum()), original, extended, focus, first, last) != (
            1714109, 76549, 86525, 95, 9, 153):
        raise ValueError("El volumen o los niveles discrepan de la narración")
    # Tres octetos por vóxel. Se omiten cortes en blanco, cabeceras, fechas y metadatos.
    filename = out / "resonancia.bin"
    part = filename.with_suffix(".part")
    with part.open("wb") as f:
        f.write(struct.pack("<10i", MAGIC, *SHAPE, first, last, original, extended, focus, 72))
        vox = np.stack((gris(t1, 65, 1150), gris(flair, 230, 1800), flags), axis=-1)
        f.write(np.ascontiguousarray(vox[:, :, first:last+1, :].transpose(2, 1, 0, 3)).tobytes())
        shapes = [
            superficie(f, "Tejido y líquido conservados", retained, .75, .62),
            superficie(f, "Unión revisada", marked, .43, .4),
            superficie(f, "Ensayo de dilatación", expanded, .43, .4),
        ]
    part.replace(filename)
    info = {
        "titulo": "Resonancia cerebral y sensibilidad del volumen segmentado",
        "credito": "Filimonova, E., Leone, A., Carbone, F. et al. Glioblastoma MRI Dataset "
                   "with Standardized Preprocessing, Expert-Validated Segmentation, and MGMT "
                   "Profiling. Scientific Data 13, 1213 (2026).",
        "articulo": "https://doi.org/10.1038/s41597-026-07953-2",
        "datos": "https://doi.org/10.18112/openneuro.ds007045.v3.0.0",
        "licencia_datos": "CC0 1.0 Universal, https://creativecommons.org/publicdomain/zero/1.0/",
        "declaracion": "https://raw.githubusercontent.com/OpenNeuroDatasets/ds007045/main/dataset_description.json",
        "metodo_origen": "https://github.com/OpenNeuroDatasets/ds007045",
        "entradas": {k: {"url": BUCKET + src[0], "sha256": src[1]} for k, src in SOURCES.items()},
        "seleccion": "Un único caso anonimizado. Se usan solo dos derivados sin cráneo ni "
                     "rostro, registrados a MNI152 con corrección N4, y sus etiquetas revisadas. "
                     "No se incorporan imágenes originales de cabeza, fichas ni datos clínicos personales.",
        "coordenadas": "Corte axial visto desde los pies. Izquierda de la imagen = derecha "
                        "anatómica. Parte superior = anterior. La barra del visor representa 20 mm.",
        "datos_dimensiones": SHAPE, "afin_vóxel_a_RAS_mm": AFFINE.tolist(),
        "índices_z_inclusivos": [first, last], "índice_z_de_máxima_área": focus,
        "máxima_área_mm2": int(counts[focus]),
        "presentación": "Luminancia de pantalla de 20 a 255 dentro de la región retenida "
                        "y 0 fuera. Ventanas fijas de [65, 1150] para T1 poscontraste y [230, 1800] "
                        "para FLAIR. Sus intensidades relativas no son unidades de densidad.",
        "segmentación": "Unión de las tres etiquetas positivas publicadas. Las partes pueden "
                        "incluir edema y necrosis. Las fronteras en la imagen se calculan en "
                        "cada plano con cuatro vecinos. La máscara se cuenta antes de simplificar.",
        "ensayo": "Una iteración de dilatación binaria 3D, seis vecinos que comparten cara. "
                   "El color dorado representa los vóxeles añadidos. Es una perturbación "
                   "ilustrativa del contorno, no otro estudio ni un intervalo de confianza.",
        "cambio_relativo_pct": round(100 * (extended / original - 1), 4),
        "superficies": "Isosuperficie de 0,5 con marching cubes y simplificación de la malla. "
                        "La envolvente indica qué conservó la extracción, sin individualizar "
                        "la corteza. Los recuentos de volumen proceden de las máscaras originales "
                        "y del ensayo digital en MNI152. No equivalen a un volumen clínico nativo.",
        "mediciones": shapes, "bytes": filename.stat().st_size,
        "sha256": hashlib.sha256(filename.read_bytes()).hexdigest(),
        "alcance": "Demostración educativa de un estudio único. Sin uso diagnóstico.",
    }
    (out / "fuentes.json").write_text(json.dumps(info, ensure_ascii=False, indent=2) + "\n",
                                      encoding="utf-8")
    print(json.dumps([info["bytes"], shapes, info["cambio_relativo_pct"]], ensure_ascii=False))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cache", type=Path, required=True, help="directorio de trabajo para los NIfTI")
    parser.add_argument("--salida", type=Path, default=ROOT / "Content" / "Datos" / "Astra" / "rm")
    args = parser.parse_args()
    generar(args.cache.resolve(), args.salida.resolve())

