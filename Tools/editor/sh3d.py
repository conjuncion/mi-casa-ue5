"""Importa los glTF que deja Tools/convertir_sh3d.py (BlendSwap CC0 y CC-BY). Vienen en medida real. Corre en el editor."""
import glob
import os

import modelos as M

FUENTE = os.path.join(M.RAIZ, "Saved/Claude/glb")
DEST = "/Game/ThirdParty/SweetHome3D"


def ruta(k):
    return f"{DEST}/SH_{k}/StaticMeshes/SM_{k}"


async def importar(call_tool, cuantos=6):
    faltan = [os.path.basename(f)[3:-4] for f in sorted(glob.glob(FUENTE + "/SH_*.glb"))]
    faltan = [k for k in faltan if not M.EAL.does_asset_exist(ruta(k))]
    for k in faltan[:cuantos]:
        await call_tool("EditorToolset.StaticMeshToolset.ImportFile", folderPath=DEST, assetName=f"SM_{k}",
                        sourceFile=f"{FUENTE}/SH_{k}.glb", bCombineMeshes=True, bRecomputeNormals=False, bReplaceExisting=True)
        M.EAL.save_directory(f"{DEST}/SH_{k}")
    return max(0, len(faltan) - cuantos)
