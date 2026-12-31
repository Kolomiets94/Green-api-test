"""Execute the Unreal map generator against a strict lightweight API mock.

This checks generator control flow and required actor/property setup without claiming
that Unreal Editor, asset serialization, or a real .umap has been tested.
"""
import runpy
import sys
import types
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
GENERATOR = ROOT / "Content" / "Python" / "generate_starter_workshop.py"


class Vector:
    def __init__(self, x=0, y=0, z=0):
        self.x, self.y, self.z = x, y, z


class Rotator:
    def __init__(self, pitch=0, yaw=0, roll=0):
        self.pitch, self.yaw, self.roll = pitch, yaw, roll


class Asset:
    def __init__(self, path):
        self.path = path


class Component:
    def __init__(self, name):
        self.name = name
        self.properties = {}
        self.collision_profile = None
        self.static_mesh = None
        self.relative_location = None
        self.relative_rotation = None
        self.relative_scale = None

    def set_static_mesh(self, mesh):
        self.static_mesh = mesh

    def set_collision_profile_name(self, profile):
        self.collision_profile = profile

    def set_editor_property(self, name, value):
        self.properties[name] = value

    def set_intensity(self, value):
        self.properties["intensity"] = value

    def set_attenuation_radius(self, value):
        self.properties["attenuation_radius"] = value

    def set_relative_location(self, value):
        self.relative_location = value

    def set_relative_rotation(self, value):
        self.relative_rotation = value

    def set_relative_scale3d(self, value):
        self.relative_scale = value


class Actor:
    COMPONENT_PROPERTIES = {
        "static_mesh_component", "workbench_mesh", "board_mesh", "station_mesh",
        "item_mesh", "faulty_part_mesh", "replacement_part_mesh",
        "repaired_part_mesh", "fastener_one", "fastener_two",
        "fastener_three", "fastener_four",
    }

    def __init__(self, actor_class):
        self.actor_class = actor_class
        self.label = ""
        self.properties = {}
        self.components = {}
        self.scale = None

    def set_actor_label(self, label):
        self.label = label

    def set_actor_scale3d(self, scale):
        self.scale = scale

    def get_editor_property(self, name):
        if name in self.COMPONENT_PROPERTIES:
            return self.components.setdefault(name, Component(name))
        return self.properties.get(name)

    def set_editor_property(self, name, value):
        self.properties[name] = value

    def get_name(self):
        return self.label or str(self.actor_class)

    def get_components_by_class(self, component_class):
        if component_class is LightComponent:
            return [self.components.setdefault("light_component", Component("light_component"))]
        return []


class StaticMeshActor:
    pass


class PlayerStart:
    pass


class SkyLight:
    pass


class DirectionalLight:
    pass


class PointLight:
    pass


class LightComponent:
    pass


class EditorAssetLibrary:
    directories = set()
    fail_make_directory = False

    @classmethod
    def does_directory_exist(cls, path):
        return path in cls.directories

    @classmethod
    def make_directory(cls, path):
        if cls.fail_make_directory:
            return False
        cls.directories.add(path)
        return True


class LevelEditorSubsystem:
    actors = []
    level_path = None
    saved = False

    @classmethod
    def new_level(cls, path):
        cls.level_path = path
        cls.actors = []
        cls.saved = False
        return True

    @classmethod
    def spawn_actor_from_class(cls, actor_class, location, rotation):
        actor = Actor(actor_class)
        actor.properties["spawn_location"] = location
        actor.properties["spawn_rotation"] = rotation
        cls.actors.append(actor)
        return actor

    @classmethod
    def get_all_level_actors(cls):
        return list(cls.actors)

    @classmethod
    def save_current_level(cls):
        cls.saved = True
        return True



class EditorActorSubsystem:
    @classmethod
    def spawn_actor_from_class(cls, actor_class, location, rotation):
        return LevelEditorSubsystem.spawn_actor_from_class(actor_class, location, rotation)

    @classmethod
    def get_all_level_actors(cls):
        return LevelEditorSubsystem.get_all_level_actors()


def load_object(_outer, path):
    return Asset(path)


def load_class(_outer, path):
    return path if path.startswith("/Script/WorkshopTycoon.") else None


fake = types.ModuleType("unreal")
fake.Vector = Vector
fake.Rotator = Rotator
fake.Text = lambda value: value
fake.Asset = Asset
fake.StaticMeshActor = StaticMeshActor
fake.PlayerStart = PlayerStart
fake.SkyLight = SkyLight
fake.DirectionalLight = DirectionalLight
fake.PointLight = PointLight
fake.LightComponent = LightComponent
fake.LevelEditorSubsystem = LevelEditorSubsystem
fake.EditorActorSubsystem = EditorActorSubsystem
fake.get_editor_subsystem = lambda subsystem: subsystem
fake.EditorAssetLibrary = EditorAssetLibrary
fake.load_object = load_object
fake.load_class = load_class
fake.log = lambda _message: None
fake.log_warning = lambda _message: None

previous_unreal = sys.modules.get("unreal")
sys.modules["unreal"] = fake
try:
    runpy.run_path(str(GENERATOR), run_name="__main__")
finally:
    if previous_unreal is None:
        del sys.modules["unreal"]
    else:
        sys.modules["unreal"] = previous_unreal

