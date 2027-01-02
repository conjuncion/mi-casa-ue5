"""Arma L_Casa desde el plano de la V37. Corre dentro del editor: py Tools/editor/armar_casa.py

Borra y rehace sólo lo que tiene la etiqueta "Armado"; lo puesto a mano no se toca.
Los huecos del plano (pisos y techos que faltaban en el JSON) están completados acá y anotados en docs/PLANO.md.
"""
import json
import math
import os

import unreal

RAIZ = os.path.abspath(unreal.SystemLibrary.get_project_directory())
MAPA = "/Game/MiCasa/Mapas/L_Casa"
PLANO = json.load(open(os.path.join(RAIZ, "Tools/datos/plano_v37.json"), encoding="utf-8"))
ACT = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
NIV = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
CUBO = unreal.load_asset("/Engine/BasicShapes/Cube")
V, R = unreal.Vector, unreal.Rotator
H = 272  # los muros pasan el cielorraso: así no entra luz por las juntas
MATS = {}


def mat(n):
    """Material por nombre; si todavía no existe usa el gris del motor."""
    if n not in MATS:
        p = f"/Game/MiCasa/Materiales/MI_{n}"
        MATS[n] = unreal.load_asset(p) if unreal.EditorAssetLibrary.does_asset_exist(p) else unreal.load_asset(
            "/Engine/BasicShapes/BasicShapeMaterial")
    return MATS[n]


def marcar(a, nombre, carpeta, *tags):
    a.set_actor_label(nombre)
    a.set_folder_path(carpeta)
    a.tags = [unreal.Name(t) for t in ("Armado",) + tags]
    return a


