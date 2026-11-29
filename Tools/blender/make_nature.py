"""Builds the nature of region 1: spruces, a dead tree, rocks, grass and a tent.

Run from the project root:

    blender --background --python Tools/blender/make_nature.py

Writes Art/Source/Nature.blend and one FBX per mesh to Art/Export. Material
slots carry the names of the project's Unreal materials, which the import
assigns by name. Trees have no collision of their own: the level places an
invisible SM_TrunkCollider at every trunk, so characters walk under the
branches but not through the trunk.

Sizes in metres, Z up, every mesh stands on its origin.
"""

import math
import os
import random

import bmesh
import bpy
from mathutils import Matrix, Vector, noise

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
SOURCE_PATH = os.path.join(ROOT, "Art", "Source", "Nature.blend")
EXPORT_DIR = os.path.join(ROOT, "Art", "Export")


def material(name):
    return bpy.data.materials.get(name) or bpy.data.materials.new(name)


def finish(name, bm, slots, sharp_angle=None):
    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh)
    bm.free()
    for slot in slots:
        mesh.materials.append(material(slot))
    mesh.uv_layers.new(name="UVMap")
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.scene.collection.objects.link(obj)
    for polygon in mesh.polygons:
        polygon.use_smooth = True
    if sharp_angle is not None:
        mesh.set_sharp_from_angle(angle=math.radians(sharp_angle))
    return obj


def cone(bm, base, radius_bottom, radius_top, depth, segments, slot_index, rotation=None):
    verts = bmesh.ops.create_cone(bm, cap_ends=True, segments=segments, radius1=radius_bottom,
                                  radius2=radius_top, depth=depth)["verts"]
    matrix = Matrix.Translation(Vector(base)) @ (rotation or Matrix.Identity(4)) @ Matrix.Translation((0.0, 0.0, depth / 2.0))
    bmesh.ops.transform(bm, matrix=matrix, verts=verts)
    for face in {face for vert in verts for face in vert.link_faces}:
        face.material_index = slot_index



# --- Trees ---------------------------------------------------------------------

def spruce(name, height, radius, seed):
    """A spruce: a trunk and stacked, drooping whorls of needled branches."""
    rng = random.Random(seed)
    bm = bmesh.new()
    cone(bm, (0.0, 0.0, 0.0), 0.022 * height + 0.08, 0.03, height * 0.97, 9, 0)

    first = height * rng.uniform(0.10, 0.16)
    count = max(8, int((height - first) / 0.55))
    for layer in range(count):
        t = layer / float(count - 1)
        level = first + t * (height - first) * 0.96
        reach = radius * (1.0 - t) ** 0.9 + 0.22
        droop = 0.32 * reach + 0.1
        spikes = 8 + int(5 * (1.0 - t))
        turn = rng.uniform(0.0, math.tau)

        top = bm.verts.new((0.0, 0.0, level + 0.10 + 0.05 * reach))
        bottom = bm.verts.new((0.0, 0.0, level - droop * 0.7))
        ring = []
        for index in range(spikes * 2):
            angle = turn + math.tau * index / (spikes * 2)
            if index % 2 == 0:
                distance = reach * rng.uniform(0.8, 1.15)
                z = level - droop * rng.uniform(0.85, 1.2)
            else:
                distance = reach * rng.uniform(0.4, 0.55)
                z = level - droop * 0.4
            ring.append(bm.verts.new((math.cos(angle) * distance, math.sin(angle) * distance, z)))
        for index in range(len(ring)):
            following = ring[(index + 1) % len(ring)]
            bm.faces.new((top, ring[index], following)).material_index = 1
            bm.faces.new((bottom, following, ring[index])).material_index = 1

    cone(bm, (0.0, 0.0, height * 0.93), 0.18, 0.0, height * 0.1, 7, 1)
    return [finish(name, bm, ["M_Bark", "M_Needles"], sharp_angle=50.0)]


