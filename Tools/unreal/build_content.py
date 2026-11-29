"""Builds the generated Unreal content of the project.

Everything this script creates can be recreated at any time, so the script is
the source of truth for it:

  1. The translucent echo material M_Echo.
  2. The props exported from Blender (Art/Export/*.fbx), imported as static meshes.
  3. The graybox level L_Graybox with floor, lighting, player start, enemy
     spawn points and a ring of grave markers.
  4. A timing analysis of the placeholder attack animations, written to
     Tools/_out/anim_analysis.json.

Run it through Tools/RunUnrealPython.ps1:

    .\\Tools\\RunUnrealPython.ps1 Tools\\unreal\\build_content.py
"""

import json
import math
import os

import unreal

PROJECT_DIR = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
EXPORT_DIR = os.path.join(PROJECT_DIR, "Art", "Export")
OUT_DIR = os.path.join(PROJECT_DIR, "Tools", "_out")

MATERIAL_DIR = "/Game/Millennium/Materials"
PROP_DIR = "/Game/Millennium/Props"
MAP_PATH = "/Game/Maps/L_Graybox"

ANIMATIONS = {
    "Attack1": "/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_Attack_01",
    "Attack2": "/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_Attack_02",
    "Attack3": "/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_Attack_03",
    "HeavyAttack": "/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_ChargedAttack",
    "Dodge": "/Game/Characters/Mannequins/Anims/Unarmed/Jump/MM_Dash",
    "HitLight": "/Game/Characters/Mannequins/Anims/Rifle/HitReact/MM_HitReact_Front_Lgt_01",
    "HitHeavy": "/Game/Characters/Mannequins/Anims/Rifle/HitReact/MM_HitReact_Front_Hvy_01",
    "Death": "/Game/Characters/Mannequins/Anims/Death/MM_Death_Front_01",
}
LIMBS = ("hand_r", "hand_l", "foot_r", "foot_l")


def report(message):
    """Logs a line that Tools/RunUnrealPython.ps1 prints to the console."""
    unreal.log("MIL_CONTENT " + message)


# --- Echo material -----------------------------------------------------------

