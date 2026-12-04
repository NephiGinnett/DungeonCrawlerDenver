"""
Re-pose a body into the shared crawler REST pose (CJ's), so the shared clips move it the way they move a crawler
(2026-11-29, Zoe: Hiss's "arms still seem to be turning inside out on themselves").

Why: an animation stores each bone's rotation, and Unreal plays it as is. On a body whose bones share CJ's axes
(Tools/rebind_mesh_to_shared_frames.py) a clip lands every bone where it lands CJ's. But the mesh is skinned relative
to its own rest pose. A crawler rests arms-out like CJ, so "lower the arm" lowers it. Hiss rests with his arms
already hanging to the floor, so the same clip rotated his arm on through his body: inside out. This is what
Unreal's IK Retargeter calls the retarget pose.

What it does:
  1. Each limb segment (shoulder, upper arm, forearm, thigh, shin, foot) is turned, about its own joint, until it
     points the way the same segment of CJ's skeleton points at rest. The torso keeps its own posture.
  2. The mesh is baked into that pose and the pose becomes the rest pose.
  3. The bones are put back on CJ's axes (as rebind_mesh_to_shared_frames.py does: joints and weights kept).
  4. Exports the body, and a one-pose clip that puts the body back in its ORIGINAL sculpted pose, so the character
     can still stand in it as an idle.

    blender --background --python Tools/repose_to_shared_rest.py -- <shared_rig.fbx> <body.fbx> <out_body.fbx> <out_pose_clip.fbx> [<out_talk_clip.fbx>]
"""

import bpy
import os
import sys
from mathutils import Matrix

argv = sys.argv[sys.argv.index("--") + 1:]
shared_src, body_src, out_body, out_clip = argv[:4]

# Each limb segment and the joint it points at.
SEGMENTS = []
for s in ("Left", "Right"):
    SEGMENTS += [(s + "Shoulder", s + "Arm"), (s + "Arm", s + "ForeArm"), (s + "ForeArm", s + "Hand"),
                 (s + "UpLeg", s + "Leg"), (s + "Leg", s + "Foot"), (s + "Foot", s + "ToeBase")]

bpy.ops.wm.read_factory_settings(use_empty=True)


def import_fbx(path):
    before = set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=path)
    new = [o for o in bpy.data.objects if o not in before]
    return next(o for o in new if o.type == "ARMATURE"), new


# CJ's rest: each bone's joint and orientation, in armature space.
ref, ref_objs = import_fbx(shared_src)
ref_head = {b.name: b.matrix_local.translation.copy() for b in ref.data.bones}
ref_rot = {b.name: b.matrix_local.to_3x3().normalized() for b in ref.data.bones}
for o in ref_objs:
    bpy.data.objects.remove(o, do_unlink=True)

arm, objs = import_fbx(body_src)
meshes = [o for o in objs if o.type == "MESH"]
if arm.animation_data:
    arm.animation_data.action = None
for pb in arm.pose.bones:
    pb.matrix_basis.identity()
orig_rest = {b.name: b.matrix_local.copy() for b in arm.data.bones}

bpy.context.view_layer.objects.active = arm
for o in bpy.context.selected_objects:
    o.select_set(False)
arm.select_set(True)
bpy.ops.object.mode_set(mode="POSE")

# 1. Turn each segment toward CJ's direction, parents first, so a child rides along with its parent's turn.
for bone, child in SEGMENTS:
    if bone not in arm.pose.bones or child not in arm.pose.bones or bone not in ref_head or child not in ref_head:
        continue
    pb = arm.pose.bones[bone]
    bpy.context.view_layer.update()
    head = pb.head.copy()
    cur = (arm.pose.bones[child].head - head).normalized()
    tgt = (ref_head[child] - ref_head[bone]).normalized()
    q = cur.rotation_difference(tgt)
    pivot = Matrix.Translation(head) @ q.to_matrix().to_4x4() @ Matrix.Translation(-head)
    pb.matrix = pivot @ pb.matrix
    bpy.context.view_layer.update()
    print(f"[repose] {bone}: turned {q.angle * 57.2958:.0f} deg")

bpy.context.view_layer.update()
# How far each bone moved, as an armature-space transform: the clip will undo exactly this.
motion = {pb.name: pb.matrix @ orig_rest[pb.name].inverted() for pb in arm.pose.bones}

# 2. Bake the mesh into the pose and make the pose the rest.
bpy.ops.object.mode_set(mode="OBJECT")
for m in meshes:
    bpy.ops.object.select_all(action="DESELECT")
    m.select_set(True)
    bpy.context.view_layer.objects.active = m
    for mod in m.modifiers:
        if mod.type == "ARMATURE":
            bpy.ops.object.modifier_apply(modifier=mod.name)
            break
bpy.ops.object.select_all(action="DESELECT")
arm.select_set(True)
bpy.context.view_layer.objects.active = arm
bpy.ops.object.mode_set(mode="POSE")
bpy.ops.pose.armature_apply(selected=False)
bpy.ops.object.mode_set(mode="OBJECT")
for m in meshes:
    mod = m.modifiers.new("Armature", "ARMATURE")
    mod.object = arm

