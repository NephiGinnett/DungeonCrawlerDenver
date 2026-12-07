"""
Cut the faces that bridge the two legs below a height (2026-12-07, Pirate Scott's skin).

    blender --background <rigged.blend> --python Tools/cut_midline.py -- <rigged.blend> <z max metres>

When a model's boots (or trouser legs) touch in the T-pose, the generator or the decimator joins them with faces across the
middle. Each leg then pulls its side of those faces, and every stride stretches them into a sheet between the feet. Below
[z max], any face with verts on both sides of x = 0 is deleted (Tools/split_legs.py gives each side to its own leg by
that same sign); each leg keeps its own surface. Saves the .blend in place.
"""
import sys

import bmesh
import bpy

argv = sys.argv[sys.argv.index("--") + 1:]
path, zmax = argv[0], float(argv[1])
cut = 0
for body in [o for o in bpy.data.objects if o.type == "MESH" and o.vertex_groups.get("Hips")]:
    bm = bmesh.new()
    bm.from_mesh(body.data)
    mw = body.matrix_world
    doomed = []
    for f in bm.faces:
        ps = [mw @ v.co for v in f.verts]
        if max(p.z for p in ps) < zmax and max(p.x for p in ps) > 0.0 and min(p.x for p in ps) < 0.0:
            doomed.append(f)
    bmesh.ops.delete(bm, geom=doomed, context="FACES")
    bm.to_mesh(body.data)
    bm.free()
    cut += len(doomed)
print("[midline] %d faces across the middle below %.2f m cut" % (cut, zmax))
bpy.ops.wm.save_as_mainfile(filepath=path)
