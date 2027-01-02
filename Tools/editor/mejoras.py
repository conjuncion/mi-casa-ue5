"""Fuego en su lugar, vidrios que se rompen, charcos, campana, luz del pasaje, marco de la puerta del patio y cosas de cocina. No mueve muebles."""
import unreal

import armar_casa as C
import cuadra
import modelos as M

ACT, EAL, MEL, P = C.ACT, cuadra.EAL, cuadra.MEL, unreal.MaterialProperty
# Centro y radio de cada quemador en el modelo, en cm (medidos sobre la malla).
QUEMADORES = ((-10.4, -6.4, 5.0), (10.4, -5.0, 6.7), (-8.6, 13.1, 9.2), (12.25, 16.45, 5.2))

CHARCO = ("float2 p = uv * 2 - 1; float a = atan2(p.y, p.x); float s = azar * 6.283;"
          "float r = length(p) * (1 + 0.16 * sin(a * 2 + s) + 0.10 * sin(a * 5 + s * 3.1) + 0.05 * sin(a * 9 + s * 7.3)); return step(r, 0.76);")
ONDAS = ("float2 q = uv * 4; float2 n = 0;"
         "for (int k = 0; k < 2; k++) { float2 b = floor(q) ; for (int x = -1; x <= 1; x++) for (int y = -1; y <= 1; y++) {"
         "float2 c = b + float2(x, y); float2 h = frac(sin(float2(dot(c, float2(127.1, 311.7)), dot(c, float2(269.5, 183.3))) + k * 17.0 + azar * 50) * 43758.5453);"
         "float t = frac(reloj * (0.7 + h.x * 0.5) + h.y); float2 d = q - (c + h); float l = length(d) + 1e-4;"
         "float w = sin((l - t * 0.9) * 42) * exp(-abs(l - t * 0.9) * 13) * (1 - t); n += d / l * w; } q = q * 1.7 + 3.1; }"
         "return normalize(float3(n * 0.55 * saturate(lluvia), 1));")


def etiqueta(a):
    return a.get_actor_label()


def busca(s):
    return next((a for a in ACT.get_all_level_actors() if s in etiqueta(a)), None)


VERSION = "2"
CHORRO = ("float n = sin(uv.x * 37.7 + reloj * 3) * 0.5 + 0.5; float v = frac(uv.y * 2.5 - reloj * 3.1); float g = frac(sin(floor(uv.x * 11) * 12.9) * 437.5);"
          "float hebra = smoothstep(0.35, 0.9, n * 0.6 + g * 0.5) * (0.6 + 0.4 * sin((v + g) * 6.283)); return saturate(0.10 + 0.55 * pow(borde, 1.3) + 0.38 * hebra);")
CORTINA = ("float a = atan2(d.y, d.x) / 6.28318; float s = 0; for (int k = 0; k < 3; k++) { float c = floor(columnas * (1 + 0.55 * k)); float x = (a + 0.5) * c; float i = floor(x);"
           "float h = frac(sin(i * 12.9898 + k * 78.233) * 43758.5453); float z = d.z / (150 + 130 * h) + reloj * (6.2 + 2.4 * h) + h * 37; float j = floor(z);"
           "float g = frac(sin(i * 4.137 + j * 9.731 + k * 3.3) * 9631.33); float u = abs(frac(x) - 0.5); float v = frac(z);"
           "s += step(1 - 0.62 * saturate(lluvia), g) * smoothstep(0.17, 0.02, u) * smoothstep(0.0, 0.2, v) * smoothstep(0.85, 0.25, v); }"
           "return saturate(s) * 0.20 * saturate(lluvia * 1.4) * saturate(1 - abs(d.z) / 640);")
