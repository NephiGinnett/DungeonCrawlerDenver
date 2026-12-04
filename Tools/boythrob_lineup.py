"""A lineup of the six Boythrob skins on a dark stage with coloured lights (2026-12-02): a first still, before any rigging.

    blender --background --python Tools/boythrob_lineup.py -- <lite_dir> <out.png> [--venue <venue.glb>]

--venue puts them on the stage of "Venue Stage for Great Events" (Fab, SourceArt/Boythrob/venue/venue.glb): the raised stage is at
y 0..9, x -15..15, z 0.8; the audience is at -y.

Reads <lite_dir>/<Name>.glb (Tools/decimate_glb.py output, T-pose, ~1.9 m). Places the six in an arc, Zoe centre, each turned a
little toward the camera, on a reflective floor under spot and rim lights. Renders with EEVEE (falls back to Workbench).
"""
import bpy
import math
import sys
from mathutils import Vector

argv = sys.argv[sys.argv.index("--") + 1:]
lite, out = argv[0], argv[1]
ORDER = ["Marcel", "Kyle", "Zoe", "Scott", "Vaughn", "CJ"]   # Zoe and Scott in the middle; the outer two frame the shot
bpy.ops.wm.read_factory_settings(use_empty=True)
sc = bpy.context.scene
venue = argv[argv.index("--venue") + 1] if "--venue" in argv else None
OFF = Vector((0.0, 3.5, 0.8)) if venue else Vector((0.0, 0.0, 0.0))
if venue:
    bpy.ops.import_scene.gltf(filepath=venue)

xs = [-4.9, -2.95, -0.98, 0.98, 2.95, 4.9]  # a T-pose is 1.9 m across: spaced so the arms do not overlap
rim_cols = [(1.0, 0.2, 0.6), (0.2, 0.6, 1.0), (1.0, 0.8, 0.3), (0.5, 0.2, 1.0), (0.2, 1.0, 0.8), (1.0, 0.4, 0.2)]
for i, name in enumerate(ORDER):
    before = set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=f"{lite}/{name}.glb")
    new = [o for o in bpy.data.objects if o not in before]
    root = bpy.data.objects.new(name + "_root", None)
    sc.collection.objects.link(root)
    for o in new:
        if o.parent is None:
            o.parent = root
    pts = [o.matrix_world @ v.co for o in new if o.type == "MESH" for v in o.data.vertices]
    lo = min(p.z for p in pts)
    root.location = Vector((xs[i], 0.0, -lo)) + OFF
    root.rotation_euler[2] = math.radians({0: 14, 1: 8, 2: 0, 3: 0, 4: -8, 5: -14}[i])
    # Each one gets a back light in their own colour.
    ld = bpy.data.lights.new(name + "_rim", "SPOT")
    ld.energy = 2500
    ld.spot_size = math.radians(55)
    ld.color = rim_cols[i]
    lo_obj = bpy.data.objects.new(name + "_rim", ld)
    sc.collection.objects.link(lo_obj)
    lo_obj.location = (xs[i] + (0.9 if i < 3 else -0.9), 2.6 + OFF.y, 2.4 + OFF.z)
    lo_obj.rotation_euler = (math.radians(65), 0, math.radians(180 + (-12 if i < 3 else 12)))

if not venue:
    # The stage: a dark glossy floor, a back wall of light bars.
    bpy.ops.mesh.primitive_plane_add(size=30, location=(0, 0, 0))
    floor = bpy.context.active_object
    fm = bpy.data.materials.new("floor")
    fm.use_nodes = True
    b = next(n for n in fm.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
    b.inputs["Base Color"].default_value = (0.02, 0.02, 0.035, 1)
    b.inputs["Roughness"].default_value = 0.18
    b.inputs["Metallic"].default_value = 0.6
    floor.data.materials.append(fm)
    for k in range(9):
        bpy.ops.mesh.primitive_cube_add(size=1, location=(-8.0 + k * 2.0, 5.5, 2.2))
        bar = bpy.context.active_object
        bar.scale = (0.12, 0.12, 2.0 + (k % 3) * 0.7)
        bm = bpy.data.materials.new("bar%d" % k)
        bm.use_nodes = True
        e = next(n for n in bm.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
        c = rim_cols[k % 6]
        e.inputs["Emission Color"].default_value = (c[0], c[1], c[2], 1)
        e.inputs["Emission Strength"].default_value = 6.0
        bar.data.materials.append(bm)

key = bpy.data.lights.new("key", "AREA")
key.energy = 900
key.size = 6
ko = bpy.data.objects.new("key", key)
sc.collection.objects.link(ko)
ko.location = (0, -4.5 + OFF.y, 4.5 + OFF.z)
ko.rotation_euler = (math.radians(60), 0, 0)

cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
cam.data.lens = 28
sc.collection.objects.link(cam)
sc.camera = cam
cam.location = (0, -9.5 + OFF.y - (3.0 if venue else 0.0), 1.5 + OFF.z + (0.3 if venue else 0.0))
cam.rotation_euler = (math.radians(88), 0, 0)

sc.render.resolution_x, sc.render.resolution_y = 1920, 1080
sc.render.filepath = out
sc.world = bpy.data.worlds.new("w")
sc.world.use_nodes = True
sc.world.node_tree.nodes["Background"].inputs[0].default_value = (0.01, 0.008, 0.02, 1)
for eng in ("BLENDER_EEVEE_NEXT", "BLENDER_EEVEE", "BLENDER_WORKBENCH"):
    try:
        sc.render.engine = eng
        break
    except TypeError:
        continue
print("[lineup] engine", sc.render.engine)
bpy.ops.render.render(write_still=True)
print("[lineup] wrote", out)
