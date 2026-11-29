"""Builds the props of the shrine: pillar, brazier, sarcophagus, banner, candles.

Run from the project root:

    blender --background --python Tools/blender/make_shrine_kit.py

Writes Art/Source/ShrineKit.blend and one FBX per prop to Art/Export. The
material slots carry the names of the project's Unreal materials; the import
script assigns those by name, so the colours here only serve the preview.

Sizes are in metres, Z is up, every prop stands on the origin.
"""

import math
import os

import bmesh
import bpy
from mathutils import Matrix, Vector

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
SOURCE_PATH = os.path.join(ROOT, "Art", "Source", "ShrineKit.blend")
EXPORT_DIR = os.path.join(ROOT, "Art", "Export")

MATERIALS = {
    "M_Masonry": ((0.36, 0.34, 0.31), 0.0, 0.85),
    "M_GraveStone": ((0.30, 0.30, 0.31), 0.0, 0.8),
    "M_Iron": ((0.10, 0.10, 0.11), 1.0, 0.55),
    "M_Wood": ((0.21, 0.14, 0.08), 0.0, 0.8),
    "M_Ember": ((1.0, 0.35, 0.05), 0.0, 0.6),
    "M_BannerCloth": ((0.32, 0.04, 0.04), 0.0, 0.9),
    "M_Wax": ((0.80, 0.74, 0.60), 0.0, 0.5),
}


def material(name):
    color, metallic, roughness = MATERIALS[name]
    created = bpy.data.materials.new(name)
    created.use_nodes = True
    shader = created.node_tree.nodes["Principled BSDF"]
    shader.inputs["Base Color"].default_value = (*color, 1.0)
    shader.inputs["Metallic"].default_value = metallic
    shader.inputs["Roughness"].default_value = roughness
    return created


class Builder:
    """Collects boxes and cylinders in one mesh, each with a material slot."""

    def __init__(self, name, slots):
        self.name = name
        self.slots = list(slots)
        self.bm = bmesh.new()

    def _assign(self, verts, slot, matrix):
        bmesh.ops.transform(self.bm, matrix=matrix, verts=verts)
        index = self.slots.index(slot)
        for face in {face for vert in verts for face in vert.link_faces}:
            face.material_index = index

    def box(self, size, center, slot, rotation=None):
        verts = bmesh.ops.create_cube(self.bm, size=1.0)["verts"]
        matrix = Matrix.Translation(Vector(center)) @ (rotation or Matrix.Identity(4)) @ Matrix.Diagonal((*size, 1.0))
        self._assign(verts, slot, matrix)

    def cylinder(self, radius_bottom, radius_top, height, base, slot, segments=20, rotation=None):
        """A cylinder or cone frustum that stands on `base`."""
        verts = bmesh.ops.create_cone(
            self.bm, cap_ends=True, segments=segments, radius1=radius_bottom, radius2=radius_top, depth=height)["verts"]
        matrix = Matrix.Translation(Vector(base)) @ (rotation or Matrix.Identity(4)) @ Matrix.Translation((0.0, 0.0, height / 2.0))
        self._assign(verts, slot, matrix)

    def finish(self, sharp_angle):
        mesh = bpy.data.meshes.new(self.name)
        self.bm.to_mesh(mesh)
        self.bm.free()
        for slot in self.slots:
            mesh.materials.append(bpy.data.materials.get(slot) or material(slot))

        obj = bpy.data.objects.new(self.name, mesh)
        bpy.context.scene.collection.objects.link(obj)
        bpy.ops.object.select_all(action="DESELECT")
        bpy.context.view_layer.objects.active = obj
        obj.select_set(True)
        bpy.ops.object.shade_smooth()
        mesh.set_sharp_from_angle(angle=math.radians(sharp_angle))
        bpy.ops.object.mode_set(mode="EDIT")
        bpy.ops.mesh.select_all(action="SELECT")
        bpy.ops.mesh.normals_make_consistent(inside=False)
        bpy.ops.uv.smart_project(angle_limit=math.radians(66.0), island_margin=0.02)
        bpy.ops.object.mode_set(mode="OBJECT")
        return obj


def build_pillar():
    """Round column of five metres with a square base and a square capital."""
    b = Builder("SM_Pillar", ["M_Masonry"])
    b.box((0.95, 0.95, 0.28), (0.0, 0.0, 0.14), "M_Masonry")
    b.cylinder(0.43, 0.40, 0.14, (0.0, 0.0, 0.28), "M_Masonry", 24)
    b.cylinder(0.33, 0.29, 4.06, (0.0, 0.0, 0.42), "M_Masonry", 24)
    b.cylinder(0.33, 0.42, 0.20, (0.0, 0.0, 4.48), "M_Masonry", 24)
    b.box((0.98, 0.98, 0.32), (0.0, 0.0, 4.84), "M_Masonry")
    return b.finish(40.0)