MOJADO = ("float2 p = uv * float2(26, 26); float n = 0; float w = 0.5; for (int k = 0; k < 4; k++) { float2 i = floor(p); float2 f = frac(p); f = f * f * (3 - 2 * f);"
          "float a = frac(sin(dot(i, float2(127.1, 311.7))) * 43758.5); float b = frac(sin(dot(i + float2(1, 0), float2(127.1, 311.7))) * 43758.5);"
          "float c = frac(sin(dot(i + float2(0, 1), float2(127.1, 311.7))) * 43758.5); float e = frac(sin(dot(i + 1, float2(127.1, 311.7))) * 43758.5);"
          "n += w * lerp(lerp(a, b, f.x), lerp(c, e, f.x), f.y); p = p * 2.03 + 17; w *= 0.5; }"
          "float2 q = abs(uv - 0.5) * 2; float borde = smoothstep(1.0, 0.985, max(q.x, q.y)); return saturate(mojado * 1.9 - n) * 0.62 * borde;")


def compuesto(nom, codigo, entradas, color, rug, brillo=0.0, **prop):
    """Material con la opacidad calculada en HLSL. entradas: nombre -> nodo del motor o valor inicial de un parámetro."""
    p = f"{cuadra.MAT}/{nom}"
    if brillo and EAL.does_asset_exist(p) and EAL.get_metadata_tag(unreal.load_asset(p), "version") != VERSION:
        EAL.delete_asset(p)
    if EAL.does_asset_exist(p):
        return
    m = cuadra.AT.create_asset(nom, cuadra.MAT, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_properties(prop)
    e = MEL.create_material_expression(m, unreal.MaterialExpressionCustom, -400, 200)
    lista = []
    for n in entradas:
        i = unreal.CustomInput()
        i.set_editor_property("input_name", n)
        lista.append(i)
    e.set_editor_properties({"output_type": unreal.CustomMaterialOutputType.CMOT_FLOAT1, "code": codigo, "inputs": lista})
    for k, (n, de) in enumerate(entradas.items()):
        if isinstance(de, (int, float)):
            x = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -800, 120 * k)
            x.set_editor_properties({"parameter_name": n.capitalize(), "default_value": float(de)})
        else:
            x = MEL.create_material_expression(m, de, -800, 120 * k)
            if de is unreal.MaterialExpressionWorldPosition:
                x.set_editor_property("world_position_shader_offset", unreal.WorldPositionIncludedOffsets.WPT_CAMERA_RELATIVE)
        MEL.connect_material_expressions(x, "", e, n)
    c = MEL.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -400, 0)
    c.set_editor_property("constant", unreal.LinearColor(*color))
    r = MEL.create_material_expression(m, unreal.MaterialExpressionConstant, -400, 100)
    r.set_editor_property("r", rug)
    MEL.connect_material_property(c, "", P.MP_BASE_COLOR)
    MEL.connect_material_property(r, "", P.MP_ROUGHNESS)
    MEL.connect_material_property(e, "", P.MP_OPACITY)
    if brillo:
        # Sin luz propia el agua traslúcida se ve negra en un cuarto oscuro: un poco de brillo la deja clara.
        b = MEL.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -400, 400)
        b.set_editor_property("constant", unreal.LinearColor(*[q * brillo for q in color]))
        MEL.connect_material_property(b, "", P.MP_EMISSIVE_COLOR)
    MEL.recompile_material(m)
    EAL.set_metadata_tag(m, "version", VERSION)
    EAL.save_asset(p)


