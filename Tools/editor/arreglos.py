"""Agrega el timbre que se toca y el material de las llamas. Sólo suma."""
import unreal

import armar_casa as C
import cuadra

MEL = unreal.MaterialEditingLibrary


def llama():
    p = f"{cuadra.MAT}/M_Llama"
    if cuadra.EAL.does_asset_exist(p):
        return False
    m = cuadra.AT.create_asset("M_Llama", cuadra.MAT, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_properties({"blend_mode": unreal.BlendMode.BLEND_ADDITIVE, "shading_model": unreal.MaterialShadingModel.MSM_UNLIT, "two_sided": True, "used_with_instanced_static_meshes": True})
    c = MEL.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -300, 0)
    c.set_editor_property("constant", unreal.LinearColor(0.25, 0.75, 3.2))
    MEL.connect_material_property(c, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    MEL.recompile_material(m)
    cuadra.EAL.save_asset(p)
    return True


def todo():
    r = {"llama": llama()}
    if not cuadra.hay("Timbre"):
        # Donde esté el timbre que ya se ve, aunque lo hayas corrido.
        v = next((a for a in C.ACT.get_all_level_actors() if "Timbre" in a.get_actor_label()), None)
        p = v.get_actor_bounds(False)[0] if v else C.V(381, 90, 123)
        cuadra.poner(unreal.TimbreCasa, "Timbre", p.x, p.y, p.z)
        r["timbre"] = True
    return r
