"""
Joint positions for a person in a T-pose, measured from the mesh itself (2026-12-02, the Boythrob skins).

    blender --background --python Tools/fit_tpose_joints.py -- <in.glb> <out_joints.json> <out_prepped.glb> [--height 1.8]
        [--centre span] [--crotch 0.46]

Normalises the model (one mesh, transforms applied, feet at z=0, centred on x and y, scaled to --height, facing -Y), then
measures it: arm span and hand tips from the widest verts, the torso's width under the arms, where the legs part, each leg's
centre line, where the feet point. Writes a joints file in the format Tools/rig_hiss.py reads (the same 27 names as
hiss_joints.json), so a person who never had a rig can go through the Hiss chain:

    fit_tpose_joints.py -> rig_hiss.py -> unify_rig.py -> repose_to_shared_rest.py -> import_unified.py

Check a fit with: blender --background --python Tools/hiss_views.py -- <prepped.glb> <prefix> --joints <joints.json>
Assumes arms along +-X, the person facing -Y, standing upright. Heights along the body are fractions of the height that fit an
adult; the horizontal ones (shoulders, knees, feet) come from the mesh.
"""
import bpy
import json
import math
import sys
import numpy as np
from mathutils import Matrix, Vector

argv = sys.argv[sys.argv.index("--") + 1:]
src, out_json, out_glb = argv[0], argv[1], argv[2]
height = float(argv[argv.index("--height") + 1]) if "--height" in argv else 1.8
# --centre span: centre on the middle of the arm span, not the torso's median vert (a cut-down mesh keeps more verts on
# one side, which pulls the median off the middle; CJ Take 2 came out 7 cm off). --crotch 0.46: say where the legs part,
# as a fraction of the height, for a body whose shirt or coat hides it.
centre_span = "--centre" in argv and argv[argv.index("--centre") + 1] == "span"
crotch_arg = float(argv[argv.index("--crotch") + 1]) if "--crotch" in argv else 0.0

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=src)
meshes = [o for o in bpy.context.scene.objects if o.type == "MESH"]
for o in meshes:
    bpy.ops.object.select_all(action="DESELECT")
    o.select_set(True)
    bpy.context.view_layer.objects.active = o
    bpy.ops.object.parent_clear(type="CLEAR_KEEP_TRANSFORM")
for o in list(bpy.context.scene.objects):
    if o.type != "MESH":
        bpy.data.objects.remove(o, do_unlink=True)
bpy.ops.object.select_all(action="DESELECT")
for o in meshes:
    o.select_set(True)
bpy.context.view_layer.objects.active = meshes[0]
if len(meshes) > 1:
    bpy.ops.object.join()
body = bpy.context.view_layer.objects.active
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)

P = np.array([(body.matrix_world @ v.co)[:] for v in body.data.vertices], dtype=np.float64)
lo, hi = P.min(axis=0), P.max(axis=0)
k = height / (hi[2] - lo[2])
cx = float(np.median(P[(P[:, 2] > lo[2] + 0.55 * (hi[2] - lo[2])) & (P[:, 2] < lo[2] + 0.75 * (hi[2] - lo[2]))][:, 0]))
if centre_span:
    cx = float((lo[0] + hi[0]) / 2)
centre = Vector((cx, (lo[1] + hi[1]) / 2, lo[2]))
body.data.transform(Matrix.Scale(k, 4) @ Matrix.Translation(-centre))
body.data.update()
P = np.array([(body.matrix_world @ v.co)[:] for v in body.data.vertices], dtype=np.float64)
H = P[:, 2].max()
print("[fit] height %.2f, span %.2f, depth %.2f" % (H, np.ptp(P[:, 0]), np.ptp(P[:, 1])))


def band(z0, z1):
    return P[(P[:, 2] >= z0 * H) & (P[:, 2] < z1 * H)]