def build_echo_material():
    path = MATERIAL_DIR + "/M_Echo"
    library = unreal.MaterialEditingLibrary

    if unreal.EditorAssetLibrary.does_asset_exist(path):
        material = unreal.load_asset(path)
        library.delete_all_material_expressions(material)
    else:
        material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            "M_Echo", MATERIAL_DIR, unreal.Material, unreal.MaterialFactoryNew())

    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    material.set_editor_property("two_sided", False)
    library.set_material_usage(material, unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH)

    color = library.create_material_expression(material, unreal.MaterialExpressionVectorParameter, -900, -100)
    color.set_editor_property("parameter_name", "EchoColor")
    color.set_editor_property("default_value", unreal.LinearColor(0.30, 0.55, 1.0, 1.0))

    fresnel = library.create_material_expression(material, unreal.MaterialExpressionFresnel, -900, 200)
    fresnel.set_editor_property("exponent", 2.2)
    fresnel.set_editor_property("base_reflect_fraction", 0.06)

    glow = library.create_material_expression(material, unreal.MaterialExpressionScalarParameter, -900, 420)
    glow.set_editor_property("parameter_name", "RimGlow")
    glow.set_editor_property("default_value", 6.0)

    core = library.create_material_expression(material, unreal.MaterialExpressionScalarParameter, -900, 540)
    core.set_editor_property("parameter_name", "CoreGlow")
    core.set_editor_property("default_value", 0.35)

    base_opacity = library.create_material_expression(material, unreal.MaterialExpressionScalarParameter, -900, 660)
    base_opacity.set_editor_property("parameter_name", "BaseOpacity")
    base_opacity.set_editor_property("default_value", 0.18)

    # Emissive = EchoColor * (Fresnel * RimGlow + CoreGlow)
    rim = library.create_material_expression(material, unreal.MaterialExpressionMultiply, -600, 250)
    library.connect_material_expressions(fresnel, "", rim, "A")
    library.connect_material_expressions(glow, "", rim, "B")

    brightness = library.create_material_expression(material, unreal.MaterialExpressionAdd, -420, 300)
    library.connect_material_expressions(rim, "", brightness, "A")
    library.connect_material_expressions(core, "", brightness, "B")

    emissive = library.create_material_expression(material, unreal.MaterialExpressionMultiply, -240, 0)
    library.connect_material_expressions(color, "", emissive, "A")
    library.connect_material_expressions(brightness, "", emissive, "B")
    library.connect_material_property(emissive, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

    # Opacity = saturate(Fresnel * 0.8 + BaseOpacity)
    rim_opacity = library.create_material_expression(material, unreal.MaterialExpressionMultiply, -600, 520)
    library.connect_material_expressions(fresnel, "", rim_opacity, "A")
    rim_opacity.set_editor_property("const_b", 0.8)

    opacity = library.create_material_expression(material, unreal.MaterialExpressionAdd, -420, 600)
    library.connect_material_expressions(rim_opacity, "", opacity, "A")
    library.connect_material_expressions(base_opacity, "", opacity, "B")

    clamped = library.create_material_expression(material, unreal.MaterialExpressionSaturate, -240, 600)
    library.connect_material_expressions(opacity, "", clamped, "")
    library.connect_material_property(clamped, "", unreal.MaterialProperty.MP_OPACITY)

    library.recompile_material(material)
    unreal.EditorAssetLibrary.save_asset(path)
    report("material %s expressions=%d" % (path, library.get_num_material_expressions(material)))


# --- Surface materials -------------------------------------------------------

# name: (base color, metallic, roughness). The names match the material names
# used in the Blender files, so imported meshes pick them up by slot name.
SURFACE_MATERIALS = {
    "M_GraveStone": ((0.30, 0.29, 0.27), 0.0, 0.92),
    "M_Steel": ((0.56, 0.57, 0.58), 1.0, 0.32),
    "M_Iron": ((0.28, 0.28, 0.29), 1.0, 0.55),
    "M_Leather": ((0.11, 0.07, 0.045), 0.0, 0.80),
    "M_ShieldWood": ((0.20, 0.13, 0.08), 0.0, 0.75),
}


def build_surface_materials():
    library = unreal.MaterialEditingLibrary
    materials = {}
    for name, (color, metallic, roughness) in SURFACE_MATERIALS.items():
        path = MATERIAL_DIR + "/" + name
        if unreal.EditorAssetLibrary.does_asset_exist(path):
            material = unreal.load_asset(path)
            library.delete_all_material_expressions(material)
        else:
            material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
                name, MATERIAL_DIR, unreal.Material, unreal.MaterialFactoryNew())

        base_color = library.create_material_expression(material, unreal.MaterialExpressionConstant3Vector, -400, -100)
        base_color.set_editor_property("constant", unreal.LinearColor(color[0], color[1], color[2], 1.0))
        library.connect_material_property(base_color, "", unreal.MaterialProperty.MP_BASE_COLOR)

        metallic_value = library.create_material_expression(material, unreal.MaterialExpressionConstant, -400, 100)
        metallic_value.set_editor_property("r", metallic)
        library.connect_material_property(metallic_value, "", unreal.MaterialProperty.MP_METALLIC)

        roughness_value = library.create_material_expression(material, unreal.MaterialExpressionConstant, -400, 200)
        roughness_value.set_editor_property("r", roughness)
        library.connect_material_property(roughness_value, "", unreal.MaterialProperty.MP_ROUGHNESS)

        library.recompile_material(material)
        unreal.EditorAssetLibrary.save_asset(path)
        materials[name] = material

    report("surface materials=%d" % len(materials))
    return materials


# --- Props from Blender ------------------------------------------------------