def build_brazier():
    """Iron fire bowl on three legs, filled with glowing coals."""
    b = Builder("SM_Brazier", ["M_Iron", "M_Ember"])
    for index in range(3):
        angle = math.radians(90.0 + index * 120.0)
        direction = Vector((math.cos(angle), math.sin(angle), 0.0))
        lean = Matrix.Rotation(angle, 4, "Z") @ Matrix.Rotation(math.radians(-14.0), 4, "Y")
        b.cylinder(0.022, 0.022, 0.98, direction * 0.36, "M_Iron", 8, lean)
    b.cylinder(0.15, 0.15, 0.025, (0.0, 0.0, 0.40), "M_Iron", 16)
    b.cylinder(0.17, 0.36, 0.24, (0.0, 0.0, 0.86), "M_Iron", 20)
    b.cylinder(0.37, 0.37, 0.03, (0.0, 0.0, 1.09), "M_Iron", 20)
    b.cylinder(0.32, 0.20, 0.09, (0.0, 0.0, 1.07), "M_Ember", 12)
    return b.finish(35.0)


def build_sarcophagus():
    """Eskil's tomb: a stone chest on a step, the lid pushed aside from within."""
    b = Builder("SM_Sarcophagus", ["M_GraveStone"])
    b.box((1.60, 2.80, 0.16), (0.0, 0.0, 0.08), "M_GraveStone")
    b.box((1.20, 2.40, 0.62), (0.0, 0.0, 0.47), "M_GraveStone")
    # The lid leans against the side of the chest, one edge on the floor.
    lean = Matrix.Rotation(math.radians(4.0), 4, "Z") @ Matrix.Rotation(math.radians(62.0), 4, "Y")
    b.box((1.30, 2.50, 0.16), (-1.02, 0.06, 0.60), "M_GraveStone", lean)
    return b.finish(40.0)


def build_banner():
    """Banner of the Order on a wooden bar. The origin is where it hangs from."""
    b = Builder("SM_Banner", ["M_BannerCloth", "M_Wood"])
    b.cylinder(0.03, 0.03, 1.3, (-0.65, 0.0, 0.0), "M_Wood", 10, Matrix.Rotation(math.radians(90.0), 4, "Y"))

    width, height, columns, rows = 1.05, 3.1, 8, 20
    cloth = b.slots.index("M_BannerCloth")
    grid = []
    for row in range(rows + 1):
        line = []
        t = row / rows
        for column in range(columns + 1):
            s = column / columns - 0.5
            point = 0.42 * (1.0 - abs(s) * 2.0) * t**3
            wave = 0.035 * math.sin(s * 5.0 + t * 7.0) * t
            line.append(b.bm.verts.new((s * width, 0.02 + wave, -t * height - point)))
        grid.append(line)
    for row in range(rows):
        for column in range(columns):
            face = b.bm.faces.new((grid[row][column], grid[row + 1][column], grid[row + 1][column + 1], grid[row][column + 1]))
            face.material_index = cloth
    return b.finish(60.0)


def build_candles():
    """Offerings of the pilgrims: a handful of candles on a stone slab."""
    b = Builder("SM_Candles", ["M_GraveStone", "M_Wax", "M_Ember"])
    b.box((0.55, 0.40, 0.05), (0.0, 0.0, 0.025), "M_GraveStone")
    for x, y, height in ((-0.17, 0.05, 0.22), (-0.05, -0.08, 0.31), (0.08, 0.07, 0.16), (0.18, -0.04, 0.26), (0.0, 0.11, 0.12)):
        b.cylinder(0.022, 0.020, height, (x, y, 0.05), "M_Wax", 10)
        b.cylinder(0.011, 0.002, 0.045, (x, y, 0.05 + height + 0.008), "M_Ember", 8)
    return b.finish(40.0)


def export(obj):
    bpy.ops.object.select_all(action="DESELECT")
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)

    path = os.path.join(EXPORT_DIR, obj.name + ".fbx")
    bpy.ops.export_scene.fbx(
        filepath=path,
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

    obj.data.calc_loop_triangles()
    size = obj.dimensions
    print("RESULT asset=%s triangles=%d size_m=(%.2f, %.2f, %.2f) fbx_bytes=%d" % (
        obj.name, len(obj.data.loop_triangles), size.x, size.y, size.z, os.path.getsize(path)))


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    os.makedirs(os.path.dirname(SOURCE_PATH), exist_ok=True)
    os.makedirs(EXPORT_DIR, exist_ok=True)

    props = [build_pillar(), build_brazier(), build_sarcophagus(), build_banner(), build_candles()]
    for obj in props:
        export(obj)

    # Side by side in the source file; the banner is lifted so it hangs above the ground.
    for index, obj in enumerate(props):
        obj.location = Vector((index * 3.0, 0.0, 3.6 if obj.name == "SM_Banner" else 0.0))

    bpy.ops.wm.save_as_mainfile(filepath=SOURCE_PATH)


if __name__ == "__main__":
    main()
