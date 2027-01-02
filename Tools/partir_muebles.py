"""Separa puertas y cajones de los muebles ya convertidos. Uso: python Tools/partir_muebles.py <carpeta glb>

Deja SH_<mueble>-c.glb (cuerpo), SH_<mueble>-<n>.glb (cada hoja, en el mismo espacio) y partes.json con bisagras.
A los cajones les agrega el fondo y los costados, que el original no trae porque nunca se abría.
"""
import json
import sys
from pathlib import Path

import numpy as np
import trimesh


def juntas(m):
    t = trimesh.Trimesh(np.round(m.vertices, 4), m.faces, process=False)
    t.merge_vertices(merge_tex=True, merge_norm=True)
    return trimesh.graph.connected_component_labels(t.face_adjacency, node_count=len(t.faces))


def tabla(x0, x1, y0, y1, z0, z1, mat):
    b = trimesh.creation.box((x1 - x0, y1 - y0, z1 - z0))
    b.apply_translation(((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2))
    b.unmerge_vertices()
    b.visual = trimesh.visual.TextureVisuals(uv=np.zeros((len(b.vertices), 2)), material=mat)
    return b


def partir(base, k, regla, info):
    s = trimesh.load(base / f"SH_{k}.glb")
    hojas = regla["hojas"]
    grupos = {i: [] for i in ["c", *range(len(hojas))]}
    liso = trimesh.visual.material.PBRMaterial(name=f"{k}_interior", baseColorFactor=[225, 222, 212, 255], roughnessFactor=0.6, metallicFactor=0)
    for g in s.geometry.values():
        n = g.visual.material.name.lower()
        cen = g.triangles_center * 100
        quien = np.full(len(g.faces), -1)
        if any(t in n for t in regla["mats"]):
            et = juntas(g)
            for e in np.unique(et):
                sel = et == e
                c = cen[sel].mean(0)
                if c[2] < regla["z"]:
                    continue
                for i, h in enumerate(hojas):
                    if h["x"][0] <= c[0] <= h["x"][1] and h["y"][0] <= c[1] <= h["y"][1]:
                        quien[sel] = i
                        break
        if "tapa" in regla:  # cara de adelante del cuerpo: se saca para que sea hueco
            quien[(quien == -1) & (np.abs(cen[:, 2] - regla["tapa"]) < 0.8) & (np.abs(g.face_normals[:, 2]) > 0.9)] = -2
        for i in np.unique(quien):
            if i != -2:
                grupos["c" if i == -1 else int(i)].append(g.submesh([np.flatnonzero(quien == i)], append=True))
    for est in regla.get("estantes", []):
        grupos["c"].append(tabla(*[v / 100 for v in est], liso))
    for i, h in enumerate(hojas):
        if h["t"] == "cajon":
            x0, x1, y0, y1, z0, z1 = (v / 100 for v in (h["x"][0] + 3, h["x"][1] - 3, h["y"][0] + 2, h["y"][1] - 3, regla["fondo"], regla["z"]))
            e = 0.012
            grupos[i] += [tabla(x0, x1, y0, y0 + e, z0, z1, liso), tabla(x0, x0 + e, y0, y1, z0, z1, liso), tabla(x1 - e, x1, y0, y1, z0, z1, liso),
                          tabla(x0, x1, y0, y1, z0, z0 + e, liso)]
    for i, l in grupos.items():
        if l:
            e = trimesh.Scene()
            for j, g in enumerate(l):
                e.add_geometry(g, geom_name=f"g{j}")
            (base / f"SH_{k}-{i}.glb").write_bytes(e.export(file_type="glb", include_normals=True))
    info[k] = {"hojas": [dict(h, vacia=not grupos[i]) for i, h in enumerate(hojas)], "fondo": regla["fondo"], "z": regla["z"]}
    print(k, [len(v) for v in grupos.values()])


P = ["cabinetdoor", "cabinethandle"]
REGLAS = {
    "bajo": {"mats": P, "z": 23.5, "fondo": -28, "hojas": [{"t": "puerta", "x": [-30, 30], "y": [13, 67], "b": -30}, {"t": "cajon", "x": [-30, 30], "y": [67, 85]}]},
    "cajonera": {"mats": P, "z": 23.5, "fondo": -28, "hojas": [{"t": "cajon", "x": [-30, 30], "y": [13, 49]}, {"t": "cajon", "x": [-30, 30], "y": [49, 67]}, {"t": "cajon", "x": [-30, 30], "y": [67, 85]}]},
    "alacena": {"mats": P, "z": 14.5, "fondo": -19, "hojas": [{"t": "puerta", "x": [-30, 30], "y": [0, 73], "b": -30}]},
    "heladera": {"mats": ["stainless", "grey_plastic"], "z": 30.2, "fondo": -40, "tapa": 30,
                 "estantes": [[-42, 42, 83, 84, -44, 27], [-42, 42, 112, 113, -44, 22], [-42, 42, 140, 141, -44, 22]],
                 "hojas": [{"t": "puerta", "x": [-46, 0], "y": [82, 175], "b": -45}, {"t": "puerta", "x": [0, 46], "y": [82, 175], "b": 45},
                           {"t": "cajon", "x": [-45, 45], "y": [58, 82]}, {"t": "cajon", "x": [-45, 45], "y": [0, 58]}]},
}


def main():
    base = Path(sys.argv[1])
    info = {}
    for k, r in REGLAS.items():
        partir(base, k, r, info)
    (base / "partes.json").write_text(json.dumps(info))


if __name__ == "__main__":
    main()
