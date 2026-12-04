"""
Orthographic front and side renders of a model at a known scale, for placing a skeleton's joints by eye
(2026-11-28, rigging Hiss Cranson's lizard; see HISS_RIG_REPORT.md).

    blender --background --python Tools/hiss_views.py -- <model .glb|.fbx|.blend> <out_prefix> [--joints <joints.json>]

Writes <out_prefix>_front.png (looking along +Y at the model's front, which faces -Y) and <out_prefix>_side.png
(looking along -X at its right side). Both are 1000 x 1000 pixels covering X/Y -1.1..1.1 m and Z -0.05..2.15 m, so a
pixel (px, py) is world (-1.1 + px * 0.0022, ..., 2.15 - py * 0.0022). A 10 cm grid is drawn behind the model.
With --joints (a {"Name": [x, y, z]} file in metres), each joint is drawn as a red dot with its name, to check a fit.
"""

import bpy
import json
import math
import sys

argv = sys.argv[sys.argv.index("--") + 1:]
src, prefix = argv[0], argv[1]
joints = {}
if "--joints" in argv:
    joints = json.load(open(argv[argv.index("--joints") + 1]))

bpy.ops.wm.read_factory_settings(use_empty=True)
if src.lower().endswith(".blend"):
    bpy.ops.wm.open_mainfile(filepath=src)
elif src.lower().endswith(".fbx"):
    bpy.ops.import_scene.fbx(filepath=src)
else:
    bpy.ops.import_scene.gltf(filepath=src)
scene = bpy.context.scene

meshes = [o for o in scene.objects if o.type == "MESH"]
lo = [min((o.matrix_world @ v.co)[i] for o in meshes for v in o.data.vertices) for i in range(3)]
hi = [max((o.matrix_world @ v.co)[i] for o in meshes for v in o.data.vertices) for i in range(3)]
print("[hiss_views] bounds min", [round(x, 3) for x in lo], "max", [round(x, 3) for x in hi])

# A flat, readable look.
try:
    scene.render.engine = "BLENDER_WORKBENCH"
except TypeError:
    pass
scene.display.shading.light = "STUDIO"
scene.display.shading.color_type = "SINGLE"
scene.display.shading.single_color = (0.75, 0.72, 0.68)
scene.render.resolution_x = 1000
scene.render.resolution_y = 1000
scene.render.film_transparent = False

# A 10 cm grid on two planes behind the model, and joint markers.
grid_mat = bpy.data.materials.new("grid")
def bar(loc, size):
    bpy.ops.mesh.primitive_cube_add(location=loc)
    o = bpy.context.active_object
    o.scale = (size[0] / 2, size[1] / 2, size[2] / 2)
    return o
for i in range(-11, 12):
    t = 0.004 if i % 5 else 0.010
    bar((i * 0.1, 1.2, 1.05), (t, 0.001, 2.2))     # front view: vertical lines (x)
    bar((1.2, i * 0.1, 1.05), (0.001, t, 2.2))     # side view: vertical lines (y)
for k in range(0, 22):
    t = 0.004 if k % 5 else 0.010
    bar((0.0, 1.2, k * 0.1), (2.2, 0.001, t))
    bar((1.2, 0.0, k * 0.1), (0.001, 2.2, t))

for name, p in joints.items():
    bpy.ops.mesh.primitive_uv_sphere_add(radius=0.018, location=p)
    dot = bpy.context.active_object
    dot.show_in_front = True
    m = bpy.data.materials.new("dot_" + name)
    m.diffuse_color = (1.0, 0.05, 0.05, 1.0)
    dot.data.materials.append(m)
    bpy.ops.object.text_add(location=(p[0], p[1], p[2] + 0.02))
    t = bpy.context.active_object
    t.data.body = name
    t.data.size = 0.035
    t.show_in_front = True
scene.display.shading.color_type = "MATERIAL"

cam_data = bpy.data.cameras.new("cam")
cam_data.type = "ORTHO"
cam_data.ortho_scale = float(argv[argv.index("--scale") + 1]) if "--scale" in argv else 2.2
cam = bpy.data.objects.new("cam", cam_data)
scene.collection.objects.link(cam)
scene.camera = cam

def shot(loc, rot, path):
    cam.location = loc
    cam.rotation_euler = rot
    scene.render.filepath = path
    bpy.ops.render.render(write_still=True)
    print("[hiss_views] wrote", path)

# Front: camera at -Y looking +Y. Side: camera at -X looking +X (the model's right side).
shot((0.0, -5.0, 1.05), (math.radians(90), 0.0, 0.0), prefix + "_front.png")
shot((-5.0, 0.0, 1.05), (math.radians(90), 0.0, math.radians(-90)), prefix + "_side.png")
