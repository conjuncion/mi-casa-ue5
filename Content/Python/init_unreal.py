"""Al abrir el editor corre una sola vez lo que quedó anotado en Saved/Claude/pendiente.txt: un módulo de Tools/editor por línea."""
import importlib
import os
import sys
import traceback

import unreal

_raiz = os.path.abspath(unreal.SystemLibrary.get_project_directory())
_lista = os.path.join(_raiz, "Saved/Claude/pendiente.txt")
_mapa = "/Game/MiCasa/Mapas/L_Casa"
_cuenta = {"t": 0.0}


def _hacer(dt):
    _cuenta["t"] += dt
    if _cuenta["t"] < 12:
        return
    # Con el juego en Play no se puede importar ni tocar el mapa: espera a que se corte.
    if unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world():
        _cuenta["t"] = 0
        return
    unreal.unregister_slate_post_tick_callback(_cuenta["h"])
    sys.path.insert(0, os.path.join(_raiz, "Tools/editor"))
    niv = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    lineas = open(_lista, encoding="utf-8").read().split()
    os.replace(_lista, _lista + ".hecho")
    with open(_lista + ".log", "w", encoding="utf-8") as s:
        try:
            if unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world().get_path_name().split(".")[0] != _mapa:
                niv.load_level(_mapa)
            for n in lineas:
                try:
                    s.write(f"{n}: {importlib.import_module(n).todo()}\n")
                except Exception:  # noqa: BLE001 - que uno falle no frena a los demás
                    s.write(f"{n}: {traceback.format_exc()}\n")
            niv.save_current_level()
        except Exception:  # noqa: BLE001
            s.write(traceback.format_exc())


if os.path.exists(_lista):
    _cuenta["h"] = unreal.register_slate_post_tick_callback(_hacer)
