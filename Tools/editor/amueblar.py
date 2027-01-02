"""Coloca los modelos en cada ambiente. Rehace sólo lo etiquetado "Amueblado". Corre en el editor."""
import unreal

import modelos as M

# ambiente: (modelo, x, y, z, giro, escala)
LUGARES = {
    "pieza": [
        ("metal_office_desk", -516, -337, 0, 90, .85), ("dining_chair_02", -442, -330, 0, -100, 1), ("vintage_day_bed", -279, -354, 0, 90, 1),
        ("painted_wooden_cabinet", -268, -163, 0, 90, 1), ("painted_wooden_nightstand", -351, -433, 0, 0, 1), ("drawer_cabinet", -440, -434, 0, 0, 1),
        ("classic_laptop", -522, -337, 67, 90, .8), ("desk_lamp_arm_01", -528, -272, 67, 60, .8), ("stationery_supplies", -500, -390, 67, 20, 1),
        ("binder_notebook", -490, -290, 67, 80, .8), ("gaming_console", -505, -404, 67, 70, .9), ("alarm_clock_01", -351, -440, 62, 15, 1),
        ("boombox", -268, -163, 118, 90, .8), ("standing_chalkboard_01", -500, -140, 0, 10, .8), ("cardboard_box_01", -540, -190, 0, 12, 1),
        ("dirty_football", -470, -190, 0, 0, 1), ("modern_ceiling_lamp_01", -340, -277, 165, 0, 1), ("hanging_picture_frame_02", -300, -458.5, 150, 0, 1),
        ("book_encyclopedia_set_01", -440, -436, 126, 0, 1), ("throw_pillows_01", -279, -425, 50, 0, .55)],
    "living": [
        ("wooden_table_02", -485, 200, 0, 0, 1), ("painted_wooden_chair_01", -485, 150, 0, 180, 1), ("industrial_pipe_lamp", -525, 215, 80, 30, 1),
        ("vintage_radio_transceiver", -470, 210, 80, 0, .7), ("wooden_bookshelf_worn", -529, 82, 0, 90, .9), ("modern_arm_chair_01", -435, 75, 0, 60, .9),
        ("modern_arm_chair_01", -382, 180, 0, -60, .9), ("side_table_tall_01", -362, 102, 0, 0, .8), ("plastic_thermos", -362, 102, 61, 0, .9),
        ("book_encyclopedia_set_01", -529, 60, 115, 90, 1), ("hanging_picture_frame_01", -440, 235.5, 140, 0, 1), ("modern_ceiling_lamp_01", -445, 51, 180, 0, .85),
        ("potted_plant_02", -222, -60, 0, 0, .6)],
    "hall": [("side_table_tall_01", -140, 30, 0, 0, 1), ("ceramic_vase_01", -140, 30, 76, 0, .8), ("hanging_picture_frame_02", -60, 48.5, 140, 0, 1)],
    "dorm": [
        ("GothicBed_01", 40, -398, 0, 0, 1), ("painted_wooden_nightstand", 150, -474, 0, 0, .9), ("painted_wooden_nightstand", -72, -474, 0, 0, .9),
        ("industrial_pipe_lamp", 150, -474, 56, 0, .9), ("industrial_pipe_lamp", -72, -474, 56, 0, .9), ("drawer_cabinet", -190, -300, 0, 90, 1), ("drawer_cabinet", -190, -416, 0, 90, 1),
        ("modern_wooden_cabinet", 206, -262, 0, 90, .65), ("Television_01", 204, -262, 44, 90, 1), ("painted_wooden_chair_01", -40, -215, 0, 150, 1),
        ("hanging_picture_frame_01", 60, -179.5, 130, 180, 1), ("ceiling_fan", 70, -350, 208, 0, .9), ("vintage_radio_transceiver", -72, -480, 56, 0, .4)],
    "cocina": [
        ("wooden_table_02", -765, 127, 0, 90, (1.15, .95, 1.1)), ("bar_chair_round_01", -800, 62, 0, 0, 1), ("bar_chair_round_01", -735, 62, 0, 40, 1),
        ("bar_chair_round_01", -798, 195, 0, 10, 1), ("bar_chair_round_01", -735, 195, 0, 70, 1), ("electric_stove", -603, 178, 0, 90, 1),
        ("painted_wooden_cabinet", -602, 85, 0, 90, (1, 1, .75)), ("painted_wooden_cabinet", -602, 272, 0, 90, (1, 1, .75)),
        ("painted_wooden_cabinet", -745, 382, 0, 0, (1, 1, .75)), ("vintage_microwave", -604, 75, 89, 90, .55), ("brass_pot_01", -600, 165, 86, 0, .8),
        ("vintage_electric_kettle", -600, 250, 89, 40, .9), ("tea_set_01", -602, 300, 89, 90, .5), ("wooden_cutting_board", -770, 378, 89, 10, 1),
        ("wooden_bowl_01", -765, 127, 88, 0, 1), ("lemon", -762, 124, 91, 0, 1), ("lemon", -770, 131, 91, 50, 1), ("yellow_onion", -757, 133, 91, 0, 1),
        ("modified_thermos", -735, 110, 88, 20, 1), ("wall_clock", -595, 411, 165, 0, 1), ("wine_bottles_01", -745, 395, 89, 0, .7),
        ("potted_plant_02", -905, -60, 0, 0, .8), ("metal_trash_can", -660, 395, 0, 0, .3)],
    "garage": [
        ("covered_car", 98, 352, 0, 90, 1), ("metal_tool_chest", -288, 150, 0, 90, 1), ("worn_metal_rack", -292, 250, 0, 90, 1), ("bench_vice_01", -288, 150, 65, 90, 1),
        ("ladder_sectioned_01", -180, 545, 0, 0, 1), ("wooden_crate_02", -270, 490, 0, 90, .9), ("wooden_crate_01", -90, 520, 0, 0, 1),
        ("old_tyre", -30, 535, 0, 0, 1), ("old_tyre", 30, 538, 0, 8, 1), ("metal_toolbox", -290, 235, 62, 90, 1), ("power_box_01", -100, 126, 118, 180, 1),
        ("korean_fire_extinguisher_01", 236, 530, 0, 0, .8), ("plastic_broom", 330, 530, 0, 0, 1), ("spray_paint_bottles", -225, 478, 0, 0, 1),
        ("crowbar_01", -290, 270, 62, 80, 1), ("trashbag", 320, 145, 0, 0, 1), ("plastic_monobloc_chair_01", -120, 165, 0, 200, 1),
        ("plastic_crate_01", -40, 155, 0, 15, 1), ("potted_plant_01", -446, 500, 0, 0, .8), ("potted_plant_02", -700, 505, 0, 0, 1)],
    "patio": [
        ("round_wooden_table_01", -755, -290, 0, 0, .75), ("plastic_monobloc_chair_01", -675, -290, 0, -90, 1), ("plastic_monobloc_chair_01", -835, -290, 0, 90, 1),
        ("plastic_monobloc_chair_01", -755, -210, 0, 0, 1), ("plastic_monobloc_chair_01", -755, -370, 0, 180, 1), ("potted_plant_01", -910, -405, 0, 0, 1),
        ("potted_plant_02", -610, -405, 0, 0, 1.1), ("plastic_crate_01", -600, -150, 0, 20, 1)],
    "fondo": [
        ("dining_table", -1400, 50, 0, 90, 1), ("painted_wooden_chair_01", -1310, -5, 0, 90, 1), ("painted_wooden_chair_01", -1310, 100, 0, 90, 1),
        ("painted_wooden_chair_01", -1490, -5, 0, -90, 1), ("painted_wooden_chair_01", -1490, 100, 0, -90, 1), ("painted_wooden_chair_01", -1400, 195, 0, 180, 1),
        ("tea_set_01", -1400, 40, 88, 30, .8), ("croissant", -1390, 95, 89, 0, 1), ("pot_enamel_01", -1410, -20, 88, 0, 1), ("modern_arm_chair_01", -1740, 40, 0, -90, 1), ("modern_arm_chair_01", -1740, 145, 0, -90, 1),
        ("television_02", -1600, 395, 50, 180, 1), ("painted_wooden_cabinet", -1600, 388, 0, 180, (1, .8, .42)), ("drawer_cabinet", -1300, 394, 0, 180, 1),
        ("painted_wooden_chair_01", -1133, 105, 0, 90, 1), ("wall_clock", -1400, 417, 190, 180, 1), ("standing_picture_frame_01", -1320, 388, 93, 190, 1),
        ("hanging_picture_frame_01", -1500, 418.5, 150, 180, 1)],
    "calle": [
        ("street_lamp_01", 620, -700, -2, 90, 1.3), ("street_lamp_01", 620, 900, -2, 90, 1.3), ("utility_box_02", 400, -900, -2, 90, 1),
        ("trashbag", 600, 330, -2, 0, 1), ("korean_public_payphone_01", 1105, 909, 105, -90, 1), ("potted_plant_01", 395, -60, -2, 0, .7)],
}

PANTALLAS = {"modern_ceiling_lamp_01", "industrial_pipe_lamp", "desk_lamp_arm_01", "street_lamp_01"}


def amueblar(*cuales):
    for a in M.ACT.get_all_level_actors():
        if a.actor_has_tag("Amueblado") and (not cuales or any(a.actor_has_tag(c) for c in cuales)):
            M.ACT.destroy_actor(a)
    n = 0
    for amb, filas in LUGARES.items():
        if cuales and amb not in cuales:
            continue
        for k, x, y, z, g, e in filas:
            a = M.poner(k, x, y, z, g, e, f"Muebles/{amb}", tags=(amb,))
            if a and k in PANTALLAS:
                a.static_mesh_component.set_cast_shadow(False)  # la luz sale de adentro
            n += a is not None
    return n
