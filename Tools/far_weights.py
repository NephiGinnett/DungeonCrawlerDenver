"""
Drop weights from bones that are far from the vert (2026-12-07, Ken Scott's skin).

    blender --background <rigged.blend> --python Tools/far_weights.py -- <rigged.blend> [max metres, default 0.30]

When heat weighting fails, rig_hiss.py falls back to envelope weights, and a thin loose piece (a drawstring, a strap) can
end up partly on a bone across the body: in every clip it stretches into a long spike. For each vert, any bone whose
segment is further than [max] from it loses its weight; a vert left with nothing goes wholly to the nearest bone. The
rest are normalised. Saves the .blend in place.
"""
import sys

import bpy
from mathutils.geometry import intersect_point_line

argv = sys.argv[sys.argv.index("--") + 1:]
path = argv[0]
far = float(argv[1]) if len(argv) > 1 else 0.30

arm = next(o for o in bpy.data.objects if o.type == "ARMATURE")
segs = {b.name: (arm.matrix_world @ b.head_local, arm.matrix_world @ b.tail_local) for b in arm.data.bones}


def dist(p, seg):
    a, b = seg
    closest, t = intersect_point_line(p, a, b)
    if t < 0.0:
        closest = a
    elif t > 1.0:
        closest = b
    return (p - closest).length


dropped = moved = 0
for body in [o for o in bpy.data.objects if o.type == "MESH" and o.vertex_groups.get("Hips")]:
    names = {g.index: g.name for g in body.vertex_groups}
    for v in body.data.vertices:
        p = body.matrix_world @ v.co
        keep, lose = {}, []
        for g in v.groups:
            name = names.get(g.group)
            if g.weight <= 1e-5 or name not in segs:
                continue
            if dist(p, segs[name]) > far:
                lose.append(g.group)
            else:
                keep[g.group] = g.weight
        if not lose:
            continue
        dropped += 1
        for gi in lose:
            body.vertex_groups[gi].remove([v.index])
        if not keep:
            nearest = min(segs, key=lambda n: dist(p, segs[n]))
            if not body.vertex_groups.get(nearest):
                body.vertex_groups.new(name=nearest)
            keep = {body.vertex_groups[nearest].index: 1.0}
            moved += 1
        total = sum(keep.values())
        for gi, w in keep.items():
            body.vertex_groups[gi].add([v.index], w / total, "REPLACE")
print("[far] %d verts lost a bone further than %.2f m (%d moved wholly to their nearest bone)" % (dropped, far, moved))
bpy.ops.wm.save_as_mainfile(filepath=path)
