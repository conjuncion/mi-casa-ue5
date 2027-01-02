"""Baja de Poly Haven (CC0) las cosas de los vecinos y las deja en /Game/MiCasa/Cosas. No toca el mapa."""
import os
import sys
from pathlib import Path

import unreal

RAIZ = os.path.abspath(unreal.SystemLibrary.get_project_directory())
sys.path.insert(0, os.path.join(RAIZ, "Tools"))
import bajar_polyhaven as PH  # noqa: E402

# nombre que usa el juego -> modelo de Poly Haven
COSAS = {"anteojos": "round_spectacles", "encendedor": "vintage_lighter", "reloj": "pocket_watch"}
EAL = unreal.EditorAssetLibrary


def todo():
    r = {}
    base = Path(RAIZ) / "Saved/Claude/fuente"
    for nombre, clave in COSAS.items():
        destino = f"/Game/MiCasa/Cosas/SM_{nombre}"
        if EAL.does_asset_exist(destino):
            continue
        try:
            PH.modelo(base, clave, "1k")
            t = unreal.AssetImportTask()
            t.filename = str(base / "modelos" / clave / f"{clave}.gltf")
            t.destination_path = f"/Game/ThirdParty/PolyHaven/{clave}"
            t.automated = True
            t.save = True
            unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
            mallas = [a for a in EAL.list_assets(t.destination_path, recursive=True)
                      if isinstance(unreal.load_asset(a), unreal.StaticMesh)]
            r[nombre] = bool(mallas and EAL.duplicate_asset(mallas[0].split(".")[0], destino))
            EAL.save_asset(destino)
        except Exception as e:  # noqa: BLE001 - si una falla queda la forma provisoria
            r[nombre] = repr(e)[:200]
    return r
