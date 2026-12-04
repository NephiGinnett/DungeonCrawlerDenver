"""
Skin weights from distance to the bones (2026-11-30, the Amethyst boss). Blender's heat solver gives up on sculpts made of
many separate shells (rocks, crystals), and its envelope fallback tears them into spikes. For a body of rigid chunks the
right answer is simple: each vertex follows its nearest bone segment, blended with the next nearest only near a joint.

    blender --background --python Tools/weight_by_bones.py -- <rigged.blend> [--power 6] [--keep 2] [--cut 0.32]

--cut (2026-12-01, Zoe: "we might need to make a clean cut around his feet area ... a few of the animations stretch quite a bit
and show his feet still being attached to his base"): below this fraction of the body's height, every face belongs to one
limb (each arm, each leg, or the body), the mesh is split along the borders between limbs, and a vertex there takes weights
only from its own limb's bones. A raised hand then leaves the floor cleanly instead of dragging a sheet of rock with it.
0 turns it off. Above the cut, weights blend as before.

Rewrites the vertex groups of every mesh parented to the armature, in place. Run before Tools/unify_rig.py.
"""

import bpy
import bmesh
import sys
from mathutils.geometry import intersect_point_line

argv = sys.argv[sys.argv.index("--") + 1:]
path = argv[0]
power = float(argv[argv.index("--power") + 1]) if "--power" in argv else 6.0
keep = int(argv[argv.index("--keep") + 1]) if "--keep" in argv else 2
cut = float(argv[argv.index("--cut") + 1]) if "--cut" in argv else 0.55  # 2026-12-01: 0.32 left the arm pillars blended into the legs above it
# Arms win close calls at the cut (2026-12-01: the back of each front fist stayed on the floor): a face goes to an arm when
# the arm is within this many times the distance of the nearest other bone.
arm_bias = float(argv[argv.index("--arm-bias") + 1]) if "--arm-bias" in argv else 1.4
# Two levels (2026-12-01, Zoe: "when he raises his arms, his chest kind of gets split in half"): under --low every limb is cut
# from every other (and the arm bias applies); between --low and --cut only limb from limb (an arm from a leg), never a limb
# from the body, so the chest and shoulders still bend smoothly as the arms rise.
low = float(argv[argv.index("--low") + 1]) if "--low" in argv else 0.32

bpy.ops.wm.open_mainfile(filepath=path)
rig = next(o for o in bpy.data.objects if o.type == "ARMATURE")
segs = []
for b in rig.data.bones:
    if not b.use_deform:
        continue
    segs.append((b.name, rig.matrix_world @ b.head_local, rig.matrix_world @ b.tail_local))


def limb(name):
    # The four limbs, from the shoulder or hip down; everything else (hips, spine, neck, head, shoulders) is the body.
    for side in ("Left", "Right"):
        if name.startswith(side) and any(k in name for k in ("Arm", "ForeArm", "Hand")):
            return side + "Arm"
        if name.startswith(side) and any(k in name for k in ("UpLeg", "Leg", "Foot", "Toe")):
            return side + "Leg"
    return "Body"


def limb_at(c, biased=True):
    ds = nearest(c)
    best = limb(ds[0][1])
    if best.endswith("Arm") or not biased:
        return best
    arm = next(((d, n) for d, n in ds if limb(n).endswith("Arm")), None)
    if arm and arm[0] <= ds[0][0] * arm_bias:
        return limb(arm[1])
    return best


def nearest(p, allowed=None):
    ds = []
    for n, h, t in segs:
        if allowed is not None and limb(n) != allowed:
            continue
        q, f = intersect_point_line(p, h, t)
        f = min(1.0, max(0.0, f))
        ds.append(((p - (h + (t - h) * f)).length, n))
    ds.sort()
    return ds


for body in [o for o in bpy.data.objects if o.type == "MESH" and (o.parent == rig or any(m.type == "ARMATURE" for m in o.modifiers))]:
    mw = body.matrix_world
    zs = [(mw @ v.co).z for v in body.data.vertices]
    lo, hi = min(zs), max(zs)
    cut_z = lo + cut * (hi - lo)
    low_z = lo + min(low, cut) * (hi - lo)

    # The cut: faces under it go to one limb each; edges between two limbs' faces are split apart.
    vert_limb = {}
    split = 0
    if cut > 0.0:
        bm = bmesh.new()
        bm.from_mesh(body.data)
        bm.faces.ensure_lookup_table()
        face_limb = {}
        for f in bm.faces:
            c = mw @ f.calc_center_median()
            if c.z < cut_z:
                face_limb[f.index] = (limb_at(c, c.z < low_z), c.z < low_z)
        edges = []
        for e in bm.edges:
            fs = e.link_faces
            if len(fs) != 2 or fs[0].index not in face_limb or fs[1].index not in face_limb:
                continue
            (a, a_low), (b, b_low) = face_limb[fs[0].index], face_limb[fs[1].index]
            if a != b and ((a_low and b_low) or (a != "Body" and b != "Body")):
                edges.append(e)
        split = len(edges)
        if edges:
            bmesh.ops.split_edges(bm, edges=edges)
        bm.faces.ensure_lookup_table()
        bm.verts.ensure_lookup_table()
        for f in bm.faces:
            c = mw @ f.calc_center_median()
            if c.z < cut_z:
                L = limb_at(c, c.z < low_z)
                for v in f.verts:
                    vert_limb.setdefault(v.index, set()).add(L)
        bm.to_mesh(body.data)
        bm.free()
        body.data.update()

    body.vertex_groups.clear()
    groups = {n: body.vertex_groups.new(name=n) for n, _, _ in segs}
    for v in body.data.vertices:
        p = mw @ v.co
        own = vert_limb.get(v.index)
        allowed = next(iter(own)) if own and len(own) == 1 else None
        if allowed == "Body" and p.z >= low_z:
            allowed = None  # the body above the floor blends freely
        ds = nearest(p, allowed) or nearest(p)
        near = ds[:keep]
        ws = [1.0 / max(1e-4, d) ** power for d, _ in near]
        total = sum(ws)
        for (d, n), w in zip(near, ws):
            if w / total > 0.02:
                groups[n].add([v.index], w / total, "REPLACE")
    if not any(m.type == "ARMATURE" for m in body.modifiers):
        mod = body.modifiers.new("Armature", "ARMATURE")
        mod.object = rig
    print("[weights] %s: %d vertices over %d bones; cut at %.2f m (%d edges split between limbs)"
          % (body.name, len(body.data.vertices), len(segs), cut_z, split))
bpy.ops.wm.save_mainfile(filepath=path)
