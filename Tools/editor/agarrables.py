"""Convierte la decoración chica en objetos que se agarran, en el mismo lugar exacto. Antes guarda una copia del mapa."""
import os
import shutil

import unreal

import armar_casa as C

ACT = C.ACT
MAPA = os.path.join(C.RAIZ, "Content/MiCasa/Mapas/L_Casa.umap")
COPIA = os.path.join(C.RAIZ, "Saved/Respaldo/L_Casa_antes_de_agarrables.umap")
TIPOS = {
    "classic_laptop": "Notebook", "stationery_supplies": "Utiles", "binder_notebook": "Carpeta", "alarm_clock": "Despertador", "boombox": "Radiograbador", "cardboard_box": "Caja",
    "dirty_football": "Pelota", "book_encyclopedia": "Libros", "decorative_book": "Libros", "vintage_radio": "RadioVieja", "ceramic_vase": "Florero", "television": "Televisor",
    "painted_wooden_chair": "Silla", "plastic_monobloc_chair": "Silla", "dining_chair": "Silla", "bar_chair": "SillaAlta", "wine_bottles": "Botellas", "bleach_bottle": "Lavandina",
    "medical_box": "Botiquin", "potted_plant": "Plantita", "plastic_crate": "CajonPlastico", "wooden_crate": "CajonDeMadera", "tea_set": "JuegoDeTe", "croissant": "Medialuna", "pot_enamel": "Olla",
    "wall_clock": "RelojDePared", "standing_picture": "Portarretrato", "hanging_picture": "Cuadro", "trashbag": "BolsaDeBasura", "old_tyre": "Neumatico", "metal_toolbox": "CajaHerramientas",
    "sh_pan": "Sarten", "wooden_cutting_board": "Tabla", "wooden_bowl": "Bol", "lemon": "Limon", "yellow_onion": "Cebolla", "sh_papel": "PapelHigienico", "sh_escobilla": "Escobilla",
}


def todo():
    todos = ACT.get_all_level_actors()
    asientos = [a.get_actor_location() for a in todos if isinstance(a, unreal.LugarCasa)]
    lista = []
    for a in todos:
        if not isinstance(a, unreal.StaticMeshActor) or not a.actor_has_tag("Amueblado"):
            continue
        n = a.get_actor_label().lower()
        tipo = next((t for k, t in TIPOS.items() if k in n), None)
        o, e = a.get_actor_bounds(False)
        if not tipo or max(e.x, e.y, e.z) > 65:
            continue
        # Las sillas donde te sentás quedan firmes.
        if tipo.startswith("Silla") and any((p - o).length() < 60 for p in asientos):
            continue
        lista.append((a, tipo))
    if not lista:
        return 0
    if not os.path.exists(COPIA):
        os.makedirs(os.path.dirname(COPIA), exist_ok=True)
        shutil.copy2(MAPA, COPIA)
    n = 0
    for a, tipo in lista:
        t, c = a.get_actor_transform(), a.static_mesh_component
        q = ACT.spawn_actor_from_class(unreal.ObjetoCasa, t.translation, t.rotation.rotator())
        q.set_editor_property("tipo", tipo)
        q.set_editor_property("quieto", True)
        q.set_editor_property("malla_propia", c.static_mesh)
        for i, m in enumerate(c.get_materials()):
            q.malla.set_material(i, m)
        q.set_actor_transform(t, False, True)
        q.set_folder_path(a.get_folder_path())
        # Sin "Mecanica" ni "Amueblado": ningún script viejo lo va a borrar.
        q.tags = [unreal.Name("Guardar"), unreal.Name("Agarrable")]
        nombre = a.get_actor_label()
        ACT.destroy_actor(a)
        q.set_actor_label(nombre)
        n += 1
    return n