def charco():
    p = f"{cuadra.MAT}/M_Charco"
    if EAL.does_asset_exist(p):
        return
    m = cuadra.AT.create_asset("M_Charco", cuadra.MAT, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_properties({"blend_mode": unreal.BlendMode.BLEND_MASKED, "used_with_instanced_static_meshes": True})

    def nodo(cls, y, **kw):
        e = MEL.create_material_expression(m, cls, -700, y)
        for k, v in kw.items():
            e.set_editor_property(k, v)
        return e

    def cuenta(codigo, tipo, y, entradas):
        e = nodo(unreal.MaterialExpressionCustom, y, output_type=tipo, code=codigo)
        lista = []
        for n in entradas:
            i = unreal.CustomInput()
            i.set_editor_property("input_name", n)
            lista.append(i)
        e.set_editor_property("inputs", lista)
        for n, de in entradas.items():
            MEL.connect_material_expressions(de, "", e, n)
        return e

    uv, azar = nodo(unreal.MaterialExpressionTextureCoordinate, 0), nodo(unreal.MaterialExpressionPerInstanceRandom, 120)
    reloj, lluvia = nodo(unreal.MaterialExpressionTime, 240), nodo(unreal.MaterialExpressionScalarParameter, 360, parameter_name="Lluvia", default_value=0.0)
    T = unreal.CustomMaterialOutputType
    MEL.connect_material_property(nodo(unreal.MaterialExpressionConstant3Vector, 480, constant=unreal.LinearColor(0.012, 0.012, 0.013)), "", P.MP_BASE_COLOR)
    MEL.connect_material_property(nodo(unreal.MaterialExpressionConstant, 560, r=0.03), "", P.MP_ROUGHNESS)
    MEL.connect_material_property(nodo(unreal.MaterialExpressionConstant, 640, r=0.75), "", P.MP_SPECULAR)
    MEL.connect_material_property(cuenta(CHARCO, T.CMOT_FLOAT1, 720, {"uv": uv, "azar": azar}), "", P.MP_OPACITY_MASK)
    MEL.connect_material_property(cuenta(ONDAS, T.CMOT_FLOAT3, 860, {"uv": uv, "azar": azar, "reloj": reloj, "lluvia": lluvia}), "", P.MP_NORMAL)
    MEL.recompile_material(m)
    EAL.save_asset(p)


def materiales():
    charco()
    tr = unreal.BlendMode.BLEND_TRANSLUCENT
    px = {"blend_mode": tr, "translucency_lighting_mode": unreal.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING}
    uv, t = unreal.MaterialExpressionTextureCoordinate, unreal.MaterialExpressionTime
    compuesto("M_Cortina", CORTINA, {"d": unreal.MaterialExpressionWorldPosition, "reloj": t, "lluvia": 0, "columnas": 300}, (.62, .68, .74), .3, brillo=1.3, two_sided=True, blend_mode=tr)
    compuesto("M_Chorro", CHORRO, {"uv": uv, "reloj": t, "borde": unreal.MaterialExpressionFresnel}, (.80, .88, .93), .02, brillo=1.5, used_with_instanced_static_meshes=True, **px)
    compuesto("M_Lluvia", "return 0.42 * smoothstep(0.0, 0.35, uv.y) * smoothstep(1.0, 0.65, uv.y);", {"uv": uv}, (.66, .72, .78), .1, brillo=1.6, used_with_instanced_static_meshes=True, blend_mode=tr)
    compuesto("M_Salpica", "float r = length(uv * 2 - 1); return 0.4 * smoothstep(0.55, 0.8, r) * smoothstep(1.0, 0.86, r);", {"uv": uv}, (.7, .76, .82), .1, brillo=1.2, used_with_instanced_static_meshes=True, blend_mode=tr)
    compuesto("M_Pileta", "return saturate(0.34 + 0.5 * pow(borde, 2) + 0.06 * sin(uv.x * 40 + reloj * 2.1) * sin(uv.y * 34 - reloj * 1.7));", {"uv": uv, "reloj": t, "borde": unreal.MaterialExpressionFresnel},
              (.55, .68, .72), .03, brillo=.8, **px)
    compuesto("M_Mojado", MOJADO, {"uv": unreal.MaterialExpressionTextureCoordinate, "mojado": 0}, (.004, .004, .005), .09, blend_mode=tr, material_domain=unreal.MaterialDomain.MD_DEFERRED_DECAL)
    cuadra.material("M_Esquirla", (0.42, 0.52, 0.52), 0.04, "float t = 1 - uv.y; return step(abs(uv.x - 0.32 - 0.25 * uv.y) * 2.1, t) * step(0.06, uv.y);")


def fuego():
    e = busca("electric_stove")
    if not e:
        return "no está la cocina"
    t = e.get_actor_transform()
    n = 0
    for i, (x, y, r) in enumerate(QUEMADORES):
        h = next((a for a in ACT.get_all_level_actors() if etiqueta(a) == f"Hornalla_{i}"), None)
        if not h:
            continue
        h.set_actor_location(t.transform_location(C.V(x, y, 85.8)), False, True)
        h.set_editor_properties({"boca": unreal.Vector2D(r * .72, r * .72), "quemador": C.V(0, 0, .3), "tamano": C.V(r * 2, r * 2, 3)})
        n += 1
    o = next((a for a in ACT.get_all_level_actors() if isinstance(a, unreal.Horno)), None)
    if o:
        o.set_editor_property("quemador", o.get_actor_transform().inverse_transform_location(t.transform_location(C.V(0, 5, 39))))
    return n


def vidrios():
    n = 0
    for a in list(ACT.get_all_level_actors()):
        if not isinstance(a, unreal.StaticMeshActor) or not etiqueta(a).startswith("Vidrio_"):
            continue
        t, c, nom, carpeta = a.get_actor_transform(), a.static_mesh_component, etiqueta(a), a.get_folder_path()
        q = ACT.spawn_actor_from_class(unreal.VidrioCasa, t.translation, t.rotation.rotator())
        q.malla.set_static_mesh(c.static_mesh)
        for i, m in enumerate(c.get_materials()):
            q.malla.set_material(i, m)
        q.malla.set_cast_shadow(c.cast_shadow)
        q.set_actor_transform(t, False, True)
        q.set_folder_path(carpeta)
        q.tags = [unreal.Name("Guardar")]
        ACT.destroy_actor(a)
        q.set_actor_label(nom)
        n += 1
    return n


def farol(nom, desde, hacia, yaw, cuarto, e=.7):
    """Farol de exterior apoyado en la pared que haya entre dos puntos. Sin pared no pone nada."""
    malla = unreal.load_asset(M.ruta("security_light"))
    if not malla or cuadra.hay(f"Aplique_{nom}"):
        return 0
    w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    h = unreal.SystemLibrary.line_trace_single(w, desde, hacia, unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [], unreal.DrawDebugTrace.NONE, True)
    if not h:
        return 0
    g = C.R(yaw=yaw, pitch=0, roll=0)
    # En el modelo la base que va a la pared está en y = -3,1 y la lámpara sale hacia +y.
    p = h.to_tuple()[4] + unreal.MathLibrary.greater_greater_vector_rotator(C.V(0, 3.1 * e, 0), g)
    a = ACT.spawn_actor_from_class(unreal.StaticMeshActor, p, g)
    a.static_mesh_component.set_static_mesh(malla)
    a.static_mesh_component.set_cast_shadow(False)
    a.set_actor_scale3d(C.V(e, e, e))
    a.set_actor_label(f"Aplique_{nom}")
    a.set_folder_path("Casa/Luces")
    luz(f"LuzAplique_{nom}", a.get_actor_transform().transform_location(C.V(0, 22, -20)), cuarto, unreal.Circuito.LUCES, 1300.0, 3900.0, 520.0, "Farol")
    return 1


def luz(nom, p, cuarto, circuito, lumenes, kelvin, alcance, nombre):
    b = ACT.spawn_actor_from_class(unreal.LuzCasa, p)
    b.set_editor_properties({"nombre": nombre, "cuarto": cuarto, "circuito": circuito, "lumenes": lumenes, "kelvin": kelvin, "alcance": alcance, "tocable": False, "prendida": True})
    b.set_actor_label(nom)
    b.set_folder_path("Casa/Luces")


def pasaje():
    """Faroles contra la medianera y en el patio. Saca las lámparas colgadas que puso la versión anterior."""
    for a in list(ACT.get_all_level_actors()):
        if etiqueta(a).startswith(("Luz_pasaje_", "Lampara_pasaje_")):
            ACT.destroy_actor(a)
    n = sum(farol(f"pasaje_{i}", C.V(x, 488, 232), C.V(x, 620, 232), 180, unreal.Cuarto.GARAGE) for i, x in enumerate((-430, -640, -850)))
    return n + farol("patio", C.V(-765, -300, 215), C.V(-765, -480, 215), 0, unreal.Cuarto.PATIO)


def calle():
    """Los postes que ya están no daban luz. Suma tres en la vereda de enfrente."""
    k = "street_lamp_01"
    if EAL.does_asset_exist(M.ruta(k)):
        for i, y in enumerate((-1750, 250, 1650)):
            if not cuadra.hay(f"Poste_{i}"):
                M.poner(k, 1032, y, -2, -90, 1.3, carpeta="Cuadra", nombre=f"Poste_{i}", tags=("calle",))
    n = 0
    for a in list(ACT.get_all_level_actors()):
        if not isinstance(a, unreal.StaticMeshActor) or not etiqueta(a).startswith(("PH_street_lamp", "Poste_")):
            continue
        o, e = a.get_actor_bounds(False)
        nom = f"LuzCalle_{round(o.x)}_{round(o.y)}"
        if cuadra.hay(nom):
            continue
        a.static_mesh_component.set_cast_shadow(False)
        luz(nom, C.V(o.x, o.y, o.z + e.z - 55), unreal.Cuarto.CALLE, unreal.Circuito.NINGUNO, 9000.0, 2700.0, 1700.0, "Farol de la calle")
        n += 1
    return n


def quietos():
    """Las cosas arrancan apoyadas donde están: antes se caían de los estantes al empezar."""
    n = 0
    todos = ACT.get_all_level_actors()
    # Lo que está en un cajón tiene que seguir suelto para viajar con él.
    cajones = [d.get_actor_bounds(False) for d in todos if isinstance(d, unreal.PiezaMovil) and d.get_editor_property("movimiento") == unreal.Movimiento.DESLIZA]
    for a in todos:
        p = a.get_actor_location()
        if any(abs(p.x - o.x) < e.x and abs(p.y - o.y) < e.y and abs(p.z - o.z) < e.z + 6 for o, e in cajones):
            continue
        if isinstance(a, unreal.ObjetoCasa) and not a.get_editor_property("quieto"):
            a.set_editor_property("quieto", True)
            n += 1
    for k in ("worn_metal_rack", "steel_frame_shelves_01", "wooden_bookshelf_worn", "wooden_table_02"):
        if EAL.does_asset_exist(M.ruta(k)):
            m = unreal.load_asset(M.ruta(k))
            m.get_editor_property("body_setup").set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
            EAL.save_loaded_asset(m)
    return n


def puerta_patio():
    d = next((a for a in ACT.get_all_level_actors() if isinstance(a, unreal.PiezaMovil) and str(a.get_editor_property("clave")) == "patio"), None)
    if not d or cuadra.hay("MarcoPatio_0"):
        return False
    d.set_editor_properties({"segundos": 1.15, "nombre": "Puerta del patio"})
    o, e = d.get_actor_bounds(False)
    x, y, z, ex, ey, ez = o.x, o.y, o.z, e.x, e.y, e.z
    largo_x = ex > ey
    L = ex if largo_x else ey
    piezas = [(-L + 2.5, 0, 2.5, ez), (L - 2.5, 0, 2.5, ez), (0, ez - 3, L, 3), (0, -ez + 4, L, 4), (L - 10, -4, .9, 16)]
    for i, (u, v, mu, mv) in enumerate(piezas):
        g = 2.4 if i < 4 else 4.2
        cx, cy = (x + u, y) if largo_x else (x, y + u)
        a = ACT.spawn_actor_from_class(unreal.StaticMeshActor, C.V(cx, cy, z + v))
        s = a.static_mesh_component
        s.set_mobility(unreal.ComponentMobility.MOVABLE)
        s.set_static_mesh(C.CUBO)
        s.set_material(0, C.mat("Aluminio"))
        s.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        a.set_actor_scale3d(C.V(mu * 2 / 100, g / 100, mv * 2 / 100) if largo_x else C.V(g / 100, mu * 2 / 100, mv * 2 / 100))
        a.set_actor_label(f"MarcoPatio_{i}")
        a.set_folder_path("Casa/Puertas")
        R = unreal.AttachmentRule.KEEP_WORLD
        s.attach_to_component(d.eje, "", R, R, R, False)
    return True


def cocina():
    r = []
    c = busca("SH_campana")
    if c and not cuadra.hay("Campana"):
        o, e = c.get_actor_bounds(False)
        a = cuadra.poner(unreal.Campana, "Campana", o.x, o.y, o.z - e.z + 8, 180, ("Guardar",))
        a.set_editor_property("tamano", C.V(e.x * 2, e.y * 2, 14))
        a.malla.set_visibility(False, False)
        a.hoja.set_visibility(False, False)
        r.append("campana")
    for i, (tipo, k, x, y, z) in enumerate((("Bol", "wooden_bowl_01", -594, 302, 163), ("Conserva", "long_life_food", -594, 242, 163), ("Conserva", "russian_food_cans_01", -594, 130, 163),
                                            ("JuegoDeTe", "tea_set_01", -594, 70, 163), ("CucharaDeMadera", "wooden_spoon", -700, 384, 91), ("Botellas", "wine_bottles_01", -603, 242, 6),
                                            ("Olla", "pot_enamel_01", -603, 130, 6))):
        nom = f"Cocina_{i}_{tipo}"
        if cuadra.hay(nom) or not EAL.does_asset_exist(M.ruta(k)):
            continue
        w = M.medidas(k)
        if max(w[0], w[1]) > 52:
            continue
        b = unreal.load_asset(M.ruta(k)).get_bounding_box()
        a = ACT.spawn_actor_from_class(unreal.ObjetoCasa, C.V(x - (b.min.x + b.max.x) / 2, y - (b.min.y + b.max.y) / 2, z - b.min.z))
        a.set_editor_properties({"tipo": tipo, "quieto": True})
        a.set_editor_property("malla_propia", unreal.load_asset(M.ruta(k)))
        a.set_actor_label(nom)
        a.set_folder_path("Mecanicas/Objetos")
        a.tags = [unreal.Name("Guardar"), unreal.Name("Agarrable")]
        r.append(tipo)
    return r


def agua():
    """Pone el pico de cada canilla donde lo tiene el modelo, esté donde esté."""
    r = []
    for nom, mueble, x, y, z in (("Canilla_cocina", "SH_bajo_bacha", -8.0, -9.9, 112.2), ("Canilla_bano", "SH_lavatorio", 0, -8.5, 86.0)):
        a, m = busca(nom), busca(mueble)
        if a and m:
            w = m.get_actor_transform().transform_location(C.V(x, y, z))
            a.set_editor_property("pico", a.get_actor_transform().inverse_transform_location(w))
            a.set_editor_properties({"grosor": 1.0, "abre": .22, "hilos": 3})
            r.append(nom)
    return r


def piletas():
    """El agua de la bacha y del lavatorio, en el centro y fondo de cada modelo."""
    if not hasattr(unreal, "Pileta"):
        return "falta compilar"
    r = []
    for nom, mueble, canilla, p, medio, hondo, abajo in (("Pileta_cocina", "SH_bajo_bacha", "Canilla_cocina", (0, 2, 70.5), (22, 18), 14.0, .97),
                                                         ("Pileta_bano", "SH_lavatorio", "Canilla_bano", (0, 1, 65.5), (19, 12.5), 9.0, .35)):
        m, c = busca(mueble), busca(canilla)
        if not m or not c or cuadra.hay(nom):
            continue
        t = m.get_actor_transform()
        w = t.transform_location(C.V(*p))
        a = cuadra.poner(unreal.Pileta, nom, w.x, w.y, w.z, m.get_actor_rotation().yaw, ("Guardar",))
        a.set_editor_properties({"canilla": c, "medio": unreal.Vector2D(*medio), "hondo": hondo, "abajo": abajo})
        r.append(nom)
    return r


def todo():
    r = {}
    for f in (materiales, agua, piletas, fuego, vidrios, pasaje, calle, quietos, puerta_patio, cocina):
        try:
            r[f.__name__] = f()
        except Exception as e:  # noqa: BLE001 - que una falle no frena a las demás
            r[f.__name__] = repr(e)[:200]
    return r
