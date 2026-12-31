"""Generate a blockout starter workshop level inside the Unreal Editor.

Run from Unreal Editor's Python console after compiling the WorkshopTycoon module:
    py "PATH/TO/Content/Python/generate_starter_workshop.py"

This uses engine basic-shape meshes as temporary greybox geometry. It is not final art.
"""
import unreal

# UE 5.4's EditorLevelLibrary is deprecated; use the supported editor subsystems.
LEVEL_EDITOR = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
ACTOR_EDITOR = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)


def require_editor_subsystems():
    if not LEVEL_EDITOR:
        raise RuntimeError("Unreal LevelEditorSubsystem is unavailable")
    if not ACTOR_EDITOR:
        raise RuntimeError("Unreal EditorActorSubsystem is unavailable")


def spawn_actor(actor_class, location, rotation):
    actor = ACTOR_EDITOR.spawn_actor_from_class(actor_class, location, rotation)
    return actor

LEVEL_PATH = "/Game/Maps/Workshop"
CUBE = unreal.load_object(None, "/Engine/BasicShapes/Cube.Cube")
CYLINDER = unreal.load_object(None, "/Engine/BasicShapes/Cylinder.Cylinder")
SPHERE = unreal.load_object(None, "/Engine/BasicShapes/Sphere.Sphere")
CONE = unreal.load_object(None, "/Engine/BasicShapes/Cone.Cone")


def require_asset(asset, label):
    if not asset:
        raise RuntimeError("Missing engine basic shape: " + label)
    return asset


def spawn_mesh(name, location, scale, mesh=CUBE, rotation=unreal.Rotator(0, 0, 0)):
    actor = spawn_actor(
        unreal.StaticMeshActor, location, rotation
    )
    if not actor:
        raise RuntimeError("Could not spawn required blockout mesh: " + name)
    actor.set_actor_label(name)
    component = actor.get_editor_property("static_mesh_component")
    if not component:
        raise RuntimeError("Static mesh component is missing on: " + name)
    component.set_static_mesh(require_asset(mesh, name))
    actor.set_actor_scale3d(scale)
    return actor


def spawn_decoration(name, location, scale, mesh=CUBE, rotation=unreal.Rotator(0, 0, 0)):
    """Spawn a visual-only prop that never blocks player traces or movement."""
    actor = spawn_mesh(name, location, scale, mesh, rotation)
    component = actor.get_editor_property("static_mesh_component")
    component.set_collision_profile_name("NoCollision")
    return actor


def spawn_class(path, label, location, rotation=unreal.Rotator(0, 0, 0)):
    cls = unreal.load_class(None, path)
    if not cls:
        raise RuntimeError("Could not load required gameplay class: " + path)
    actor = spawn_actor(cls, location, rotation)
    if not actor:
        raise RuntimeError("Could not spawn required gameplay actor: " + label)
    actor.set_actor_label(label)
    return actor


def set_component_mesh(actor, property_name, mesh):
    if not actor:
        raise RuntimeError("Cannot assign %s: gameplay actor is missing" % property_name)
    try:
        component = actor.get_editor_property(property_name)
    except Exception as exc:
        raise RuntimeError("Could not access required mesh component %s on %s: %s" % (
            property_name, actor.get_name(), str(exc)
        ))
    if not component:
        raise RuntimeError("Required mesh component %s is missing on %s" % (
            property_name, actor.get_name()
        ))
    component.set_static_mesh(require_asset(mesh, property_name))
    return component


def spawn_light(class_type, label, location, rotation, intensity, radius=None):
    actor = spawn_actor(
        class_type, location, rotation
    )
    if not actor:
        raise RuntimeError("Could not spawn required light: " + label)
    actor.set_actor_label(label)
    component = None
    # Light actors expose their light component through their component list.
    for candidate in actor.get_components_by_class(unreal.LightComponent):
        component = candidate
        break
    if not component:
        raise RuntimeError("Spawned light has no light component: " + label)
    try:
        component.set_intensity(intensity)
        if radius is not None:
            component.set_attenuation_radius(radius)
    except Exception as exc:
        raise RuntimeError("Could not configure required light %s: %s" % (
            label, str(exc)
        ))
    return actor


