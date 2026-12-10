# Copyright (c) 2026 Aslam Afiq. Licensed under the MIT License.
"""
Creates DigSite's content assets from the C++ classes, so the repo needs no
hand-made .uasset files except the HUD layout widget.

Run once after the first successful build, either:
  * In the editor: Tools > Execute Python Script... > Tools/CreateContent.py
  * Headless:      UnrealEditor-Cmd.exe <path>/DigSite.uproject -run=pythonscript
                   -script="<path>/Tools/CreateContent.py" -unattended -nosplash

Existing assets are left alone, so it is safe to run again.

Creates:
  /Game/Input/IA_Drive, IA_Swing, IA_Boom, IA_Arm, IA_Bucket, IA_Restart, IMC_DigSite
  /Game/Data/DA_ExcavatorTuning
  /Game/Blueprints/BP_ExcavatorPawn, BP_DigSitePlayerController, BP_DigSiteGameMode
  /Game/Maps/L_DigSite
"""

import unreal

INPUT_DIR = "/Game/Input"
DATA_DIR = "/Game/Data"
BLUEPRINT_DIR = "/Game/Blueprints"
MAP_PATH = "/Game/Maps/L_DigSite"

asset_tools = unreal.AssetToolsHelpers.get_asset_tools()


def log(message):
    unreal.log("[CreateContent] " + message)


def asset_path(directory, name):
    return "{0}/{1}".format(directory, name)


def load_or_create(directory, name, asset_class, factory):
    """Returns the existing asset, or creates it with the given factory."""
    path = asset_path(directory, name)
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        log("Exists, skipping: " + path)
        return unreal.EditorAssetLibrary.load_asset(path), False
    asset = asset_tools.create_asset(name, directory, asset_class, factory)
    log("Created: " + path)
    return asset, True


# --------------------------------------------------------------------------
# Input
# --------------------------------------------------------------------------

def create_input_action(name, value_type):
    action, created = load_or_create(INPUT_DIR, name, unreal.InputAction, unreal.InputAction_Factory())
    if created:
        action.set_editor_property("value_type", value_type)
        unreal.EditorAssetLibrary.save_loaded_asset(action)
    return action


def make_key(key_name):
    key = unreal.Key()
    key.set_editor_property("key_name", key_name)
    return key


def make_modifiers(outer, negate=False, swizzle=False, dead_zone=False):
    modifiers = []
    if dead_zone:
        modifiers.append(unreal.new_object(unreal.InputModifierDeadZone, outer))
    if swizzle:
        swizzle_modifier = unreal.new_object(unreal.InputModifierSwizzleAxis, outer)
        swizzle_modifier.set_editor_property("order", unreal.InputAxisSwizzle.YXZ)
        modifiers.append(swizzle_modifier)
    if negate:
        modifiers.append(unreal.new_object(unreal.InputModifierNegate, outer))
    return modifiers


def create_mapping_context(actions):
    context, created = load_or_create(INPUT_DIR, "IMC_DigSite", unreal.InputMappingContext,
                                      unreal.InputMappingContext_Factory())
    if not created:
        return context

    # (action, key, negate, swizzle, dead_zone)
    bindings = [
        # Drive: Y is throttle, X is turn.
        ("IA_Drive", "W", False, True, False),
        ("IA_Drive", "S", True, True, False),
        ("IA_Drive", "D", False, False, False),
        ("IA_Drive", "A", True, False, False),
        ("IA_Drive", "Gamepad_Left2D", False, False, True),
        # Swing
        ("IA_Swing", "E", False, False, False),
        ("IA_Swing", "Q", True, False, False),
        ("IA_Swing", "Gamepad_RightX", False, False, True),
        # Boom: up raises
        ("IA_Boom", "I", False, False, False),
        ("IA_Boom", "K", True, False, False),
        ("IA_Boom", "Gamepad_RightY", False, False, True),
        # Arm: out / in
        ("IA_Arm", "L", False, False, False),
        ("IA_Arm", "J", True, False, False),
        ("IA_Arm", "Gamepad_RightTriggerAxis", False, False, False),
        ("IA_Arm", "Gamepad_LeftTriggerAxis", True, False, False),
        # Bucket: curl / open
        ("IA_Bucket", "U", False, False, False),
        ("IA_Bucket", "O", True, False, False),
        ("IA_Bucket", "Gamepad_RightShoulder", False, False, False),
        ("IA_Bucket", "Gamepad_LeftShoulder", True, False, False),
        # Restart after the round ends
        ("IA_Restart", "Enter", False, False, False),
        ("IA_Restart", "Gamepad_Special_Right", False, False, False),
    ]

    mappings = []
    for action_name, key_name, negate, swizzle, dead_zone in bindings:
        mapping = unreal.EnhancedActionKeyMapping()
        mapping.set_editor_property("action", actions[action_name])
        mapping.set_editor_property("key", make_key(key_name))
        mapping.set_editor_property("modifiers", make_modifiers(context, negate, swizzle, dead_zone))
        mappings.append(mapping)

    context.set_editor_property("mappings", mappings)
    unreal.EditorAssetLibrary.save_loaded_asset(context)
    return context


# --------------------------------------------------------------------------
# Data and Blueprints
# --------------------------------------------------------------------------

