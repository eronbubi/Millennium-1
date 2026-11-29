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


def clear_material(material):
    """Removes every node of a material. One call can leave some behind, so it repeats."""
    library = unreal.MaterialEditingLibrary
    for _ in range(16):
        if library.get_num_material_expressions(material) == 0:
            break
        library.delete_all_material_expressions(material)


# --- Echo material -----------------------------------------------------------

def build_echo_material():
    path = MATERIAL_DIR + "/M_Echo"
    library = unreal.MaterialEditingLibrary

    if unreal.EditorAssetLibrary.does_asset_exist(path):
        material = unreal.load_asset(path)
        clear_material(material)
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
    "M_BannerCloth": ((0.24, 0.025, 0.03), 0.0, 0.90),
    "M_Wax": ((0.78, 0.72, 0.58), 0.0, 0.50),
}

# Cloth is seen from both sides; the stone of statues is used on a skinned body.
TWO_SIDED_MATERIALS = ("M_BannerCloth",)
SKINNED_MATERIALS = ("M_GraveStone",)


def build_surface_materials():
    library = unreal.MaterialEditingLibrary
    materials = {}
    for name, (color, metallic, roughness) in SURFACE_MATERIALS.items():
        path = MATERIAL_DIR + "/" + name
        if unreal.EditorAssetLibrary.does_asset_exist(path):
            material = unreal.load_asset(path)
            clear_material(material)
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

        material.set_editor_property("two_sided", name in TWO_SIDED_MATERIALS)
        if name in SKINNED_MATERIALS:
            library.set_material_usage(material, unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH)

        library.recompile_material(material)
        unreal.EditorAssetLibrary.save_asset(path)
        materials[name] = material

    report("surface materials=%d" % len(materials))
    return materials


# --- Materials with special behaviour ----------------------------------------

def new_or_cleared_material(name):
    library = unreal.MaterialEditingLibrary
    path = MATERIAL_DIR + "/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        material = unreal.load_asset(path)
        clear_material(material)
    else:
        material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            name, MATERIAL_DIR, unreal.Material, unreal.MaterialFactoryNew())
    return material, path