def dead_tree(name, seed):
    rng = random.Random(seed)
    bm = bmesh.new()
    height = 7.5
    cone(bm, (0.0, 0.0, 0.0), 0.32, 0.05, height, 10, 0)
    for _ in range(9):
        z = rng.uniform(2.0, height * 0.85)
        length = rng.uniform(1.0, 2.6) * (1.0 - z / height * 0.5)
        rotation = Matrix.Rotation(rng.uniform(0.0, math.tau), 4, "Z") @ Matrix.Rotation(math.radians(rng.uniform(45.0, 75.0)), 4, "Y")
        thickness = 0.07 * (1.0 - z / height) + 0.03
        cone(bm, (0.0, 0.0, z), thickness, 0.01, length, 6, 0, rotation)
    return [finish(name, bm, ["M_Bark"], sharp_angle=50.0)]


def trunk_collider(name):
    """Stands in for every trunk as collision; drawn nowhere in the game."""
    bm = bmesh.new()
    cone(bm, (0.0, 0.0, -0.5), 0.32, 0.32, 3.5, 8, 0)
    return [finish(name, bm, ["M_Bark"])]


# --- Rocks ---------------------------------------------------------------------

def rock(name, size, seed, roughness=0.28, flatten=0.35):
    """A boulder: a sphere pushed in and out by noise, flattened where it meets the ground."""
    bm = bmesh.new()
    bmesh.ops.create_icosphere(bm, subdivisions=4, radius=1.0)
    offset = Vector((seed * 7.31, seed * 3.17, seed * 5.53))
    for vert in bm.verts:
        direction = vert.co.normalized()
        bulk = noise.fractal(direction * 1.1 + offset, 1.0, 2.0, 4)
        detail = noise.noise(direction * 4.5 + offset)
        facet = noise.voronoi(direction * 2.2 + offset)[0][0]
        scale = 1.0 + roughness * bulk + 0.06 * detail - 0.12 * facet
        vert.co = Vector((direction.x * size[0], direction.y * size[1], direction.z * size[2])) * scale
    bottom = -flatten * size[2]
    for vert in bm.verts:
        if vert.co.z < bottom:
            vert.co.z = bottom + (vert.co.z - bottom) * 0.12
    lowest = min(vert.co.z for vert in bm.verts)
    for vert in bm.verts:
        vert.co.z -= lowest
        vert.co.z -= 0.08 * size[2]
    for face in bm.faces:
        face.material_index = 0
    return [finish(name, bm, ["M_Rock"], sharp_angle=35.0)]


# --- Grass and camp ------------------------------------------------------------

def grass_tuft(name, seed):
    rng = random.Random(seed)
    bm = bmesh.new()
    for _ in range(14):
        angle = rng.uniform(0.0, math.tau)
        base = Vector((math.cos(angle), math.sin(angle), 0.0)) * rng.uniform(0.0, 0.14)
        height = rng.uniform(0.28, 0.6)
        lean = Vector((math.cos(angle), math.sin(angle), 0.0)) * rng.uniform(0.08, 0.25) * height
        side = Vector((-math.sin(angle + 1.2), math.cos(angle + 1.2), 0.0)) * rng.uniform(0.012, 0.02)
        middle = base + lean * 0.35 + Vector((0.0, 0.0, height * 0.55))
        tip = base + lean + Vector((0.0, 0.0, height))
        a = bm.verts.new(base - side)
        b = bm.verts.new(base + side)
        c = bm.verts.new(middle + side * 0.7)
        d = bm.verts.new(middle - side * 0.7)
        e = bm.verts.new(tip)
        bm.faces.new((a, b, c, d))
        bm.faces.new((d, c, e))
    return [finish(name, bm, ["M_GrassBlade"])]


