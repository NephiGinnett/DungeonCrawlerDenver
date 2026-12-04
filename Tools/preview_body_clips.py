"""Play the game's real clips on a finished body, from three sides, to check it BEFORE importing (2026-11-29).

Reuses the maths of unify_rig.render_preview (Unreal plays a clip as absolute local rotations): for each bone,
rest-local(clip rig) x clip pose, re-expressed against the body's own rest. Hips translation is not played.

    blender --background --python Tools/preview_body_clips.py -- <body.fbx> <out_stem> [clip names...]

Clip names are files under SourceArt/Shared_Rebaked (default: OA_Alert, the idle every crawler uses, then
DW_Walking, DW_Running, ClimbLoop). Writes <out_stem>_<clip>_<frame>_<view>.png for views side, back and front.
"""
import math
import os
import sys

import bpy
from mathutils import Vector

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
args = sys.argv[sys.argv.index("--") + 1:]
body_path, stem = args[0], args[1]
hide = [a[5:] for a in args[2:] if a.startswith("hide:")]  # hide:pants hides every mesh whose name has "pants"
clips = [a for a in args[2:] if not a.startswith("hide:")] or ["A_DCC_OA_Alert", "A_DCC_DW_Walking", "A_DCC_DW_Running", "A_DCC_ClimbLoop"]

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=body_path)
arm = next(o for o in bpy.data.objects if o.type == "ARMATURE")
meshes = [o for o in bpy.data.objects if o.type == "MESH"]
for m in meshes:
    if any((m.name.lower() == h[1:]) if h.startswith("=") else (h in m.name.lower()) for h in hide):  # "=human" matches exactly
        m.hide_render = True
shown = [m for m in meshes if not m.hide_render] or meshes
low = min((m.matrix_world @ Vector(c)).z for m in shown for c in m.bound_box)
high = max((m.matrix_world @ Vector(c)).z for m in shown for c in m.bound_box)
print("[clips] meshes:", [(m.name, len(m.data.vertices), m.hide_render) for m in meshes])
height = high - low

scene = bpy.context.scene
scene.render.engine = "BLENDER_WORKBENCH"
scene.display.shading.light = "STUDIO"
scene.display.shading.color_type = "TEXTURE"
scene.render.resolution_x, scene.render.resolution_y = 420, 520
cam = bpy.data.objects.new("Cam", bpy.data.cameras.new("Cam"))
scene.collection.objects.link(cam)
scene.camera = cam
for pb in arm.pose.bones:
    pb.rotation_mode = "QUATERNION"


def look(view):
    d = {"side": (height * 2.4, 0, 0), "back": (0, height * 2.4, 0), "front": (0, -height * 2.4, 0)}[view]
    cam.location = Vector((d[0], d[1], height * 0.55))
    cam.rotation_euler = (Vector((0, 0, height * 0.5)) - cam.location).to_track_quat("-Z", "Y").to_euler()


def rest_local(a, name):
    b = a.data.bones[name]
    m = b.matrix_local if b.parent is None else b.parent.matrix_local.inverted() @ b.matrix_local
    return m.to_quaternion()


for clip in clips:
    before = set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=os.path.join(REPO, "SourceArt", "Shared_Rebaked", clip + ".fbx"))
    new = [o for o in bpy.data.objects if o not in before]
    rig = next((o for o in new if o.type == "ARMATURE"), None)
    for o in new:
        if o.type == "MESH":
            bpy.data.objects.remove(o, do_unlink=True)
    if not rig or not rig.animation_data or not rig.animation_data.action:
        print("[clips] no action in", clip)
        continue
    rig.hide_render = True
    act = rig.animation_data.action
    lo, hi = int(act.frame_range[0]), int(act.frame_range[1])
    names = [b.name for b in arm.data.bones if b.name in rig.data.bones]
    for i, f in enumerate([lo, lo + (hi - lo) // 3, lo + 2 * (hi - lo) // 3]):
        scene.frame_set(f)
        for n in names:
            absolute = rest_local(rig, n) @ rig.pose.bones[n].matrix_basis.to_quaternion()
            arm.pose.bones[n].rotation_quaternion = rest_local(arm, n).inverted() @ absolute
        bpy.context.view_layer.update()
        for view in ("side", "back", "front"):
            look(view)
            scene.render.filepath = f"{stem}_{clip}_{i}_{view}.png"
            bpy.ops.render.render(write_still=True)
    bpy.data.objects.remove(rig, do_unlink=True)
    print("[clips] done", clip)