def import_props(materials):
    imported = []
    if not os.path.isdir(EXPORT_DIR):
        report("no export folder at %s" % EXPORT_DIR)
        return imported

    tasks = []
    for file_name in sorted(os.listdir(EXPORT_DIR)):
        if not file_name.lower().endswith(".fbx"):
            continue
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", os.path.join(EXPORT_DIR, file_name))
        task.set_editor_property("destination_path", PROP_DIR)
        task.set_editor_property("automated", True)
        task.set_editor_property("replace_existing", True)
        task.set_editor_property("save", True)
        tasks.append(task)

    if not tasks:
        report("no fbx files in %s" % EXPORT_DIR)
        return imported

    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)

    mesh_subsystem = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    imported_materials = []
    for task in tasks:
        for object_path in task.get_editor_property("imported_object_paths"):
            asset = unreal.load_asset(object_path)
            if isinstance(asset, unreal.MaterialInterface):
                imported_materials.append(asset)
                continue
            if not isinstance(asset, unreal.StaticMesh):
                continue

            # Use the project's surface materials instead of the imported ones.
            replaced = 0
            for index, slot in enumerate(asset.get_editor_property("static_materials")):
                managed = materials.get(str(slot.get_editor_property("material_slot_name")))
                if managed:
                    asset.set_material(index, managed)
                    replaced += 1

            # Simple box collision so characters cannot walk through the prop.
            mesh_subsystem.remove_collisions(asset)
            mesh_subsystem.add_simple_collisions(asset, unreal.ScriptCollisionShapeType.BOX)
            unreal.EditorAssetLibrary.save_loaded_asset(asset)
            bounds = asset.get_bounds().box_extent
            report("prop %s size_cm=(%.0f, %.0f, %.0f) verts=%d materials_replaced=%d" % (
                asset.get_path_name(), bounds.x * 2.0, bounds.y * 2.0, bounds.z * 2.0,
                mesh_subsystem.get_number_verts(asset, 0), replaced))
            imported.append(asset)

    # The importer creates a material per Blender material. They are replaced
    # by the project's own materials, so the generated copies are removed.
    for material in imported_materials:
        if material.get_name() in materials and material.get_path_name().startswith(PROP_DIR):
            unreal.EditorAssetLibrary.delete_asset(material.get_path_name().split(".")[0])

    for name in materials:
        leftover = PROP_DIR + "/" + name
        if unreal.EditorAssetLibrary.does_asset_exist(leftover):
            unreal.EditorAssetLibrary.delete_asset(leftover)

    return imported


# --- Graybox level -----------------------------------------------------------

def spawn(actor_subsystem, actor_class, location, yaw=0.0, pitch=0.0, label=None):
    actor = actor_subsystem.spawn_actor_from_class(
        actor_class, unreal.Vector(*location), unreal.Rotator(roll=0.0, pitch=pitch, yaw=yaw))
    if actor and label:
        actor.set_actor_label(label)
    return actor


def spawn_box(actor_subsystem, cube, material, location, scale, label):
    actor = spawn(actor_subsystem, unreal.StaticMeshActor, location, label=label)
    component = actor.static_mesh_component
    component.set_static_mesh(cube)
    if material:
        component.set_material(0, material)
    actor.set_actor_scale3d(unreal.Vector(*scale))
    return actor


def open_fresh_level(map_path):
    """Opens the level at map_path with all of its actors removed, creating it if needed."""
    level_subsystem = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actor_subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

    if unreal.EditorAssetLibrary.does_asset_exist(map_path):
        level_subsystem.load_level(map_path)
        for actor in actor_subsystem.get_all_level_actors():
            if not isinstance(actor, (unreal.WorldSettings, unreal.Brush)):
                actor_subsystem.destroy_actor(actor)
    else:
        level_subsystem.new_level(map_path)
    return level_subsystem, actor_subsystem


