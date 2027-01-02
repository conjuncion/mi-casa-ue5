"""Pone lo que se usa: muebles que se abren, aparatos, objetos para agarrar, asientos, camas y escondites. Corre en el editor."""
import json
import os

import unreal

import armar_casa as C
import modelos as M
import sh3d

V, R, ACT, EAL = C.V, C.R, C.ACT, M.EAL
PARTES = json.load(open(os.path.join(sh3d.FUENTE, "partes.json"))) if os.path.exists(os.path.join(sh3d.FUENTE, "partes.json")) else {}


def nuevo(cls, x, y, z, yaw=0, nombre="", carpeta="Mecanicas", tags=()):
    a = ACT.spawn_actor_from_class(cls, V(x, y, z), R(yaw=yaw, pitch=0, roll=0))
    a.set_actor_label(nombre or cls.__name__)
    a.set_folder_path(carpeta)
    a.tags = [unreal.Name(t) for t in ("Mecanica",) + tuple(tags)]
    return a


def malla_partes():
    """Colisión exacta en cuerpos y cajones: así las cosas entran y se apoyan."""
    for k, p in PARTES.items():
        for i in ["c"] + [n for n, h in enumerate(p["hojas"]) if h["t"] == "cajon"]:
            m = unreal.load_asset(sh3d.ruta(f"{k}-{i}"))
            if m:
                b = m.get_editor_property("body_setup")
                b.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
                EAL.save_loaded_asset(m)


NOMBRES = {"bajo": "bajo mesada", "cajonera": "cajón", "alacena": "alacena", "heladera": "heladera"}


def muebles():
    """Cambia cada mueble entero por cuerpo + hojas que se mueven."""
    n = 0
    for a in list(ACT.get_all_level_actors()):
        k = a.get_actor_label().replace("SH_", "")
        if not a.actor_has_tag("Amueblado") or k not in PARTES:
            continue
        p, t = a.get_actor_location(), a.get_actor_rotation()
        carpeta = str(a.get_folder_path())
        # El modelo entero está centrado en su origen: cuerpo y hojas usan el mismo lugar.
        c = a.static_mesh_component
        c.set_static_mesh(unreal.load_asset(sh3d.ruta(f"{k}-c")))
        a.set_actor_label(f"SH_{k}_cuerpo")
        for i, h in enumerate(PARTES[k]["hojas"]):
            m = unreal.load_asset(sh3d.ruta(f"{k}-{i}"))
            if h["vacia"] or not m:
                continue
            bis = V(h["b"], PARTES[k]["z"], 0) if h["t"] == "puerta" else V(0, 0, 0)
            d = unreal.MathLibrary.greater_greater_vector_rotator(bis, t)
            q = nuevo(unreal.PiezaMovil, p.x + d.x, p.y + d.y, p.z, t.yaw, f"Abre_{k}_{i}", carpeta, ("Guardar",))
            n += 1
            q.set_editor_properties({"nombre": "cajón" if h["t"] == "cajon" else "puerta de la heladera" if k == "heladera" else NOMBRES[k], "clave": f"{k}{n}", "ruido": 0.08})
            if h["t"] == "puerta":
                q.set_editor_property("angulo", 105 if h["b"] < 0 else -105)
            else:
                q.set_editor_properties({"movimiento": unreal.Movimiento.DESLIZA, "recorrido": V(0, 40, 0), "segundos": 0.5})
                x0, x1, y0, y1 = h["x"][0] + 5, h["x"][1] - 5, h["y"][0] + 3, h["y"][1] - 3
                q.hueco.set_editor_property("relative_location", V(0, (PARTES[k]["fondo"] + PARTES[k]["z"]) / 2, (y0 + y1) / 2))
                q.hueco.set_box_extent(V((x1 - x0) / 2, (PARTES[k]["z"] - PARTES[k]["fondo"]) / 2 - 3, (y1 - y0) / 2))
            q.malla.set_static_mesh(m)
            q.malla.set_editor_property("relative_location", V(-bis.x, -bis.y, 0))
    return n


