"""Agrega a la cuadra los vecinos, la mesa de cartas, hojas, huellas, lluvia y el resto de la calle. Nunca mueve ni borra lo que ya está. Corre en el editor."""
import os

import unreal

import armar_casa as C
import ernesto as E

EAL, MEL, AT = E.EAL, E.MEL, E.AT
MAT = "/Game/MiCasa/Materiales"
# clave: (modelo de Rocketbox, x, y, hacia dónde mira)
VECINOS = {"Mario": ("Male_Adult_14", 1047, -1059, 180), "Ruben": ("Male_Adult_05", 1047, -429, 180), "Sergio": ("Male_Adult_08", 1047, -234, 180),
           "Osvaldo": ("Male_Adult_07", 278, -1373, 90), "Lucas": ("Male_Adult_16", -78, 1373, -90)}
P = unreal.MaterialProperty


def hay(nombre):
    return any(a.get_actor_label() == nombre for a in C.ACT.get_all_level_actors())


def poner(cls, nombre, x, y, z, yaw=0, tags=()):
    a = C.ACT.spawn_actor_from_class(cls, C.V(x, y, z), C.R(yaw=yaw, pitch=0, roll=0))
    a.set_actor_label(nombre)
    a.set_folder_path("Mecanicas/Cuadra")
    a.tags = ["Cuadra"] + list(tags)
    return a