def add_lighting(actor_subsystem):
    """Low sun, sky, clouds and fog: the outdoor lighting shared by the graybox levels."""
    sun = spawn(actor_subsystem, unreal.DirectionalLight, (0.0, 0.0, 800.0), yaw=35.0, pitch=-38.0, label="Sun")
    sun_component = sun.light_component
    sun_component.set_mobility(unreal.ComponentMobility.MOVABLE)
    sun_component.set_intensity(6.0)
    sun_component.set_light_color(unreal.LinearColor(1.0, 0.93, 0.82, 1.0))

    spawn(actor_subsystem, unreal.SkyAtmosphere, (0.0, 0.0, 0.0), label="SkyAtmosphere")
    spawn(actor_subsystem, unreal.VolumetricCloud, (0.0, 0.0, 0.0), label="Clouds")

    sky_light = spawn(actor_subsystem, unreal.SkyLight, (0.0, 0.0, 600.0), label="SkyLight")
    sky_component = sky_light.light_component
    sky_component.set_mobility(unreal.ComponentMobility.MOVABLE)
    sky_component.set_editor_property("real_time_capture", True)

    fog = spawn(actor_subsystem, unreal.ExponentialHeightFog, (0.0, 0.0, 0.0), label="Fog")
    fog.component.set_editor_property("fog_density", 0.012)


def story_trigger(actor_subsystem, label, location, extent, **properties):
    """Places a story trigger. Properties are the editor names of AMilStoryTrigger's fields."""
    trigger = spawn(actor_subsystem, unreal.MilStoryTrigger, location, label=label)
    trigger.get_component_by_class(unreal.BoxComponent).set_box_extent(unreal.Vector(*extent))
    for name, value in properties.items():
        trigger.set_editor_property(name, value)
    return trigger


def enemy_spawn(actor_subsystem, label, enemy_class, location, encounter=None):
    point = spawn(actor_subsystem, unreal.MilEnemySpawnPoint, location, yaw=180.0, label=label)
    point.set_editor_property("enemy_class", enemy_class)
    if encounter:
        point.set_editor_property("encounter_name", encounter)
    return point


def build_level(props):
    level_subsystem, actor_subsystem = open_fresh_level(MAP_PATH)

    cube = unreal.load_asset("/Engine/BasicShapes/Cube")
    grid = unreal.load_asset("/Engine/EngineMaterials/WorldGridMaterial")

    # Arena: 60 m square floor with low walls.
    half = 3000.0
    spawn_box(actor_subsystem, cube, grid, (0.0, 0.0, -50.0), (half * 2.0 / 100.0, half * 2.0 / 100.0, 1.0), "Floor")
    wall_height = 300.0
    for index, (x, y, sx, sy) in enumerate((
            (half, 0.0, 1.0, half * 2.0 / 100.0), (-half, 0.0, 1.0, half * 2.0 / 100.0),
            (0.0, half, half * 2.0 / 100.0, 1.0), (0.0, -half, half * 2.0 / 100.0, 1.0))):
        spawn_box(actor_subsystem, cube, grid, (x, y, wall_height / 2.0), (sx, sy, wall_height / 100.0), "Wall_%d" % index)

    add_lighting(actor_subsystem)

    # Eskil starts at one end, the Order at the other.
    spawn(actor_subsystem, unreal.PlayerStart, (-900.0, 0.0, 110.0), yaw=0.0, label="PlayerStart")
    # Two footmen in the middle, a zealot on each wing.
    enemy_spawns = (
        ("Footman", unreal.MilFootman, 950.0, -150.0),
        ("Footman", unreal.MilFootman, 950.0, 150.0),
        ("Zealot", unreal.MilZealot, 780.0, -520.0),
        ("Zealot", unreal.MilZealot, 780.0, 520.0),
    )
    for index, (kind, enemy_class, x, y) in enumerate(enemy_spawns):
        enemy_spawn(actor_subsystem, "EnemySpawn_%d_%s" % (index, kind), enemy_class, (x, y, 20.0))

    # A gate Eskil walks through on his way to the enemies: starts the first lines.
    story_trigger(actor_subsystem, "Story_Intro", (-550.0, 0.0, 150.0), (120.0, 1500.0, 200.0), dialogue_id="graybox_intro")

    # A ring of graves around the fighting ground, facing inwards.
    marker = next((prop for prop in props if prop.get_name() == "SM_GraveMarker"), None)
    marker_count = 0
    if marker:
        ring_radius = 2200.0
        count = 14
        for index in range(count):
            angle = 2.0 * math.pi * index / count
            x = math.cos(angle) * ring_radius
            y = math.sin(angle) * ring_radius
            actor = spawn(actor_subsystem, unreal.StaticMeshActor, (x, y, 0.0),
                          yaw=math.degrees(angle) + 180.0, label="GraveMarker_%02d" % index)
            actor.static_mesh_component.set_static_mesh(marker)
            marker_count += 1

    level_subsystem.save_current_level()
    report("level %s actors=%d grave_markers=%d" % (MAP_PATH, len(actor_subsystem.get_all_level_actors()), marker_count))