# Arms: the widest verts, at the height where the arms run.
wide = P[np.abs(P[:, 0]) > 0.5 * np.abs(P[:, 0]).max()]
arm_z = float(np.median(wide[:, 2]))
arm_y = float(np.median(wide[:, 1]))
hand_x = float(np.abs(P[:, 0]).max())
# Torso half width under the arms.
torso = P[(P[:, 2] > arm_z - 0.20 * H) & (P[:, 2] < arm_z - 0.10 * H)]
torso_half = float(np.percentile(np.abs(torso[:, 0]), 92))
wrist_x = hand_x - 0.105 * H
shoulder_x = min(torso_half * 0.92, 0.28 * H)
elbow_x = shoulder_x + 0.48 * (wrist_x - shoulder_x)

# Where the legs part: coming down from the waist, the lowest height that still has verts on the middle line.
crotch = 0.47 * H
for z in np.arange(0.62 * H, 0.30 * H, -0.004 * H):
    sl = P[(P[:, 2] >= z) & (P[:, 2] < z + 0.012 * H)]
    if not (len(sl) and np.sum(np.abs(sl[:, 0]) < 0.012 * H) > 8):
        crotch = float(z + 0.012 * H)
        break
if crotch_arg > 0.0:
    crotch = crotch_arg * H
print("[fit] crotch at %.2f of the height" % (crotch / H))
leg_sl = P[(P[:, 2] > crotch - 0.12 * H) & (P[:, 2] < crotch - 0.04 * H)]
leg_x = float(np.median(np.abs(leg_sl[(leg_sl[:, 0] > 0)][:, 0])))
knee_sl = band(0.25, 0.32)
knee_x = float(np.median(np.abs(knee_sl[knee_sl[:, 0] > 0][:, 0])))
ankle_sl = band(0.03, 0.08)
ankle_x = float(np.median(np.abs(ankle_sl[ankle_sl[:, 0] > 0][:, 0])))
foot = band(0.0, 0.05)
toe_y = float(foot[:, 1].min())
heel_y = float(foot[:, 1].max())
spine_y = float(np.median(band(0.55, 0.75)[:, 1]))
head_z = H
head_sl = band(0.88, 1.0)
head_y = float(np.median(head_sl[:, 1]))

hips_z = 0.525 * H
J = {
    "Hips": [0, spine_y, hips_z],
    "Spine02": [0, spine_y, 0.595 * H],
    "Spine01": [0, spine_y, 0.675 * H],
    "Spine": [0, spine_y, 0.755 * H],
    "neck": [0, (spine_y + head_y) / 2, 0.835 * H],
    "Head": [0, head_y, 0.875 * H],
    "head_end": [0, head_y, head_z],
}
for side, s in (("Left", 1.0), ("Right", -1.0)):
    J[side + "Shoulder"] = [s * 0.05 * H, spine_y, arm_z - 0.012 * H]
    J[side + "Arm"] = [s * shoulder_x, arm_y, arm_z]
    J[side + "ForeArm"] = [s * elbow_x, arm_y, arm_z]
    J[side + "Hand"] = [s * wrist_x, arm_y, arm_z]
    J[side + "HandTip"] = [s * hand_x, arm_y, arm_z]
    J[side + "UpLeg"] = [s * leg_x, spine_y, hips_z - 0.03 * H]
    J[side + "Leg"] = [s * knee_x, spine_y - 0.01 * H, 0.285 * H]
    J[side + "Foot"] = [s * ankle_x, spine_y + 0.01 * H, 0.055 * H]
    J[side + "ToeBase"] = [s * ankle_x, (toe_y + heel_y) / 2 - 0.02 * H, 0.022 * H]
    J[side + "ToeTip"] = [s * ankle_x, toe_y + 0.01 * H, 0.012 * H]
json.dump({n: [round(float(c), 4) for c in v] for n, v in J.items()}, open(out_json, "w"), indent=1)
print("[fit] joints ->", out_json)
bpy.ops.object.select_all(action="DESELECT")
body.select_set(True)
bpy.ops.export_scene.gltf(filepath=out_glb, export_format="GLB", use_selection=True)
print("[fit] prepped ->", out_glb)
