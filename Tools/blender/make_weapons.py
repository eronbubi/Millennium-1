"""Builds the first weapons and exports them for Unreal.

  SM_ArmingSword  One-handed sword of the Order's footmen and of Eskil.
  SM_RoundShield  Centre-gripped round shield with an iron boss.

Both are modelled so that they can be attached to the hand bones of the
character without any offset: the grip sits at the origin, the sword blade
points along +X, and the shield faces +X.

Run from the repository root:

    blender --background --factory-startup --python Tools/blender/make_weapons.py

Writes Art/Source/Weapons.blend and one FBX per weapon to Art/Export.
Dimensions are in metres.
"""

import math
import os

import bmesh
import bpy
from mathutils import Matrix, Vector

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
SOURCE_PATH = os.path.join(ROOT, "Art", "Source", "Weapons.blend")
EXPORT_DIR = os.path.join(ROOT, "Art", "Export")

ALONG_X = Matrix.Rotation(math.radians(90.0), 4, "Y")


def material(name, color, metallic, roughness):
    existing = bpy.data.materials.get(name)
    if existing:
        return existing
    created = bpy.data.materials.new(name)
    shader = created.node_tree.nodes.get("Principled BSDF") if created.node_tree else None
    if shader:
        shader.inputs["Base Color"].default_value = (color[0], color[1], color[2], 1.0)
        shader.inputs["Metallic"].default_value = metallic
        shader.inputs["Roughness"].default_value = roughness
    return created


def new_geometry(bm, operator, **arguments):
    """Runs a bmesh primitive operator and returns the faces it created."""
    before = set(bm.faces)
    operator(bm, **arguments)
    return [face for face in bm.faces if face not in before]


def set_material(faces, index):
    for face in faces:
        face.material_index = index


def face_verts(faces):
    return list({vert for face in faces for vert in face.verts})


# --- Sword -------------------------------------------------------------------

def build_sword():
    bm = bmesh.new()

    # Blade: diamond cross-sections from the guard to the tip.
    stations = (
        (0.075, 0.026, 0.0038),
        (0.300, 0.024, 0.0034),
        (0.600, 0.020, 0.0028),
        (0.800, 0.013, 0.0020),
    )
    tip_x = 0.875

    rings = []
    for x, half_width, half_thickness in stations:
        rings.append([
            bm.verts.new((x, half_width, 0.0)),
            bm.verts.new((x, 0.0, half_thickness)),
            bm.verts.new((x, -half_width, 0.0)),
            bm.verts.new((x, 0.0, -half_thickness)),
        ])
    tip = bm.verts.new((tip_x, 0.0, 0.0))

    blade = []
    for lower, upper in zip(rings, rings[1:]):
        for index in range(4):
            following = (index + 1) % 4
            blade.append(bm.faces.new((lower[index], lower[following], upper[following], upper[index])))
    last = rings[-1]
    for index in range(4):
        blade.append(bm.faces.new((last[index], last[(index + 1) % 4], tip)))
    blade.append(bm.faces.new(tuple(reversed(rings[0]))))
    set_material(blade, 0)

    # Guard: a bar across the blade.
    guard = new_geometry(bm, bmesh.ops.create_cube, size=1.0)
    guard_verts = face_verts(guard)
    bmesh.ops.scale(bm, vec=(0.020, 0.190, 0.022), verts=guard_verts)
    bmesh.ops.translate(bm, vec=(0.065, 0.0, 0.0), verts=guard_verts)
    set_material(guard, 0)

    # Grip: leather-wrapped, slightly oval.
    grip = new_geometry(bm, bmesh.ops.create_cone, cap_ends=True, segments=10, radius1=0.0145, radius2=0.0125, depth=0.110, matrix=ALONG_X)
    bmesh.ops.scale(bm, vec=(1.0, 1.15, 0.9), verts=face_verts(grip))
    set_material(grip, 1)

    # Pommel: flattened ball that balances the blade.
    pommel = new_geometry(bm, bmesh.ops.create_uvsphere, u_segments=10, v_segments=6, radius=0.024)
    pommel_verts = face_verts(pommel)
    bmesh.ops.scale(bm, vec=(0.8, 1.0, 0.8), verts=pommel_verts)
    bmesh.ops.translate(bm, vec=(-0.072, 0.0, 0.0), verts=pommel_verts)
    set_material(pommel, 0)

    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    mesh = bpy.data.meshes.new("SM_ArmingSword")
    bm.to_mesh(mesh)
    bm.free()

    mesh.materials.append(material("M_Steel", (0.56, 0.57, 0.58), 1.0, 0.32))
    mesh.materials.append(material("M_Leather", (0.11, 0.07, 0.045), 0.0, 0.8))
    return mesh