def build_glow_materials():
    """Coals, candle flames and the wavering flame shape of the fires."""
    library = unreal.MaterialEditingLibrary
    materials = {}

    # Glowing coals and candle flames: lit surface with strong emission.
    ember, path = new_or_cleared_material("M_Ember")
    color = library.create_material_expression(ember, unreal.MaterialExpressionConstant3Vector, -400, 0)
    color.set_editor_property("constant", unreal.LinearColor(1.0, 0.30, 0.05, 1.0))
    strength = library.create_material_expression(ember, unreal.MaterialExpressionMultiply, -200, 0)
    library.connect_material_expressions(color, "", strength, "A")
    strength.set_editor_property("const_b", 6.0)
    library.connect_material_property(strength, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    library.connect_material_property(color, "", unreal.MaterialProperty.MP_BASE_COLOR)
    library.recompile_material(ember)
    unreal.EditorAssetLibrary.save_asset(path)
    materials["M_Ember"] = ember

    # The flame: unlit and additive, bright in the middle and fading at the rim.
    flame, path = new_or_cleared_material("M_Flame")
    flame.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
    flame.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    flame.set_editor_property("two_sided", False)
    color = library.create_material_expression(flame, unreal.MaterialExpressionConstant3Vector, -700, 0)
    color.set_editor_property("constant", unreal.LinearColor(1.0, 0.42, 0.08, 1.0))
    fresnel = library.create_material_expression(flame, unreal.MaterialExpressionFresnel, -700, 200)
    fresnel.set_editor_property("exponent", 1.6)
    fresnel.set_editor_property("base_reflect_fraction", 0.0)
    core = library.create_material_expression(flame, unreal.MaterialExpressionOneMinus, -500, 200)
    library.connect_material_expressions(fresnel, "", core, "")
    brightness = library.create_material_expression(flame, unreal.MaterialExpressionMultiply, -300, 200)
    library.connect_material_expressions(core, "", brightness, "A")
    brightness.set_editor_property("const_b", 3.0)
    emissive = library.create_material_expression(flame, unreal.MaterialExpressionMultiply, -100, 0)
    library.connect_material_expressions(color, "", emissive, "A")
    library.connect_material_expressions(brightness, "", emissive, "B")
    library.connect_material_property(emissive, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    library.recompile_material(flame)
    unreal.EditorAssetLibrary.save_asset(path)
    materials["M_Flame"] = flame

    report("glow materials=%d" % len(materials))
    return materials


# --- Tiling surfaces: stone, ground, wood ------------------------------------

TEXTURE_DIR = "/Game/Millennium/Textures"

# material name: (texture set from Tools/blender/make_textures.py, edge length of one tile in cm)
WORLD_MATERIALS = {
    "M_Masonry": ("Masonry", 400.0),
    "M_Flagstone": ("Flagstone", 400.0),
    "M_Ground": ("Ground", 600.0),
    "M_Wood": ("Wood", 200.0),
}


def import_textures():
    source = os.path.join(PROJECT_DIR, "Art", "Textures")
    if not os.path.isdir(source):
        report("no texture folder at %s" % source)
        return 0

    tasks = []
    for file_name in sorted(os.listdir(source)):
        if not file_name.lower().endswith(".png"):
            continue
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", os.path.join(source, file_name))
        task.set_editor_property("destination_path", TEXTURE_DIR)
        task.set_editor_property("automated", True)
        task.set_editor_property("replace_existing", True)
        task.set_editor_property("save", True)
        tasks.append(task)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)

    count = 0
    for task in tasks:
        name = os.path.splitext(os.path.basename(task.get_editor_property("filename")))[0]
        texture = unreal.load_asset(TEXTURE_DIR + "/" + name)
        if not texture:
            report("FAILED texture %s" % name)
            continue
        if name.endswith("_Normal"):
            texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
            texture.set_editor_property("srgb", False)
        elif name.endswith("_ORM"):
            texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
            texture.set_editor_property("srgb", False)
        else:
            texture.set_editor_property("srgb", True)
        unreal.EditorAssetLibrary.save_loaded_asset(texture)
        count += 1
    report("textures=%d" % count)
    return count


def build_world_material(name, texture_set, tile_cm):
    """A surface whose texture is laid out in world space from three sides.

    Walls and floors are stretched boxes without usable UVs. Projecting the
    texture along the world axes gives every surface the same scale, and
    blocks line up across neighbouring pieces. The normal map is turned into
    world space per projection, so the relief is lit correctly on every side.
    """
    library = unreal.MaterialEditingLibrary
    material, path = new_or_cleared_material(name)
    material.set_editor_property("tangent_space_normal", False)
    failed = []

    def node(expression_class, x, y, **properties):
        expression = library.create_material_expression(material, expression_class, x, y)
        for key, value in properties.items():
            expression.set_editor_property(key, value)
        return expression

    def link(source, output, target, target_input):
        if not library.connect_material_expressions(source, output, target, target_input):
            failed.append("%s.%s -> %s.%s" % (source.get_name(), output, target.get_name(), target_input))

    def channel(source, x, y, r=False, g=False, b=False):
        mask = node(unreal.MaterialExpressionComponentMask, x, y, r=r, g=g, b=b, a=False)
        link(source, "", mask, "")
        return mask

    def combine(operation, a, b, x, y):
        result = node(operation, x, y)
        link(a[0], a[1], result, "A")
        link(b[0], b[1], result, "B")
        return result

    axes = ("x", "y", "z")

    # Texture coordinates of the three projections: along X, along Y, along Z.
    position = node(unreal.MaterialExpressionWorldPosition, -2600, 0)
    scaled = node(unreal.MaterialExpressionDivide, -2400, 0, const_b=tile_cm)
    link(position, "", scaled, "A")
    uv = {
        "x": channel(scaled, -2200, -150, g=True, b=True),
        "y": channel(scaled, -2200, 0, r=True, b=True),
        "z": channel(scaled, -2200, 150, r=True, g=True),
    }

    # How much each projection counts: the one the surface faces wins clearly.
    normal = node(unreal.MaterialExpressionVertexNormalWS, -2600, 700)
    absolute = node(unreal.MaterialExpressionAbs, -2400, 700)
    link(normal, "", absolute, "")
    sharpened = node(unreal.MaterialExpressionPower, -2200, 700, const_exponent=6.0)
    link(absolute, "", sharpened, "Base")
    ones = node(unreal.MaterialExpressionConstant3Vector, -2200, 850, constant=unreal.LinearColor(1.0, 1.0, 1.0, 1.0))
    total = combine(unreal.MaterialExpressionDotProduct, (sharpened, ""), (ones, ""), -2000, 780)
    weights = combine(unreal.MaterialExpressionDivide, (sharpened, ""), (total, ""), -1800, 700)
    weight = {
        "x": channel(weights, -1600, 600, r=True),
        "y": channel(weights, -1600, 700, g=True),
        "z": channel(weights, -1600, 800, b=True),
    }

    facing = node(unreal.MaterialExpressionSign, -2400, 1000)
    link(normal, "", facing, "")
    side = {
        "x": channel(facing, -2200, 1000, r=True),
        "y": channel(facing, -2200, 1100, g=True),
        "z": channel(facing, -2200, 1200, b=True),
    }

    def sample(suffix, sampler_type, y):
        texture = unreal.load_asset("%s/T_%s_%s" % (TEXTURE_DIR, texture_set, suffix))
        samples = {}
        for index, axis in enumerate(axes):
            expression = node(unreal.MaterialExpressionTextureSample, -1600, y + index * 220,
                              texture=texture, sampler_type=sampler_type)
            link(uv[axis], "", expression, "UVs")
            samples[axis] = expression
        return samples

    def blend(parts, x, y):
        """Weighted sum of one value per projection. parts: axis -> (expression, output)."""
        weighted = [combine(unreal.MaterialExpressionMultiply, parts[axis], (weight[axis], ""), x, y + index * 110)
                    for index, axis in enumerate(axes)]
        first = combine(unreal.MaterialExpressionAdd, (weighted[0], ""), (weighted[1], ""), x + 200, y)
        return combine(unreal.MaterialExpressionAdd, (first, ""), (weighted[2], ""), x + 400, y + 110)

    colors = sample("BaseColor", unreal.MaterialSamplerType.SAMPLERTYPE_COLOR, -1400)
    base_color = blend({axis: (colors[axis], "RGB") for axis in axes}, -1100, -1400)
    library.connect_material_property(base_color, "", unreal.MaterialProperty.MP_BASE_COLOR)

    masks = sample("ORM", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS, -600)
    orm = blend({axis: (masks[axis], "RGB") for axis in axes}, -1100, -600)
    occlusion = channel(orm, -400, -650, r=True)
    roughness = channel(orm, -400, -550, g=True)
    library.connect_material_property(occlusion, "", unreal.MaterialProperty.MP_AMBIENT_OCCLUSION)
    library.connect_material_property(roughness, "", unreal.MaterialProperty.MP_ROUGHNESS)

    # Normal: a texel's X points along U, its Y along V and its Z out of the
    # surface. Each projection maps those to world axes in its own way.
    normals = sample("Normal", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL, 200)

    def outward(axis, y):
        return combine(unreal.MaterialExpressionMultiply, (normals[axis], "B"), (side[axis], ""), -1300, y)

    def vector(first, second, third, y):
        pair = combine(unreal.MaterialExpressionAppendVector, first, second, -1100, y)
        return combine(unreal.MaterialExpressionAppendVector, (pair, ""), third, -900, y)

    world_normal = {
        "x": vector((outward("x", 200), ""), (normals["x"], "R"), (normals["x"], "G"), 200),
        "y": vector((normals["y"], "R"), (outward("y", 420), ""), (normals["y"], "G"), 420),
        "z": vector((normals["z"], "R"), (normals["z"], "G"), (outward("z", 640), ""), 640),
    }
    blended_normal = blend({axis: (world_normal[axis], "") for axis in axes}, -700, 300)
    unit_normal = node(unreal.MaterialExpressionNormalize, -100, 400)
    link(blended_normal, "", unit_normal, "")
    library.connect_material_property(unit_normal, "", unreal.MaterialProperty.MP_NORMAL)

    library.recompile_material(material)
    unreal.EditorAssetLibrary.save_asset(path)
    report("world material %s expressions=%d failed_links=%d %s" % (
        name, library.get_num_material_expressions(material), len(failed), "; ".join(failed[:6])))
    return material


def build_world_materials():
    return {name: build_world_material(name, texture_set, tile_cm)
            for name, (texture_set, tile_cm) in WORLD_MATERIALS.items()}


# --- Props from Blender ------------------------------------------------------

# Props that characters walk through: cloth and small things on the ground.
PROPS_WITHOUT_COLLISION = ("SM_Banner", "SM_Candles")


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
            if asset.get_name() not in PROPS_WITHOUT_COLLISION:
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
            # The level's own brush stays; volumes such as the post process volume are rebuilt.
            keep = isinstance(actor, unreal.WorldSettings) or (
                isinstance(actor, unreal.Brush) and not isinstance(actor, unreal.Volume))
            if not keep:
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


def try_set(target, name, value):
    """Sets a property that only refines the look; a wrong name must not stop the build."""
    try:
        target.set_editor_property(name, value)
    except Exception as error:
        report("could not set %s: %r" % (name, error))


def add_shrine_lighting(actor_subsystem):
    """Late light from the far end of the shrine, haze in the air, soft sky."""
    # The sun stands low behind the gate and shines back towards the tomb, so
    # Eskil walks out of the dark into the light.
    sun = spawn(actor_subsystem, unreal.DirectionalLight, (0.0, 0.0, 1200.0), yaw=214.0, pitch=-28.0, label="Sun")
    sun_component = sun.light_component
    sun_component.set_mobility(unreal.ComponentMobility.MOVABLE)
    sun_component.set_intensity(20.0)
    sun_component.set_light_color(unreal.LinearColor(1.0, 0.80, 0.58, 1.0))
    try_set(sun_component, "volumetric_scattering_intensity", 0.8)

    spawn(actor_subsystem, unreal.SkyAtmosphere, (0.0, 0.0, 0.0), label="SkyAtmosphere")
    spawn(actor_subsystem, unreal.VolumetricCloud, (0.0, 0.0, 0.0), label="Clouds")

    sky_light = spawn(actor_subsystem, unreal.SkyLight, (0.0, 0.0, 900.0), label="SkyLight")
    sky_component = sky_light.light_component
    sky_component.set_mobility(unreal.ComponentMobility.MOVABLE)
    sky_component.set_editor_property("real_time_capture", True)
    sky_component.set_intensity(2.5)

    fog = spawn(actor_subsystem, unreal.ExponentialHeightFog, (0.0, 0.0, 0.0), label="Fog")
    try_set(fog.component, "fog_density", 0.009)
    try_set(fog.component, "fog_height_falloff", 0.12)
    try_set(fog.component, "enable_volumetric_fog", True)
    try_set(fog.component, "volumetric_fog_scattering_distribution", 0.65)

    volume = spawn(actor_subsystem, unreal.PostProcessVolume, (0.0, 0.0, 0.0), label="PostProcess")
    try_set(volume, "unbound", True)
    settings = volume.get_editor_property("settings")
    # The eye adapts only a little: the tomb stays dark, the courtyard bright.
    for name, value in (("vignette_intensity", 0.55), ("bloom_intensity", 0.9),
                        ("auto_exposure_min_brightness", 2.0), ("auto_exposure_max_brightness", 3.6)):
        try_set(settings, "override_" + name, True)
        try_set(settings, name, value)
    try_set(volume, "settings", settings)


def build_shrine_level(props, materials):
    """The first region: tomb, shrine hall, courtyard and gate court.

    The level runs along +X with every door on the centre line. Story triggers
    walk Eskil through the scenes of the vertical slice in order. Rooms are
    built from stretched boxes with world-aligned stone, plus the props from
    Tools/blender/make_shrine_kit.py.
    """
    level_subsystem, actor_subsystem = open_fresh_level(SHRINE_MAP_PATH)

    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    world.get_world_settings().set_editor_property("default_game_mode", unreal.MilStoryGameMode)

    cube = unreal.load_asset("/Engine/BasicShapes/Cube")
    grid = unreal.load_asset("/Engine/EngineMaterials/WorldGridMaterial")
    masonry = materials.get("M_Masonry") or grid
    flagstone = materials.get("M_Flagstone") or grid
    earth = materials.get("M_Ground") or grid
    wood = materials.get("M_Wood") or grid
    stone = materials.get("M_GraveStone") or grid
    prop = {asset.get_name(): asset for asset in props}

    def box(label, low, high, material=masonry):
        """A box from corner `low` to corner `high`, both in centimetres."""
        center = tuple((low[axis] + high[axis]) / 2.0 for axis in range(3))
        size = tuple(abs(high[axis] - low[axis]) / 100.0 for axis in range(3))
        return spawn_box(actor_subsystem, cube, material, center, size, label)

    def place(name, label, location, yaw=0.0, scale=(1.0, 1.0, 1.0)):
        mesh = prop.get(name)
        if not mesh:
            return None
        actor = spawn(actor_subsystem, unreal.StaticMeshActor, location, yaw=yaw, label=label)
        actor.static_mesh_component.set_static_mesh(mesh)
        actor.set_actor_scale3d(unreal.Vector(*scale))
        return actor

    def fire(label, location, intensity=42.0, radius=1000.0, shadows=False, bowl=True, flame=42.0, offset=112.0):
        actor = spawn(actor_subsystem, unreal.MilBrazier, location, label=label)
        actor.set_editor_property("show_bowl", bowl)
        actor.set_editor_property("light_intensity", intensity)
        actor.set_editor_property("light_radius", radius)
        actor.set_editor_property("cast_shadows", shadows)
        actor.set_editor_property("flame_height", flame)
        actor.set_editor_property("fire_offset", offset)
        return actor

    def candles(label, location, yaw=0.0):
        place("SM_Candles", label, location, yaw)
        fire(label + "_Light", location, intensity=3.0, radius=350.0, bowl=False, flame=7.0, offset=34.0)

    def wall_with_door(label, x_low, x_high, y_low, y_high, height, gap, door_height):
        """A wall across the level with a doorway on the centre line and a lintel above it."""
        box(label + "_L", (x_low, y_low, 0.0), (x_high, -gap, height))
        box(label + "_R", (x_low, gap, 0.0), (x_high, y_high, height))
        box(label + "_Lintel", (x_low, -gap, door_height), (x_high, gap, height))

    def merlons(label, x_from, x_to, y_low, y_high, top):
        """Battlements along a wall that runs in X."""
        count = int((x_to - x_from) // 300.0)
        for index in range(count):
            x = x_from + 100.0 + index * 300.0
            box("%s_%02d" % (label, index), (x, y_low, top), (x + 140.0, y_high, top + 90.0))

    # --- Tomb chamber: x 0-750, low and closed --------------------------------
    tomb_height = 420.0
    box("Tomb_Floor", (-100.0, -400.0, -100.0), (750.0, 400.0, 0.0), flagstone)
    box("Tomb_Back", (-100.0, -400.0, 0.0), (0.0, 400.0, tomb_height))
    box("Tomb_Left", (0.0, -400.0, 0.0), (750.0, -300.0, tomb_height))
    box("Tomb_Right", (0.0, 300.0, 0.0), (750.0, 400.0, tomb_height))
    box("Tomb_Ceiling", (-100.0, -400.0, tomb_height), (750.0, 400.0, tomb_height + 80.0))
    place("SM_Sarcophagus", "Sarcophagus", (130.0, 0.0, 0.0))
    fire("Tomb_Fire_L", (620.0, -230.0, 0.0), intensity=26.0, radius=900.0, shadows=True)
    fire("Tomb_Fire_R", (620.0, 230.0, 0.0), intensity=26.0, radius=900.0)

    # --- Shrine hall: x 850-2600, tall, with two rows of pillars ---------------
    hall_height = 620.0
    wall_with_door("Hall_Back", 750.0, 850.0, -550.0, 550.0, hall_height, 110.0, 290.0)
    box("Hall_Floor", (750.0, -550.0, -100.0), (2700.0, 550.0, 0.0), flagstone)
    box("Hall_Left", (850.0, -550.0, 0.0), (2600.0, -450.0, hall_height))
    box("Hall_Right", (850.0, 450.0, 0.0), (2600.0, 550.0, hall_height))
    box("Hall_Ceiling", (750.0, -550.0, hall_height), (2700.0, 550.0, hall_height + 80.0))
    wall_with_door("Hall_Front", 2600.0, 2700.0, -550.0, 550.0, hall_height, 220.0, 390.0)

    pillar_scale = (1.0, 1.0, hall_height / 500.0)
    for index, x in enumerate((1080.0, 1460.0, 1840.0, 2220.0)):
        place("SM_Pillar", "Pillar_L_%d" % index, (x, -330.0, 0.0), scale=pillar_scale)
        place("SM_Pillar", "Pillar_R_%d" % index, (x, 330.0, 0.0), scale=pillar_scale)
    for index, x in enumerate((1270.0, 2030.0)):
        fire("Hall_Fire_L_%d" % index, (x, -390.0, 0.0), shadows=index == 0)
        fire("Hall_Fire_R_%d" % index, (x, 390.0, 0.0))
    for index, x in enumerate((1270.0, 1650.0, 2030.0)):
        place("SM_Banner", "Hall_Banner_L_%d" % index, (x, -444.0, 560.0))
        place("SM_Banner", "Hall_Banner_R_%d" % index, (x, 444.0, 560.0))

    # The pilgrims pray towards the sealed door: candles and banners around it.
    place("SM_Banner", "Tomb_Banner_L", (856.0, -290.0, 560.0), yaw=90.0)
    place("SM_Banner", "Tomb_Banner_R", (856.0, 290.0, 560.0), yaw=90.0)
    candles("Tomb_Candles_L", (900.0, -200.0, 0.0), yaw=90.0)
    candles("Tomb_Candles_R", (900.0, 200.0, 0.0), yaw=90.0)
    candles("Hall_Candles_L", (1650.0, -410.0, 0.0))
    candles("Hall_Candles_R", (1650.0, 410.0, 0.0))

    # --- Courtyard: x 2700-5200, open to the sky, graves along the walls -------
    court_height = 520.0
    box("Court_Ground_L", (2700.0, -1400.0, -100.0), (5300.0, -220.0, 0.0), earth)
    box("Court_Ground_R", (2700.0, 220.0, -100.0), (5300.0, 1400.0, 0.0), earth)
    box("Court_Path", (2700.0, -220.0, -100.0), (5300.0, 220.0, 0.0), flagstone)
    box("Court_Back_L", (2600.0, -1400.0, 0.0), (2700.0, -550.0, court_height))
    box("Court_Back_R", (2600.0, 550.0, 0.0), (2700.0, 1400.0, court_height))
    box("Court_Left", (2700.0, -1400.0, 0.0), (5200.0, -1300.0, court_height))
    box("Court_Right", (2700.0, 1300.0, 0.0), (5200.0, 1400.0, court_height))
    wall_with_door("Court_Gate", 5200.0, 5300.0, -1400.0, 1400.0, court_height, 260.0, 400.0)
    merlons("Court_Merlon_L", 2700.0, 5200.0, -1400.0, -1300.0, court_height)
    merlons("Court_Merlon_R", 2700.0, 5200.0, 1300.0, 1400.0, court_height)

    fire("Court_Fire_L", (2820.0, -340.0, 0.0), intensity=42.0)
    fire("Court_Fire_R", (2820.0, 340.0, 0.0), intensity=42.0)
    place("SM_Banner", "Court_Banner_L", (2706.0, -400.0, 500.0), yaw=90.0)
    place("SM_Banner", "Court_Banner_R", (2706.0, 400.0, 500.0), yaw=90.0)

    grave_index = 0
    for x in (3050.0, 3350.0, 4450.0, 4750.0, 5050.0):
        for y, yaw in ((-1180.0, 90.0), (1180.0, -90.0)):
            place("SM_GraveMarker", "Grave_%02d" % grave_index, (x, y, 0.0), yaw=yaw)
            grave_index += 1
    for x in (3650.0, 4150.0):
        place("SM_GraveMarker", "Grave_%02d" % grave_index, (x, 1180.0, 0.0), yaw=-90.0)
        grave_index += 1

    # --- Gate court: x 5300-7400, where the Warden waits -----------------------
    gate_height = 520.0
    box("Gate_Floor", (5300.0, -1100.0, -100.0), (7500.0, 1100.0, 0.0), flagstone)
    box("Gate_Left", (5300.0, -1100.0, 0.0), (7400.0, -1000.0, gate_height))
    box("Gate_Right", (5300.0, 1000.0, 0.0), (7400.0, 1100.0, gate_height))
    merlons("Gate_Merlon_L", 5300.0, 7400.0, -1100.0, -1000.0, gate_height)
    merlons("Gate_Merlon_R", 5300.0, 7400.0, 1000.0, 1100.0, gate_height)
    # The outer wall with the great gate, shut.
    box("Gate_End", (7400.0, -1100.0, 0.0), (7500.0, 1100.0, 760.0))
    box("Gate_Frame_L", (7340.0, -330.0, 0.0), (7400.0, -260.0, 560.0))
    box("Gate_Frame_R", (7340.0, 260.0, 0.0), (7400.0, 330.0, 560.0))
    box("Gate_Frame_Top", (7340.0, -330.0, 560.0), (7400.0, 330.0, 640.0))
    box("Gate_Door_L", (7370.0, -260.0, 0.0), (7400.0, -2.0, 560.0), wood)
    box("Gate_Door_R", (7370.0, 2.0, 0.0), (7400.0, 260.0, 560.0), wood)
    place("SM_Banner", "Gate_Banner_L", (7394.0, -560.0, 700.0), yaw=90.0, scale=(1.4, 1.4, 1.4))
    place("SM_Banner", "Gate_Banner_R", (7394.0, 560.0, 700.0), yaw=90.0, scale=(1.4, 1.4, 1.4))

    fire("Gate_Fire_0", (5600.0, -820.0, 0.0), intensity=80.0, radius=1500.0)
    fire("Gate_Fire_1", (5600.0, 820.0, 0.0), intensity=80.0, radius=1500.0)
    fire("Gate_Fire_2", (7180.0, -700.0, 0.0), intensity=80.0, radius=1500.0, shadows=True)
    fire("Gate_Fire_3", (7180.0, 700.0, 0.0), intensity=80.0, radius=1500.0, shadows=True)

    # Saint Eskil in stone, twice as tall as a man, with his back to the gate.
    box("Statue_Plinth", (7120.0, -110.0, 0.0), (7340.0, 110.0, 150.0), stone)
    body = unreal.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple")
    pose = unreal.load_asset("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle")
    if body:
        statue = spawn(actor_subsystem, unreal.SkeletalMeshActor, (7230.0, 0.0, 150.0), yaw=90.0, label="Statue_SaintEskil")
        statue.set_actor_scale3d(unreal.Vector(2.2, 2.2, 2.2))
        component = statue.skeletal_mesh_component
        component.set_skeletal_mesh_asset(body)
        for index in range(component.get_num_materials()):
            component.set_material(index, stone)
        if pose:
            component.set_animation_mode(unreal.AnimationMode.ANIMATION_SINGLE_NODE)
            animation = component.get_editor_property("animation_data")
            animation.set_editor_property("anim_to_play", pose)
            animation.set_editor_property("saved_looping", False)
            animation.set_editor_property("saved_playing", False)
            component.set_editor_property("animation_data", animation)

    add_shrine_lighting(actor_subsystem)

    spawn(actor_subsystem, unreal.PlayerStart, (300.0, 0.0, 110.0), yaw=0.0, label="PlayerStart")

    # The scenes of the slice, in the order Eskil walks through them.
    story_trigger(actor_subsystem, "Story_Awakening", (480.0, 0.0, 150.0), (80.0, 280.0, 200.0),
                  dialogue_id="r1_awakening", start_quest_id="r1_main")
    story_trigger(actor_subsystem, "Story_LeaveTomb", (960.0, 0.0, 150.0), (60.0, 420.0, 200.0),
                  event_name="leave_tomb")
    story_trigger(actor_subsystem, "Story_Pilgrims", (1600.0, 0.0, 150.0), (80.0, 440.0, 200.0),
                  dialogue_id="r1_pilgrims")
    story_trigger(actor_subsystem, "Story_Courtyard", (2840.0, 0.0, 150.0), (80.0, 700.0, 200.0),
                  event_name="reach_courtyard", dialogue_id="r1_guards", spawn_encounter="guards")

    enemy_spawn(actor_subsystem, "Guard_Footman", unreal.MilFootman, (3900.0, 0.0, 20.0), "guards")
    enemy_spawn(actor_subsystem, "Guard_Zealot_L", unreal.MilZealot, (3700.0, -480.0, 20.0), "guards")
    enemy_spawn(actor_subsystem, "Guard_Zealot_R", unreal.MilZealot, (3700.0, 480.0, 20.0), "guards")

    story_trigger(actor_subsystem, "Story_Maren", (4450.0, 0.0, 150.0), (120.0, 1250.0, 200.0),
                  event_name="meet_maren", flag_name="met_maren", dialogue_id="r1_maren_meet", spawn_companion=True)
    story_trigger(actor_subsystem, "Story_Runa", (4950.0, 0.0, 150.0), (80.0, 1250.0, 200.0),
                  required_flag="met_maren", dialogue_id="r1_memory_runa", unlock_echo_name="Runa")

    # Side quest: Hale's grave at the edge of the courtyard, the one with offerings.
    place("SM_GraveMarker", "Grave_Hale", (3900.0, -1180.0, 0.0), yaw=90.0)
    candles("Grave_Hale_Candles", (3900.0, -1090.0, 0.0))
    place("SM_Banner", "Grave_Hale_Banner", (3900.0, -1294.0, 470.0))
    story_trigger(actor_subsystem, "Story_HaleGrave", (3900.0, -1000.0, 150.0), (220.0, 180.0, 200.0),
                  required_flag="met_maren", start_quest_id="r1_side_hale", event_name="find_hale_grave")

    # The Warden. The checkpoint sits at the door so a death leads back here.
    story_trigger(actor_subsystem, "Story_Osric", (5460.0, 0.0, 150.0), (80.0, 950.0, 200.0),
                  dialogue_id="r1_osric_intro", spawn_encounter="osric", checkpoint=True)
    enemy_spawn(actor_subsystem, "Boss_Osric", unreal.MilWardenOsric, (6700.0, 0.0, 20.0), "osric")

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

    try:
        materials.update(build_glow_materials())
    except Exception as error:
        report("FAILED glow materials: %r" % (error,))

    try:
        import_textures()
        materials.update(build_world_materials())
    except Exception as error:
        report("FAILED world materials: %r" % (error,))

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
        build_shrine_level(props, materials)
    except Exception as error:
        report("FAILED shrine level: %r" % (error,))

    report("done")


main()
