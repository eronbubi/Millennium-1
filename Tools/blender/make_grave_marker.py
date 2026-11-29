"""Builds the grave marker prop and exports it for Unreal.

This is the reference asset of the Blender-to-Unreal pipeline: a weathered
standing stone on a base slab, as it stands on the graves of Eskil's comrades.

Run from the repository root:

    blender --background --factory-startup --python Tools/blender/make_grave_marker.py

Writes Art/Source/SM_GraveMarker.blend and Art/Export/SM_GraveMarker.fbx.
Dimensions are in metres; the FBX export converts them to Unreal's centimetres.
"""

import math
import os

import bmesh
import bpy
from mathutils import Matrix, noise

ASSET_NAME = "SM_GraveMarker"
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
SOURCE_PATH = os.path.join(ROOT, "Art", "Source", ASSET_NAME + ".blend")
EXPORT_PATH = os.path.join(ROOT, "Art", "Export", ASSET_NAME + ".fbx")

SLAB_WIDTH = 0.62
SLAB_DEPTH = 0.20
SLAB_HEIGHT = 1.60
BASE_WIDTH = 0.90
BASE_DEPTH = 0.50
BASE_HEIGHT = 0.14
SLAB_SINK = 0.04  # how deep the slab sits in the base


def add_box(bm, size, center_z, cuts):
    """Adds a subdivided box and returns its vertices."""
    before = set(bm.verts)
    created = bmesh.ops.create_cube(bm, size=1.0)["verts"]
    bmesh.ops.scale(bm, vec=size, verts=created)
    bmesh.ops.translate(bm, vec=(0.0, 0.0, center_z), verts=created)
    edges = list({edge for vert in created for edge in vert.link_edges})
    bmesh.ops.subdivide_edges(bm, edges=edges, cuts=cuts, use_grid_fill=True)
    return [vert for vert in bm.verts if vert not in before]


def weather(bm, verts, strength, frequency):
    """Pushes vertices along their normals with smooth noise."""
    bm.normal_update()
    for vert in verts:
        vert.co += vert.normal * noise.noise(vert.co * frequency) * strength


def build_mesh():
    bm = bmesh.new()

    slab_bottom = BASE_HEIGHT - SLAB_SINK
    slab = add_box(bm, (SLAB_DEPTH, SLAB_WIDTH, SLAB_HEIGHT), slab_bottom + SLAB_HEIGHT / 2.0, cuts=7)

    arch_start = slab_bottom + SLAB_HEIGHT * 0.72
    arch_height = slab_bottom + SLAB_HEIGHT - arch_start
    for vert in slab:
        height_fraction = (vert.co.z - slab_bottom) / SLAB_HEIGHT
        vert.co.y *= 1.0 - 0.10 * height_fraction
        vert.co.x *= 1.0 - 0.15 * height_fraction
        if vert.co.z > arch_start:
            arch_fraction = (vert.co.z - arch_start) / arch_height
            vert.co.y *= math.sqrt(max(0.0, 1.0 - 0.80 * arch_fraction * arch_fraction))

    weather(bm, slab, strength=0.012, frequency=4.0)
    bmesh.ops.rotate(bm, cent=(0.0, 0.0, 0.0), matrix=Matrix.Rotation(math.radians(3.0), 3, "Y"), verts=slab)

    base = add_box(bm, (BASE_DEPTH, BASE_WIDTH, BASE_HEIGHT), BASE_HEIGHT / 2.0, cuts=3)
    weather(bm, base, strength=0.010, frequency=6.0)

    # Keep the underside flat on the ground.
    for vert in base:
        if vert.co.z < 0.02:
            vert.co.z = 0.0

    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)

    mesh = bpy.data.meshes.new(ASSET_NAME)
    bm.to_mesh(mesh)
    bm.free()
    return mesh


def make_material():
    material = bpy.data.materials.new("M_GraveStone")
    shader = material.node_tree.nodes.get("Principled BSDF") if material.node_tree else None
    if shader:
        shader.inputs["Base Color"].default_value = (0.32, 0.31, 0.29, 1.0)
        shader.inputs["Roughness"].default_value = 0.9
    return material


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)

    mesh = build_mesh()
    obj = bpy.data.objects.new(ASSET_NAME, mesh)
    bpy.context.scene.collection.objects.link(obj)
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)

    mesh.materials.append(make_material())

    bpy.ops.object.shade_smooth()
    mesh.set_sharp_from_angle(angle=math.radians(40.0))

    bevel = obj.modifiers.new("Bevel", "BEVEL")
    bevel.width = 0.012
    bevel.segments = 2
    bevel.limit_method = "ANGLE"
    bevel.angle_limit = math.radians(40.0)

    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.smart_project(angle_limit=math.radians(66.0), island_margin=0.02)
    bpy.ops.object.mode_set(mode="OBJECT")

    os.makedirs(os.path.dirname(SOURCE_PATH), exist_ok=True)
    os.makedirs(os.path.dirname(EXPORT_PATH), exist_ok=True)

    bpy.ops.wm.save_as_mainfile(filepath=SOURCE_PATH)

    bpy.ops.export_scene.fbx(
        filepath=EXPORT_PATH,
        use_selection=True,
        object_types={"MESH"},
        use_mesh_modifiers=True,
        mesh_smooth_type="FACE",
        use_tspace=True,
        add_leaf_bones=False,
        bake_anim=False,
        axis_forward="-Y",
        axis_up="Z",
        apply_unit_scale=True,
        apply_scale_options="FBX_SCALE_UNITS",
    )

    evaluated = obj.evaluated_get(bpy.context.evaluated_depsgraph_get())
    evaluated_mesh = evaluated.to_mesh()
    evaluated_mesh.calc_loop_triangles()
    triangle_count = len(evaluated_mesh.loop_triangles)
    evaluated.to_mesh_clear()

    size = obj.dimensions
    print(
        "RESULT asset=%s triangles=%d size_m=(%.2f, %.2f, %.2f) fbx_bytes=%d"
        % (ASSET_NAME, triangle_count, size.x, size.y, size.z, os.path.getsize(EXPORT_PATH))
    )


if __name__ == "__main__":
    main()