# --- Shrine level: graybox of the vertical slice -----------------------------

SHRINE_MAP_PATH = "/Game/Maps/L_Shrine"


def build_shrine_level(props):
    """The first region as a graybox: tomb, shrine hall, courtyard, gate court.

    The level runs along +X with every door on the centre line. Story triggers
    walk Eskil through the scenes of the vertical slice in order.
    """
    level_subsystem, actor_subsystem = open_fresh_level(SHRINE_MAP_PATH)

    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    world.get_world_settings().set_editor_property("default_game_mode", unreal.MilStoryGameMode)

    cube = unreal.load_asset("/Engine/BasicShapes/Cube")
    grid = unreal.load_asset("/Engine/EngineMaterials/WorldGridMaterial")
    stone = unreal.load_asset(MATERIAL_DIR + "/M_GraveStone")
    marker = next((prop for prop in props if prop.get_name() == "SM_GraveMarker"), None)

    wall_height = 350.0
    thickness = 50.0

    def box(label, center, size, material=grid):
        return spawn_box(actor_subsystem, cube, material, center,
                         (size[0] / 100.0, size[1] / 100.0, size[2] / 100.0), label)

    def wall_x(label, x, y_from, y_to):
        """A wall across the level at x, from y_from to y_to."""
        box(label, (x, (y_from + y_to) / 2.0, wall_height / 2.0), (thickness, abs(y_to - y_from), wall_height))

    def wall_y(label, y, x_from, x_to):
        """A wall along the level at y, from x_from to x_to."""
        box(label, ((x_from + x_to) / 2.0, y, wall_height / 2.0), (abs(x_to - x_from), thickness, wall_height))

    def doorway(label, x, half_width, half_gap):
        """A wall across the level at x with a door on the centre line."""
        wall_x(label + "_L", x, -half_width, -half_gap)
        wall_x(label + "_R", x, half_gap, half_width)

    box("Floor", (3700.0, 0.0, -50.0), (8200.0, 3200.0, 100.0))

    # Tomb chamber: x 0-800.
    wall_x("Tomb_Back", 0.0, -300.0, 300.0)
    wall_y("Tomb_Left", -300.0, 0.0, 800.0)
    wall_y("Tomb_Right", 300.0, 0.0, 800.0)
    doorway("Tomb_Door", 800.0, 300.0, 110.0)
    box("Sarcophagus", (110.0, 0.0, 35.0), (120.0, 240.0, 70.0), stone)

    # Shrine hall: x 800-2600.
    wall_y("Hall_Left", -450.0, 800.0, 2600.0)
    wall_y("Hall_Right", 450.0, 800.0, 2600.0)
    wall_x("Hall_Front_L", 800.0, -450.0, -300.0)
    wall_x("Hall_Front_R", 800.0, 300.0, 450.0)
    doorway("Hall_Door", 2600.0, 450.0, 220.0)

    # Courtyard: x 2600-5200.
    wall_y("Court_Left", -1300.0, 2600.0, 5200.0)
    wall_y("Court_Right", 1300.0, 2600.0, 5200.0)
    wall_x("Court_Front_L", 2600.0, -1300.0, -450.0)
    wall_x("Court_Front_R", 2600.0, 450.0, 1300.0)
    doorway("Court_Door", 5200.0, 1300.0, 260.0)

    # Gate court, where the Warden waits: x 5200-7400.
    wall_y("Gate_Left", -1000.0, 5200.0, 7400.0)
    wall_y("Gate_Right", 1000.0, 5200.0, 7400.0)
    wall_x("Gate_End", 7400.0, -1000.0, 1000.0)

    add_lighting(actor_subsystem)

    spawn(actor_subsystem, unreal.PlayerStart, (260.0, 0.0, 110.0), yaw=0.0, label="PlayerStart")

    # The scenes of the slice, in the order Eskil walks through them.
    story_trigger(actor_subsystem, "Story_Awakening", (480.0, 0.0, 150.0), (80.0, 280.0, 200.0),
                  dialogue_id="r1_awakening", start_quest_id="r1_main")
    story_trigger(actor_subsystem, "Story_LeaveTomb", (920.0, 0.0, 150.0), (60.0, 420.0, 200.0),
                  event_name="leave_tomb")
    story_trigger(actor_subsystem, "Story_Pilgrims", (1600.0, 0.0, 150.0), (80.0, 440.0, 200.0),
                  dialogue_id="r1_pilgrims")
    story_trigger(actor_subsystem, "Story_Courtyard", (2740.0, 0.0, 150.0), (80.0, 700.0, 200.0),
                  event_name="reach_courtyard", dialogue_id="r1_guards", spawn_encounter="guards")

    enemy_spawn(actor_subsystem, "Guard_Footman", unreal.MilFootman, (3900.0, 0.0, 20.0), "guards")
    enemy_spawn(actor_subsystem, "Guard_Zealot_L", unreal.MilZealot, (3700.0, -480.0, 20.0), "guards")
    enemy_spawn(actor_subsystem, "Guard_Zealot_R", unreal.MilZealot, (3700.0, 480.0, 20.0), "guards")

    story_trigger(actor_subsystem, "Story_Maren", (4450.0, 0.0, 150.0), (120.0, 1250.0, 200.0),
                  event_name="meet_maren", flag_name="met_maren", dialogue_id="r1_maren_meet", spawn_companion=True)
    story_trigger(actor_subsystem, "Story_Runa", (4950.0, 0.0, 150.0), (80.0, 1250.0, 200.0),
                  required_flag="met_maren", dialogue_id="r1_memory_runa", unlock_echo_name="Runa")

    # Side quest: Hale's grave at the edge of the courtyard.
    if marker:
        grave = spawn(actor_subsystem, unreal.StaticMeshActor, (3900.0, -1180.0, 0.0), yaw=90.0, label="Grave_Hale")
        grave.static_mesh_component.set_static_mesh(marker)
    story_trigger(actor_subsystem, "Story_HaleGrave", (3900.0, -1000.0, 150.0), (220.0, 180.0, 200.0),
                  required_flag="met_maren", start_quest_id="r1_side_hale", event_name="find_hale_grave")

    # The Warden. The checkpoint sits at the door so a death leads back here.
    story_trigger(actor_subsystem, "Story_Osric", (5420.0, 0.0, 150.0), (80.0, 950.0, 200.0),
                  dialogue_id="r1_osric_intro", spawn_encounter="osric", checkpoint=True)
    enemy_spawn(actor_subsystem, "Boss_Osric", unreal.MilWardenOsric, (6800.0, 0.0, 20.0), "osric")

    level_subsystem.save_current_level()
    report("level %s actors=%d" % (SHRINE_MAP_PATH, len(actor_subsystem.get_all_level_actors())))


