"""Importa modelos libres de las bibliotecas de Sweet Home 3D (BlendSwap CC0 y CC-BY). Corre en el editor."""
import io
import os
import re
import zipfile

import unreal

import modelos as M

BASE = os.path.join(M.RAIZ, "Saved/Claude/sh3d")
DEST = "/Game/ThirdParty/SweetHome3D"
# clave: (biblioteca, número en el catálogo)
MODELOS = {
    "heladera": ("CC-0", 128), "bajo_bacha": ("CC-0", 165), "bajo": ("CC-0", 153), "cajonera": ("CC-0", 144), "bajo_esquina": ("CC-0", 154),
    "alacena": ("CC-0", 172), "alacena_chica": ("CC-0", 166), "alacena_esquina": ("CC-0", 173), "campana": ("CC-0", 161), "anafe": ("CC-0", 24),
    "horno": ("CC-0", 28), "microondas": ("CC-BY", 48), "inodoro": ("CC-0", 57), "bidet": ("CC-0", 104), "lavatorio": ("CC-0", 62),
    "ducha": ("CC-0", 131), "toallero": ("CC-0", 59), "papel": ("CC-0", 56), "escobilla": ("CC-0", 55), "cama_simple": ("CC-BY", 31),
    "cama_doble": ("CC-0", 5), "placard": ("CC-0", 68), "ropero": ("CC-BY", 135), "sofa_cuero": ("CC-BY", 119), "sofa": ("CC-0", 132),
    "arbolito": ("CC-BY", 1), "olla": ("CC-BY", 43), "pan": ("CC-0", 90), "estufa": ("CC-BY", 114),
}
MEDIDAS = {}


def _catalogo(lic):
    z = zipfile.ZipFile(f"{BASE}/3DModels-BlendSwap-{lic}-1.9.3.zip")
    y = zipfile.ZipFile(io.BytesIO(z.read(f"BlendSwap-{lic}.sh3f")))
    return y, {a: b.strip() for a, b in re.findall(r"^([a-zA-Z]+#\d+)=(.*)$", y.read("PluginFurnitureCatalog.properties").decode("latin-1"), re.M)}


def preparar():
    """Extrae cada modelo y anota medidas y autor."""
    autores = []
    for lic in ("CC-0", "CC-BY"):
        y, p = _catalogo(lic)
        for k, (li, n) in MODELOS.items():
            if li != lic:
                continue
            MEDIDAS[k] = [float(p[f"{c}#{n}"]) for c in ("width", "depth", "height")] + [p.get(f"modelRotation#{n}", "")]
            autores.append(f"{k}: {p[f'name#{n}']}, {p.get(f'creator#{n}', '')}, {lic}")
            ruta = p[f"model#{n}"].lstrip("/")
            carpeta = ruta.rsplit("/", 1)[0] + "/"
            for nom in y.namelist():
                if nom.startswith(carpeta) and not nom.endswith("/") and ".." not in nom:
                    f = os.path.join(BASE, "x", k, re.sub(r'[<>:"|?*]', '_', os.path.basename(nom)))
                    os.makedirs(os.path.dirname(f), exist_ok=True)
                    with open(f, "wb") as s:
                        s.write(y.read(nom))
            viejo = os.path.join(BASE, "x", k, os.path.basename(ruta))
            nuevo = os.path.join(BASE, "x", k, f"SH_{k}.obj")
            if os.path.exists(viejo) and not os.path.exists(nuevo):
                os.rename(viejo, nuevo)
    return autores


def ruta(k):
    return f"{DEST}/SH_{k}/StaticMeshes/SM_{k}"


async def importar(call_tool):
    fallas = []
    for k in MODELOS:
        if M.EAL.does_asset_exist(ruta(k)):
            continue
        try:
            await call_tool("EditorToolset.StaticMeshToolset.ImportFile", folderPath=DEST, assetName=f"SM_{k}",
                            sourceFile=f"{BASE}/x/{k}/SH_{k}.obj", bCombineMeshes=True, bReplaceExisting=True)
        except Exception as e:  # noqa: BLE001
            fallas.append(f"{k}: {str(e)[:150]}")
    M.EAL.save_directory(DEST)
    return fallas


def poner(k, x, y, z=0, yaw=0, medidas=None, amb="", nombre=None):
    """Igual que modelos.poner, pero ajusta el modelo a sus medidas de catálogo (ancho, fondo, alto)."""
    if not MEDIDAS:
        preparar()
    m = unreal.load_asset(ruta(k))
    if not m:
        unreal.log_warning(f"Falta {k}")
        return None
    b = m.get_bounding_box()
    t = medidas or MEDIDAS[k][:3]
    e = [t[i] / max(0.01, (b.max.to_tuple()[i] - b.min.to_tuple()[i])) for i in range(3)]
    cx, cy = (b.min.x + b.max.x) / 2 * e[0], (b.min.y + b.max.y) / 2 * e[1]
    g = M.R(yaw=yaw, pitch=0, roll=0)
    d = unreal.MathLibrary.greater_greater_vector_rotator(M.V(cx, cy, 0), g)
    a = M.ACT.spawn_actor_from_class(unreal.StaticMeshActor, M.V(x - d.x, y - d.y, z - b.min.z * e[2]), g)
    a.static_mesh_component.set_static_mesh(m)
    a.set_actor_scale3d(M.V(*e))
    a.set_actor_label(nombre or f"SH_{k}")
    a.set_folder_path(f"Muebles/{amb}")
    a.tags = [unreal.Name(s) for s in ("Amueblado", amb)]
    return a