def create_tuning_asset():
    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", unreal.ExcavatorTuningData)
    asset, created = load_or_create(DATA_DIR, "DA_ExcavatorTuning", unreal.ExcavatorTuningData, factory)
    if created:
        unreal.EditorAssetLibrary.save_loaded_asset(asset)
    return asset


def create_blueprint(name, parent_class, defaults):
    """Creates a Blueprint subclass and sets its class defaults. Returns the generated class."""
    path = asset_path(BLUEPRINT_DIR, name)
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        log("Exists, skipping: " + path)
        return unreal.EditorAssetLibrary.load_blueprint_class(path)

    factory = unreal.BlueprintFactory()
    factory.set_editor_property("parent_class", parent_class)
    blueprint = asset_tools.create_asset(name, BLUEPRINT_DIR, None, factory)
    unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)

    generated_class = unreal.EditorAssetLibrary.load_blueprint_class(path)
    class_defaults = unreal.get_default_object(generated_class)
    for property_name, value in defaults.items():
        class_defaults.set_editor_property(property_name, value)

    unreal.EditorAssetLibrary.save_loaded_asset(blueprint)
    log("Created: " + path)
    return generated_class


# --------------------------------------------------------------------------
# Level
# --------------------------------------------------------------------------

def spawn(actor_class, location, rotation=unreal.Rotator(0.0, 0.0, 0.0), label=None):
    actor = unreal.EditorLevelLibrary.spawn_actor_from_class(actor_class, location, rotation)
    if label:
        actor.set_actor_label(label)
    return actor


def create_level():
    if unreal.EditorAssetLibrary.does_asset_exist(MAP_PATH):
        log("Exists, skipping: " + MAP_PATH)
        return

    level_subsystem = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    level_subsystem.new_level(MAP_PATH)

    # 100 m x 100 m floor whose top surface is at Z = 0.
    floor = spawn(unreal.StaticMeshActor, unreal.Vector(0.0, 0.0, -50.0), label="Floor")
    floor.static_mesh_component.set_static_mesh(unreal.EditorAssetLibrary.load_asset("/Engine/BasicShapes/Cube"))
    floor.set_actor_scale3d(unreal.Vector(100.0, 100.0, 1.0))

    sun = spawn(unreal.DirectionalLight, unreal.Vector(0.0, 0.0, 1000.0), unreal.Rotator(0.0, -50.0, -30.0), "Sun")
    sun.light_component.set_mobility(unreal.ComponentMobility.MOVABLE)
    sun.light_component.set_editor_property("atmosphere_sun_light", True)

    sky_light = spawn(unreal.SkyLight, unreal.Vector(0.0, 0.0, 500.0), label="SkyLight")
    sky_light.light_component.set_mobility(unreal.ComponentMobility.MOVABLE)
    sky_light.light_component.set_editor_property("real_time_capture", True)

    spawn(unreal.SkyAtmosphere, unreal.Vector(0.0, 0.0, 0.0), label="SkyAtmosphere")
    spawn(unreal.ExponentialHeightFog, unreal.Vector(0.0, 0.0, 0.0), label="Fog")

    # Excavator starts west of the soil, facing it; the truck waits to its left.
    spawn(unreal.PlayerStart, unreal.Vector(-1300.0, 0.0, 100.0), label="PlayerStart")
    spawn(unreal.DiggableGround, unreal.Vector(0.0, 0.0, 0.0), label="DiggableGround")
    spawn(unreal.DumpZone, unreal.Vector(-1300.0, -1050.0, 0.0), unreal.Rotator(0.0, 0.0, 90.0), "DumpTruck")

    level_subsystem.save_current_level()
    log("Created: " + MAP_PATH)


# --------------------------------------------------------------------------

def main():
    actions = {
        "IA_Drive": create_input_action("IA_Drive", unreal.InputActionValueType.AXIS2D),
        "IA_Swing": create_input_action("IA_Swing", unreal.InputActionValueType.AXIS1D),
        "IA_Boom": create_input_action("IA_Boom", unreal.InputActionValueType.AXIS1D),
        "IA_Arm": create_input_action("IA_Arm", unreal.InputActionValueType.AXIS1D),
        "IA_Bucket": create_input_action("IA_Bucket", unreal.InputActionValueType.AXIS1D),
        "IA_Restart": create_input_action("IA_Restart", unreal.InputActionValueType.BOOLEAN),
    }
    mapping_context = create_mapping_context(actions)
    tuning = create_tuning_asset()

    pawn_class = create_blueprint("BP_ExcavatorPawn", unreal.ExcavatorPawn, {
        "tuning_data": tuning,
        "drive_action": actions["IA_Drive"],
        "swing_action": actions["IA_Swing"],
        "boom_action": actions["IA_Boom"],
        "arm_action": actions["IA_Arm"],
        "bucket_action": actions["IA_Bucket"],
    })
    controller_class = create_blueprint("BP_DigSitePlayerController", unreal.DigSitePlayerController, {
        "default_mapping_context": mapping_context,
        "restart_action": actions["IA_Restart"],
    })
    create_blueprint("BP_DigSiteGameMode", unreal.DigSiteGameMode, {
        "default_pawn_class": pawn_class,
        "player_controller_class": controller_class,
    })

    create_level()

    log("Done. Remaining manual step: create WBP_DigSiteHUD (see README) and assign it "
        "to BP_DigSitePlayerController > HUD Widget Class.")


main()
