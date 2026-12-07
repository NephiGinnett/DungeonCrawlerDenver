"""
Give every vert inside a box to one bone, rigidly (2026-12-07, the Supercan Vaughn skin).

    blender --background <rigged.blend> --python Tools/box_weights.py -- <rigged.blend> <bone> <x0> <x1> <y0> <y1> <z0> <z1> [fade]
    blender --background <rigged.blend> --python Tools/box_weights.py -- <rigged.blend> --probe

A costume that is a hard shell (the Supercan's can) or a cape must not bend with the thighs: automatic weights give its
lower edge to both legs, and every step tears it. Inside the box (metres, T-pose, the model facing -Y, so +Y is behind
it) the vert's weights become 100% <bone>; over [fade] metres (default 0.04) at the box's faces the old weights fade in.
--probe prints the body's extent in slices of height, to pick the box. Saves the .blend in place.
"""
import sys

import bpy

argv = sys.argv[sys.argv.index("--") + 1:]
path = argv[0]
bodies = [o for o in bpy.data.objects if o.type == "MESH" and o.vertex_groups.get("Hips")]

if len(argv) > 1 and argv[1] == "--probe":
    for body in bodies:
        pts = [body.matrix_world @ v.co for v in body.data.vertices]
        for z0 in [i * 0.1 for i in range(19)]:
            s = [p for p in pts if z0 <= p.z < z0 + 0.1]
            if s:
                print("[box] z %.1f-%.1f  x %.2f..%.2f  y %.2f..%.2f  (%d verts)" % (
                    z0, z0 + 0.1, min(p.x for p in s), max(p.x for p in s), min(p.y for p in s), max(p.y for p in s), len(s)))
    sys.exit(0)

bone = argv[1]
x0, x1, y0, y1, z0, z1 = (float(a) for a in argv[2:8])
fade = float(argv[8]) if len(argv) > 8 else 0.04


def smooth(t):
    t = max(0.0, min(1.0, t))
    return t * t * (3.0 - 2.0 * t)


def inside(v, lo, hi):
    return smooth((v - (lo - fade)) / fade) * smooth(((hi + fade) - v) / fade) if fade > 0 else float(lo <= v <= hi)


count = 0
for body in bodies:
    if not body.vertex_groups.get(bone):
        body.vertex_groups.new(name=bone)
    target = body.vertex_groups[bone].index
    for v in body.data.vertices:
        p = body.matrix_world @ v.co
        k = inside(p.x, x0, x1) * inside(p.y, y0, y1) * inside(p.z, z0, z1)
        if k <= 1e-4:
            continue
        old = {g.group: g.weight for g in v.groups}
        total = sum(old.values()) or 1.0
        new = {gi: w / total * (1.0 - k) for gi, w in old.items()}
        new[target] = new.get(target, 0.0) + k
        for gi in old:
            if new.get(gi, 0.0) <= 1e-5:
                body.vertex_groups[gi].remove([v.index])
        for gi, w in new.items():
            if w > 1e-5:
                body.vertex_groups[gi].add([v.index], w, "REPLACE")
        count += 1
print("[box] %d verts in x %.2f..%.2f y %.2f..%.2f z %.2f..%.2f now follow %s" % (count, x0, x1, y0, y1, z0, z1, bone))
bpy.ops.wm.save_as_mainfile(filepath=path)
