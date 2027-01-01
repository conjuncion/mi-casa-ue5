#!/usr/bin/env python3
"""Controles del repo. Corre igual en tu compu que en el CI: python Tools/verificar_repo.py"""
from __future__ import annotations

import json
import re
import subprocess
import sys
from pathlib import Path

MB = 1024 * 1024
MAX_SIN_LFS = 1 * MB
MAX_ARCHIVO_LFS = 2000 * MB  # tope por archivo en cuentas gratuitas: 2 GB
AVISO_LFS_TOTAL = 8 * 1024 * MB  # avisa antes de los 10 GiB gratuitos
MAX_RUTA = 180  # margen para el límite de 260 de Windows

GENERADAS = {"Binaries", "Intermediate", "Saved", "DerivedDataCache"}
SEMVER = re.compile(r"^(0|[1-9]\d*)\.(0|[1-9]\d*)\.(0|[1-9]\d*)(-[0-9A-Za-z.-]+)?$")
PUNTERO = b"version https://git-lfs.github.com/spec/v1\n"
PREFIJOS = (
    "ABP_ AM_ AS_ BB_ BP_ BPI_ BS_ BT_ CR_ CUE_ CURVE_ DA_ DT_ E_ F_ FONT_ GA_ GE_ IA_ IMC_ L_ LS_ LUT_ M_ MF_ "
    "MI_ MPC_ MS_ MT_ NS_ NE_ PHYS_ PP_ RT_ SA_ SC_ SK_ SKEL_ SM_ ST_ SW_ T_ WBP_"
).split()


def git(*args: str, entrada: bytes | None = None) -> bytes:
    return subprocess.run(["git", *args], input=entrada, stdout=subprocess.PIPE, check=True).stdout


def archivos() -> list[tuple[str, str]]:
    """(blob, ruta) de lo que está en el índice."""
    salida = []
    for linea in git("ls-files", "-s", "-z").split(b"\0"):
        if linea:
            datos, ruta = linea.decode().split("\t", 1)
            salida.append((datos.split()[1], ruta))
    return salida


def con_lfs(rutas: list[str]) -> set[str]:
    if not rutas:
        return set()
    partes = git("check-attr", "--cached", "--stdin", "-z", "filter", entrada="\0".join(rutas).encode()).split(b"\0")
    return {partes[i].decode() for i in range(0, len(partes) - 2, 3) if partes[i + 2] == b"lfs"}


def tamano_puntero(datos: bytes) -> int | None:
    if not datos.startswith(PUNTERO):
        return None
    hallado = re.search(rb"^size (\d+)$", datos, re.M)
    return int(hallado.group(1)) if hallado else None


def error_de_nombre(ruta: str) -> str | None:
    p = Path(ruta)
    if p.suffix not in {".uasset", ".umap"} or not ruta.startswith("Content/MiCasa/"):
        return None
    if re.search(r"[^A-Za-z0-9_/.]", ruta):
        return f"{ruta}: usá solo letras sin acento, números y guión bajo"
    if p.suffix == ".umap":
        return None if p.stem.startswith("L_") else f"{ruta}: los mapas empiezan con L_"
    if not any(p.stem.startswith(x) for x in PREFIJOS):
        return f"{ruta}: falta el prefijo del tipo de asset (ver docs/NOMBRES.md)"
    return None


def revisar(raiz: Path) -> tuple[list[str], list[str]]:
    errores: list[str] = []
    avisos: list[str] = []
    lista = archivos()
    rutas = [r for _, r in lista]
    lfs = con_lfs(rutas)
    total = 0
    vistos: dict[str, str] = {}
    inventario = (raiz / "docs/ASSETS.md").read_text(encoding="utf-8")

    for blob, ruta in lista:
        partes = ruta.split("/")
        if GENERADAS & set(partes[:-1]):
            errores.append(f"{ruta}: carpeta generada por Unreal, no se sube")
        if len(ruta) > MAX_RUTA:
            errores.append(f"{ruta}: ruta de {len(ruta)} caracteres, Windows puede fallar")
        otro = vistos.setdefault(ruta.lower(), ruta)
        if otro != ruta:
            errores.append(f"{ruta}: choca con {otro} en Windows (solo cambia la mayúscula)")
        if problema := error_de_nombre(ruta):
            errores.append(problema)
        if ruta.startswith("Content/ThirdParty/") and len(partes) > 3 and f"`{partes[2]}`" not in inventario:
            errores.append(f"{ruta}: el paquete {partes[2]} no figura en docs/ASSETS.md")

        peso = int(git("cat-file", "-s", blob))
        if ruta in lfs:
            real = tamano_puntero(git("cat-file", "blob", blob)) if peso < 1024 else None
            if real is None:
                errores.append(f"{ruta}: tenía que subirse con Git LFS (git lfs install y volvé a agregarlo)")
            else:
                total += real
                if real > MAX_ARCHIVO_LFS:
                    errores.append(f"{ruta}: {real / MB:.0f} MB, pasa el tope gratuito por archivo")
        elif peso > MAX_SIN_LFS:
            errores.append(f"{ruta}: {peso / MB:.1f} MB sin LFS, agregá la extensión a .gitattributes")

    if total > AVISO_LFS_TOTAL:
        avisos.append(f"LFS: {total / MB / 1024:.1f} GiB en uso, el plan gratuito llega a 10 GiB")

    version = (raiz / "VERSION").read_text(encoding="utf-8").strip()
    if not SEMVER.match(version):
        errores.append(f"VERSION: '{version}' no es una versión válida (ej: 0.2.0)")
    juego = (raiz / "Config/DefaultGame.ini").read_text(encoding="utf-8")
    if f"ProjectVersion={version}\n" not in juego:
        errores.append("Config/DefaultGame.ini: ProjectVersion no coincide con VERSION")
    try:
        proyecto = json.loads((raiz / "MiCasa.uproject").read_text(encoding="utf-8"))
        for modulo in proyecto["Modules"]:
            if not (raiz / "Source" / modulo["Name"] / f"{modulo['Name']}.Build.cs").exists():
                errores.append(f"MiCasa.uproject: falta el código del módulo {modulo['Name']}")
        if not re.fullmatch(r"5\.\d+", proyecto["EngineAssociation"]):
            errores.append("MiCasa.uproject: EngineAssociation tiene que ser una versión oficial, tipo 5.9")
    except (json.JSONDecodeError, KeyError) as e:
        errores.append(f"MiCasa.uproject: inválido ({e})")
    return errores, avisos


def main() -> int:
    raiz = Path(git("rev-parse", "--show-toplevel").decode().strip())
    errores, avisos = revisar(raiz)
    for a in avisos:
        print(f"::warning::{a}")
    for e in errores:
        print(f"::error::{e}")
    print(f"{len(errores)} errores, {len(avisos)} avisos")
    return 1 if errores else 0


if __name__ == "__main__":
    sys.exit(main())
