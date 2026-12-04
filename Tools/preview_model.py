"""
A quick look at a downloaded model, textured, framed to fit (2026-11-30).

    blender --background --python Tools/preview_model.py -- <model.glb> <out.png>

Imports the glb, measures it, and renders a front view and a three-quarter view side by side (1600 x 800, Eevee, its own
materials). Prints its size in metres, its vertex and triangle counts, whether it has an armature, and its materials
and image textures, so a model can be judged before importing it.
"""
import math
import os
import sys

import bpy
from mathutils import Vector

argv = sys.argv[sys.argv.index("--") + 1:]
src, out = os.path.abspath(argv[0]), os.path.abspath(argv[1])

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=src)

meshes = [o for o in bpy.context.scene.objects if o.type == "MESH"]
arms = [o for o in bpy.context.scene.objects if o.type == "ARMATURE"]
lo = Vector((1e9, 1e9, 1e9))
hi = Vector((-1e9, -1e9, -1e9))
verts = tris = 0
for o in meshes:
    for c in o.bound_box:
        w = o.matrix_world @ Vector(c)
        lo = Vector((min(lo[i], w[i]) for i in range(3)))
        hi = Vector((max(hi[i], w[i]) for i in range(3)))
    verts += len(o.data.vertices)
    tris += sum(len(p.vertices) - 2 for p in o.data.polygons)
size = hi - lo
centre = (lo + hi) / 2
print(f"[preview] size m: x {size.x:.2f}  y {size.y:.2f}  z {size.z:.2f}   verts {verts}  tris {tris}  armature: {bool(arms)}")
for m in bpy.data.materials:
    imgs = []
    if m.use_nodes:
        for n in m.node_tree.nodes:
            if n.type == "TEX_IMAGE" and n.image:
                imgs.append(f"{n.image.name} {n.image.size[0]}x{n.image.size[1]}")
    print(f"[preview] material {m.name}: {', '.join(imgs) or 'no textures'}")

scene = bpy.context.scene
for engine in ("BLENDER_EEVEE_NEXT", "BLENDER_EEVEE", "CYCLES"):
    try:
        scene.render.engine = engine
        break
    except TypeError:
        continue
scene.render.resolution_x = 800
scene.render.resolution_y = 800
world = bpy.data.worlds.new("W")
world.use_nodes = True
bg = next(n for n in world.node_tree.nodes if n.type == "BACKGROUND")
bg.inputs[0].default_value = (0.22, 0.22, 0.25, 1)
bg.inputs[1].default_value = 1.0
scene.world = world
sun = bpy.data.objects.new("Sun", bpy.data.lights.new("Sun", "SUN"))
sun.data.energy = 4.0
sun.rotation_euler = (math.radians(50), 0, math.radians(30))
scene.collection.objects.link(sun)

cam = bpy.data.objects.new("Cam", bpy.data.cameras.new("Cam"))
cam.data.lens = 50
scene.collection.objects.link(cam)
scene.camera = cam
radius = max(size.x, size.y, size.z) * 1.25


def shot(yaw_deg, path):
    yaw = math.radians(yaw_deg)
    d = radius * 2.2
    cam.location = centre + Vector((math.sin(yaw) * d, -math.cos(yaw) * d, size.z * 0.15))
    direction = centre - cam.location
    cam.rotation_euler = direction.to_track_quat("-Z", "Y").to_euler()
    scene.render.filepath = path
    bpy.ops.render.render(write_still=True)


base = os.path.splitext(out)[0]
shot(0, base + "_a.png")
shot(40, base + "_b.png")
try:
    from PIL import Image
    a, b = Image.open(base + "_a.png"), Image.open(base + "_b.png")
    c = Image.new("RGB", (1600, 800))
    c.paste(a, (0, 0))
    c.paste(b, (800, 0))
    c.save(out)
    os.remove(base + "_a.png")
    os.remove(base + "_b.png")
except Exception as e:  # PIL not in Blender's Python: keep the two files
    print(f"[preview] two files, not one: {e}")
print(f"[preview] wrote {out}")
