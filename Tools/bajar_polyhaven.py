"""Baja de Poly Haven (CC0) los modelos y texturas de la casa. Uso: python Tools/bajar_polyhaven.py <carpeta>

Modelos en glTF y texturas por canal. Lo que ya está no se vuelve a bajar.
"""
import json
import sys
import time
import urllib.request
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

API = "https://api.polyhaven.com/files/"
GRANDES = """vintage_day_bed GothicBed_01 painted_wooden_nightstand side_table_tall_01 drawer_cabinet vintage_cabinet_01
painted_wooden_cabinet modern_wooden_cabinet wooden_bookshelf_worn steel_frame_shelves_01 worn_metal_rack metal_office_desk
wooden_table_02 small_wooden_table_01 dining_table round_wooden_table_01 dining_chair_02 painted_wooden_chair_01
modern_arm_chair_01 Sofa_01 bar_chair_round_01 electric_stove covered_car ornate_mirror_01 standing_chalkboard_01""".split()
CHICOS = """plastic_monobloc_chair_01 desk_lamp_arm_01 modern_ceiling_lamp_01 industrial_wall_sconce security_light Television_01
television_02 classic_laptop gaming_console gamepad boombox cassette_player vintage_microwave vintage_electric_kettle plastic_thermos
modified_thermos brass_pot_01 pot_enamel_01 tea_set_01 power_box_01 exterior_aircon_unit wall_clock korean_public_payphone_01
korean_fire_extinguisher_01 throw_pillows_01 cardboard_box_01 wooden_crate_01 wooden_crate_02 crowbar_01 flathead_screwdriver
spray_paint_bottles lubricant_spray measuring_tape_01 vintage_flashlight small_plastic_torch vintage_radio_transceiver
portable_cassette_player wine_bottles_01 dirty_football medical_box all_purpose_cleaner bleach_bottle trashbag metal_toolbox
metal_tool_chest bench_vice_01 cross_pein_hammer pliers handsaw_wood ladder_sectioned_01 plastic_broom plastic_crate_01 old_tyre
hanging_picture_frame_01 hanging_picture_frame_02 standing_picture_frame_01 book_encyclopedia_set_01 decorative_book_set_01
stationery_supplies office_notepads binder_notebook clipboard alarm_clock_01 mantel_clock_01 ceramic_vase_01 potted_plant_01
potted_plant_02 potted_plant_04 pachira_aquatica_01 lemon yellow_onion croissant long_life_food russian_food_cans_01
wooden_cutting_board wooden_bowl_01 wooden_spoon street_lamp_01 modular_electricity_poles metal_trash_can utility_box_02
lightbulb_01 industrial_pipe_lamp ceiling_fan security_camera_01""".split()
TEXTURAS = """plastered_wall_04 beige_wall_001 painted_plaster_wall white_plaster_02 grey_plaster_02 worn_plaster_wall damaged_plaster
wood_floor old_wooden_floor_01 laminate_floor_02 herringbone_parquet floor_tiles_06 interior_tiles long_white_tiles terrazzo_tiles
patio_tiles garage_floor corrugated_iron_02 asphalt_01 pavement_04 concrete_floor_01 dark_wood oak_veneer_01 rough_linen
brick_wall_001 metal_plate_02""".split()


def traer(url, destino, intentos=4):
    destino = Path(destino)
    if destino.exists() and destino.stat().st_size:
        return
    destino.parent.mkdir(parents=True, exist_ok=True)
    for i in range(intentos):
        try:
            pedido = urllib.request.Request(url, headers={"User-Agent": "mi-casa-ue5"})
            with urllib.request.urlopen(pedido, timeout=60) as r:
                datos = r.read()
            destino.write_bytes(datos)
            return
        except OSError:
            if i == intentos - 1:
                raise
            time.sleep(2 + 3 * i)


def pedir(clave):
    pedido = urllib.request.Request(API + clave, headers={"User-Agent": "mi-casa-ue5"})
    with urllib.request.urlopen(pedido, timeout=60) as r:
        return json.load(r)


def modelo(base, clave, res):
    carpeta = base / "modelos" / clave
    g = pedir(clave)["gltf"]
    g = g.get(res) or g[sorted(g)[0]]
    for ruta, f in g["gltf"].get("include", {}).items():
        if not Path(ruta).is_absolute() and ".." not in Path(ruta).parts:
            traer(f["url"], carpeta / ruta)
    traer(g["gltf"]["url"], carpeta / f"{clave}.gltf")


def textura(base, clave):
    f = pedir(clave)
    for canal, sufijo in (("Diffuse", "D"), ("nor_dx", "N"), ("arm", "ARM")):
        traer(f[canal]["2k"]["jpg"]["url"], base / "texturas" / clave / f"T_{clave}_{sufijo}.jpg")


def main():
    base = Path(sys.argv[1])
    tareas = [(modelo, (base, k, "2k")) for k in GRANDES] + [(modelo, (base, k, "1k")) for k in CHICOS]
    tareas += [(textura, (base, k)) for k in TEXTURAS]
    fallos = []

    def hacer(t):
        try:
            t[0](*t[1])
        except Exception as e:  # noqa: BLE001 - un modelo que falla no frena al resto
            fallos.append(f"{t[1][1]}: {e!r}")

    with ThreadPoolExecutor(6) as ex:
        list(ex.map(hacer, tareas))
    (base / "listo.txt").write_text("\n".join(fallos) or "todo bien", encoding="utf-8")


if __name__ == "__main__":
    main()
