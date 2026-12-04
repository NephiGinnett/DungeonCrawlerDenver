"""
Render a rigged body in a few bent poses, to check its skin weights hold (2026-11-30).

    blender --background --python Tools/pose_check.py -- <rigged.blend|.fbx> <out_prefix> '<json poses>' [--low]

--low looks at the feet from near the floor.

Poses: a list of {"Bone": [x_deg, y_deg, z_deg], ...}, each turned in the bone's own frame from rest. One PNG per pose,
looking at the model's front-left from a little above.
"""

import bpy
import json
import math
import sys
from mathutils import Euler, Vector

argv = sys.argv[sys.argv.index("--") + 1:]
src, prefix, poses = argv[0], argv[1], json.loads(argv[2])
if src.lower().endswith(".blend"):
    bpy.ops.wm.open_mainfile(filepath=src)
else:
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=src)
scene = bpy.context.scene
rig = next(o for o in scene.objects if o.type == "ARMATURE")
meshes = [o for o in scene.objects if o.type == "MESH"]
pts = [o.matrix_world @ v.co for o in meshes for v in list(o.data.vertices)[::50]]
lo = Vector((min(p.x for p in pts), min(p.y for p in pts), min(p.z for p in pts)))
hi = Vector((max(p.x for p in pts), max(p.y for p in pts), max(p.z for p in pts)))
mid = (lo + hi) / 2
size = (hi - lo).length

try:
    scene.render.engine = "BLENDER_WORKBENCH"
except TypeError:
    pass
scene.display.shading.light = "STUDIO"
scene.display.shading.color_type = "SINGLE"
scene.display.shading.single_color = (0.7, 0.66, 0.62)
scene.render.resolution_x = 600
scene.render.resolution_y = 600
cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
scene.collection.objects.link(cam)
scene.camera = cam
low = "--low" in argv
d = (Vector((-0.6, -1.4, 0.12)) if low else Vector((-0.8, -1.3, 0.55))).normalized() * size * (1.2 if low else 1.6)
if low:
    mid = Vector((mid.x, mid.y, lo.z + (hi.z - lo.z) * 0.22))
cam.location = mid + d
cam.rotation_euler = (mid - cam.location).to_track_quat("-Z", "Y").to_euler()

for i, pose in enumerate([{}] + poses):
    for pb in rig.pose.bones:
        pb.rotation_mode = "XYZ"
        pb.rotation_euler = (0, 0, 0)
    for name, deg in pose.items():
        if name in rig.pose.bones:
            rig.pose.bones[name].rotation_euler = Euler([math.radians(a) for a in deg], "XYZ")
    bpy.context.view_layer.update()
    scene.render.filepath = "%s_%d.png" % (prefix, i)
    bpy.ops.render.render(write_still=True)
print("[pose_check] wrote %d poses" % (len(poses) + 1))
