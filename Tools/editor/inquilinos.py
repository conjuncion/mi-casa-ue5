"""Los cinco cuerpos de los jugadores (Microsoft Rocketbox, MIT), sobre el esqueleto de Ernesto. No toca el mapa."""
import os

import unreal

import cuadra
import ernesto as E

ANIM = ("walk_neutral_01", "run_neutral_01", "crouch_idle", "sit_chair_breathe_01")


def todo():
    sk = unreal.load_asset(f"{E.D}/SK_Ernesto").skeleton
    r = {}
    for k in ANIM:
        if E.EAL.does_asset_exist(f"{E.D}/AS_{k}"):
            continue
        if not os.path.exists(f"{E.F}/AS_{k}.fbx"):
            r[k] = "falta el archivo"
            continue
        o = unreal.FbxImportUI()
        o.set_editor_properties({"import_mesh": False, "import_as_skeletal": True, "import_animations": True, "import_materials": False, "import_textures": False,
                                 "mesh_type_to_import": unreal.FBXImportType.FBXIT_ANIMATION, "skeleton": sk})
        r[k] = bool(E.tarea(f"AS_{k}.fbx", f"AS_{k}", o))
    for i in range(1, 6):
        r[f"Inquilino{i}"] = bool(cuadra.cuerpo(f"Inquilino{i}"))
    return r