assert EditorAssetLibrary.directories == {"/Game/Maps"}, "Generator did not create the map folder"
assert LevelEditorSubsystem.level_path == "/Game/Maps/Workshop"
assert LevelEditorSubsystem.saved, "Generator did not save the level"
actors = LevelEditorSubsystem.actors
labels = [actor.label for actor in actors]
repair_actors = [
    actor for actor in actors
    if actor.actor_class == "/Script/WorkshopTycoon.WorkshopRepairableItem"
]
assert len(repair_actors) == 6, f"Expected six repair targets, found {len(repair_actors)}"
repair_ids = [actor.properties.get("repair_item_id") for actor in repair_actors]
assert len(set(repair_ids)) == 6, "Repair target IDs are not unique"
assert set(repair_ids) == {
    "Toolbox", "Radio", "DeskLamp", "CoffeeMaker", "GameController", "DeskFan"
}
for actor in repair_actors:
    for prop in (
        "item_mesh", "faulty_part_mesh", "replacement_part_mesh",
        "repaired_part_mesh", "fastener_one", "fastener_two",
        "fastener_three", "fastener_four",
    ):
        component = actor.get_editor_property(prop)
        assert component.static_mesh is not None, f"{actor.label}: {prop} has no mesh"
    assert actor.properties.get("fault_description"), f"{actor.label}: missing fault description"

decorations = [
    actor for actor in actors
    if any(token in actor.label for token in (
        "Latch", "Handle", "Knob", "Display", "Antenna", "Base",
        "Arm", "Shade", "Spout", "Carafe", "Thumbstick", "FaceButton",
        "Stand", "Guard",
    ))
]
assert len(actors) == 48, f"Expected 48 total level actors, found {len(actors)}"
assert len(decorations) == 20, f"Expected 20 recognizable detail props, found {len(decorations)}"
props_by_label = {actor.label: actor for actor in decorations}
for label in ("Toolbox_Latch", "Radio_Tuning_Knob"):
    assert props_by_label[label].properties["spawn_location"].y == 135, (
        f"{label} is not positioned on the repair item's front face"
    )
assert abs(props_by_label["Radio_Display"].properties["spawn_location"].y - 136.2) < 0.001, (
    "Radio display is not positioned on the repair item's front face"
)
assert props_by_label["Toolbox_Handle"].properties["spawn_location"].z == 161.0, (
    "Toolbox handle is not seated on the item body"
)
assert props_by_label["Controller_Thumbstick"].properties["spawn_location"].y == 135, (
    "Controller thumbsticks are not positioned on the repair item's front face"
)
assert props_by_label["Controller_FaceButton"].properties["spawn_location"].y == 135, (
    "Controller face buttons are not positioned on the repair item's front face"
)
assert props_by_label["CoffeeMaker_Carafe"].properties["spawn_location"].y == 134, (
    "Coffee maker carafe is hidden behind the repair target body"
)
assert props_by_label["DeskFan_Guard"].properties["spawn_location"].y == 134, (
    "Desk fan guard is hidden behind the repair target body"
)
assert props_by_label["DeskLamp_Arm"].properties["spawn_location"].z == 140.5, (
    "Desk lamp arm does not connect the base to the shade"
)
assert props_by_label["DeskLamp_Arm"].scale.z == 0.42, (
    "Desk lamp arm does not reach the base and shade"
)
assert len({actor.properties.get("fault_description") for actor in repair_actors}) == 6, "Repair targets should have distinct fault descriptions"
for actor in repair_actors:
    assert actor.properties.get("item_name"), f"{actor.label}: missing display name"
for actor in decorations:
    component = actor.get_editor_property("static_mesh_component")
    assert component.collision_profile == "NoCollision", (
        f"Decoration {actor.label} may block player interaction"
    )

for required in (
    "Workshop_Player_Start", "Interactive_Workbench", "Job_Board",
    "Upgrade_Station", "Workshop_Ambient_Sky", "Workshop_Key_Light",
    "Workbench_Task_Light",
):
    assert required in labels, f"Missing required level actor: {required}"

lights = [
    actor for actor in actors
    if actor.actor_class in (SkyLight, DirectionalLight, PointLight)
]
assert len(lights) == 3, f"Expected three configured lights, found {len(lights)}"
light_settings = {
    actor.label: actor.components["light_component"].properties
    for actor in lights
}
assert light_settings["Workshop_Ambient_Sky"].get("intensity") == 0.8
assert light_settings["Workshop_Key_Light"].get("intensity") == 6.0
assert light_settings["Workbench_Task_Light"].get("intensity") == 3500.0
assert light_settings["Workbench_Task_Light"].get("attenuation_radius") == 1400.0

print(
    "PASS: mocked map-generator execution "
    f"({len(actors)} actors, {len(repair_actors)} repair targets, "
    f"{len(decorations)} non-blocking decorations, level saved)"
)
print("NOTE: mock execution does not replace Unreal Editor or a real .umap build.")

# Verify that a failed Content Browser directory creation aborts before level creation.
sys.modules["unreal"] = fake
EditorAssetLibrary.directories = set()
EditorAssetLibrary.fail_make_directory = True
LevelEditorSubsystem.level_path = None
try:
    runpy.run_path(str(GENERATOR), run_name="__main__")
except RuntimeError as exc:
    assert "Could not create Content Browser directory: /Game/Maps" in str(exc), (
        "Directory-creation failure did not produce the expected diagnostic: " + str(exc)
    )
else:
    raise AssertionError("Generator continued after Content Browser directory creation failed")
finally:
    EditorAssetLibrary.fail_make_directory = False
assert LevelEditorSubsystem.level_path is None, "Generator created a level despite map-folder creation failure"
if previous_unreal is None:
    del sys.modules["unreal"]
else:
    sys.modules["unreal"] = previous_unreal
print("PASS: mocked map-folder creation failure stops generation with a clear error")