PH, CIL, ESF = "ph:", "/Engine/BasicShapes/Cylinder", "/Engine/BasicShapes/Sphere"
MALLAS = {
    "Desodorante": "lubricant_spray", "AerosolDePintura": "lubricant_spray", "Insecticida": "lubricant_spray", "AireComprimido": "lubricant_spray",
    "Matafuegos": "korean_fire_extinguisher_01", "Destornillador": "flathead_screwdriver", "Barreta": "crowbar_01", "Pinza": "pliers", "Linterna": "small_plastic_torch",
    "Pava": "vintage_electric_kettle", "Olla": "pot_enamel_01", "Cacerola": "sh:olla", "Pelota": "dirty_football", "Caja": "cardboard_box_01",
    "CajonDeMadera": "plastic_crate_01", "Termo": "modified_thermos", "Grabadora": "portable_cassette_player", "Vaso": "sh:vaso", "Cuchillo": "sh:cuchillo",
    "Cuchara": "sh:cuchara", "Leche": "sh:leche", "Yogur": "sh:yogur", "Gaseosa": "sh:botella", "Verduras": "yellow_onion", "LamparaNueva": "lightbulb_01",
    "LataVacia": "russian_food_cans_01",
}
# (tipo, x, y, z)
OBJETOS = (
    # garage
    ("Barreta", -290, 285, 66), ("Destornillador", -288, 262, 64), ("Pinza", -288, 245, 64), ("Masilla", -290, 225, 64), ("Clavo", -285, 215, 64), ("Clavo", -285, 210, 64),
    ("CintaAdhesiva", -288, 262, 36), ("Cable", -288, 240, 36), ("Soga", -288, 215, 40), ("AerosolDePintura", -288, 285, 36), ("Desodorante", -288, 275, 36),
    ("AireComprimido", -288, 228, 102), ("Insecticida", -288, 240, 102), ("LataVacia", -288, 262, 102), ("LamparaNueva", -288, 280, 102),
    ("Matafuegos", 236, 530, 2), ("Plomada", -50, 480, 8), ("Plomada", -38, 480, 8), ("Ladrillo", -135, 515, 6), ("Ladrillo", -135, 490, 6), ("Pelota", -180, 400, 16),
    ("Caja", -190, 490, 4), ("CajonDeMadera", 40, 500, 4), ("Iman", -36, 505, 6),
    # living
    ("Pegamento", -500, 200, 82), ("Pilas", -455, 190, 82), ("Linterna", -440, 212, 84), ("Grabadora", -515, 190, 82), ("Mochila", -350, 215, 4), ("Almohadon", -290, -50, 60),
    # dormitorio de Ernesto
    ("Dormilon", 168, -466, 58), ("LlaveAzul", -88, -462, 58), ("Linterna", 155, -462, 58), ("Bolso", -60, -260, 4), ("SensorDeMovimiento", 205, -240, 46),
    # pieza
    ("Handy", -500, -372, 69), ("Almohada", -289, -432, 60),
    # cocina
    ("Pava", -592, 200, 88), ("Olla", -592, 172, 88), ("Cacerola", -740, 378, 90), ("Crisol", -600, 255, 90), ("Vaso", -790, 105, 90), ("Vaso", -600, 300, 90), ("Vaso", -600, 290, 90),
    ("Termo", -735, 105, 90), ("Yerba", -735, 140, 90), ("Vela", -790, 150, 90), ("Cuchara", -770, 160, 90), ("Cuchara", -770, 166, 90), ("Cuchillo", -745, 365, 92), ("LataVacia", -600, 60, 90),
    # adentro de cajones y heladera
    ("Cuchillo", -602, 70, 72), ("Cuchara", -612, 62, 72), ("Cuchara", -602, 302, 72), ("Vela", -612, 310, 72), ("Pilas", -602, 62, 54),
    ("Leche", -845, 375, 85), ("Gaseosa", -862, 375, 85), ("Yogur", -878, 372, 85), ("Queso", -850, 375, 114), ("Manzana", -868, 370, 114), ("Huevos", -850, 375, 142),
    ("Verduras", -862, 375, 64), ("Helado", -850, 375, 8),
    # patio
    ("Ladrillo", -900, -320, 2), ("Ladrillo", -872, -325, 2),
)
COLOR = {"Soga": "Tela", "CintaAdhesiva": "PlasticoBlanco", "Masilla": "MuroClaro", "Vela": "PlasticoBlanco", "Cable": "PuertaVerde", "Ladrillo": "MuroNaranja", "Crisol": "Medianera",
         "Almohada": "PlasticoBlanco", "Almohadon": "PuertaVerde", "Mochila": "PuertaVerde", "Bolso": "MuroRojo", "Dormilon": "MuroRojo", "LlaveAzul": "Aluminio", "Iman": "MuroRojo",
         "Yerba": "PuertaVerde", "Queso": "MuroNaranja", "Manzana": "MuroRojo", "Huevos": "MuroDormi", "Helado": "PlasticoBlanco", "Pegamento": "PlasticoBlanco"}
