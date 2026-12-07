"""
Make each sleeve follow its own arm only (2026-12-05, CJ Take 2: a shard of his left sleeve stayed behind as a spike).

    blender --background <rigged.blend> --python Tools/arm_weights.py -- <rigged.blend> [margin metres]

A generated model is many shells, and automatic weights hand some small ones in a sleeve to the chest or to nothing useful,
so they stay in the air when the arm comes down. In the T-pose everything further out than the shoulder joint (plus
[margin], default 0.07 m) is arm: such a vert keeps only its own side's Shoulder/Arm/ForeArm/Hand weights, and one with
none of those goes to the arm bone it lies along. Saves the .blend in place.
"""
import bpy
import sys

argv = sys.argv[sys.argv.index("--") + 1:]
path = argv[0]
margin = float(argv[1]) if len(argv) > 1 else 0.07
CHAIN = ("Shoulder", "Arm", "ForeArm", "Hand")
arm = [o for o in bpy.data.objects if o.type == "ARMATURE"][0]
X = {n: abs((arm.matrix_world @ arm.data.bones[n].head_local).x) for n in ("LeftArm", "LeftForeArm", "LeftHand")}
# Only near the arms' height (2026-12-07): in the T-pose the arms are level with the shoulders, and a body with a narrow
# arm joint and wide hips (Lava Scott) had its hips and thighs counted as sleeve, so they swung with the arms.
ARM_Z = (arm.matrix_world @ arm.data.bones["LeftArm"].head_local).z
count = fixed = 0
for body in [o for o in bpy.data.objects if o.type == "MESH"]:
    if not body.vertex_groups.get("LeftArm"):
        continue
    names = {g.index: g.name for g in body.vertex_groups}
    for v in body.data.vertices:
        p = body.matrix_world @ v.co
        if abs(p.x) < X["LeftArm"] + margin or p.z < ARM_Z - 0.28:
            continue
        side = "Left" if p.x >= 0.0 else "Right"
        own = {side + c for c in CHAIN}
        old = [(g.group, g.weight) for g in v.groups]
        mine = sum(w for gi, w in old if names[gi] in own)
        count += 1
        if mine > 0.999 and len(old) > 0:
            continue
        fixed += 1
        for gi, w in old:
            if names[gi] not in own:
                body.vertex_groups[gi].remove([v.index])
        if mine < 1e-4:
            bone = "Arm" if abs(p.x) < X["LeftForeArm"] else "ForeArm" if abs(p.x) < X["LeftHand"] else "Hand"
            body.vertex_groups[side + bone].add([v.index], 1.0, "REPLACE")
        else:
            for gi, w in old:
                if names[gi] in own:
                    body.vertex_groups[gi].add([v.index], w / mine, "REPLACE")
print("[arms] %d verts out past the shoulders, %d given back to their own arm" % (count, fixed))
bpy.ops.wm.save_as_mainfile(filepath=path)
