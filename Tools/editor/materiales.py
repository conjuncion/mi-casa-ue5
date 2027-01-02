"""Materiales de la casa: un maestro para superficies y otro para vidrio, con instancias por uso. Corre en el editor."""
import os

import unreal

RAIZ = os.path.abspath(unreal.SystemLibrary.get_project_directory())
FUENTE = os.path.join(RAIZ, "Saved/Claude/fuente/texturas")
TEX = "/Game/ThirdParty/PolyHaven/Texturas"
MAT = "/Game/MiCasa/Materiales"
MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary
AT = unreal.AssetToolsHelpers.get_asset_tools()
C = unreal.LinearColor

# nombre: (textura, tinte, tamaño en cm de la repetición, rugosidad x, fuerza del relieve, desaturar)
INSTANCIAS = {
    "MuroClaro": ("plastered_wall_04", (0.88, 0.85, 0.78), 260, 1.0, 0.35, 1), "MuroRojo": ("plastered_wall_04", (0.42, 0.018, 0.024), 220, 0.9, 0.7, 1),
    "MuroDormi": ("plastered_wall_04", (0.84, 0.79, 0.68), 260, 1.0, 0.35, 1), "MuroNaranja": ("plastered_wall_04", (0.62, 0.24, 0.07), 220, 1.0, 0.7, 1),
    "MuroCocina": ("plastered_wall_04", (0.84, 0.82, 0.76), 220, 0.95, 0.7, 1), "MuroFondo": ("plastered_wall_04", (0.84, 0.81, 0.73), 260, 1.0, 0.35, 1),
    "Cielorraso": ("plastered_wall_04", (0.86, 0.84, 0.79), 300, 1.1, 0.4, 1), "Garage": ("grey_plaster_02", (0.95, 0.90, 0.80), 260, 1.0, 1.0, 0),
    "Patio": ("white_plaster_02", (1.0, 0.95, 0.85), 260, 1.0, 1.0, 0), "Exterior": ("white_plaster_02", (0.92, 0.86, 0.74), 280, 1.0, 1.0, 0),
    "Medianera": ("concrete_floor_01", (0.6, 0.6, 0.6), 300, 1.0, 1.0, 0), "AzulejoBano": ("long_white_tiles", (0.90, 0.92, 0.90), 120, 0.55, 1.0, 1),
    "PisoMadera": ("laminate_floor_02", (0.95, 0.86, 0.76), 220, 0.9, 0.8, 0), "PisoMaderaOscura": ("laminate_floor_02", (0.70, 0.56, 0.46), 220, 0.9, 0.8, 0),
    "PisoCocina": ("floor_tiles_06", (0.95, 0.95, 0.95), 160, 0.7, 0.8, 1), "PisoBano": ("interior_tiles", (0.95, 0.95, 0.95), 140, 0.8, 1.0, 0),
    "PisoGarage": ("garage_floor", (0.9, 0.82, 0.74), 300, 1.0, 1.0, 0), "PisoPatio": ("patio_tiles", (0.85, 0.72, 0.62), 200, 1.0, 1.0, 0),
    "PisoFondo": ("laminate_floor_02", (0.80, 0.68, 0.56), 220, 0.85, 0.8, 0), "Chapa": ("corrugated_iron_02", (1.0, 1.0, 1.0), 200, 1.0, 1.0, 0),
    "ChapaPorton": ("corrugated_iron_02", (0.30, 0.36, 0.40), 200, 0.8, 0.6, 0), "Asfalto": ("asphalt_01", (0.8, 0.8, 0.8), 300, 1.0, 1.0, 0),
    "Vereda": ("pavement_04", (1.3, 1.25, 1.15), 220, 1.0, 1.0, 0), "Cordon": ("concrete_floor_01", (0.9, 0.9, 0.88), 200, 1.0, 1.0, 0),
    "Tierra": ("concrete_floor_01", (0.35, 0.28, 0.2), 300, 1.0, 1.0, 0), "MaderaVieja": ("plastered_wall_04", (0.80, 0.77, 0.70), 300, 0.9, 0.2, 1),
    "Marco": ("plastered_wall_04", (0.80, 0.78, 0.72), 300, 0.6, 0.1, 1), "Zocalo": ("plastered_wall_04", (0.80, 0.78, 0.72), 300, 0.6, 0.1, 1),
    "PuertaCrema": ("plastered_wall_04", (0.82, 0.79, 0.71), 300, 0.55, 0.1, 1), "PuertaVerde": ("oak_veneer_01", (0.035, 0.10, 0.075), 120, 0.55, 0.6, 1),
    "PuertaOscura": ("dark_wood", (0.45, 0.28, 0.2), 120, 0.8, 0.8, 0), "Aluminio": ("metal_plate_02", (0.55, 0.56, 0.57), 200, 0.8, 0.2, 1),
    "PlasticoBlanco": ("plastered_wall_04", (0.82, 0.80, 0.74), 400, 0.55, 0.0, 1), "Tela": ("rough_linen", (0.9, 0.86, 0.78), 60, 1.0, 1.0, 1),
    "Tabla": ("wood_floor", (0.75, 0.60, 0.45), 120, 1.1, 1.0, 0),
    "Provisorio": ("plastered_wall_04", (0.35, 0.36, 0.38), 200, 1.0, 0.0, 1),
}


