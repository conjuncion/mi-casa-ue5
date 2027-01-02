"""Importa el cuerpo de Ernesto (Microsoft Rocketbox, MIT) y lo pone en la casa. Corre en el editor."""
import os

import unreal

import armar_casa as C

F = os.path.join(C.RAIZ, "Saved/Claude/rb")
D = "/Game/ThirdParty/Rocketbox/Ernesto"
EAL, MEL = unreal.EditorAssetLibrary, unreal.MaterialEditingLibrary
AT = unreal.AssetToolsHelpers.get_asset_tools()
ANIM = {"caminar": "walk_slow_01", "quieto": "idle_breathe_01", "mirar": "idle_look_around_01", "oreja": "listen_door",
        "telefono": "cell_phone_listen_01", "diario": "newspaper_hand_idle", "hablar": "gestic_talk_neutral_01"}


def tarea(archivo, nombre, opciones=None):
    t = unreal.AssetImportTask()
    t.set_editor_properties({"filename": f"{F}/{archivo}", "destination_path": D, "destination_name": nombre, "automated": True, "save": True, "replace_existing": True})
    if opciones:
        t.set_editor_property("options", opciones)
    AT.import_asset_tasks([t])
    return [str(p) for p in t.get_editor_property("imported_object_paths")]


def texturas():
    for n in ("head_color", "head_normal", "head_specular", "body_color", "body_normal", "body_specular", "opacity_color"):
        a = f"{D}/T_Ernesto_{n}"
        if not EAL.does_asset_exist(a):
            tarea(f"T_Ernesto_{n}.tga", f"T_Ernesto_{n}")
        t = unreal.load_asset(a)
        if "normal" in n:
            t.set_editor_properties({"srgb": False, "compression_settings": unreal.TextureCompressionSettings.TC_NORMALMAP, "flip_green_channel": True})
        elif "specular" in n:
            t.set_editor_property("srgb", False)
        EAL.save_asset(a)


def malla():
    o = unreal.FbxImportUI()
    o.set_editor_properties({"import_mesh": True, "import_as_skeletal": True, "import_animations": False, "import_materials": False, "import_textures": False,
                             "create_physics_asset": False, "mesh_type_to_import": unreal.FBXImportType.FBXIT_SKELETAL_MESH})
    return tarea("SK_Ernesto.fbx", "SK_Ernesto", o)


def animaciones():
    sk = unreal.load_asset(f"{D}/SK_Ernesto").skeleton
    r = []
    for k in ANIM.values():
        o = unreal.FbxImportUI()
        o.set_editor_properties({"import_mesh": False, "import_as_skeletal": True, "import_animations": True, "import_materials": False, "import_textures": False,
                                 "mesh_type_to_import": unreal.FBXImportType.FBXIT_ANIMATION, "skeleton": sk})
        r += tarea(f"AS_{k}.fbx", f"AS_{k}", o)
    return r


def material(n, zona, piel):
    p = f"{D}/M_Ernesto_{n}"
    if EAL.does_asset_exist(p):
        return unreal.load_asset(p)
    m = AT.create_asset(f"M_Ernesto_{n}", D, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("used_with_skeletal_mesh", True)

    def tex(t, y, tipo):
        e = MEL.create_material_expression(m, unreal.MaterialExpressionTextureSample, -500, y)
        e.set_editor_properties({"texture": unreal.load_asset(f"{D}/T_Ernesto_{t}"), "sampler_type": tipo})
        return e

    S = unreal.MaterialSamplerType
    P = unreal.MaterialProperty
    if zona == "opacity":
        m.set_editor_properties({"blend_mode": unreal.BlendMode.BLEND_MASKED, "two_sided": True})
        c = tex("opacity_color", 0, S.SAMPLERTYPE_COLOR)
        MEL.connect_material_property(c, "RGB", P.MP_BASE_COLOR)
        MEL.connect_material_property(c, "A", P.MP_OPACITY_MASK)
    else:
        MEL.connect_material_property(tex(f"{zona}_color", 0, S.SAMPLERTYPE_COLOR), "RGB", P.MP_BASE_COLOR)
        MEL.connect_material_property(tex(f"{zona}_normal", 260, S.SAMPLERTYPE_NORMAL), "RGB", P.MP_NORMAL)
        k = MEL.create_material_expression(m, unreal.MaterialExpressionConstant, -500, 520)
        k.set_editor_property("r", 0.52 if piel else 0.85)
        MEL.connect_material_property(k, "", P.MP_ROUGHNESS)
    MEL.recompile_material(m)
    EAL.save_asset(p)
    return m


def materiales():
    sm = unreal.load_asset(f"{D}/SK_Ernesto")
    lista, nombres = [], []
    for s in sm.materials:
        n = str(s.material_slot_name).lower()
        z = "head" if "head" in n else "opacity" if "opac" in n or "hair" in n or "lash" in n else "body"
        s.set_editor_property("material_interface", material(z, z, z == "head"))
        lista.append(s)
        nombres.append(n)
    sm.set_editor_property("materials", lista)
    EAL.save_asset(f"{D}/SK_Ernesto")
    return nombres


def poner():
    for a in C.ACT.get_all_level_actors():
        if a.actor_has_tag("Ernesto") or a.actor_has_tag("Historia"):
            C.ACT.destroy_actor(a)
    sm = unreal.load_asset(f"{D}/SK_Ernesto")
    e = C.ACT.spawn_actor_from_class(unreal.Ernesto, C.V(-135, 175, 92), C.R(yaw=0, pitch=0, roll=0))
    e.mesh.set_skeletal_mesh_asset(sm)
    e.mesh.set_editor_property("relative_location", C.V(0, 0, -90 - sm.get_bounds().origin.z + sm.get_bounds().box_extent.z))
    e.set_actor_label("Ernesto")
    e.set_folder_path("Sistema")
    e.tags = ["Ernesto"]
    con_anim = False
    try:
        e.set_editor_property("animaciones", {k: unreal.load_asset(f"{D}/AS_{v}") for k, v in ANIM.items()})
        con_anim = True
    except Exception:  # noqa: BLE001 - falta compilar: por ahora respira en el lugar
        e.mesh.play_animation(unreal.load_asset(f"{D}/AS_{ANIM['quieto']}"), True)
    for c, x, y, z, g in ((unreal.CapturaCasa, -1133, 105, 0, 180), (unreal.VisitaInicial, 300, 200, 50, 0), (unreal.ReglasCasa, -315, -99, 145, 0),
                          (unreal.TelefonoPublico, 1083, 909, 135, 180)):
        a = C.ACT.spawn_actor_from_class(c, C.V(x, y, z), C.R(yaw=g, pitch=0, roll=0))
        a.set_actor_label(c.__name__)
        a.set_folder_path("Sistema")
        a.tags = ["Historia"]
    return con_anim
