"""Importa los modelos de Poly Haven (CC0) y los coloca. Corre en el editor; importar() es asíncrona."""
import glob
import os

import unreal

RAIZ = os.path.abspath(unreal.SystemLibrary.get_project_directory())
FUENTE = os.path.join(RAIZ, "Saved/Claude/fuente/modelos")
DEST = "/Game/ThirdParty/PolyHaven"
EAL = unreal.EditorAssetLibrary
ACT = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
V, R = unreal.Vector, unreal.Rotator


def ruta(k):
    if k.startswith("sh:"):
        return f"/Game/ThirdParty/SweetHome3D/SH_{k[3:]}/StaticMeshes/SM_{k[3:]}"
    return f"{DEST}/{k}/StaticMeshes/SM_{k}"


async def importar(call_tool, cuantos=12):
    """Importa hasta `cuantos` por llamada. Devuelve (hechos ahora, faltan, fallas)."""
    faltan = [os.path.basename(os.path.dirname(f)) for f in sorted(glob.glob(FUENTE + "/*/*.gltf"))]
    faltan = [k for k in faltan if not EAL.does_asset_exist(ruta(k))]
    fallas = []
    for k in faltan[:cuantos]:
        try:
            await call_tool("EditorToolset.StaticMeshToolset.ImportFile", folderPath=DEST, assetName=f"SM_{k}",
                            sourceFile=f"{FUENTE}/{k}/{k}.gltf", bCombineMeshes=True, bRecomputeNormals=False, bReplaceExisting=True)
            EAL.save_directory(f"{DEST}/{k}")
        except Exception as e:  # noqa: BLE001 - uno que falla no frena al resto
            fallas.append(f"{k}: {str(e)[:160]}")
    return min(cuantos, len(faltan)), max(0, len(faltan) - cuantos), fallas


def medidas(k):
    b = unreal.load_asset(ruta(k)).get_bounding_box()
    return [round(c) for c in (b.max.x - b.min.x, b.max.y - b.min.y, b.max.z - b.min.z)]


def poner(k, x, y, z=0, yaw=0, escala=1.0, carpeta="Muebles", nombre=None, fisico=False, tags=()):
    """Apoya el modelo en z con su centro en (x, y), sin importar dónde tenga el pivote."""
    m = unreal.load_asset(ruta(k))
    if not m:
        unreal.log_warning(f"Falta {k}")
        return None
    e = escala if isinstance(escala, (tuple, list)) else (escala,) * 3
    b = m.get_bounding_box()
    cx, cy = (b.min.x + b.max.x) / 2 * e[0], (b.min.y + b.max.y) / 2 * e[1]
    g = R(yaw=yaw, pitch=0, roll=0)
    d = unreal.MathLibrary.greater_greater_vector_rotator(V(cx, cy, 0), g)
    a = ACT.spawn_actor_from_class(unreal.StaticMeshActor, V(x - d.x, y - d.y, z - b.min.z * e[2]), g)
    a.static_mesh_component.set_static_mesh(m)
    a.set_actor_scale3d(V(*e))
    a.set_actor_label(nombre or f"PH_{k}".replace("PH_sh:", "SH_"))
    a.set_folder_path(carpeta)
    a.tags = [unreal.Name(t) for t in ("Amueblado",) + tuple(tags)]
    return a
