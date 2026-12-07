"""
Make a dress or long skirt follow the hips and thighs, never the shins (2026-12-05, Zoe's new body).

    blender --background <rigged.blend> --python Tools/skirt_weights.py -- <rigged.blend> <hem z> <waist z> [fade]

Automatic (and envelope) weights give a skirt's cloth a share of BOTH shins, so when one leg steps forward the hem is
pulled toward the other foot and the game shows long flat sheets between the legs. A real skirt hangs from the hips and
is pushed by the thighs. Between <hem z> and <waist z> (metres, T-pose) every vert is re-weighted to:
    Hips, from 30% at the hem to 100% at the waist,
    the rest to the thigh on its side, blended across the middle so the front and back seams do not tear.
Over [fade] metres (default 0.06) at each end the old weights fade in, so the shins under the hem and the body above
the waist keep theirs. Above the waist, any shin, foot or toe weight is dropped (envelope weights put some there).
Saves the .blend in place.
"""
import sys

import bpy

argv = sys.argv[sys.argv.index("--") + 1:]
path, hem, waist = argv[0], float(argv[1]), float(argv[2])
fade = float(argv[3]) if len(argv) > 3 else 0.06
LOWER = {s + c for s in ("Left", "Right") for c in ("Leg", "Foot", "ToeBase")}
MIDDLE = 0.06  # half-width (metres) of the blend between the two thighs at the front and back seams


def smooth(t):
    t = max(0.0, min(1.0, t))
    return t * t * (3.0 - 2.0 * t)


count = 0
for body in [o for o in bpy.data.objects if o.type == "MESH"]:
    if not body.vertex_groups.get("LeftUpLeg"):
        continue
    for bone in ("Hips", "LeftUpLeg", "RightUpLeg"):
        if not body.vertex_groups.get(bone):
            body.vertex_groups.new(name=bone)
    names = {g.index: g.name for g in body.vertex_groups}
    index = {n: i for i, n in names.items()}
    for v in body.data.vertices:
        p = body.matrix_world @ v.co
        if p.z < hem - fade:
            continue
        old = {g.group: g.weight for g in v.groups}
        if p.z > waist + fade:
            # Above the skirt: only strip shin/foot weight.
            if any(names[gi] in LOWER and w > 0.0 for gi, w in old.items()):
                new = {gi: w for gi, w in old.items() if names[gi] not in LOWER}
            else:
                continue
        else:
            # How much of the skirt rule applies: full inside the band, fading over [fade] past each end.
            k = smooth((p.z - (hem - fade)) / fade) * smooth(((waist + fade) - p.z) / fade)
            h = 0.3 + 0.7 * smooth((p.z - hem) / max(1e-4, waist - hem))
            left = smooth((p.x + MIDDLE) / (2.0 * MIDDLE))
            skirt = {index["Hips"]: h, index["LeftUpLeg"]: (1.0 - h) * left, index["RightUpLeg"]: (1.0 - h) * (1.0 - left)}
            new = {gi: w * (1.0 - k) for gi, w in old.items()}
            for gi, w in skirt.items():
                new[gi] = new.get(gi, 0.0) + w * k
            if p.z > hem:
                new = {gi: w for gi, w in new.items() if names[gi] not in LOWER}
        total = sum(new.values())
        if total <= 1e-6:
            continue
        for gi in old:
            if gi not in new or new[gi] <= 1e-5:
                body.vertex_groups[gi].remove([v.index])
        for gi, w in new.items():
            if w > 1e-5:
                body.vertex_groups[gi].add([v.index], w / total, "REPLACE")
        count += 1
print("[skirt] %d verts between %.2f and %.2f m now hang from the hips and thighs" % (count, hem, waist))
bpy.ops.wm.save_as_mainfile(filepath=path)
