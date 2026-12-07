"""
Put fitted joints in the middle of the body front-to-back (2026-12-07, Scott's skins).

    blender --background --python Tools/recenter_depth.py -- <prep.glb> <joints.json>

fit_tpose_joints.py sometimes puts the spine and knees on the body's front surface (a loose shirt or a coat pulls its
estimate forward): the neck then tilts and every clip throws the head back. For the spine, neck, hips and legs, this sets
each joint's depth (Y) to the middle of the mesh's depth in a thin slice at the joint's height, near the joint's X.
The shoulders get the torso's middle. Arms, hands, feet and toes are left alone. Writes the joints file in place.
"""
import json
import sys

import bpy

argv = sys.argv[sys.argv.index("--") + 1:]
glb, joints_path = argv[0], argv[1]
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=glb)
pts = []
for o in bpy.data.objects:
    if o.type == "MESH":
        pts += [o.matrix_world @ v.co for v in o.data.vertices]
joints = json.load(open(joints_path))
CHAIN = ["Hips", "Spine02", "Spine01", "Spine", "neck", "Head", "head_end"]
LEGS = ["LeftUpLeg", "RightUpLeg", "LeftLeg", "RightLeg"]
# The shoulders (clavicles) too: fitted on the chest's front, the repose swings them ~90 degrees round to CJ's rest and
# drags the chest and neck back with them (the head thrown back, the shirt split down the back). They get the torso's
# middle at their height, measured across the torso (x near 0), not at their own x.
SHOULDERS = ["LeftShoulder", "RightShoulder"]
for name in CHAIN + LEGS + SHOULDERS:
    if name not in joints:
        continue
    x, y, z = joints[name]
    half_x = 0.12 if name in CHAIN else 0.07
    band = 0.03
    if name in SHOULDERS:
        x, half_x = 0.0, 0.10
    s = [p for p in pts if abs(p.z - z) < band and abs(p.x - x) < half_x]
    if name == "head_end":
        s = [p for p in pts if abs(p.z - (z - 0.08)) < band and abs(p.x - x) < half_x]
    if len(s) < 8:
        print("[depth] %s: too few verts, left at %.3f" % (name, y))
        continue
    mid = (min(p.y for p in s) + max(p.y for p in s)) * 0.5
    print("[depth] %s: %.3f -> %.3f" % (name, y, mid))
    joints[name][1] = round(mid, 4)
# Feet: unify_rig.py reads the body's facing from ankle to toe, and on Scott's skins the fitter put the ankle in front of
# the toe, so every skin was turned 180 degrees (faces in the back view, knees bending the wrong way). The ankle goes to
# the middle of the leg a little above the shoe's top; the toe to 5 cm behind the shoe's front, at toe height. The front is
# -Y (the prep files face -Y).
for side in ("Left", "Right"):
    foot, toe = side + "Foot", side + "ToeBase"
    if foot not in joints or toe not in joints:
        continue
    fx, fy, fz = joints[foot]
    s = [p for p in pts if abs(p.z - (fz + 0.04)) < 0.02 and abs(p.x - fx) < 0.08]
    if len(s) >= 8:
        joints[foot][1] = round((min(p.y for p in s) + max(p.y for p in s)) * 0.5, 4)
    tx, ty, tz = joints[toe]
    s = [p for p in pts if abs(p.z - tz) < 0.02 and abs(p.x - tx) < 0.08]
    if len(s) >= 8:
        joints[toe][1] = round(min(p.y for p in s) + 0.05, 4)
    print("[depth] %s ankle y %.3f, toe y %.3f (toe must be the smaller)" % (side, joints[foot][1], joints[toe][1]))
json.dump(joints, open(joints_path, "w"), indent=1)
