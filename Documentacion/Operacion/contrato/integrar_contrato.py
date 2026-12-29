"""Integra únicamente los archivos del contrato verificado en una carpeta indicada."""
from __future__ import annotations

import argparse
import sys
from pathlib import Path

sys.dont_write_bytecode = True
import generar as g

ARCHIVOS = (
    "generar.py", "calculo_docente.py", "practica_docente.py", "vinculo_docente.py",
    "abdomen_docente.py", "pruebas_abdomen.py", "lectura_docente.py", "casos_docente.py",
    "comparacion_docente.py", "pruebas_comparacion.py",
    "contrato.schema.json", "LEEME.md", "pruebas.py", "comprobar_cpp.py",
    "integrar_contrato.py", "pasos.json"
)


def integrar(destino, analizar=False):
    """Compara el paquete completo antes de escribir y deja intactos los demás documentos."""
    ruta = Path(destino)
    if ruta.is_symlink() or (ruta.exists() and not ruta.is_dir()):
        raise ValueError("Se necesita una carpeta de destino sin enlaces")
    ruta = ruta.resolve()
    manifiesto = ruta / "pasos.json"
    cambios = {}
    for nombre in ARCHIVOS:
        archivo = ruta / nombre
        if archivo.is_symlink() or (archivo.exists() and not archivo.is_file()):
            raise ValueError("Entrada no regular en el destino " + nombre)
        b = (g.AQUI / nombre).read_bytes()
        if not archivo.is_file() or archivo.read_bytes() != b:
            cambios[nombre] = b
    if any((ruta / k).exists() for k in cambios):
        if not manifiesto.is_file() or g.leer(manifiesto).get("procedimiento") != "bypass":
            raise ValueError("El destino contiene documentos ajenos al contrato del bypass")
    if not analizar and cambios:
        ruta.mkdir(parents=True, exist_ok=True)
        for nombre, datos in cambios.items():
            (ruta / nombre).write_bytes(datos)
    return list(cambios)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("destino", type=Path, help="Carpeta final del contrato")
    parser.add_argument("--analizar", action="store_true", help="Verifica y enumera cambios sin escribir")
    args = parser.parse_args()
    try:
        g.comprobar(g.serializar(g.preparar()) == g.DESTINO.read_text("utf8"),
                    "Regenerá pasos.json antes de integrar")
        cambios = integrar(args.destino, args.analizar)
        print("Análisis" if args.analizar else "Integración", "·", ", ".join(cambios) or "sin cambios")
    except (ValueError, KeyError, OSError, AssertionError) as error:
        parser.exit(1, f"Contrato sin integrar. {error}\n")


if __name__ == "__main__":
    main()