def build():
    require_editor_subsystems()
    require_asset(CUBE, "Cube")
    require_asset(CYLINDER, "Cylinder")
    require_asset(SPHERE, "Sphere")
    require_asset(CONE, "Cone")

    map_directory = "/Game/Maps"
    if not unreal.EditorAssetLibrary.does_directory_exist(map_directory):
        if not unreal.EditorAssetLibrary.make_directory(map_directory):
            raise RuntimeError("Could not create Content Browser directory: " + map_directory)
    if not unreal.EditorAssetLibrary.does_directory_exist(map_directory):
        raise RuntimeError("Required Content Browser directory is still missing: " + map_directory)

    if not LEVEL_EDITOR.new_level(LEVEL_PATH):
        raise RuntimeError("Could not create level at " + LEVEL_PATH)

    # Concrete floor and simple enclosing walls.
    spawn_mesh("Workshop_Floor", unreal.Vector(0, 0, -20), unreal.Vector(18, 14, 0.4))
    spawn_mesh("Back_Wall", unreal.Vector(0, 700, 250), unreal.Vector(18, 0.35, 5))
    spawn_mesh("Left_Wall", unreal.Vector(-900, 0, 250), unreal.Vector(0.35, 14, 5))
    spawn_mesh("Right_Wall", unreal.Vector(900, 0, 250), unreal.Vector(0.35, 14, 5))
    spawn_mesh("Ceiling_Light_Blockout", unreal.Vector(0, 0, 520), unreal.Vector(2, 1, 0.08))

    # Work areas and shelving, built from engine primitives.
    spawn_mesh("Main_Workbench_Top", unreal.Vector(0, 160, 105), unreal.Vector(7.2, 1.4, 0.18))
    for x in (-330, -110, 110, 330):
        spawn_mesh("Workbench_Leg", unreal.Vector(x, 160, 48), unreal.Vector(0.18, 1.1, 0.96))
    spawn_mesh("Parts_Shelf", unreal.Vector(-620, 420, 150), unreal.Vector(1.0, 0.35, 1.5))
    spawn_mesh("Tool_Cabinet", unreal.Vector(620, 420, 120), unreal.Vector(0.8, 0.8, 1.2))

    # Player spawn and gameplay actors.
    player_start = spawn_actor(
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
    workbench.set_actor_scale3d(unreal.Vector(7.2, 1.4, 0.25))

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
        ("Toolbox", "Customer_Toolbox", -250, 160),
        ("Radio", "Vintage_Radio", -150, 160),
        ("DeskLamp", "Desk_Lamp", -50, 160),
        ("CoffeeMaker", "Customer_Coffee_Maker", 50, 160),
        ("GameController", "Game_Controller", 150, 160),
        ("DeskFan", "Desk_Fan", 250, 160),
    ]
    repair_item_ids = [item_id for item_id, _, _, _ in repair_items]
    if len(repair_item_ids) != len(set(repair_item_ids)):
        raise RuntimeError("Repair targets must have unique repair item IDs")
    bolt_layout = {
        "fastener_one": unreal.Vector(-35, -62, -35),
        "fastener_two": unreal.Vector(35, -62, -35),
        "fastener_three": unreal.Vector(-35, -62, 35),
        "fastener_four": unreal.Vector(35, -62, 35),
    }
    for item_id, label, x_offset, bench_y in repair_items:
        repairable = spawn_class(
            "/Script/WorkshopTycoon.WorkshopRepairableItem",
            label, unreal.Vector(x_offset, bench_y, 136.5)
        )
        repairable.set_editor_property("repair_item_id", item_id)
        repairable.set_editor_property("item_name", unreal.Text(label.replace("_", " ")))
        fault_descriptions = {
            "Toolbox": "Bent latch — lid will not stay closed",
            "Radio": "Loose antenna connection — reception is unstable",
            "DeskLamp": "Failed lamp socket — light does not turn on",
            "CoffeeMaker": "Clogged water outlet — brewing flow is blocked",
            "GameController": "Left stick drift — input moves without touching it",
            "DeskFan": "Worn motor bearing — fan rattles while spinning",
        }
        repairable.set_editor_property("fault_description", unreal.Text(fault_descriptions[item_id]))
        if repairable.get_editor_property("repair_item_id") != item_id:
            raise RuntimeError("Repair target ID was not assigned: " + item_id)
        repairable.set_actor_scale3d(unreal.Vector(0.45, 0.45, 0.45))
        item_shape = CYLINDER if item_id in ("DeskLamp", "CoffeeMaker", "DeskFan") else CUBE
        set_component_mesh(repairable, "item_mesh", item_shape)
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

        # Non-interactive detail props distinguish each repair target at a glance.
        if item_id == "Toolbox":
            for side in (-1, 1):
                spawn_decoration(
                    "Toolbox_Latch", unreal.Vector(x_offset + side * 12, bench_y - 25, 136.5),
                    unreal.Vector(0.035, 0.035, 0.11), CYLINDER,
                    unreal.Rotator(0, 0, 90)
                )
            spawn_decoration(
                "Toolbox_Handle", unreal.Vector(x_offset, 160, 161.0),
                unreal.Vector(0.12, 0.34, 0.035), CUBE
            )
        elif item_id == "Radio":
            for side in (-1, 1):
                spawn_decoration(
                    "Radio_Tuning_Knob", unreal.Vector(x_offset + side * 13, bench_y - 25, 136.5),
                    unreal.Vector(0.075, 0.075, 0.075), SPHERE
                )
            spawn_decoration(
                "Radio_Display", unreal.Vector(x_offset, bench_y - 23.8, 142.5),
                unreal.Vector(0.18, 0.018, 0.055), CUBE
            )
            spawn_decoration(
                "Radio_Antenna", unreal.Vector(x_offset + 17, bench_y, 164.0),
                unreal.Vector(0.012, 0.012, 0.22), CYLINDER,
                unreal.Rotator(0, 0, 12)
            )
        elif item_id == "DeskLamp":
            spawn_decoration(
                "DeskLamp_Base", unreal.Vector(x_offset, bench_y, 116.75),
                unreal.Vector(0.28, 0.28, 0.055), CYLINDER
            )
            spawn_decoration(
                "DeskLamp_Arm", unreal.Vector(x_offset, bench_y, 140.5),
                unreal.Vector(0.045, 0.045, 0.42), CYLINDER,
                unreal.Rotator(0, 0, -18)
            )
            spawn_decoration(
                "DeskLamp_Shade", unreal.Vector(x_offset - 8, bench_y, 166.5),
                unreal.Vector(0.18, 0.18, 0.13), CONE,
                unreal.Rotator(180, 0, 0)
            )
        elif item_id == "CoffeeMaker":
            spawn_decoration("CoffeeMaker_Handle", unreal.Vector(x_offset + 22, bench_y - 3, 145), unreal.Vector(0.035, 0.12, 0.11), CYLINDER, unreal.Rotator(0, 0, 90))
            spawn_decoration("CoffeeMaker_Spout", unreal.Vector(x_offset - 18, bench_y - 28, 144), unreal.Vector(0.035, 0.035, 0.12), CYLINDER)
            spawn_decoration("CoffeeMaker_Carafe", unreal.Vector(x_offset, bench_y - 26, 118), unreal.Vector(0.16, 0.12, 0.12), CYLINDER)
        elif item_id == "GameController":
            for side in (-1, 1):
                spawn_decoration("Controller_Thumbstick", unreal.Vector(x_offset + side * 22, bench_y - 25, 143), unreal.Vector(0.055, 0.055, 0.045), CYLINDER)
                spawn_decoration("Controller_FaceButton", unreal.Vector(x_offset + side * 12, bench_y - 25, 143), unreal.Vector(0.025, 0.025, 0.025), SPHERE)
        elif item_id == "DeskFan":
            spawn_decoration("DeskFan_Base", unreal.Vector(x_offset, bench_y, 116.75), unreal.Vector(0.22, 0.22, 0.055), CYLINDER)
            spawn_decoration("DeskFan_Stand", unreal.Vector(x_offset, bench_y, 149), unreal.Vector(0.045, 0.045, 0.22), CYLINDER)
            spawn_decoration("DeskFan_Guard", unreal.Vector(x_offset, bench_y - 26, 165), unreal.Vector(0.18, 0.035, 0.18), CYLINDER, unreal.Rotator(90, 0, 0))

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

    generated_actors = ACTOR_EDITOR.get_all_level_actors()
    if len(generated_actors) != 48:
        raise RuntimeError(
            "Generated workshop level has %d actors; expected 48" % len(generated_actors)
        )

    if not LEVEL_EDITOR.save_current_level():
        raise RuntimeError("Could not save generated level: " + LEVEL_PATH)
    unreal.log("Workshop Tycoon blockout saved: " + LEVEL_PATH)
    unreal.log_warning(
        "Greybox only: review actor overlaps, assign proper meshes/materials, "
        "and verify interaction traces and repair visuals in Play-in-Editor."
    )


build()
