"""Renders a preview image of a .blend asset for a quick visual check.

Run from the repository root:

    blender --background --factory-startup Art/Source/SM_GraveMarker.blend --python Tools/blender/render_preview.py -- Tools/_out/SM_GraveMarker.png

The camera is placed automatically so that all mesh objects are in view.
"""

import math
import os
import sys

import bpy
from mathutils import Vector


def scene_bounds():
    low = Vector((math.inf, math.inf, math.inf))
    high = Vector((-math.inf, -math.inf, -math.inf))
    for obj in bpy.context.scene.objects:
        if obj.type != "MESH":
            continue
        for corner in obj.bound_box:
            world = obj.matrix_world @ Vector(corner)
            low = Vector((min(low.x, world.x), min(low.y, world.y), min(low.z, world.z)))
            high = Vector((max(high.x, world.x), max(high.y, world.y), max(high.z, world.z)))
    return low, high


def main():
    arguments = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    output = os.path.abspath(arguments[0] if arguments else "preview.png")

    scene = bpy.context.scene
    low, high = scene_bounds()
    center = (low + high) / 2.0
    radius = max((high - low).length / 2.0, 0.1)

    camera_data = bpy.data.cameras.new("PreviewCamera")
    camera = bpy.data.objects.new("PreviewCamera", camera_data)
    scene.collection.objects.link(camera)
    direction = Vector((1.0, -0.75, 0.35)).normalized()
    camera.location = center + direction * radius * 3.2
    camera.rotation_euler = (center - camera.location).to_track_quat("-Z", "Y").to_euler()
    scene.camera = camera

    sun_data = bpy.data.lights.new("PreviewSun", "SUN")
    sun_data.energy = 3.5
    sun = bpy.data.objects.new("PreviewSun", sun_data)
    scene.collection.objects.link(sun)
    sun.rotation_euler = (math.radians(50.0), 0.0, math.radians(60.0))

    world = scene.world or bpy.data.worlds.new("PreviewWorld")
    scene.world = world
    background = world.node_tree.nodes.get("Background") if world.node_tree else None
    if background:
        background.inputs["Color"].default_value = (0.35, 0.38, 0.42, 1.0)
        background.inputs["Strength"].default_value = 0.8

    for engine in ("BLENDER_EEVEE", "BLENDER_EEVEE_NEXT", "BLENDER_WORKBENCH"):
        try:
            scene.render.engine = engine
            break
        except TypeError:
            continue

    scene.render.resolution_x = 900
    scene.render.resolution_y = 900
    scene.render.image_settings.file_format = "PNG"
    scene.render.filepath = output
    os.makedirs(os.path.dirname(output), exist_ok=True)
    bpy.ops.render.render(write_still=True)
    print("RESULT preview=%s engine=%s" % (output, scene.render.engine))


if __name__ == "__main__":
    main()
