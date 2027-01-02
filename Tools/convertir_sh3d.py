"""Convierte modelos OBJ de Sweet Home 3D (BlendSwap CC0 / CC-BY) a glTF limpio, en su medida real.

Uso: python -I Tools/convertir_sh3d.py <carpeta con los zip> <salida>
Los OBJ originales tienen caras rotas que hacen caer a Unreal; acá se triangulan y se descartan las degeneradas.
"""
import io
import json
import posixpath
import re
import sys
import zipfile
from pathlib import Path

import numpy as np
import trimesh
from PIL import Image
from trimesh.visual.material import PBRMaterial
from trimesh.visual.texture import TextureVisuals

MODELOS = {
    "heladera": ("CC-0", 128), "bajo_bacha": ("CC-0", 165), "bajo": ("CC-0", 153), "cajonera": ("CC-0", 144), "bajo_esquina": ("CC-0", 154),
    "alacena": ("CC-0", 172), "alacena_chica": ("CC-0", 166), "alacena_esquina": ("CC-0", 173), "campana": ("CC-0", 161), "anafe": ("CC-0", 24),
    "horno": ("CC-0", 28), "microondas": ("CC-BY", 48), "inodoro": ("CC-0", 57), "bidet": ("CC-0", 104), "lavatorio": ("CC-0", 62),
    "ducha": ("CC-0", 131), "toallero": ("CC-0", 59), "papel": ("CC-0", 56), "escobilla": ("CC-0", 55), "cama_simple": ("CC-BY", 31),
    "cama_doble": ("CC-0", 5), "placard": ("CC-0", 68), "ropero": ("CC-BY", 135), "sofa_cuero": ("CC-BY", 119), "sofa": ("CC-0", 132),
    "vaso": ("CC-BY", 27), "cuchillo": ("CC-BY", 42), "cuchara": ("CC-BY", 55), "leche": ("CC-0", 53), "yogur": ("CC-0", 64), "botella": ("CC-BY", 6),
    "arbolito": ("CC-BY", 1), "olla": ("CC-BY", 43), "pan": ("CC-0", 90), "estufa": ("CC-BY", 114),
}


def materiales(texto):
    m, a = {}, None
    for linea in texto.splitlines():
        t = linea.split()
        if not t:
            continue
        if t[0] == "newmtl":
            a = m.setdefault(" ".join(t[1:]), {})
        elif a is not None and t[0] in ("Kd", "Ks", "Ns", "d"):
            a[t[0]] = [float(x) for x in t[1:4]]
        elif a is not None and t[0] == "map_Kd":
            a["map"] = t[-1]
    return m


def leer(y, ruta):
    base = posixpath.dirname(ruta)
    mtl, v, vt, caras, act, suave = {}, [], [], {}, "sin", 0
    for linea in y.read(ruta).decode("latin-1").splitlines():
        t = linea.split()
        if not t:
            continue
        if t[0] == "mtllib":
            n = posixpath.join(base, linea.split(None, 1)[1].strip())
            if n in y.namelist():
                mtl.update(materiales(y.read(n).decode("latin-1")))
        elif t[0] == "v":
            v.append([float(x) for x in t[1:4]])
        elif t[0] == "vt":
            vt.append([float(x) for x in t[1:3]])
        elif t[0] == "usemtl":
            act = " ".join(t[1:])
        elif t[0] == "s":
            suave = 0 if t[1] in ("off", "0") else t[1]
        elif t[0] == "f":
            p = []
            for c in t[1:]:
                q = (c.split("/") + [""])[:2]
                i = int(q[0])
                j = int(q[1]) if q[1] else 0
                p.append((i - 1 if i > 0 else len(v) + i, (j - 1 if j > 0 else len(vt) + j) if j else -1))
            caras.setdefault((act, suave != 0), []).append(p)
    return base, mtl, np.array(v), np.array(vt) if vt else np.zeros((0, 2)), caras


def triangulos(p, v):
    if len(p) == 3:
        return [p]
    if len(p) == 4:
        return [[p[0], p[1], p[2]], [p[0], p[2], p[3]]]
    import mapbox_earcut
    q = v[[a for a, _ in p]]
    n = np.zeros(3)
    for a, b in zip(q, np.roll(q, -1, 0)):
        n += np.cross(a, b)
    k = [i for i in range(3) if i != int(np.argmax(np.abs(n)))]
    t = mapbox_earcut.triangulate_float64(q[:, k], np.array([len(p)], dtype=np.uint32)).reshape(-1, 3)
    out = []
    for a, b, c in t:
        if np.dot(np.cross(q[b] - q[a], q[c] - q[a]), n) < 0:
            b, c = c, b
        out.append([p[a], p[b], p[c]])
    return out