REDONDOS = {"Soga": CIL, "CintaAdhesiva": CIL, "Vela": CIL, "Cable": CIL, "Crisol": CIL, "Manzana": ESF, "Plomada": CIL, "Pegamento": CIL, "Dormilon": CIL, "Helado": CIL}


def objetos():
    for t, x, y, z in OBJETOS:
        a = nuevo(unreal.ObjetoCasa, x, y, z + 1, 0, f"Cosa_{t}", "Mecanicas/Objetos", ("Guardar",))
        a.set_editor_property("tipo", t)
        if t in MALLAS and EAL.does_asset_exist(M.ruta(MALLAS[t])):
            a.set_editor_property("malla_propia", unreal.load_asset(M.ruta(MALLAS[t])))
        elif t in COLOR:
            a.malla.set_material(0, C.mat(COLOR[t]))
        if t == "Mochila":
            a.set_editor_property("trae_adentro", ["Pegamento", "Plomada"])
        if t == "Bolso":
            a.set_editor_property("trae_adentro", ["CintaAdhesiva", "Soga", "Clavo", "Insecticida"])
    return len(OBJETOS)


def aparato(cls, x, y, z, yaw, tam=None, ver=False, nombre="", **kw):
    """ver=False: el modelo real ya está puesto y esto es sólo la zona que se usa."""
    a = nuevo(cls, x, y, z, yaw, nombre, "Mecanicas/Aparatos", ("Guardar",))
    if tam:
        a.set_editor_property("tamano", V(*tam))
    for k, v in kw.items():
        a.set_editor_property(k, v)
    if not ver:
        a.malla.set_visibility(False, False)
        a.hoja.set_visibility(False, False)
    return a


def aparatos():
    for a in ACT.get_all_level_actors():
        if a.actor_has_tag("Provisorio") and any(s in a.get_actor_label() for s in ("Tabla_clavada", "Teclado", "Candado_rojo")):
            ACT.destroy_actor(a)
    aparato(unreal.Microondas, -598, 120, 102, 180, (34, 46, 28))
    aparato(unreal.Horno, -603, 186, 46, 180, (68, 52, 62), altura_perilla=24.0)
    for i, (x, y) in enumerate(((-590, 172), (-590, 200), (-616, 172), (-616, 200))):
        aparato(unreal.Hornalla, x, y, 87, 180, (18, 18, 3), nombre=f"Hornalla_{i}")
    aparato(unreal.Canilla, -683, 386, 108, -90, (20, 12, 36), nombre="Canilla_cocina")
    aparato(unreal.Canilla, 100, -146, 92, 90, (20, 12, 22), nombre="Canilla_bano")
    aparato(unreal.Canilla, 310, 544, 64, -90, None, True, "Canilla_garage").malla.set_material(0, C.mat("Aluminio"))
    aparato(unreal.Ducha, 224, -118, 195, 0)
    aparato(unreal.Tablero, -100, 128, 141, 90, (44, 50, 54))
    for i, (x, y, z, g) in enumerate(((-498, 236, 35, -90), (-150, -142, 35, -90), (-572, -60, 35, 180), (-175, 117, 35, 90), (-555, -200, 35, 0))):
        aparato(unreal.Enchufe, x, y, z, g, None, True, f"Enchufe_{i}").malla.set_material(0, C.mat("PlasticoBlanco"))
    for i, (x, y, z) in enumerate(((-350, 60, 258), (-50, 240, 293), (-760, -30, 258))):
        aparato(unreal.BocaLuz, x, y, z, 0, None, True, f"Boca_{i}").malla.set_material(0, C.mat("PlasticoBlanco"))
    aparato(unreal.GanchoPolea, -90, 300, 286, 0, None, True).malla.set_material(0, C.mat("Aluminio"))
    aparato(unreal.MateCasa, -755, 160, 93, 180, None, True).malla.set_material(0, C.mat("MaderaVieja"))
    aparato(unreal.FrascoColgado, 150, 300, 215, 0, None, True).malla.set_material(0, C.mat("Vidrio"))
    f = aparato(unreal.PuertaFondo, -1040, 9, 0, 0)
    for a in ACT.get_all_level_actors():
        if isinstance(a, unreal.PiezaMovil) and str(a.get_editor_property("clave")) == "fondo":
            f.set_editor_property("puerta", a)
    # Los tres números del teclado: rojo, verde y azul dan el orden.
    for t, x, y, z, g, c in (("7", -322, 400, 170, 0, (190, 20, 20)), ("2", 231, -215, 160, 180, (20, 140, 50)), ("9", 13, 5, 160, 0, (30, 70, 200))):
        a = nuevo(unreal.TextRenderActor, x, y, z, g, f"Numero_{t}")
        a.text_render.set_text(t)
        a.text_render.set_text_render_color(unreal.Color(r=c[0], g=c[1], b=c[2], a=255))
        a.text_render.set_world_size(16)