# --- Animation timing --------------------------------------------------------

def analyze_animation(name, path):
    animation = unreal.load_asset(path)
    if not animation:
        return {"name": name, "error": "not found"}

    length = animation.get_play_length()
    options = unreal.AnimPoseEvaluationOptions()
    step = 1.0 / 60.0
    sample_count = max(2, int(length / step) + 1)

    tracks = {limb: [] for limb in LIMBS}
    for sample in range(sample_count):
        time = min(length, sample * step)
        pose = unreal.AnimPoseExtensions.get_anim_pose_at_time(animation, time, options)
        root = unreal.AnimPoseExtensions.get_bone_pose(pose, "root", unreal.AnimPoseSpaces.WORLD).translation
        pelvis = unreal.AnimPoseExtensions.get_bone_pose(pose, "pelvis", unreal.AnimPoseSpaces.WORLD).translation
        for limb in LIMBS:
            position = unreal.AnimPoseExtensions.get_bone_pose(pose, limb, unreal.AnimPoseSpaces.WORLD).translation
            tracks[limb].append((time, position.x - root.x, position.y - root.y, position.z - root.z,
                                 math.hypot(position.x - pelvis.x, position.y - pelvis.y)))

    result = {"name": name, "length": round(length, 3), "limbs": {}}
    best_limb = None
    best_speed = 0.0
    for limb, samples in tracks.items():
        peak_speed = 0.0
        peak_time = 0.0
        for previous, current in zip(samples, samples[1:]):
            speed = math.dist(previous[1:4], current[1:4]) / step
            if speed > peak_speed:
                peak_speed = speed
                peak_time = current[0]
        reach_time, reach = max(((sample[0], sample[4]) for sample in samples), key=lambda item: item[1])
        result["limbs"][limb] = {
            "peak_speed": round(peak_speed, 1), "peak_speed_time": round(peak_time, 3),
            "max_reach": round(reach, 1), "max_reach_time": round(reach_time, 3)}
        if peak_speed > best_speed:
            best_speed = peak_speed
            best_limb = limb

    striking = result["limbs"][best_limb]
    result["striking_limb"] = best_limb
    result["hit_time"] = striking["max_reach_time"]
    result["hit_fraction"] = round(striking["max_reach_time"] / length, 3) if length > 0 else 0.0
    result["peak_speed_fraction"] = round(striking["peak_speed_time"] / length, 3) if length > 0 else 0.0
    return result


