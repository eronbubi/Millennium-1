"""Builds the terrain of region 1 and its ground mask from Tools/world/region1.py.

Run from the project root:

    blender --background --python Tools/blender/make_terrain.py

Writes:
    Art/Export/SM_Terrain_Region1.fbx   one mesh: a fine grid over the playable
                                        valley and coarser rings out to the far
                                        mountains, without seams between them
    Art/Textures/T_Region1_Mask.png     ground mask over region1.CORE:
                                        R = trodden road, G = forest floor

Unreal mirrors the Y axis on import, so a point (x, y) in Unreal is built at
(x, -y) in Blender. Tools/unreal/build_content.py checks this by tracing.
"""

import math
import os
import sys

import bpy
import numpy as np

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
sys.path.insert(0, os.path.join(ROOT, "Tools", "world"))
import region1  # noqa: E402

EXPORT_DIR = os.path.join(ROOT, "Art", "Export")
TEXTURE_DIR = os.path.join(ROOT, "Art", "Textures")
NAME = "SM_Terrain_Region1"
CORE_STEP = 250.0
GROWTH = 1.3
BLENDER_Y_SIGN = -1.0
MASK_SIZE = (768, 512)


def axis_lines(low, high, step, far):
    """Grid lines: every `step` between low and high, then wider and wider out to +-far."""
    lines = []
    value = low
    while value < high:
        lines.append(value)
        value += step
    lines.append(high)
    for direction, start in ((-1.0, low), (1.0, high)):
        spacing = step
        value = start
        while abs(value) < far:
            spacing *= GROWTH
            value += direction * spacing
            lines.append(max(-far, min(far, value)))
    return sorted(set(round(line, 1) for line in lines))


def build_mesh():
    xs = axis_lines(region1.CORE[0], region1.CORE[2], CORE_STEP, region1.FAR)
    ys = axis_lines(region1.CORE[1], region1.CORE[3], CORE_STEP, region1.FAR)

    verts = []
    for y in ys:
        for x in xs:
            verts.append((x / 100.0, BLENDER_Y_SIGN * y / 100.0, region1.height(x, y) / 100.0))

    columns = len(xs)
    faces = []
    for row in range(len(ys) - 1):
        for column in range(columns - 1):
            a = row * columns + column
            b = a + 1
            c = a + columns
            d = c + 1
            # Mirroring Y flips the winding; keep the faces pointing up after the flip.
            if BLENDER_Y_SIGN < 0.0:
                faces.append((a, c, b))
                faces.append((b, c, d))
            else:
                faces.append((a, b, c))
                faces.append((b, d, c))

    mesh = bpy.data.meshes.new(NAME)
    mesh.from_pydata(verts, [], faces)
    mesh.validate()
    mesh.materials.append(bpy.data.materials.new("M_Terrain"))
    uv = mesh.uv_layers.new(name="UVMap")
    for loop in mesh.loops:
        x, y, _ = verts[loop.vertex_index]
        uv.data[loop.index].uv = (x / 10.0, y / 10.0)
    for polygon in mesh.polygons:
        polygon.use_smooth = True

    obj = bpy.data.objects.new(NAME, mesh)
    bpy.context.scene.collection.objects.link(obj)
    print("RESULT terrain grid=%dx%d verts=%d triangles=%d" % (len(xs), len(ys), len(verts), len(faces)))
    return obj


def export(obj):
    bpy.ops.object.select_all(action="DESELECT")
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    path = os.path.join(EXPORT_DIR, NAME + ".fbx")
    bpy.ops.export_scene.fbx(
        filepath=path, use_selection=True, object_types={"MESH"}, use_mesh_modifiers=True,
        mesh_smooth_type="FACE", use_tspace=False, add_leaf_bones=False, bake_anim=False,
        axis_forward="-Y", axis_up="Z", apply_unit_scale=True, apply_scale_options="FBX_SCALE_UNITS")
    print("RESULT fbx=%s bytes=%d" % (path, os.path.getsize(path)))


def build_mask():
    """Ground mask over region1.CORE. Row 0 is y = CORE min, column 0 is x = CORE min."""
    width, height = MASK_SIZE
    x0, y0, x1, y1 = region1.CORE
    pixels = np.zeros((height, width, 4), dtype=np.float32)
    pixels[..., 3] = 1.0
    for row in range(height):
        y = y0 + (row + 0.5) / height * (y1 - y0)
        for column in range(width):
            x = x0 + (column + 0.5) / width * (x1 - x0)
            pixels[row, column, 0] = region1.road_mask(x, y)
            pixels[row, column, 1] = region1.forest_density(x, y)

    image = bpy.data.images.new("T_Region1_Mask", width, height, alpha=False)
    image.colorspace_settings.name = "Non-Color"
    # Blender stores the bottom row first; the PNG must start with row 0.
    image.pixels.foreach_set(pixels[::-1].ravel())
    path = os.path.join(TEXTURE_DIR, "T_Region1_Mask.png")
    image.filepath_raw = path
    image.file_format = "PNG"
    image.save()
    print("RESULT mask=%s road_pixels=%d" % (path, int((pixels[..., 0] > 0.5).sum())))


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    os.makedirs(EXPORT_DIR, exist_ok=True)
    os.makedirs(TEXTURE_DIR, exist_ok=True)
    export(build_mesh())
    build_mask()


if __name__ == "__main__":
    main()
