"""
Get a downloaded model ready for rigging by hand-placed joints (2026-11-30, the Amethyst boss; Hiss's chain, see
Tools/rig_hiss.py): one mesh, transforms applied, feet on the ground at the origin, scaled to a height, turned to face -Y.

    blender --background --python Tools/prep_model.py -- <in.glb> <out.glb> --height 1.6 [--yaw 180]

--yaw turns it about Z (degrees) before the scale; use it when the views show the model's back.
--center puts the middle of the model at the origin instead of its feet (worn gear hung on a chest socket).
"""

import bpy
import math
import sys
from mathutils import Vector, Matrix

argv = sys.argv[sys.argv.index("--") + 1:]
src, out = argv[0], argv[1]
height = float(argv[argv.index("--height") + 1]) if "--height" in argv else 1.6
yaw = float(argv[argv.index("--yaw") + 1]) if "--yaw" in argv else 0.0
centered = "--center" in argv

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
body.rotation_euler[2] += math.radians(yaw)
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)

pts = [body.matrix_world @ v.co for v in body.data.vertices]
lo = Vector((min(p.x for p in pts), min(p.y for p in pts), min(p.z for p in pts)))
hi = Vector((max(p.x for p in pts), max(p.y for p in pts), max(p.z for p in pts)))
k = height / max(1e-6, hi.z - lo.z)
centre = Vector(((lo.x + hi.x) / 2, (lo.y + hi.y) / 2, (lo.z + hi.z) / 2 if centered else lo.z))
body.data.transform(Matrix.Scale(k, 4) @ Matrix.Translation(-centre))
body.data.update()
size = (hi - lo) * k
print("[prep] %s -> %s: %.2f x %.2f x %.2f m (scale %.4f, yaw %.0f)" % (src, out, size.x, size.y, size.z, k, yaw))
bpy.ops.export_scene.gltf(filepath=out, export_format="GLB", use_selection=False)