def analyze_animations():
    results = [analyze_animation(name, path) for name, path in ANIMATIONS.items()]
    os.makedirs(OUT_DIR, exist_ok=True)
    with open(os.path.join(OUT_DIR, "anim_analysis.json"), "w", encoding="utf-8") as handle:
        json.dump(results, handle, indent=2)
    for result in results:
        if "error" in result:
            report("animation %s %s" % (result["name"], result["error"]))
        else:
            report("animation %s length=%.2f limb=%s hit_fraction=%.2f peak_speed_fraction=%.2f" % (
                result["name"], result["length"], result["striking_limb"],
                result["hit_fraction"], result["peak_speed_fraction"]))


def main():
    steps = (
        ("material", build_echo_material),
        ("animations", analyze_animations),
    )
    for step_name, step in steps:
        try:
            step()
        except Exception as error:  # keep going so one failure does not hide the others
            report("FAILED %s: %r" % (step_name, error))

    materials = {}
    try:
        materials = build_surface_materials()
    except Exception as error:
        report("FAILED surface materials: %r" % (error,))

    props = []
    try:
        props = import_props(materials)
    except Exception as error:
        report("FAILED props: %r" % (error,))

    try:
        build_level(props)
    except Exception as error:
        report("FAILED level: %r" % (error,))

    try:
        build_shrine_level(props)
    except Exception as error:
        report("FAILED shrine level: %r" % (error,))

    report("done")


main()