def tent(name):
    """A pilgrim's tent: canvas over a ridge pole, open at the front."""
    bm = bmesh.new()
    length, half_width, ridge = 2.6, 1.05, 1.55
    columns, rows = 8, 5
    for side in (-1.0, 1.0):
        grid = []
        for row in range(rows + 1):
            v = row / rows
            line = []
            for column in range(columns + 1):
                u = column / columns
                sag = 0.07 * math.sin(math.pi * v) * math.sin(math.pi * u)
                line.append(bm.verts.new((u * length - length / 2.0, side * (half_width * v - sag), ridge * (1.0 - v) - sag * 0.5)))
            grid.append(line)
        for row in range(rows):
            for column in range(columns):
                quad = (grid[row][column], grid[row][column + 1], grid[row + 1][column + 1], grid[row + 1][column])
                bm.faces.new(quad if side > 0 else tuple(reversed(quad))).material_index = 0
    back = [bm.verts.new((-length / 2.0, -half_width, 0.0)), bm.verts.new((-length / 2.0, half_width, 0.0)),
            bm.verts.new((-length / 2.0, 0.0, ridge))]
    bm.faces.new(back).material_index = 0
    cone(bm, (length / 2.0, 0.0, 0.0), 0.035, 0.03, ridge + 0.1, 6, 1)
    cone(bm, (-length / 2.0, 0.0, 0.0), 0.035, 0.03, ridge + 0.1, 6, 1)
    cone(bm, (-length / 2.0 - 0.1, 0.0, ridge + 0.02), 0.03, 0.03, length + 0.2, 6, 1,
         Matrix.Rotation(math.radians(90.0), 4, "Y"))
    return [finish(name, bm, ["M_Canvas", "M_Wood"], sharp_angle=60.0)]


def export(objects):
    bpy.ops.object.select_all(action="DESELECT")
    for obj in objects:
        obj.select_set(True)
    bpy.context.view_layer.objects.active = objects[0]
    path = os.path.join(EXPORT_DIR, objects[0].name + ".fbx")
    bpy.ops.export_scene.fbx(
        filepath=path, use_selection=True, object_types={"MESH"}, use_mesh_modifiers=True,
        mesh_smooth_type="FACE", use_tspace=False, add_leaf_bones=False, bake_anim=False,
        axis_forward="-Y", axis_up="Z", apply_unit_scale=True, apply_scale_options="FBX_SCALE_UNITS")
    obj = objects[0]
    obj.data.calc_loop_triangles()
    size = obj.dimensions
    print("RESULT asset=%s triangles=%d size_m=(%.2f, %.2f, %.2f) collision_meshes=%d" % (
        obj.name, len(obj.data.loop_triangles), size.x, size.y, size.z, len(objects) - 1))


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    os.makedirs(os.path.dirname(SOURCE_PATH), exist_ok=True)
    os.makedirs(EXPORT_DIR, exist_ok=True)

    sets = [
        spruce("SM_Spruce_A", 14.0, 3.0, 1),
        spruce("SM_Spruce_B", 10.5, 2.4, 2),
        spruce("SM_Spruce_C", 17.0, 3.4, 3),
        dead_tree("SM_DeadTree", 4),
        rock("SM_Rock_A", (1.2, 1.0, 0.8), 1),
        rock("SM_Rock_B", (1.6, 0.9, 0.55), 2, flatten=0.2),
        rock("SM_Rock_C", (0.7, 0.6, 1.3), 3, roughness=0.35),
        rock("SM_Rock_D", (3.0, 2.2, 2.4), 4, roughness=0.4, flatten=0.1),
        grass_tuft("SM_GrassTuft", 5),
        tent("SM_Tent"),
        trunk_collider("SM_TrunkCollider"),
    ]
    for objects in sets:
        export(objects)

    for index, objects in enumerate(sets):
        for obj in objects:
            obj.location = Vector((index * 8.0, 0.0, 0.0))
    bpy.ops.wm.save_as_mainfile(filepath=SOURCE_PATH)


if __name__ == "__main__":
    main()
