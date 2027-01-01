#!/usr/bin/env python3
"""Valida el título del PR, que termina siendo el commit en main. Lo lee de la variable TITULO."""
import os
import re
import sys

TIPOS = "feat fix perf refactor art audio level docs test build ci chore revert".split()
FORMA = re.compile(rf"^({'|'.join(TIPOS)})(\([a-z0-9-]+\))?!?: \S.*$")


def valido(titulo: str) -> bool:
    return bool(FORMA.match(titulo)) and len(titulo) <= 100


if __name__ == "__main__":
    if not valido(os.environ.get("TITULO", "")):
        print("::error::El título tiene que ser 'tipo(zona): qué cambia', hasta 100 letras. Ej: feat(puertas): abrir con llave")
        print("Tipos:", ", ".join(TIPOS))
        sys.exit(1)
