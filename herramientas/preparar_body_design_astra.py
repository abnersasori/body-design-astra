#!/usr/bin/env python3
"""
Descarga, verifica criptograficamente por SHA-256 y descomprime todos los paquetes publicos
de Body Design ASTRA (abnersasori/body-design-astra, Release v1.0.0) SIN requerir token ni cuenta,
reensambla archivos grandes divididos en bloques (.pak), despliega Coordinacion/ (motor Python + ONNX + SQLite)
tanto en la raiz del proyecto como en el ejecutable empaquetado DirectX 12, y ajusta rutas locales.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import shutil
import subprocess
import sys
import urllib.request
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MANIFEST = ROOT / "ASSETS_MANIFEST.json"


def lp(p: Path | str) -> str:
    s = os.path.abspath(str(p))
    if os.name == "nt" and not s.startswith("\\\\?\\"):
        return "\\\\?\\" + s
    return s


def sha256_file(p: Path) -> str:
    h = hashlib.sha256()
    with open(lp(p), "rb") as f:
        while b := f.read(8 * 1024 * 1024):
            h.update(b)
    return h.hexdigest()


def download_file(url: str, dest: Path, expected_bytes: int):
    print(f"  Descargando {dest.name} ({expected_bytes / (1024*1024):.1f} MB)...")
    req = urllib.request.Request(url, headers={"User-Agent": "body-design-astra-installer"})
    tmp = dest.with_suffix(".part")
    with urllib.request.urlopen(req, timeout=1800) as resp, open(lp(tmp), "wb") as out:
        done = 0
        while chunk := resp.read(4 * 1024 * 1024):
            out.write(chunk)
            done += len(chunk)
            pct = (done * 100.0 / expected_bytes) if expected_bytes else 0
            print(f"\r    {done / (1024*1024):7.1f} / {expected_bytes / (1024*1024):7.1f} MB ({pct:5.1f}%)", end="", flush=True)
    print()
    if os.path.exists(lp(dest)):
        os.remove(lp(dest))
    os.replace(lp(tmp), lp(dest))


def reensamblar_archivos_fragmentados(chunked_specs: list[dict]):
    for spec in chunked_specs:
        target = ROOT / spec["target_file"]
        if os.path.isfile(lp(target)) and os.stat(lp(target)).st_size == spec["target_bytes"]:
            for ch_rel in spec["chunks"]:
                ch_p = ROOT / ch_rel
                if os.path.isfile(lp(ch_p)):
                    os.remove(lp(ch_p))
            continue

        chunks = [ROOT / c for c in spec["chunks"]]
        if not all(os.path.isfile(lp(c)) for c in chunks):
            continue

        print(f"  Reensamblando {spec['target_file']} ({spec['target_bytes'] / (1024*1024):.1f} MB)...")
        os.makedirs(lp(target.parent), exist_ok=True)
        tmp_out = target.with_suffix(target.suffix + ".assembling")
        h = hashlib.sha256()
        written = 0
        with open(lp(tmp_out), "wb") as out_f:
            for c in chunks:
                with open(lp(c), "rb") as in_f:
                    while buf := in_f.read(8 * 1024 * 1024):
                        out_f.write(buf)
                        h.update(buf)
                        written += len(buf)
        got_sha = h.hexdigest()
        if written != spec["target_bytes"] or got_sha != spec["target_sha256"]:
            if os.path.exists(lp(tmp_out)):
                os.remove(lp(tmp_out))
            raise RuntimeError(
                f"Error al reensamblar {spec['target_file']}: SHA esperado {spec['target_sha256']}, obtenido {got_sha}"
            )
        if os.path.exists(lp(target)):
            os.remove(lp(target))
        os.replace(lp(tmp_out), lp(target))
        for c in chunks:
            if os.path.exists(lp(c)):
                os.remove(lp(c))
        print(f"  [OK] {spec['target_file']} verificado por SHA-256.")


def sincronizar_coordinacion_en_ejecutable():
    origen = ROOT / "Coordinacion"
    catalogo = origen / "distribucion_cardio.json"
    app_dir = ROOT / "Salida_Astra3" / "Windows" / "AnatomyAstra"
    destino = app_dir / "Coordinacion"
    if not os.path.isfile(lp(catalogo)) or not os.path.isdir(lp(app_dir)):
        return
    info = json.loads(Path(lp(catalogo)).read_text("utf-8"))
    copiados = 0
    for item in info.get("archivos_detalle", []):
        rel = item["ruta"]
        src_f = origen / rel
        dst_f = destino / rel
        if not os.path.isfile(lp(src_f)):
            continue
        if not os.path.isfile(lp(dst_f)) or os.stat(lp(dst_f)).st_size != os.stat(lp(src_f)).st_size:
            os.makedirs(lp(dst_f.parent), exist_ok=True)
            shutil.copy2(lp(src_f), lp(dst_f))
            copiados += 1
    cat_dst = destino / "distribucion_cardio.json"
    if not os.path.isfile(lp(cat_dst)) or os.stat(lp(cat_dst)).st_size != os.stat(lp(catalogo)).st_size:
        os.makedirs(lp(destino), exist_ok=True)
        shutil.copy2(lp(catalogo), lp(cat_dst))
    if copiados:
        print(f"  [OK] Motor Coordinacion sincronizado en Salida_Astra3 ({copiados} archivos).")


def ajustar_rutas_locales():
    raiz = ROOT.as_posix()
    ue_default = os.environ.get("ASTRA_UE") or os.environ.get("UE_5_9_ROOT") or "C:/Program Files/Epic Games/UE_5.9"
    ue_default = ue_default.replace("\\", "/")
    home = Path.home().as_posix()
    exts = {".py", ".sh", ".bat", ".ps1", ".mjs", ".json", ".md"}
    ajustados = 0
    for sub in ("Guiones", "Caminar", "Documentacion"):
        sp = ROOT / sub
        if not os.path.isdir(lp(sp)):
            continue
        for cur, _, files in os.walk(lp(sp)):
            cp = Path(cur.replace("\\\\?\\", ""))
            for fn in files:
                f = cp / fn
                if f.suffix.lower() in exts and os.stat(lp(f)).st_size < 2_000_000:
                    try:
                        txt = Path(lp(f)).read_text("utf-8")
                    except UnicodeDecodeError:
                        continue
                    nuevo = (
                        txt.replace("@BODY_DESIGN_ASTRA_ROOT@", raiz)
                           .replace("@BODY_DESIGN_ROOT@", raiz)
                           .replace("@UE_5_9_ROOT@", ue_default)
                           .replace("@USER_HOME@", home)
                    )
                    if nuevo != txt:
                        Path(lp(f)).write_text(nuevo, "utf-8")
                        ajustados += 1
    if ajustados:
        print(f"  [OK] {ajustados} archivos ajustados a la ruta local {raiz}")


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--desde", type=Path, help="Carpeta local con los .zip descargados para instalar sin Internet")
    ap.add_argument("--verificar", action="store_true", help="Solo comprobar estado de instalacion de paquetes")
    ap.add_argument("--solo-app", action="store_true", help="Descargar solo el ejecutable Win64 DirectX 12 y su motor Coordinacion")
    ap.add_argument("--instalar-dependencias", action="store_true", help="Instalar tambien requirements.txt en el Python del sistema")
    opt = ap.parse_args()

    doc = json.loads(MANIFEST.read_text("utf-8"))
    repo_full = doc["repository"]
    tag = doc["release_tag"]
    packs = doc["packages"]
    chunked_specs = doc.get("chunked_files", [])

    # Mapa de archivos finales fragmentados ya ensamblados
    chunk_owner_ready = set()
    for spec in chunked_specs:
        t_p = ROOT / spec["target_file"]
        if os.path.isfile(lp(t_p)) and os.stat(lp(t_p)).st_size == spec["target_bytes"]:
            for ch_rel in spec["chunks"]:
                chunk_owner_ready.add(ch_rel)

    cache_dir = opt.desde if opt.desde else (ROOT / ".cache_body_design_astra_release")
    if not opt.desde and not opt.verificar:
        os.makedirs(lp(cache_dir), exist_ok=True)

    pendientes = 0
    for pack in packs:
        zname = pack["zip_name"]
        if opt.solo_app and not (
            zname.startswith("body-design-astra-win64-app") or zname.startswith("body-design-astra-dependencias")
        ):
            continue

        chk_rel = pack["check_file"]
        marker = ROOT / chk_rel
        already = (chk_rel in chunk_owner_ready) or (
            os.path.isfile(lp(marker)) and os.stat(lp(marker)).st_size == pack["check_size"]
        )
        if already:
            print(f"[OK] Paquete ya instalado: {zname}")
            continue

        if opt.verificar:
            print(f"[PENDIENTE] Falta instalar: {zname} ({chk_rel})")
            pendientes += 1
            continue

        zpath = cache_dir / zname
        need_dl = True
        if os.path.isfile(lp(zpath)) and os.stat(lp(zpath)).st_size == pack["zip_bytes"]:
            if sha256_file(zpath) == pack["zip_sha256"]:
                need_dl = False
        if need_dl:
            if opt.desde:
                raise FileNotFoundError(f"No se encontro {zpath} valido en --desde {opt.desde}")
            url = f"https://github.com/{repo_full}/releases/download/{tag}/{zname}"
            download_file(url, zpath, pack["zip_bytes"])

        got_sha = sha256_file(zpath)
        if got_sha != pack["zip_sha256"]:
            raise RuntimeError(f"SHA-256 invalido en {zname}: esperado {pack['zip_sha256']}, obtenido {got_sha}")

        print(f"  Extrayendo {zname}...")
        with zipfile.ZipFile(lp(zpath), "r") as zf:
            for member in zf.infolist():
                out_p = ROOT / member.filename
                if member.is_dir():
                    os.makedirs(lp(out_p), exist_ok=True)
                else:
                    os.makedirs(lp(out_p.parent), exist_ok=True)
                    with zf.open(member, "r") as src_f, open(lp(out_p), "wb") as dst_f:
                        shutil.copyfileobj(src_f, dst_f, length=4 * 1024 * 1024)

        if not opt.desde and os.path.isfile(lp(zpath)):
            os.remove(lp(zpath))

    if opt.verificar:
        return 1 if pendientes else 0

    reensamblar_archivos_fragmentados(chunked_specs)
    sincronizar_coordinacion_en_ejecutable()
    ajustar_rutas_locales()

    if not opt.desde and os.path.isdir(lp(cache_dir)):
        shutil.rmtree(lp(cache_dir), ignore_errors=True)

    if opt.instalar_dependencias:
        req = ROOT / "requirements.txt"
        if os.path.isfile(lp(req)):
            print("\n[DEPS] Instalando paquetes de requirements.txt...")
            subprocess.run([sys.executable, "-m", "pip", "install", "-r", str(req)], check=True)

    print("\n[LISTO] Body Design ASTRA preparado al 100%.")
    print("  - Abrir aplicacion DirectX 12:  Abrir_Body_Design_ASTRA.cmd")
    print("  - Abrir proyecto Unreal 5.9:    Abrir_Proyecto_Unreal.cmd")
    print("  - Videos Operacion de Bypass:   Videos\\Bypass_Coronario\\")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
