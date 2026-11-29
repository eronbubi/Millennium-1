"""Measures how a sword and a shield have to be placed in the character's hands.

The weapons are modelled with the grip at the origin (see
Tools/blender/make_weapons.py). This script reads the hand and finger bones of
the placeholder character and prints the offset that puts

  - the sword into the right fist: blade out of the thumb side, edge towards
    the knuckles;
  - the shield into the left fist: grip bar through the fist, board in front
    of the back of the hand, parallel to the forearm.

The printed values go into the character classes as hand item offsets.

    .\\Tools\\RunUnrealPython.ps1 Tools\\unreal\\measure_hand_grip.py
"""

import unreal

IDLE = "/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle"


def report(message):
    unreal.log("MIL_GRIP " + message)


def bone(pose, name):
    return unreal.AnimPoseExtensions.get_bone_pose(pose, name, unreal.AnimPoseSpaces.WORLD)


def measure(pose, side):
    hand = bone(pose, "hand_" + side)
    hand_location = hand.translation
    index = bone(pose, "index_01_" + side).translation
    middle = bone(pose, "middle_01_" + side).translation
    pinky = bone(pose, "pinky_01_" + side).translation

    # Directions in the space of the character, then in the space of the hand bone.
    along_fist = (index - pinky).normal()      # from the little finger to the index finger
    to_knuckles = (middle - hand_location).normal()  # from the wrist to the knuckles

    local_fist = hand.inverse_transform_direction(along_fist).normal()
    local_knuckles = hand.inverse_transform_direction(to_knuckles).normal()

    # The back of the hand faces away from the body while the arm hangs down.
    outward = hand_location - bone(pose, "pelvis").translation
    outward.z = 0.0
    back_of_hand = along_fist.cross(to_knuckles).normal()
    if back_of_hand.dot(outward) < 0.0:
        back_of_hand = back_of_hand * -1.0
    local_back = hand.inverse_transform_direction(back_of_hand).normal()

    # The grip sits in the palm, a little behind the knuckles.
    grip_world = hand_location + (middle - hand_location) * 0.72
    local_grip = hand.inverse_transform_location(grip_world)
    return local_fist, local_knuckles, local_back, local_grip


def main():
    animation = unreal.load_asset(IDLE)
    if not animation:
        report("FAILED idle animation not found")
        return

    pose = unreal.AnimPoseExtensions.get_anim_pose_at_time(animation, 0.0, unreal.AnimPoseEvaluationOptions())

    fist, knuckles, back, grip = measure(pose, "r")
    sword = unreal.MathLibrary.make_rot_from_xy(fist, knuckles)
    report("sword hand_r location=(%.2f, %.2f, %.2f) rotation=(pitch=%.2f, yaw=%.2f, roll=%.2f)" % (
        grip.x, grip.y, grip.z, sword.pitch, sword.yaw, sword.roll))

    # A centre-gripped shield lies along the forearm: the board is in front of
    # the back of the hand, the grip bar runs through the fist.
    fist, knuckles, back, grip = measure(pose, "l")
    shield = unreal.MathLibrary.make_rot_from_xz(back, fist)
    report("shield hand_l location=(%.2f, %.2f, %.2f) rotation=(pitch=%.2f, yaw=%.2f, roll=%.2f)" % (
        grip.x, grip.y, grip.z, shield.pitch, shield.yaw, shield.roll))


main()
