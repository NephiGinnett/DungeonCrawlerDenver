"""
Make each trouser leg follow its own leg only (2026-12-05, CJ Take 2's baggy trousers).

    blender --background <rigged.blend> --python Tools/split_legs.py -- <rigged.blend> <z metres> [fade metres]

Automatic weights share the cloth between a person's legs among the hips and both legs, so when the game's wide-legged
idle spreads the legs, baggy trousers balloon into a bag between them. Below <z> (T-pose, the height where the legs are
two separate tubes, e.g. the hem of a long shirt) every vert on the +X side keeps only its Left leg weights and every vert
on the -X side only its Right leg weights; over [fade] metres under <z> (default 0.06) the old weights fade out.
A vert with no weight on its own leg goes to the nearest bone of that leg (it used to go to the thigh, which pinned
Scott's heels to his thigh and stretched them across the floor when he walked, 2026-12-05). Saves the .blend in place.
"""
import bpy
import sys

from mathutils import geometry

argv = sys.argv[sys.argv.index("--") + 1:]
path, top = argv[0], float(argv[1])
fade = float(argv[2]) if len(argv) > 2 else 0.06
CHAIN = ("UpLeg", "Leg", "Foot", "ToeBase")
count = 0
rig = next((o for o in bpy.data.objects if o.type == "ARMATURE"), None)


def nearest_own_bone(point, side):
    """The bone of this leg whose head-to-tail segment is closest to the point (the thigh when there is no rig)."""
    best, best_d = side + "UpLeg", None
    if not rig:
        return best
    for c in CHAIN:
        b = rig.data.bones.get(side + c)
        if not b:
            continue
        h, t = rig.matrix_world @ b.head_local, rig.matrix_world @ b.tail_local
        q, f = geometry.intersect_point_line(point, h, t)
        q = h if f < 0.0 else (t if f > 1.0 else q)
        d = (point - q).length
        if best_d is None or d < best_d:
            best, best_d = side + c, d
    return best


for body in [o for o in bpy.data.objects if o.type == "MESH"]:
    if not body.vertex_groups.get("LeftUpLeg"):
        continue
    for bone in [s + c for s in ("Left", "Right") for c in CHAIN]:
        if not body.vertex_groups.get(bone):
            body.vertex_groups.new(name=bone)
    names = {g.index: g.name for g in body.vertex_groups}
    for v in body.data.vertices:
        p = body.matrix_world @ v.co
        if p.z >= top:
            continue
        t = min(1.0, (top - p.z) / fade)
        side = "Left" if p.x >= 0.0 else "Right"
        own = {side + c for c in CHAIN}
        old = [(g.group, g.weight) for g in v.groups]
        kept = {gi: (w if names[gi] in own else w * (1.0 - t)) for gi, w in old}
        total = sum(kept.values())
        mine = sum(w for gi, w in kept.items() if names[gi] in own)
        if mine < 1e-4 and t >= 1.0:
            for gi, _ in old:
                body.vertex_groups[gi].remove([v.index])
            body.vertex_groups[nearest_own_bone(p, side)].add([v.index], 1.0, "REPLACE")
        elif total > 1e-6:
            for gi, w in kept.items():
                if w <= 1e-5:
                    body.vertex_groups[gi].remove([v.index])
                else:
                    body.vertex_groups[gi].add([v.index], w / total, "REPLACE")
        count += 1
print("[legs] %d verts below %.2f m follow their own leg" % (count, top))
bpy.ops.wm.save_as_mainfile(filepath=path)
