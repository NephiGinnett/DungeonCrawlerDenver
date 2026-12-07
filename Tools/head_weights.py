"""
Give everything above a height to the head bone alone (2026-12-05, CJ Take 2's cap).

    blender --background <rigged.blend> --python Tools/head_weights.py -- <rigged.blend> <z metres> [blend metres]

Automatic weights spread a hat, a brim or tall hair across the head, neck and shoulders, so the hat stretches into a spike
when the head tips back (the climb clip). In the T-pose nothing but the head is above the chin, so every vert above <z> is
weighted to Head only; over [blend] metres below that (default 0.05) the old weights fade in. Saves the .blend in place.
"""
import bpy
import sys

argv = sys.argv[sys.argv.index("--") + 1:]
path, cut = argv[0], float(argv[1])
fade = float(argv[2]) if len(argv) > 2 else 0.05
count = 0
for body in [o for o in bpy.data.objects if o.type == "MESH"]:
    head = body.vertex_groups.get("Head")
    if not head:
        continue
    names = {g.index: g.name for g in body.vertex_groups}
    for v in body.data.vertices:
        z = (body.matrix_world @ v.co).z
        if z <= cut - fade:
            continue
        t = 1.0 if z >= cut else (z - (cut - fade)) / fade
        old = [(g.group, g.weight) for g in v.groups]
        for gi, w in old:
            if names[gi] != "Head":
                body.vertex_groups[gi].add([v.index], w * (1.0 - t), "REPLACE")
        mine = sum(w for gi, w in old if names[gi] == "Head")
        head.add([v.index], mine + (1.0 - mine) * t, "REPLACE")
        count += 1
print("[head] %d verts above %.2f m now follow the head" % (count, cut))
bpy.ops.wm.save_as_mainfile(filepath=path)