def material(n, color, rug, mascara, mezcla=unreal.BlendMode.BLEND_MASKED, variar=0.0):
    """Material chico con el dibujo hecho por cuenta: mascara es HLSL sobre uv y devuelve 0 a 1."""
    p = f"{MAT}/{n}"
    if EAL.does_asset_exist(p):
        return
    m = AT.create_asset(n, MAT, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_properties({"blend_mode": mezcla, "two_sided": True, "used_with_instanced_static_meshes": True})

    def nodo(cls, y, **kw):
        e = MEL.create_material_expression(m, cls, -500, y)
        for k, v in kw.items():
            e.set_editor_property(k, v)
        return e

    col = nodo(unreal.MaterialExpressionConstant3Vector, 0, constant=unreal.LinearColor(*color))
    if variar:
        az = nodo(unreal.MaterialExpressionPerInstanceRandom, 120)
        cu = nodo(unreal.MaterialExpressionCustom, 60, output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3, code="return lerp(c, c * float3(1.9, 2.1, 1.2), r) * (0.6 + 0.8 * frac(r * 7.3));")
        e1, e2 = unreal.CustomInput(), unreal.CustomInput()
        e1.set_editor_property("input_name", "c")
        e2.set_editor_property("input_name", "r")
        cu.set_editor_property("inputs", [e1, e2])
        MEL.connect_material_expressions(col, "", cu, "c")
        MEL.connect_material_expressions(az, "", cu, "r")
        col = cu
    MEL.connect_material_property(col, "", P.MP_BASE_COLOR)
    MEL.connect_material_property(nodo(unreal.MaterialExpressionConstant, 260, r=rug), "", P.MP_ROUGHNESS)
    uv = nodo(unreal.MaterialExpressionTextureCoordinate, 400)
    ms = nodo(unreal.MaterialExpressionCustom, 400, output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT1, code=mascara)
    i = unreal.CustomInput()
    i.set_editor_property("input_name", "uv")
    ms.set_editor_property("inputs", [i])
    MEL.connect_material_expressions(uv, "", ms, "uv")
    MEL.connect_material_property(ms, "", P.MP_OPACITY_MASK if mezcla == unreal.BlendMode.BLEND_MASKED else P.MP_OPACITY)
    MEL.recompile_material(m)
    EAL.save_asset(p)


HUELLA = ("float2 p = uv - 0.5; float planta = length(float2((p.x - 0.14) / 0.30, p.y / 0.40)); float talon = length(float2((p.x + 0.34) / 0.14, p.y / 0.31));"
          "float puente = (abs(p.y) < 0.2 && p.x > -0.34 && p.x < 0.1) ? 0.0 : 2.0; float s = step(min(min(planta, talon), puente), 1.0);"
          "return s * step(0.3, frac(uv.x * 17.0)) * {0};")


def materiales():
    tr = unreal.BlendMode.BLEND_TRANSLUCENT
    material("M_Hoja", (0.16, 0.055, 0.012), 0.85, "float2 p = uv * 2 - 1; float w = 0.85 * pow(saturate(1 - p.x * p.x), 0.8) * (1 - 0.25 * p.x); return step(abs(p.y), w) * step(0.018, abs(p.y) + step(0.9, abs(p.x)));", variar=1.0)
    material("M_HuellaBarro", (0.07, 0.038, 0.016), 0.95, HUELLA.replace("{0}", "0.85"), tr)
    material("M_HuellaAgua", (0.02, 0.022, 0.024), 0.05, HUELLA.replace("{0}", "0.35"), tr)
    material("M_Gota", (0.55, 0.6, 0.66), 0.2, "return 0.16;", tr)


def cuerpo(k):
    """Malla, texturas y materiales de un vecino, sobre el esqueleto de Ernesto para usar las mismas animaciones."""
    d = f"/Game/ThirdParty/Rocketbox/{k}"
    f = os.path.join(C.RAIZ, "Saved/Claude/rb/vecinos", k)
    sk = f"{d}/SK_{k}"
    if EAL.does_asset_exist(sk):
        return unreal.load_asset(sk)
    if not os.path.exists(f"{f}/cuerpo.fbx"):
        return None
    E.D = d
    fuente, E.F = E.F, f
    try:
        for n in ("head_color", "head_normal", "body_color", "body_normal", "opacity_color"):
            if not os.path.exists(f"{f}/{n}.tga"):
                continue  # algunos no traen pelo con transparencia
            E.tarea(f"{n}.tga", f"T_{k}_{n}")
            t = unreal.load_asset(f"{d}/T_{k}_{n}")
            t.set_editor_property("max_texture_size", 2048)
            if "normal" in n:
                t.set_editor_properties({"srgb": False, "compression_settings": unreal.TextureCompressionSettings.TC_NORMALMAP, "flip_green_channel": True})
            EAL.save_asset(f"{d}/T_{k}_{n}")
        o = unreal.FbxImportUI()
        o.set_editor_properties({"import_mesh": True, "import_as_skeletal": True, "import_animations": False, "import_materials": False, "import_textures": False, "create_physics_asset": False,
                                 "mesh_type_to_import": unreal.FBXImportType.FBXIT_SKELETAL_MESH, "skeleton": unreal.load_asset("/Game/ThirdParty/Rocketbox/Ernesto/SK_Ernesto").skeleton})
        E.tarea("cuerpo.fbx", f"SK_{k}", o)
    finally:
        E.F, E.D = fuente, "/Game/ThirdParty/Rocketbox/Ernesto"
    sm = unreal.load_asset(sk)
    if not sm:
        return None
    lista = []
    for s in sm.materials:
        n = str(s.material_slot_name).lower()
        z = "head" if "head" in n else "opacity" if any(q in n for q in ("opac", "hair", "lash")) else "body"
        if z == "opacity" and not EAL.does_asset_exist(f"{d}/T_{k}_opacity_color"):
            z = "head" if "hair" in n or "lash" in n else "body"
        s.set_editor_property("material_interface", piel(k, d, z))
        lista.append(s)
    sm.set_editor_property("materials", lista)
    EAL.save_asset(sk)
    return sm


def piel(k, d, z):
    p = f"{d}/M_{k}_{z}"
    if EAL.does_asset_exist(p):
        return unreal.load_asset(p)
    m = AT.create_asset(f"M_{k}_{z}", d, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("used_with_skeletal_mesh", True)
    S = unreal.MaterialSamplerType

    def tex(t, y, tipo):
        e = MEL.create_material_expression(m, unreal.MaterialExpressionTextureSample, -500, y)
        e.set_editor_properties({"texture": unreal.load_asset(f"{d}/T_{k}_{t}"), "sampler_type": tipo})
        return e

    c = tex(f"{z}_color", 0, S.SAMPLERTYPE_COLOR)
    MEL.connect_material_property(c, "RGB", P.MP_BASE_COLOR)
    if z == "opacity":
        m.set_editor_properties({"blend_mode": unreal.BlendMode.BLEND_MASKED, "two_sided": True})
        MEL.connect_material_property(c, "A", P.MP_OPACITY_MASK)
    else:
        MEL.connect_material_property(tex(f"{z}_normal", 260, S.SAMPLERTYPE_NORMAL), "RGB", P.MP_NORMAL)
        r = MEL.create_material_expression(m, unreal.MaterialExpressionConstant, -500, 520)
        r.set_editor_property("r", 0.52 if z == "head" else 0.85)
        MEL.connect_material_property(r, "", P.MP_ROUGHNESS)
    MEL.recompile_material(m)
    EAL.save_asset(p)
    return m


def piso(x, y):
    w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    h = unreal.SystemLibrary.line_trace_single(w, C.V(x, y, 180), C.V(x, y, -100), unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [], unreal.DrawDebugTrace.NONE, True)
    return h.to_tuple()[4].z if h else -2


def vecinos():
    r = {}
    for k, (_, x, y, yaw) in VECINOS.items():
        if hay(f"Vecino_{k}"):
            continue
        sm = cuerpo(k)
        r[k] = bool(sm)
        if not sm:
            continue
        z = piso(x, y)
        a = poner(unreal.VecinoCasa, f"Vecino_{k}", x, y, z + 91, yaw, ("Guardar",))
        a.set_editor_property("quien", k)
        a.malla.set_skeletal_mesh_asset(sm)
        b = sm.get_bounds()
        a.malla.set_editor_property("relative_location", C.V(0, 0, -90 - b.origin.z + b.box_extent.z))
        d = a.get_actor_forward_vector()
        q = poner(unreal.PuertaVecino, f"Puerta_{k}", x - d.x * 44, y - d.y * 44, z + 105, yaw)
        q.set_editor_property("vecino", k)
    return r


def calle():
    """Sigue la calle para los dos lados: los autos aparecen y se van lejos, no adelante tuyo."""
    if hay("CalleLejos_0"):
        return 0
    n = 0
    for s, (y0, y1) in enumerate(((-9000, -2600), (2600, 9000))):
        for nom, x0, x1, z0, z1, m in (("CalleLejos", 655, 1000, -30, -17, "Asfalto"), ("VeredaLejos", 372, 640, -14, -2, "Vereda"), ("CordonLejos", 640, 655, -20, -2, "Cordon"),
                                       ("Cordon2Lejos", 1000, 1015, -20, -2, "Cordon"), ("Vereda2Lejos", 1015, 1120, -14, -2, "Vereda")):
            C.caja(f"{nom}_{s}", "Cuadra/Lejos", x0, x1, y0, y1, z0, z1, m)
            n += 1
        for i in range(10):
            a = y0 + i * 640
            for lado, (x0, x1) in enumerate(((-60, 372), (1120, 1550))):
                C.caja(f"CasaLejos_{s}{lado}{i}", "Cuadra/Lejos", x0, x1, a, a + 638, -20, 300 + (i * 37 + lado * 90 + s * 53) % 260, "Exterior", "Provisorio")
                n += 1
    return n


def todo():
    r = {}
    materiales()
    if not hay("Cuadra"):
        poner(unreal.CuadraCasa, "Cuadra", 0, 0, 0)
    if not hay("MesaCartas"):
        # Va donde esté la mesa redonda del patio, aunque la hayas corrido.
        m = next((a for a in C.ACT.get_all_level_actors() if "round_wooden_table_01" in a.get_actor_label()), None)
        p = m.get_actor_location() if m else C.V(-755, -290, 0)
        alto = m.get_actor_bounds(False)[1].z * 2 if m else 75
        poner(unreal.MesaCartas, "MesaCartas", p.x, p.y, p.z + alto, 0)
    r["calle"] = calle()
    r["vecinos"] = vecinos()
    return r
