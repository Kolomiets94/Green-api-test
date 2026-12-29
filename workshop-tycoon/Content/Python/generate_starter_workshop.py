"""Generate a blockout starter workshop level inside the Unreal Editor.

Run from Unreal Editor's Python console after compiling the WorkshopTycoon module:
    py "PATH/TO/Content/Python/generate_starter_workshop.py"

This uses engine basic-shape meshes as temporary greybox geometry. It is not final art.
"""
import unreal

LEVEL_PATH = "/Game/Maps/Workshop"
CUBE = unreal.load_object(None, "/Engine/BasicShapes/Cube.Cube")
CYLINDER = unreal.load_object(None, "/Engine/BasicShapes/Cylinder.Cylinder")


def require_asset(asset, label):
    if not asset:
        raise RuntimeError("Missing engine basic shape: " + label)
    return asset


def spawn_mesh(name, location, scale, mesh=CUBE, rotation=unreal.Rotator(0, 0, 0)):
    actor = unreal.EditorLevelLibrary.spawn_actor_from_class(
        unreal.StaticMeshActor, location, rotation
    )
    actor.set_actor_label(name)
    component = actor.get_editor_property("static_mesh_component")
    component.set_static_mesh(require_asset(mesh, name))
    actor.set_actor_scale3d(scale)
    return actor


def spawn_class(path, label, location, rotation=unreal.Rotator(0, 0, 0)):
    cls = unreal.load_class(None, path)
    if not cls:
        raise RuntimeError("Could not load required gameplay class: " + path)
    actor = unreal.EditorLevelLibrary.spawn_actor_from_class(cls, location, rotation)
    if not actor:
        raise RuntimeError("Could not spawn required gameplay actor: " + label)
    actor.set_actor_label(label)
    return actor


def set_component_mesh(actor, property_name, mesh):
    if not actor:
        return None
    try:
        component = actor.get_editor_property(property_name)
        if component:
            component.set_static_mesh(mesh)
            return component
    except Exception as exc:
        unreal.log_warning("Could not assign %s on %s: %s" % (
            property_name, actor.get_name(), str(exc)
        ))
    return None


def spawn_light(class_type, label, location, rotation, intensity, radius=None):
    actor = unreal.EditorLevelLibrary.spawn_actor_from_class(
        class_type, location, rotation
    )
    if not actor:
        unreal.log_warning("Could not spawn light: " + label)
        return None
    actor.set_actor_label(label)
    component = None
    # Light actors expose their light component through their component list.
    for candidate in actor.get_components_by_class(unreal.LightComponent):
        component = candidate
        break
    if component:
        try:
            component.set_editor_property("intensity", intensity)
            if radius is not None:
                component.set_editor_property("attenuation_radius", radius)
        except Exception as exc:
            unreal.log_warning("Could not configure %s: %s" % (label, str(exc)))
    return actor