def lugares():
    P = unreal.Postura
    # Ojos: dónde queda la vista en el mundo. Escondido, justo afuera de la hoja: se espía por la rendija.
    for txt, pos, x, y, z, ext, ojos, mira in (
        ("Acostarte en tu cama", P.ACOSTADO, -289, -354, 45, (44, 97, 20), (-289, -415, 78), 90), ("Sentarte al escritorio", P.SENTADO, -442, -330, 50, (26, 26, 45), (-450, -330, 118), 180),
        ("Sentarte en el sillón", P.SENTADO, -290, -46, 45, (42, 44, 42), (-290, -40, 112), 90), ("Acostarte en la cama", P.ACOSTADO, 40, -387, 45, (72, 102, 20), (40, -445, 80), 90),
        ("Sentarte en el sofá", P.SENTADO, -1760, 90, 45, (48, 92, 40), (-1745, 90, 112), 0), ("Esconderte en el placard", P.ESCONDIDO, -185, -335, 118, (40, 102, 118), (-148, -335, 150), 0),
        ("Esconderte en el ropero", P.ESCONDIDO, -262, -176, 100, (42, 54, 100), (-310, -176, 148), 180), ("Esconderte debajo de la cama", P.ESCONDIDO, 40, -300, 15, (74, 26, 14), (40, -278, 17), 90),
        ("Esconderte en la ducha", P.ESCONDIDO, 224, -118, 100, (60, 50, 100), (205, -104, 150), 120), ("Esconderte debajo del auto", P.ESCONDIDO, 98, 262, 17, (160, 16, 16), (98, 258, 18), -90),
        ("Sentarte", P.SENTADO, -800, 62, 40, (24, 24, 42), (-800, 62, 135), 90), ("Sentarte", P.SENTADO, -735, 62, 40, (24, 24, 42), (-735, 62, 135), 90),
    ):
        a = nuevo(unreal.LugarCasa, x, y, z, 0, "Lugar_" + C.limpio(txt), "Mecanicas/Lugares")
        sube = 77 if pos == P.ESCONDIDO else 30
        a.set_editor_properties({"texto": txt, "postura": pos, "cuerpo": V(ojos[0] - x, ojos[1] - y, ojos[2] - z - sube), "mira": float(mira)})
        a.zona.set_box_extent(V(*ext))


def todo():
    for a in ACT.get_all_level_actors():
        if a.actor_has_tag("Mecanica"):
            ACT.destroy_actor(a)
    # Lo suelto que ahora es un objeto de verdad deja de ser decoración.
    for a in ACT.get_all_level_actors():
        if a.actor_has_tag("Amueblado") and a.get_actor_label() in ("PH_crowbar_01", "PH_korean_fire_extinguisher_01", "PH_spray_paint_bottles", "PH_modified_thermos", "PH_brass_pot_01",
                                                                    "PH_vintage_electric_kettle", "SH_olla", "PH_tea_set_01") and not a.actor_has_tag("fondo"):
            ACT.destroy_actor(a)
    malla_partes()
    r = [muebles(), objetos()]
    aparatos()
    lugares()
    return r