def caja(nombre, carpeta, x0, x1, y0, y1, z0, z1, m, *tags):
    if x1 - x0 < 0.1 or y1 - y0 < 0.1 or z1 - z0 < 0.1:
        return None
    a = ACT.spawn_actor_from_class(unreal.StaticMeshActor, V((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2))
    c = a.static_mesh_component
    c.set_static_mesh(CUBO)
    c.set_material(0, mat(m))
    a.set_actor_scale3d(V((x1 - x0) / 100, (y1 - y0) / 100, (z1 - z0) / 100))
    return marcar(a, nombre, carpeta, *tags)


def muro(nombre, eje, en, desde, hasta, caras, alto=H, grosor=12, huecos=(), zocalo=True, z0=0):
    """Muro recto. eje 'x': corre a lo largo de X en y=en. caras: material de la cara baja y de la alta.
    huecos: (desde, hasta, z0, z1) para puertas y ventanas."""
    def tramo(n, a, b, za, zb):
        za = -15 if za == 0 else za  # se hunde en el piso: por la junta entraba luz
        for k, (g0, g1) in enumerate(((en - grosor / 2, en), (en, en + grosor / 2))):
            args = (a, b, g0, g1) if eje == "x" else (g0, g1, a, b)
            caja(f"{n}_{'AB'[k]}", "Casa/Muros", *args, za, zb, caras[k])
        # Alma maciza: las dos caras sueltas son finas y Lumen dejaba pasar la luz de afuera.
        g = grosor / 2 - 0.5
        args = (a, b, en - g, en + g) if eje == "x" else (en - g, en + g, a, b)
        caja(f"{n}_N", "Casa/Muros", *args, za, zb, caras[0])

    def zoc(a, b):
        for k, s in enumerate((-1, 1)):
            if caras[k] in SIN_ZOCALO:
                continue
            c0, c1 = sorted((en + s * grosor / 2, en + s * (grosor / 2 + 1.2)))
            args = (a, b, c0, c1) if eje == "x" else (c0, c1, a, b)
            caja(f"Zocalo_{nombre}_{'AB'[k]}", "Casa/Zocalos", *args, 0, 8, "Zocalo")

    p = desde
    for i, (a, b, za, zb) in enumerate(sorted(huecos)):
        tramo(f"Muro_{nombre}_{i}", p, a, z0, alto)
        if zb < alto:
            tramo(f"Muro_{nombre}_{i}_dintel", a, b, zb, alto)
        if za > z0:
            tramo(f"Muro_{nombre}_{i}_antepecho", a, b, z0, za)
        if zocalo:
            zoc(p, a)
            if za > 8:
                zoc(a, b)
        p = b
    tramo(f"Muro_{nombre}_f", p, hasta, z0, alto)
    if zocalo:
        zoc(p, hasta)


SIN_ZOCALO = {"Exterior", "AzulejoBano", "Patio", "Garage", "Medianera"}


def arquitectura():
    L, E = "MuroClaro", "Exterior"
    # Pieza
    muro("PiezaRoja", "x", -466, -572, -224, (E, "MuroRojo"))
    muro("PiezaPatio", "y", -563, -472, -86, ("Patio", "MuroRojo"), huecos=[(-422, -232, 95, 215)])
    muro("PiezaDormi", "y", -229, -472, -98, (L, "MuroDormi"))
    muro("PiezaLiving", "x", -92, -569, -179, (L, L), huecos=[(-438, -352, 0, 208)])
    # Dormitorio
    muro("DormiFrente", "x", -508, -223, 244, (E, "MuroDormi"))
    muro("DormiCalle", "y", 238, -514, -166, ("MuroDormi", E), alto=300, huecos=[(-420, -250, 90, 218)])
    muro("DormiPasillo", "x", -135, -179, 12, ("MuroDormi", L), huecos=[(-131.5, -48.5, 0, 208)])
    muro("DormiBano", "x", -172, 12, 292, ("MuroDormi", "AzulejoBano"))
    muro("DormiNichoA", "x", -172, -223, -185, ("MuroDormi", L), zocalo=False)
    muro("DormiNichoB", "y", -185, -166, -141, (L, "MuroDormi"), zocalo=False)
    # Pasillo y baño
    muro("PasilloLiving", "y", -185, -86, 116, (L, L), huecos=[(-81.5, 1.5, 0, 208)])
    muro("PasilloGarage", "x", 56, -179, 12, (L, "Garage"))
    muro("BanoPasillo", "y", 6, -166, 50, (L, "AzulejoBano"), huecos=[(-81.5, 1.5, 0, 208)])
    muro("BanoGarage", "x", 20, 12, 292, ("AzulejoBano", "Garage"), huecos=[(73, 127, 171, 214)])
    muro("BanoCalle", "y", 286, -166, 14, ("AzulejoBano", E))
    # Living
    muro("LivingGarage", "x", 110, -336, 366, (L, "Garage"), alto=390, huecos=[(-300.5, -209.5, 0, 208)])
    muro("LivingCortina", "y", -330, 116, 425, (L, "Garage"), alto=340, huecos=[(140, 230, 105, 230)])
    muro("LivingFondo", "x", 243, -569, -336, ("MuroNaranja", "Medianera"))
    muro("LivingCocina", "y", -565, -86, 420, ("MuroCocina", L), huecos=[(-81.5, 1.5, 0, 208)])
    # Cocina
    muro("CocinaPasaje", "x", 420, -941, -324, ("MuroCocina", "Garage"), alto=330, huecos=[(-768, -608, 110, 152)])
    muro("CocinaPatio", "x", -96, -1051, -569, ("Patio", "MuroCocina"),
         huecos=[(-990, -920, 0, 230), (-870, -585, 0, 222)])
    muro("CocinaLado", "y", -935, 98, 414, ("Medianera", "MuroCocina"))
    muro("CocinaNicho", "x", 104, -1046, -929, ("MuroCocina", "Medianera"))
    muro("PuertaFondo", "y", -1049, -332, 432, ("MuroFondo", "MuroCocina"), alto=372, huecos=[(-32.5, 50.5, 0, 208)])
    caja("Tabique_heladera", "Casa/Muros", -810, -792, 347, 414, 0, H, "MuroCocina")
    caja("Columna_isla", "Casa/Muros", -850, -830, 99, 149, 0, H, "MuroCocina")
    # Garage, pasaje y frente
    muro("Lateral", "x", 556, -936, 366, ("Garage", E), alto=462)
    muro("PasajeFondo", "y", -930, 426, 550, (E, "Garage"), alto=340, huecos=[(446, 528, 0, 205)])
    muro("Frente", "y", 366, 104, 562, ("Garage", E), alto=390, huecos=[(126, 530, 0, 252)], zocalo=False)
    muro("FrenteBano", "y", 366, -179, 104, ("Medianera", E), alto=390)
    muro("FrenteLado", "x", -173, 232, 372, (E, "Medianera"), alto=390)
    # Patio
    muro("PatioLado", "x", -446, -961, -569, (E, "Patio"), alto=300)
    muro("PatioFondo", "y", -955, -440, -102, (E, "Patio"), alto=300)
    # El fondo
    muro("FondoIzq", "x", -326, -1892, -1043, (E, "MuroFondo"), alto=372)
    muro("FondoDer", "x", 426, -1892, -1043, ("MuroFondo", E), alto=372)
    muro("FondoFin", "y", -1886, -320, 420, (E, "MuroFondo"), alto=372)

    P = "Casa/Pisos"
    for n, x0, x1, y0, y1, m in (
        ("Pieza", -563, -229, -466, -92, "PisoMadera"), ("Living", -565, -185, -92, 110, "PisoMadera"),
        ("LivingFondo", -565, -330, 110, 243, "PisoMadera"), ("Pasillo", -185, 6, -135, 56, "PisoMadera"),
        ("Dormi", -229, 238, -508, -172, "PisoMaderaOscura"), ("DormiEntrada", -185, 6, -172, -135, "PisoMaderaOscura"),
        ("Bano", 6, 286, -172, 20, "PisoBano"), ("Cocina", -935, -565, -96, 420, "PisoCocina"),
        ("PasoFondo", -1049, -935, -96, 104, "PisoCocina"), ("Garage", -330, 372, 110, 556, "PisoGarage"),
        ("Pasaje", -930, -330, 420, 556, "PisoGarage"), ("Fondo", -1886, -1049, -326, 426, "PisoFondo"),
    ):
        caja(f"Piso_{n}", P, x0, x1, y0, y1, -12, 0, m)
    caja("Piso_Patio", P, -955, -563, -446, -96, -14, -2, "PisoPatio")

    caja("Platea", P, -1890, 370, -512, 560, -19.5, -11.5, "Medianera")

    T = "Casa/Techos"
    for n, x0, x1, y0, y1, m in (
        ("Pieza", -563, -229, -466, -92, "Cielorraso"), ("Living", -565, -185, -92, 110, "Cielorraso"),
        ("LivingFondo", -565, -330, 110, 243, "Cielorraso"), ("Pasillo", -185, 6, -135, 56, "Cielorraso"),
        ("Dormi", -229, 238, -508, -172, "Cielorraso"), ("DormiEntrada", -185, 6, -172, -135, "Cielorraso"),
        ("Bano", 6, 286, -172, 20, "Cielorraso"), ("Cocina", -935, -565, -96, 420, "Cielorraso"),
        ("PasoFondo", -1049, -935, -96, 104, "Cielorraso"),
    ):
        caja(f"Techo_{n}", T, x0, x1, y0, y1, 260, 270, m)
    for n, x0, x1, y0, y1 in (("Losa1", -569, 372, -514, 104), ("Losa2", -569, -336, 104, 249), ("Losa3", -1055, -569, -102, 426)):
        caja(n, T, x0, x1, y0, y1, 272, 292, "Exterior")
    # Chapa a dos aguas: garage (340 en los costados, 455 en la medianera) y cuarto del fondo
    chapa("ChapaGarage", -324, 372, 104, 562, 372, 440)
    chapa("ChapaPasaje", -936, -324, 420, 562, 340, 372)
    chapa("ChapaFondo", -1892, -1043, -332, 432, 300, 368, "Cielorraso")
    caja("TapaFondo", T, -1898, -1040, -340, 440, 376, 388, "Exterior")
    for i, x in enumerate((-250, -90, 70, 230)):
        caja(f"Tirante_garage_{i}", T, x - 5, x + 5, 116, 550, 296, 312, "MaderaVieja")
    for i, x in enumerate((-1250, -1466, -1680)):
        caja(f"Tirante_fondo_{i}", T, x - 6, x + 6, -320, 420, 282, 298, "MaderaVieja")


def chapa(nombre, x0, x1, y0, y1, za, zb, m="Chapa"):
    """Techo inclinado: sube de y0 a y1."""
    largo = math.hypot(y1 - y0, zb - za)
    a = ACT.spawn_actor_from_class(unreal.StaticMeshActor, V((x0 + x1) / 2, (y0 + y1) / 2, (za + zb) / 2 + 5))
    a.static_mesh_component.set_static_mesh(CUBO)
    a.static_mesh_component.set_material(0, mat(m))
    a.set_actor_rotation(R(roll=-math.degrees(math.atan2(zb - za, y1 - y0)), pitch=0, yaw=0), False)
    a.set_actor_scale3d(V((x1 - x0) / 100, largo / 100, 0.1))
    marcar(a, nombre, "Casa/Techos")
    # Cierra el triángulo entre el muro y la chapa
    for n, x in (("i", x0 + 6), ("f", x1 - 6)):
        caja(f"{nombre}_cierre_{n}", "Casa/Techos", x - 5, x + 5, y0 + 6, y1 - 6, min(za, 372) - 4, za + 4, "Exterior")


def puerta(nombre, clave, x, y, ancho, yaw, angulo=95, alto=208, grosor=4.5, m="Puerta", ruido=0.16, traba="", marco=True,
           desliza=None, z=0, tag=""):
    """Hoja con bisagra en (x, y); con yaw 0 la hoja corre hacia +Y."""
    a = ACT.spawn_actor_from_class(unreal.PiezaMovil, V(x, y, z), R(yaw=yaw, pitch=0, roll=0))
    a.set_editor_properties({"nombre": nombre, "clave": clave, "angulo": angulo, "ruido": ruido, "motivo_traba": traba})
    if desliza:
        a.set_editor_properties({"movimiento": unreal.Movimiento.DESLIZA, "recorrido": V(*desliza), "segundos": 0.9})
    c = a.malla
    c.set_static_mesh(CUBO)
    c.set_material(0, mat(m))
    c.set_editor_property("relative_location", V(0, ancho / 2, alto / 2 + 0.6))
    c.set_editor_property("relative_scale3d", V(grosor / 100, (ancho - 0.8) / 100, (alto - 1.2) / 100))
    marcar(a, f"Puerta_{clave}", "Casa/Puertas", "Guardar", *( [tag] if tag else []))
    return a


def marco(n, eje, en, a, b, z=208, grosor=12, m="Marco"):
    """Marco y contramarco de una abertura."""
    g = grosor / 2 + 1.6
    for k, (p, q, z0, z1) in enumerate(((a - 7, a, 0, z + 7), (b, b + 7, 0, z + 7), (a, b, z, z + 7))):
        for s in (-1, 1):
            c0, c1 = sorted((en + s * grosor / 2, en + s * g))
            caja(f"Marco_{n}_{k}{s}", "Casa/Marcos", *((p, q, c0, c1) if eje == "x" else (c0, c1, p, q)), z0, z1, m)
    for k, (p, q, z0, z1) in enumerate(((a - 0.2, a + 1, 0, z), (b - 1, b + 0.2, 0, z))):
        caja(f"Jamba_{n}_{k}", "Casa/Marcos", *((p, q, en - grosor / 2, en + grosor / 2) if eje == "x" else (en - grosor / 2, en + grosor / 2, p, q)), z0, z1, m)


def puertas():
    puerta("Puerta de tu pieza", "pieza", -438, -92, 86, -90, desliza=(0, -86, 0), m="PuertaCrema")
    marco("pieza", "x", -92, -438, -352)
    puerta("Puerta del pasillo", "hall", -183, -81.5, 83, 0, angulo=-95, m="PuertaCrema")
    marco("hall", "y", -185, -81.5, 1.5)
    puerta("Puerta del baño", "bano", 8, -81.5, 83, 0, angulo=-95, m="PuertaCrema")
    marco("bano", "y", 6, -81.5, 1.5)
    puerta("Puerta del dormitorio", "dormi", -131.5, -137, 83, -90, angulo=-95, m="PuertaCrema")
    marco("dormi", "x", -135, -131.5, -48.5)
    puerta("Puerta de la cocina", "cocina", -567, -81.5, 83, 0, angulo=95, m="PuertaCrema")
    marco("cocina", "y", -565, -81.5, 1.5)
    puerta("Puerta de entrada", "calle", -300.5, 108, 91, -90, angulo=-95, m="PuertaVerde", ruido=0.25)
    marco("calle", "x", 110, -300.5, -209.5)
    puerta("Puerta del fondo", "fondo", -1047, -32.5, 83, 0, angulo=95, m="PuertaOscura", ruido=0.3, traba="tiene tablas clavadas")
    marco("fondo", "y", -1049, -32.5, 50.5)
    puerta("Puerta del pasaje", "pasaje", -930, 446, 82, 0, angulo=-90, alto=205, m="PuertaOscura")
    puerta("Puerta del patio", "patio", -870, -92, 142, -90, desliza=(0, 140, 0), alto=220, grosor=4, m="Vidrio", ruido=0.14)
    puerta("Puerta del portón", "portoncito", 366, 126, 146, 0, angulo=-90, alto=220, m="ChapaPorton", ruido=0.35)
    # El portón grande sube deslizando
    puerta("Portón", "porton", 366, 274, 256, 0, desliza=(0, 0, 205), alto=250, m="ChapaPorton", ruido=0.45)
    caja("Dintel_porton", "Casa/Marcos", 360, 372, 126, 274, 221, 252, "ChapaPorton")
    caja("Parante_porton", "Casa/Marcos", 358, 374, 271, 275, 0, 252, "ChapaPorton")


def ventanas():
    for n, x0, x1, y0, y1, z0, z1 in (
        ("Pieza", -564, -562, -422, -232, 95, 215), ("Dormi", 237, 239, -420, -250, 90, 218),
        ("Living", -331, -329, 140, 230, 105, 230), ("Cocina", -768, -608, 419, 421, 110, 152),
        ("PatioAngosta", -990, -920, -97, -95, 0, 230), ("PatioFija", -728, -585, -100, -98, 0, 220),
        ("Bano", 73, 127, 19, 21, 171, 214),
    ):
        caja(f"Vidrio_{n}", "Casa/Ventanas", x0, x1, y0, y1, z0, z1, "Vidrio")
        largo_x = x1 - x0 > y1 - y0
        a, b = (x0, x1) if largo_x else (y0, y1)
        en = (y0 + y1) / 2 if largo_x else (x0 + x1) / 2
        m = (a + b) / 2
        for k, (p, q, za, zb) in enumerate(((a, a + 4, z0, z1), (b - 4, b, z0, z1), (a, b, z0, z0 + 4), (a, b, z1 - 4, z1), (m - 2, m + 2, z0, z1))):
            caja(f"Carpinteria_{n}_{k}", "Casa/Ventanas", *((p, q, en - 3, en + 3) if largo_x else (en - 3, en + 3, p, q)), za, zb, "Aluminio")


def provisorios():
    """Muebles que faltan: una caja gris por zona medida. Se apagan a medida que entran los modelos."""
    hechos = leer_hechos()
    for i, q in enumerate(PLANO["interactivos"]):
        n, c, t = q["nombre"], q["centro_cm"], q["tam_cm"]
        obstaculo = any(s in n for s in ("Tabla clavada", "Teclado", "Candado rojo"))
        if not obstaculo and (q["ambiente"] in hechos or any(s in n for s in ("uerta", "ortón", "idrio", "agarrar", "Hablar", "Golpear", "Auto", "Esconderte", "Subirte", "Persiana"))):
            continue
        t = [max(k, 2) for k in t]
        caja(f"Prov_{i:03d}_{limpio(n)}", f"Pendientes/{q['ambiente']}", c[0] - t[0] / 2, c[0] + t[0] / 2, c[1] - t[1] / 2, c[1] + t[1] / 2,
             c[2] - t[2] / 2, c[2] + t[2] / 2, "Tabla" if "Tabla" in n else "Provisorio", "Provisorio")


def leer_hechos():
    p = os.path.join(RAIZ, "Tools/datos/ambientes_terminados.txt")
    return set(open(p, encoding="utf-8").read().split()) if os.path.exists(p) else set()


def limpio(s):
    import unicodedata
    s = unicodedata.normalize("NFD", s).encode("ascii", "ignore").decode()
    return "".join(k if k.isalnum() else "_" for k in s)[:28]


CUARTO = {"pieza": "PIEZA", "living": "LIVING", "hall": "PASILLO", "bano": "BANO", "dorm": "DORMITORIO", "cocina": "COCINA",
          "fondo": "FONDO", "garage": "GARAGE", "patio": "PATIO", "calle": "CALLE"}


def luces():
    # (ambiente, x, y, z, lúmenes, kelvin, alcance, se toca, prendida, nombre, circuito)
    for q in (
        ("pieza", -340, -277, 196, 750, 4200, 800, 0, 1, "Lámpara", "LUCES"), ("pieza", -512, -237, 104, 260, 4200, 360, 1, 1, "lámpara de escritorio", "TOMAS"),
        ("living", -445, 51, 246, 900, 4000, 750, 0, 1, "Luz", "LUCES"), ("living", -542, 213, 88, 300, 4000, 450, 1, 1, "velador", "TOMAS"),
        ("hall", -90, -40, 250, 420, 3900, 420, 0, 1, "Luz del pasillo", "LUCES"), ("bano", 102, -146, 226, 700, 5200, 420, 0, 1, "Luz del baño", "BANO"),
        ("dorm", 70, -350, 188, 650, 4200, 750, 0, 1, "Lámpara del dormitorio", "LUCES"), ("dorm", 150, -475, 100, 230, 3900, 300, 1, 1, "velador", "TOMAS"),
        ("dorm", -70, -475, 100, 230, 3900, 300, 1, 0, "velador", "TOMAS"), ("cocina", -800, 129, 168, 450, 4200, 500, 0, 1, "Lámpara de la isla", "COCINA"),
        ("cocina", -730, 129, 168, 450, 4200, 500, 0, 1, "Lámpara de la isla", "COCINA"), ("cocina", -725, 260, 246, 900, 5000, 700, 0, 1, "Luz de la cocina", "COCINA"),
        ("garage", -130, 250, 288, 1500, 4600, 900, 0, 1, "Tubo del garage", "LUCES"), ("garage", 200, 200, 288, 1100, 4600, 800, 0, 1, "Tubo del garage", "LUCES"),
        ("garage", -60, 524, 240, 500, 4200, 700, 0, 1, "Aplique", "LUCES"), ("garage", 330, 230, 252, 300, 4200, 450, 0, 1, "Luz del alero", "LUCES"),
        ("garage", 330, 430, 252, 300, 4200, 450, 0, 1, "Luz del alero", "LUCES"), ("fondo", -1430, 220, 190, 600, 4000, 700, 0, 1, "Lámpara", "LUCES"),
        ("fondo", -1400, -160, 190, 600, 4000, 700, 0, 1, "Lámpara", "LUCES"), ("fondo", -1730, 385, 112, 250, 3900, 400, 1, 1, "velador", "TOMAS"),
        ("fondo", -1590, -285, 180, 350, 4000, 500, 1, 1, "lámpara de pie", "TOMAS"),
    ):
        amb, x, y, z, lm, k, alc, toca, pren, nom, cir = q
        a = ACT.spawn_actor_from_class(unreal.LuzCasa, V(x, y, z))
        a.set_editor_properties({"nombre": nom, "cuarto": getattr(unreal.Cuarto, CUARTO[amb]), "circuito": getattr(unreal.Circuito, cir),
                                 "lumenes": lm * 3.2, "kelvin": k, "alcance": alc, "tocable": bool(toca), "prendida": bool(pren)})
        marcar(a, f"Luz_{amb}_{limpio(nom)}", "Casa/Luces")
    for amb, x, y, z, yaw in (("pieza", -556, -101, 115, 0), ("living", -192, 97, 115, 180), ("hall", -178, 21, 115, 0), ("bano", 13, -101, 115, 0),
                              ("cocina", -586, -89, 115, 90), ("garage", 75, 117, 115, 90), ("fondo", -1056, 74, 115, 180), ("dorm", -25, -142, 115, -90)):
        a = ACT.spawn_actor_from_class(unreal.LlaveLuz, V(x, y, z), R(yaw=yaw, pitch=0, roll=0))
        a.set_editor_property("cuarto", getattr(unreal.Cuarto, CUARTO[amb]))
        a.malla.set_static_mesh(CUBO)
        a.malla.set_material(0, mat("PlasticoBlanco"))
        a.set_actor_scale3d(V(0.012, 0.08, 0.12))
        marcar(a, f"Llave_{amb}", "Casa/Luces")


def afuera():
    caja("Vereda", "Cuadra", 372, 640, -2600, 2600, -14, -2, "Vereda")
    caja("Cordon", "Cuadra", 640, 655, -2600, 2600, -20, -2, "Cordon")
    caja("Calle64", "Cuadra", 655, 1000, -2600, 2600, -30, -17, "Asfalto")
    caja("Cordon2", "Cuadra", 1000, 1015, -2600, 2600, -20, -2, "Cordon")
    caja("Vereda2", "Cuadra", 1015, 1120, -2600, 2600, -14, -2, "Vereda")
    caja("Suelo", "Cuadra", -3200, 372, -2600, 2600, -40, -20, "Tierra")
    for i, q in enumerate(PLANO["casas"]):
        a, f = q["ancho_cm"], q["fondo_cm"]
        if round(q["yaw"] / 90) % 2:
            a, f = f, a
        x, y, _ = q["centro_cm"]
        if x + f / 2 > -1900 and x - f / 2 < 372 and y + a / 2 > -520 and y - a / 2 < 565:
            continue  # pisaría nuestro terreno
        caja(f"Casa_{i:02d}", "Cuadra/Casas", x - f / 2, x + f / 2, y - a / 2, y + a / 2, -20, q["alto_cm"], "Exterior", "Provisorio")


def sistema():
    a = ACT.spawn_actor_from_class(unreal.CieloCasa, V(0, 0, 600))
    marcar(a, "Cielo", "Sistema")
    for i, (x, y) in enumerate(((430, 200), (430, 150), (430, 250), (480, 180), (480, 230))):
        p = ACT.spawn_actor_from_class(unreal.PlayerStart, V(x, y, 92), R(yaw=180, pitch=0, roll=0))
        marcar(p, f"Inicio_{i + 1}", "Sistema")
    n = ACT.spawn_actor_from_class(unreal.NavMeshBoundsVolume, V(-760, 40, 100))
    n.set_actor_scale3d(V(12.5, 6.5, 2.2))
    marcar(n, "Navegacion", "Sistema")


def armar():
    if unreal.EditorAssetLibrary.does_asset_exist(MAPA):
        if unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world().get_path_name().split(".")[0] != MAPA:
            NIV.load_level(MAPA)
    else:
        NIV.new_level(MAPA)
    for a in ACT.get_all_level_actors():
        if a.actor_has_tag("Armado"):
            ACT.destroy_actor(a)
    with unreal.ScopedSlowTask(1, "Armando la casa"):
        for f in (arquitectura, puertas, ventanas, luces, afuera, provisorios, sistema):
            f()
    # Al quedar un instante sin luces, el editor pasa solo a "sin iluminar".
    unreal.SystemLibrary.execute_console_command(None, "viewmode lit")
    NIV.save_current_level()
    return len(ACT.get_all_level_actors())


if __name__ == "__main__":
    print("Actores:", armar())