def build():
    require_asset(CUBE, "Cube")
    require_asset(CYLINDER, "Cylinder")

    if not unreal.EditorLevelLibrary.new_level(LEVEL_PATH):
        raise RuntimeError("Could not create level at " + LEVEL_PATH)

    # Concrete floor and simple enclosing walls.
    spawn_mesh("Workshop_Floor", unreal.Vector(0, 0, -20), unreal.Vector(18, 14, 0.4))
    spawn_mesh("Back_Wall", unreal.Vector(0, 700, 250), unreal.Vector(18, 0.35, 5))
    spawn_mesh("Left_Wall", unreal.Vector(-900, 0, 250), unreal.Vector(0.35, 14, 5))
    spawn_mesh("Right_Wall", unreal.Vector(900, 0, 250), unreal.Vector(0.35, 14, 5))
    spawn_mesh("Ceiling_Light_Blockout", unreal.Vector(0, 0, 520), unreal.Vector(2, 1, 0.08))

    # Work areas and shelving, built from engine primitives.
    spawn_mesh("Main_Workbench_Top", unreal.Vector(0, 160, 105), unreal.Vector(4.2, 1.4, 0.18))
    for x in (-300, 300):
        spawn_mesh("Workbench_Leg", unreal.Vector(x, 160, 45), unreal.Vector(0.18, 1.1, 1.0))
    spawn_mesh("Parts_Shelf", unreal.Vector(-620, 420, 150), unreal.Vector(1.0, 0.35, 1.5))
    spawn_mesh("Tool_Cabinet", unreal.Vector(620, 420, 120), unreal.Vector(0.8, 0.8, 1.2))

    # Player spawn and gameplay actors.
    player_start = unreal.EditorLevelLibrary.spawn_actor_from_class(
        unreal.PlayerStart, unreal.Vector(0, -420, 110), unreal.Rotator(0, 90, 0)
    )
    if not player_start:
        raise RuntimeError("Could not spawn required PlayerStart")
    player_start.set_actor_label("Workshop_Player_Start")

    workbench = spawn_class(
        "/Script/WorkshopTycoon.WorkshopWorkbench",
        "Interactive_Workbench", unreal.Vector(0, 160, 70)
    )
    set_component_mesh(workbench, "workbench_mesh", CUBE)
    workbench.set_actor_scale3d(unreal.Vector(4.2, 1.4, 0.25))

    board = spawn_class(
        "/Script/WorkshopTycoon.WorkshopJobBoard",
        "Job_Board", unreal.Vector(-620, 180, 130)
    )
    set_component_mesh(board, "board_mesh", CUBE)

    upgrade = spawn_class(
        "/Script/WorkshopTycoon.WorkshopUpgradeStation",
        "Upgrade_Station", unreal.Vector(620, 180, 120)
    )
    set_component_mesh(upgrade, "station_mesh", CUBE)

    repair_items = [
        ("Toolbox", "Customer_Toolbox", -250),
        ("Radio", "Vintage_Radio", 0),
        ("DeskLamp", "Desk_Lamp", 250),
    ]
    bolt_layout = {
        "fastener_one": unreal.Vector(-35, -62, -35),
        "fastener_two": unreal.Vector(35, -62, -35),
        "fastener_three": unreal.Vector(-35, -62, 35),
        "fastener_four": unreal.Vector(35, -62, 35),
    }
    for item_id, label, x_offset in repair_items:
        repairable = spawn_class(
            "/Script/WorkshopTycoon.WorkshopRepairableItem",
            label, unreal.Vector(x_offset, 160, 145)
        )
        repairable.set_editor_property("repair_item_id", item_id)
        repairable.set_editor_property("item_name", unreal.Text(label.replace("_", " ")))
        if repairable.get_editor_property("repair_item_id") != item_id:
            raise RuntimeError("Repair target ID was not assigned: " + item_id)
        repairable.set_actor_scale3d(unreal.Vector(0.45, 0.45, 0.45))
        set_component_mesh(repairable, "item_mesh", CUBE)
        for prop in ("faulty_part_mesh", "replacement_part_mesh", "repaired_part_mesh"):
            component = set_component_mesh(repairable, prop, CUBE)
            if component:
                component.set_relative_location(unreal.Vector(0, -50, 0))
                component.set_relative_scale3d(unreal.Vector(0.32, 0.08, 0.32))
        for prop, location in bolt_layout.items():
            component = set_component_mesh(repairable, prop, CYLINDER)
            if component:
                component.set_relative_location(location)
                component.set_relative_rotation(unreal.Rotator(90, 0, 0))
                component.set_relative_scale3d(unreal.Vector(0.2, 0.2, 0.2))

    # Practical workshop lighting: soft ambient fill plus focused overhead light.
    spawn_light(
        unreal.SkyLight, "Workshop_Ambient_Sky",
        unreal.Vector(0, 0, 480), unreal.Rotator(0, 0, 0), 0.8
    )
    spawn_light(
        unreal.DirectionalLight, "Workshop_Key_Light",
        unreal.Vector(0, 0, 500), unreal.Rotator(-35, -25, 0), 6.0
    )
    spawn_light(
        unreal.PointLight, "Workbench_Task_Light",
        unreal.Vector(0, 100, 430), unreal.Rotator(0, 0, 0), 3500.0, 1400.0
    )

    # Add a few visual props to make the blockout legible.
    for x in (-500, 0, 500):
        spawn_mesh("Ceiling_Beam", unreal.Vector(x, 0, 490), unreal.Vector(0.12, 12, 0.12))

    if not unreal.EditorLevelLibrary.save_current_level():
        raise RuntimeError("Could not save generated level: " + LEVEL_PATH)
    unreal.log("Workshop Tycoon blockout saved: " + LEVEL_PATH)
    unreal.log_warning(
        "Greybox only: review actor overlaps, assign proper meshes/materials, "
        "and verify interaction traces and repair visuals in Play-in-Editor."
    )


build()
