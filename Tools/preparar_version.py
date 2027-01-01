#!/usr/bin/env python3
"""Prepara una versión: python Tools/preparar_version.py 0.2.0

Cambia VERSION, DefaultGame.ini y CHANGELOG.md. No hace commit ni tag: eso va por pull request.
Con --notas imprime los cambios de una versión (lo usa el CI para publicar).
"""
from __future__ import annotations

import datetime
import re
import sys
from pathlib import Path

from verificar_repo import SEMVER

RAIZ = Path(__file__).resolve().parent.parent
PENDIENTE = "## [Sin publicar]"


def clave(v: str) -> tuple:
    nucleo, _, previa = v.partition("-")
    ids = tuple((0, int(x), "") if x.isdigit() else (1, 0, x) for x in previa.split(".")) if previa else ()
    return (*map(int, nucleo.split(".")), not previa, ids)


def notas(texto: str, version: str) -> str:
    m = re.search(rf"^## \[{re.escape(version)}\][^\n]*\n(.*?)(?=^## \[|\Z)", texto, re.M | re.S)
    return m.group(1).strip() if m else ""


def cerrar(texto: str, version: str, fecha: str) -> str:
    if PENDIENTE not in texto:
        raise ValueError(f"CHANGELOG.md no tiene la sección '{PENDIENTE}'")
    if not notas(texto, "Sin publicar"):
        raise ValueError("No hay cambios anotados en 'Sin publicar'")
    return texto.replace(PENDIENTE, f"{PENDIENTE}\n\n## [{version}] - {fecha}", 1)


def main(args: list[str]) -> int:
    registro = RAIZ / "CHANGELOG.md"
    texto = registro.read_text(encoding="utf-8")
    if len(args) == 2 and args[0] == "--notas":
        contenido = notas(texto, args[1])
        print(contenido)
        return 0 if contenido else 1
    if len(args) != 1 or not SEMVER.match(args[0]):
        print(__doc__)
        return 2
    nueva = args[0]
    actual = (RAIZ / "VERSION").read_text(encoding="utf-8").strip()
    publicada = bool(notas(texto, actual))
    if clave(nueva) < clave(actual) or (nueva == actual and publicada):
        print(f"La versión nueva tiene que ser mayor que {actual}")
        return 1
    try:
        cerrado = cerrar(texto, nueva, datetime.date.today().isoformat())
    except ValueError as e:
        print(e)
        return 1
    registro.write_text(cerrado, encoding="utf-8")
    (RAIZ / "VERSION").write_text(nueva + "\n", encoding="utf-8")
    juego = RAIZ / "Config/DefaultGame.ini"
    juego.write_text(
        re.sub(r"^ProjectVersion=.*$", f"ProjectVersion={nueva}", juego.read_text(encoding="utf-8"), flags=re.M),
        encoding="utf-8",
    )
    print(f"Listo: {actual} -> {nueva}. Abrí un PR titulado 'chore: versión {nueva}' y, ya fusionado, creá el tag v{nueva}.")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