def convertir(y, prop, n, destino, clave):
    base, mtl, v, vt, caras = leer(y, prop[f"model#{n}"].lstrip("/"))
    rot = prop.get(f"modelRotation#{n}")
    if rot:
        v = v @ np.array([float(x) for x in rot.split()]).reshape(3, 3).T
    usados = sorted({a for l in caras.values() for p in l for a, _ in p})
    lo, hi = v[usados].min(0), v[usados].max(0)
    med = np.array([float(prop[f"{c}#{n}"]) for c in ("width", "height", "depth")]) / 100
    v = (v - [(lo[0] + hi[0]) / 2, lo[1], (lo[2] + hi[2]) / 2]) * (med / np.maximum(hi - lo, 1e-6))
    esc = trimesh.Scene()
    for (nom, _), lista in caras.items():
        pos, uv = [], []
        for p in lista:
            if len({a for a, _ in p}) < 3:
                continue
            for tri in triangulos(p, v):
                q = v[[a for a, _ in tri]]
                if np.linalg.norm(np.cross(q[1] - q[0], q[2] - q[0])) < 1e-10:
                    continue
                pos += list(q)
                uv += [vt[j] if 0 <= j < len(vt) else (0, 0) for _, j in tri]
        if not pos:
            continue
        pos, uv = np.array(pos), np.array(uv)
        d = mtl.get(nom, {})
        kd = (d.get("Kd") or [0.8] * 3)[:3]
        ks = float(np.mean(d.get("Ks") or [0.1]))
        ns = (d.get("Ns") or [20])[0]
        alfa = (d.get("d") or [1])[0]
        metal = ks > 0.55 and max(kd) < 0.75 and max(kd) - min(kd) < 0.08
        rug = float(np.clip(0.75 - 0.35 * min(ks, 1) - 0.0012 * min(ns, 250), 0.16, 0.8))
        img = None
        if d.get("map"):
            r = posixpath.join(base, d["map"])
            if r in y.namelist():
                img = Image.open(io.BytesIO(y.read(r))).convert("RGB")
                if max(img.size) > 1024:
                    img.thumbnail((1024, 1024))
        mat = PBRMaterial(name=re.sub(r"\W", "_", f"{clave}_{nom}")[:40], baseColorTexture=img, metallicFactor=0.9 if metal else 0.0, roughnessFactor=rug,
                          baseColorFactor=[int(255 * min(1, c)) for c in ([1, 1, 1] if img else kd)] + [int(255 * alfa)],
                          alphaMode="BLEND" if alfa < 0.95 else "OPAQUE", doubleSided=True)
        g = trimesh.Trimesh(pos, np.arange(len(pos)).reshape(-1, 3), process=False)
        # Normales suaves hasta 35 grados: los bordes quedan nítidos y la losa redonda.
        cn = np.repeat(g.face_normals, 3, 0)
        _, inv = np.unique(np.round(pos, 5), axis=0, return_inverse=True)
        inv = inv.reshape(-1)
        orden = np.argsort(inv)
        nor = cn.copy()
        for grupo in np.split(orden, np.flatnonzero(np.diff(inv[orden])) + 1):
            if 1 < len(grupo) < 400:
                c = cn[grupo]
                s = ((c @ c.T) > 0.82) @ c
                nor[grupo] = s / np.maximum(np.linalg.norm(s, axis=1, keepdims=True), 1e-9)
        esc.add_geometry(trimesh.Trimesh(pos, g.faces, vertex_normals=nor, process=False, visual=TextureVisuals(uv=uv, material=mat)), geom_name=f"g{len(esc.geometry)}")
    (destino / f"SH_{clave}.glb").write_bytes(esc.export(file_type="glb", include_normals=True))
    return [clave, prop[f"name#{n}"].strip(), prop.get(f"creator#{n}", "").strip(), sum(len(g.faces) for g in esc.geometry.values())]


def main():
    origen, destino = Path(sys.argv[1]), Path(sys.argv[2])
    destino.mkdir(parents=True, exist_ok=True)
    info = []
    for lic in ("CC-0", "CC-BY"):
        z = zipfile.ZipFile(next(origen.glob(f"*BlendSwap-{lic}-*.zip")))
        y = zipfile.ZipFile(io.BytesIO(z.read(f"BlendSwap-{lic}.sh3f")))
        prop = {a: b.strip() for a, b in re.findall(r"^([a-zA-Z]+#\d+)=(.*)$", y.read("PluginFurnitureCatalog.properties").decode("latin-1"), re.M)}
        for k, (li, n) in MODELOS.items():
            if li == lic:
                info.append(convertir(y, prop, n, destino, k) + [lic])
    (destino / "info.json").write_text(json.dumps(info, ensure_ascii=False))
    for i in info:
        print(*i)


if __name__ == "__main__":
    main()