def borrar(p):
    if EAL.does_asset_exist(p):
        EAL.delete_asset(p)


def texturas():
    """Importa las texturas que falten. ARM y N van lineales."""
    tareas = []
    for k in sorted({v[0] for v in INSTANCIAS.values()}):
        for s in ("D", "N", "ARM"):
            n, f = f"T_{k}_{s}", os.path.join(FUENTE, k, f"T_{k}_{s}.jpg")
            if os.path.exists(f) and not EAL.does_asset_exist(f"{TEX}/{n}"):
                t = unreal.AssetImportTask()
                t.set_editor_properties({"filename": f, "destination_path": TEX, "destination_name": n, "automated": True, "save": False, "replace_existing": True})
                tareas.append(t)
    if tareas:
        AT.import_asset_tasks(tareas)
    for k in sorted({v[0] for v in INSTANCIAS.values()}):
        for s in ("N", "ARM"):
            t = unreal.load_asset(f"{TEX}/T_{k}_{s}")
            if t:
                t.set_editor_property("srgb", False)
                t.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP if s == "N" else unreal.TextureCompressionSettings.TC_MASKS)
    EAL.save_directory(TEX)
    return len(tareas)


def maestro():
    """Proyección por ejes del mundo: los muros y pisos no necesitan UV y la escala es real en todos lados."""
    p = f"{MAT}/M_Superficie"
    if EAL.does_asset_exist(p):
        return unreal.load_asset(p)
    m = AT.create_asset("M_Superficie", MAT, unreal.Material, unreal.MaterialFactoryNew())

    def nodo(c, x, y, **kw):
        e = MEL.create_material_expression(m, c, x, y)
        for a, v in kw.items():
            e.set_editor_property(a, v)
        return e

    def une(a, ao, b, bi):
        if not MEL.connect_material_expressions(a, ao, b, bi):
            raise RuntimeError(f"no conecta {a.get_name()}.{ao} -> {b.get_name()}.{bi}")

    tam = nodo(unreal.MaterialExpressionScalarParameter, -1700, 300, parameter_name="Tamano", default_value=200.0)
    wat = unreal.load_asset("/Engine/Functions/Engine_MaterialFunctions01/Texturing/WorldAlignedTexture")
    wan = unreal.load_asset("/Engine/Functions/Engine_MaterialFunctions01/Texturing/WorldAlignedNormal")
    tam3 = nodo(unreal.MaterialExpressionAppendVector, -1500, 300)
    tam2 = nodo(unreal.MaterialExpressionAppendVector, -1600, 300)
    une(tam, "", tam2, "A"); une(tam, "", tam2, "B"); une(tam2, "", tam3, "A"); une(tam, "", tam3, "B")
    sal = {}
    for i, (s, f) in enumerate((("D", wat), ("N", wan), ("ARM", wat))):
        t = nodo(unreal.MaterialExpressionTextureObjectParameter, -1500, -300 + i * 250, parameter_name=s, texture=unreal.load_asset(f"{TEX}/T_plastered_wall_04_{s}"))
        t.set_editor_property("sampler_type", {"D": unreal.MaterialSamplerType.SAMPLERTYPE_COLOR, "N": unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL,
                                               "ARM": unreal.MaterialSamplerType.SAMPLERTYPE_MASKS}[s])
        c = nodo(unreal.MaterialExpressionMaterialFunctionCall, -1100, -300 + i * 250)
        c.set_material_function(f)
        ent = [str(x) for x in MEL.get_material_expression_input_names(c)]
        une(t, "", c, next(x for x in ent if x.startswith("TextureObject")))
        une(tam3, "", c, next(x for x in ent if x.startswith("TextureSize")))
        sal[s] = c
    tinte = nodo(unreal.MaterialExpressionVectorParameter, -900, -560, parameter_name="Tinte", default_value=C(0.8, 0.8, 0.8, 1))
    des = nodo(unreal.MaterialExpressionScalarParameter, -900, -420, parameter_name="Desaturar", default_value=0.0)
    gris = nodo(unreal.MaterialExpressionDesaturation, -700, -320)
    une(sal["D"], "XYZ Texture", gris, ""); une(des, "", gris, "Fraction")
    col = nodo(unreal.MaterialExpressionMultiply, -450, -380)
    une(gris, "", col, "A"); une(tinte, "", col, "B")
    # Variación grande y muy suave: rompe la repetición de la textura en paredes largas.
    pos = nodo(unreal.MaterialExpressionWorldPosition, -900, -760)
    ruido = nodo(unreal.MaterialExpressionNoise, -700, -760, scale=0.006, levels=2, output_min=0.90, output_max=1.06, quality=1)
    une(pos, "", ruido, "")
    col2 = nodo(unreal.MaterialExpressionMultiply, -250, -420)
    une(col, "", col2, "A"); une(ruido, "", col2, "B")
    MEL.connect_material_property(col2, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mascaras = {}
    for i, (n, canal) in enumerate((("AO", "r"), ("Rug", "g"), ("Met", "b"))):
        k = nodo(unreal.MaterialExpressionComponentMask, -700, 160 + i * 110, r=canal == "r", g=canal == "g", b=canal == "b", a=False)
        une(sal["ARM"], "XYZ Texture", k, "")
        mascaras[n] = k
    rx = nodo(unreal.MaterialExpressionScalarParameter, -700, 520, parameter_name="Rugosidad", default_value=1.0)
    rug = nodo(unreal.MaterialExpressionMultiply, -450, 260)
    une(mascaras["Rug"], "", rug, "A"); une(rx, "", rug, "B")
    MEL.connect_material_property(rug, "", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.connect_material_property(mascaras["AO"], "", unreal.MaterialProperty.MP_AMBIENT_OCCLUSION)
    MEL.connect_material_property(mascaras["Met"], "", unreal.MaterialProperty.MP_METALLIC)
    plano = nodo(unreal.MaterialExpressionVertexNormalWS, -700, 20)
    fz = nodo(unreal.MaterialExpressionScalarParameter, -700, 90, parameter_name="Relieve", default_value=1.0)
    mez = nodo(unreal.MaterialExpressionLinearInterpolate, -450, 0)
    une(plano, "", mez, "A"); une(sal["N"], "XYZ Texture", mez, "B"); une(fz, "", mez, "Alpha")
    m.set_editor_property("tangent_space_normal", False)
    MEL.connect_material_property(mez, "", unreal.MaterialProperty.MP_NORMAL)
    MEL.recompile_material(m)
    EAL.save_asset(p)
    return m


def vidrio():
    p = f"{MAT}/MI_Vidrio"
    if EAL.does_asset_exist(p):
        return
    m = AT.create_asset("M_Vidrio", MAT, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property("translucency_lighting_mode", unreal.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
    for n, v, prop in (("Tinte", C(0.75, 0.86, 0.82, 1), unreal.MaterialProperty.MP_BASE_COLOR), ("Opacidad", 0.10, unreal.MaterialProperty.MP_OPACITY),
                       ("Rugosidad", 0.03, unreal.MaterialProperty.MP_ROUGHNESS), ("Especular", 0.6, unreal.MaterialProperty.MP_SPECULAR)):
        e = MEL.create_material_expression(m, unreal.MaterialExpressionVectorParameter if isinstance(v, C) else unreal.MaterialExpressionScalarParameter, -400, 0)
        e.set_editor_property("parameter_name", n)
        e.set_editor_property("default_value", v)
        MEL.connect_material_property(e, "", prop)
    MEL.recompile_material(m)
    i = AT.create_asset("MI_Vidrio", MAT, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(i, m)
    EAL.save_directory(MAT)


def instancias():
    m = maestro()
    for n, (t, c, tam, rug, rel, des) in INSTANCIAS.items():
        p = f"{MAT}/MI_{n}"
        i = unreal.load_asset(p) if EAL.does_asset_exist(p) else AT.create_asset(f"MI_{n}", MAT, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        MEL.set_material_instance_parent(i, m)
        for s in ("D", "N", "ARM"):
            x = unreal.load_asset(f"{TEX}/T_{t}_{s}")
            if x:
                MEL.set_material_instance_texture_parameter_value(i, s, x)
        # El revoque original refleja un 35 %: se compensa para que una pared crema sea crema.
        k = 2.3 if t == "plastered_wall_04" and n != "Provisorio" else 1.0
        MEL.set_material_instance_vector_parameter_value(i, "Tinte", C(*(x * k for x in c), 1))
        for k, v in (("Tamano", tam), ("Rugosidad", rug), ("Relieve", rel), ("Desaturar", des)):
            MEL.set_material_instance_scalar_parameter_value(i, k, v)
        MEL.update_material_instance(i)
    EAL.save_directory(MAT)
    return len(INSTANCIAS)
