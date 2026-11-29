"""Measures the bones of the placeholder bodies that armour pieces hang on.

Writes Tools/_out/body_bones.json: for SKM_Manny_Simple and SKM_Quinn_Simple,
the reference-pose position (cm) and the bone axes in mesh space. The armour
in Tools/blender/make_gear.py is modelled around these positions.

    .\\Tools\\RunUnrealPython.ps1 Tools\\unreal\\measure_body.py
"""

import json
import os

import unreal

MESHES = {
    "Manny": "/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple",
    "Quinn": "/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple",
}
BONES = ("pelvis", "spine_03", "spine_05", "neck_01", "head", "clavicle_l", "clavicle_r",
         "upperarm_l", "upperarm_r", "lowerarm_l", "lowerarm_r", "thigh_l", "thigh_r", "calf_l", "calf_r")
OUT = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "Tools", "_out", "body_bones.json")


def main():
    result = {}
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    for name, path in MESHES.items():
        mesh = unreal.load_asset(path)
        actor = actors.spawn_actor_from_class(unreal.SkeletalMeshActor, unreal.Vector(0, 0, 0))
        component = actor.skeletal_mesh_component
        component.set_skeletal_mesh_asset(mesh)
        bones = {}
        for bone in BONES:
            transform = component.get_socket_transform(bone, unreal.RelativeTransformSpace.RTS_COMPONENT)
            rotation = transform.rotation
            bones[bone] = {
                "location": [transform.translation.x, transform.translation.y, transform.translation.z],
                "x_axis": list(rotation.get_axis_x().to_tuple()),
                "y_axis": list(rotation.get_axis_y().to_tuple()),
                "z_axis": list(rotation.get_axis_z().to_tuple()),
            }
        bounds = mesh.get_bounds()
        result[name] = {"bones": bones, "box_extent": list(bounds.box_extent.to_tuple()), "origin": list(bounds.origin.to_tuple())}
        actors.destroy_actor(actor)
        unreal.log("MIL_BODY %s head=%s spine_05=%s" % (name, bones["head"]["location"], bones["spine_05"]["location"]))
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with open(OUT, "w", encoding="utf-8") as handle:
        json.dump(result, handle, indent=1)


main()