# --- Shield ------------------------------------------------------------------

def build_shield():
    bm = bmesh.new()

    radius = 0.42
    thickness = 0.018
    dome = 0.035  # how far the centre bulges forward
    segments = 28
    ring_count = 5

    # Front and back surfaces as concentric rings around the centre.
    def surface(offset):
        center = bm.verts.new((dome + offset, 0.0, 0.0))
        ring_list = []
        for ring in range(1, ring_count + 1):
            fraction = ring / ring_count
            x = dome * (1.0 - fraction * fraction) + offset
            ring_list.append([
                bm.verts.new((x, math.cos(2.0 * math.pi * step / segments) * radius * fraction,
                              math.sin(2.0 * math.pi * step / segments) * radius * fraction))
                for step in range(segments)
            ])
        return center, ring_list

    front_center, front_rings = surface(0.0)
    back_center, back_rings = surface(-thickness)

    board = []
    for center, ring_list, flip in ((front_center, front_rings, False), (back_center, back_rings, True)):
        for step in range(segments):
            following = (step + 1) % segments
            corners = (center, ring_list[0][step], ring_list[0][following])
            board.append(bm.faces.new(tuple(reversed(corners)) if flip else corners))
        for inner, outer in zip(ring_list, ring_list[1:]):
            for step in range(segments):
                following = (step + 1) % segments
                corners = (inner[step], outer[step], outer[following], inner[following])
                board.append(bm.faces.new(tuple(reversed(corners)) if flip else corners))
    set_material(board, 0)

    # Iron rim that joins front and back.
    rim = []
    for step in range(segments):
        following = (step + 1) % segments
        rim.append(bm.faces.new((front_rings[-1][step], back_rings[-1][step], back_rings[-1][following], front_rings[-1][following])))
    set_material(rim, 1)

    # Boss: iron dome over the hand.
    boss = new_geometry(bm, bmesh.ops.create_uvsphere, u_segments=14, v_segments=8, radius=0.085)
    boss_verts = face_verts(boss)
    bmesh.ops.scale(bm, vec=(0.65, 1.0, 1.0), verts=boss_verts)
    bmesh.ops.translate(bm, vec=(dome - 0.005, 0.0, 0.0), verts=boss_verts)
    set_material(boss, 1)

    # Grip bar across the back, where the fist closes.
    grip = new_geometry(bm, bmesh.ops.create_cone, cap_ends=True, segments=8, radius1=0.013, radius2=0.013, depth=0.26)
    bmesh.ops.translate(bm, vec=(-thickness - 0.03, 0.0, 0.0), verts=face_verts(grip))
    set_material(grip, 1)

    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)

    # The fist holds the grip bar, so the bar becomes the origin.
    bmesh.ops.translate(bm, vec=(thickness + 0.03, 0.0, 0.0), verts=bm.verts)

    mesh = bpy.data.meshes.new("SM_RoundShield")
    bm.to_mesh(mesh)
    bm.free()

    mesh.materials.append(material("M_ShieldWood", (0.20, 0.13, 0.08), 0.0, 0.75))
    mesh.materials.append(material("M_Iron", (0.30, 0.30, 0.31), 1.0, 0.5))
    return mesh


# --- Finish and export -------------------------------------------------------

def finish(mesh, sharp_angle):
    obj = bpy.data.objects.new(mesh.name, mesh)
    bpy.context.scene.collection.objects.link(obj)

    bpy.ops.object.select_all(action="DESELECT")
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)

    bpy.ops.object.shade_smooth()
    mesh.set_sharp_from_angle(angle=math.radians(sharp_angle))

    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.smart_project(angle_limit=math.radians(66.0), island_margin=0.02)
    bpy.ops.object.mode_set(mode="OBJECT")
    return obj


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

    sword = finish(build_sword(), sharp_angle=35.0)
    shield = finish(build_shield(), sharp_angle=50.0)

    # Side by side in the source file, exported from the origin.
    for obj in (sword, shield):
        export(obj)
    shield.location = Vector((0.0, 1.0, 0.0))

    bpy.ops.wm.save_as_mainfile(filepath=SOURCE_PATH)


if __name__ == "__main__":
    main()