# 3. Back on CJ's axes (joints, lengths and weights kept; at rest no vertex moves).
bpy.ops.object.mode_set(mode="EDIT")
# Every joint and length first, and every bone disconnected, before any bone turns (2026-11-29): a connected child's
# start is its parent's end, so re-aiming a parent dragged the child's joint with it (Hiss's elbows ended up 1.1 m out
# to the side). Meshy's own files have unconnected bones, which is why the crawlers never showed it.
heads = {eb.name: (eb.head.copy(), eb.length) for eb in arm.data.edit_bones}
for eb in arm.data.edit_bones:
    eb.use_connect = False
for eb in arm.data.edit_bones:
    r = ref_rot.get(eb.name)
    if r is None:
        continue
    head, length = heads[eb.name]
    mtx = r.to_4x4()
    mtx.translation = head
    eb.matrix = mtx
    eb.length = length
bpy.ops.object.mode_set(mode="OBJECT")

arm.name = "Armature"
arm.data.name = "Armature"
os.makedirs(os.path.dirname(os.path.abspath(out_body)), exist_ok=True)
bpy.ops.export_scene.fbx(
    filepath=out_body, use_selection=False, add_leaf_bones=False, bake_anim=False,
    mesh_smooth_type="FACE", path_mode="COPY", embed_textures=True,
    object_types={"ARMATURE", "MESH"}, global_scale=1.0, apply_scale_options="FBX_SCALE_NONE")
print("[repose] body:", out_body)

# 4. The original pose as a clip: every bone carried back by the inverse of how far it moved.
rest_now = {b.name: b.matrix_local.copy() for b in arm.data.bones}
bpy.context.view_layer.objects.active = arm
arm.select_set(True)
bpy.ops.object.mode_set(mode="POSE")
action = bpy.data.actions.new("Hunch")
arm.animation_data_create()
arm.animation_data.action = action
for pb in arm.pose.bones:  # hierarchy order: parents first
    pb.matrix = motion[pb.name].inverted() @ rest_now[pb.name]
    bpy.context.view_layer.update()
for frame in (0, 10):
    for pb in arm.pose.bones:
        pb.keyframe_insert("location", frame=frame)
        pb.keyframe_insert("rotation_quaternion", frame=frame)
        pb.keyframe_insert("scale", frame=frame)
bpy.context.scene.frame_start = 0
bpy.context.scene.frame_end = 10
bpy.ops.object.mode_set(mode="OBJECT")
bpy.ops.export_scene.fbx(
    filepath=out_clip, use_selection=False, add_leaf_bones=False, bake_anim=True,
    bake_anim_use_all_actions=False, bake_anim_use_nla_strips=False, bake_anim_force_startend_keying=True,
    mesh_smooth_type="FACE", path_mode="AUTO", embed_textures=False,
    object_types={"ARMATURE", "MESH"}, global_scale=1.0, apply_scale_options="FBX_SCALE_NONE")
print("[repose] pose clip:", out_clip)


# 5. Optional third output: a talk loop built on the original pose (2026-11-29, for Hiss): the head nods, the neck
#    follows a little, and one forearm gestures. Pass a fifth argument for its path.
if len(argv) > 4:
    import math
    from mathutils import Quaternion
    out_talk = argv[4]
    bpy.context.view_layer.objects.active = arm
    arm.select_set(True)
    bpy.ops.object.mode_set(mode="POSE")
    base = {pb.name: pb.matrix_basis.copy() for pb in arm.pose.bones}  # the original pose, from step 4
    talk = bpy.data.actions.new("Talk")
    arm.animation_data.action = talk
    wobble = {  # bone: (axis in the bone's own frame, amplitude in radians, cycles per loop)
        "Head": ((1.0, 0.0, 0.0), 0.16, 3),
        "neck": ((1.0, 0.0, 0.0), 0.06, 3),
        "Spine": ((0.0, 0.0, 1.0), 0.04, 1),
        "RightForeArm": ((1.0, 0.0, 0.0), 0.30, 1),
        "RightHand": ((0.0, 0.0, 1.0), 0.25, 2),
        "LeftHand": ((0.0, 0.0, 1.0), 0.12, 1),
    }
    frames = 48
    for frame in range(0, frames + 1, 3):
        t = frame / frames
        for pb in arm.pose.bones:
            m = base[pb.name].copy()
            if pb.name in wobble:
                axis, amp, cycles = wobble[pb.name]
                q = Quaternion(axis, amp * math.sin(2.0 * math.pi * cycles * t))
                m = m @ q.to_matrix().to_4x4()
            pb.matrix_basis = m
            pb.keyframe_insert("location", frame=frame)
            pb.keyframe_insert("rotation_quaternion", frame=frame)
            pb.keyframe_insert("scale", frame=frame)
    bpy.context.scene.frame_start = 0
    bpy.context.scene.frame_end = frames
    bpy.ops.object.mode_set(mode="OBJECT")
    bpy.ops.export_scene.fbx(
        filepath=out_talk, use_selection=False, add_leaf_bones=False, bake_anim=True,
        bake_anim_use_all_actions=False, bake_anim_use_nla_strips=False, bake_anim_force_startend_keying=True,
        mesh_smooth_type="FACE", path_mode="AUTO", embed_textures=False,
        object_types={"ARMATURE", "MESH"}, global_scale=1.0, apply_scale_options="FBX_SCALE_NONE")
    print("[repose] talk clip:", out_talk)
