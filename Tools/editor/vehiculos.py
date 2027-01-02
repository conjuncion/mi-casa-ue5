"""Pone el auto y la patineta en la vereda. Corre en el editor."""
import unreal

import armar_casa as C
import modelos as M

AUTO = "/Game/Vehicles/SportsCar/"


def busca(nombre):
    r = unreal.AssetRegistryHelpers.get_asset_registry().get_assets_by_path("/Game/Vehicles", True) or []
    return next((a.get_asset() for a in r if str(a.asset_name) == nombre), None)


def todo():
    for a in C.ACT.get_all_level_actors():
        if a.actor_has_tag("Vehiculo"):
            C.ACT.destroy_actor(a)

    def nuevo(n, x, y, z, yaw, **kw):
        a = C.ACT.spawn_actor_from_class(unreal.VehiculoCasa, C.V(x, y, z), C.R(yaw=yaw, pitch=0, roll=0))
        a.set_actor_label(n)
        a.set_folder_path("Mecanicas/Vehiculos")
        a.tags = ["Vehiculo", "Guardar"]
        for k, v in kw.items():
            a.set_editor_property(k, v)
        return a

    cuerpo, rueda, vidrio = busca("SM_SportsCar"), busca("SM_SportsCar_Wheel"), busca("SM_SportsCar_Glass")
    libre = cuerpo is None
    cuerpo = cuerpo or unreal.load_asset(M.ruta("covered_car"))
    b = cuerpo.get_bounding_box()
    t = [b.max.x - b.min.x, b.max.y - b.min.y, b.max.z - b.min.z]
    largo, ancho = max(t[:2]), min(t[:2])
    alto = max(t[2], 115)
    a = nuevo("Auto", 740, -700, 90, 90, nombre="Auto", medida=C.V(largo, ancho, alto), asiento=C.V(-20, -36, alto - 24))
    mitad = (alto + 22) / 2
    yaw = 90 if t[1] > t[0] else 0
    a.malla.set_static_mesh(cuerpo)
    a.malla.set_editor_property("relative_rotation", C.R(yaw=yaw, pitch=0, roll=0))
    # El origen de la carrocería de plantilla está en el piso; el modelo libre se centra.
    a.malla.set_editor_property("relative_location", C.V(0, 0, -mitad - (b.min.z if libre else 0)))
    if vidrio:
        a.vidrios.set_static_mesh(vidrio)
    if rueda:
        rb = rueda.get_bounding_box()
        radio = (rb.max.z - rb.min.z) / 2
        a.set_editor_property("radio_rueda", radio)
        for i, (x, y) in enumerate(((largo * .30, -1), (largo * .30, 1), (-largo * .28, -1), (-largo * .28, 1))):
            a.ruedas[i].set_static_mesh(rueda)
            a.ruedas[i].set_editor_property("relative_location", C.V(x, y * (ancho / 2 - 14), radio - mitad))
    p = nuevo("Patineta", 475, 20, 10, 90, nombre="Patineta", medida=C.V(80, 24, 14), maxima=650, aceleracion=460, roce=.45, doblado=2.9, asiento=C.V(5, 0, 150),
              distancia_camara=260, radio_rueda=3, cerrado=False)
    tabla = unreal.load_asset(M.ruta("wooden_cutting_board"))
    tb = tabla.get_bounding_box()
    p.malla.set_static_mesh(tabla)
    p.malla.set_editor_property("relative_scale3d", C.V(80 / (tb.max.x - tb.min.x), 21 / (tb.max.y - tb.min.y), .6))
    for i in range(4):
        q = p.ruedas[i]
        q.set_static_mesh(unreal.load_asset("/Engine/BasicShapes/Sphere"))
        q.set_editor_property("relative_scale3d", C.V(.055, .045, .055))
        q.set_editor_property("relative_location", C.V(26 if i < 2 else -26, 7.5 if i % 2 else -7.5, -6))
        q.set_material(0, C.mat("PlasticoBlanco"))
    return [libre, round(largo), round(ancho), round(alto)]
