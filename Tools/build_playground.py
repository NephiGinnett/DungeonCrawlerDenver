"""
The Playground (2026-12-06): an editor level for looking at our art and building from it.

Run INSIDE the editor (MCP ProgrammaticToolset, or Tools > Execute Python Script):

    exec(open(r"<project>/Tools/build_playground.py").read()); build()

Makes /Game/DCC/Playground/Lvl_Playground (a plain, non World Partition level, so DCCSets can load anything built in
it into a game) with:
  - the BUILD PAD at the origin: a 40 m grid floor to kitbash on, and a PlayerStart;
  - the GALLERY to the east: every mesh in SourceArt/Kits/<Pack>.json standing on the floor with its name under it,
    one band per pack, sorted floors -> walls -> doors -> pillars -> props -> big. Each pack is its own Outliner
    folder (Gallery/<Pack>), so its eye icon hides the whole pack;
  - PLACES to the west, filled by Tools/bake_place.py (Fort Tiner first): the code-built places as real actors.

Rebuilding replaces the level's Gallery folder only; the Build Pad and anything Zoe made are left alone.
"""
import json
import math
import os

import unreal

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))) if "__file__" in globals() else \
    r"C:/Users/kmett/Documents/Unreal Projects/DungeonCrawlerDenver"
KITS = os.path.join(ROOT, "SourceArt", "Kits")
LEVEL = "/Game/DCC/Playground/Lvl_Playground"
GRID = "/Game/LevelPrototyping/Materials/MI_PrototypeGrid_Gray.MI_PrototypeGrid_Gray"
PLANE = "/Engine/BasicShapes/Plane.Plane"

GALLERY_X = 4000.0          # the gallery starts 40 m east of the pad
BAND_WIDTH = 30000.0        # a pack block is about square, but never wider than 300 m
GAP = 150.0                 # between meshes
LABEL_SIZE = 22.0
widest = [0.0]
ROLE_ORDER = {"floor": 0, "wall": 1, "door": 2, "pillar": 3, "prop": 4, "big": 5}

actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)


def open_or_make_level():
    if unreal.EditorAssetLibrary.does_asset_exist(LEVEL):
        levels.load_level(LEVEL)
        return False
    levels.new_level(LEVEL)
    return True


def spawn(cls, loc, rot=unreal.Rotator(0, 0, 0), label=None, folder=None):
    a = actors.spawn_actor_from_class(cls, loc, rot)
    if label:
        a.set_actor_label(label)
    if folder:
        a.set_folder_path(folder)
    return a


def mesh_actor(mesh, loc, rot=unreal.Rotator(0, 0, 0), scale=unreal.Vector(1, 1, 1), label=None, folder=None):
    a = spawn(unreal.StaticMeshActor, loc, rot, label, folder)
    a.static_mesh_component.set_static_mesh(mesh)
    a.set_actor_scale3d(scale)
    return a


def text(words, loc, size=LABEL_SIZE, yaw=180.0, colour=unreal.Color(235, 235, 235, 255), folder=None, label=None):
    """Upright text facing west (-X), the way the gallery is walked."""
    a = spawn(unreal.TextRenderActor, loc, unreal.Rotator(0, 0, yaw), label or f"Label {words[:40]}", folder)
    t = a.text_render
    t.set_text(words)
    t.set_world_size(size)
    t.set_text_render_color(colour)
    t.set_horizontal_alignment(unreal.HorizTextAligment.EHTA_CENTER)
    for b in a.get_components_by_class(unreal.BillboardComponent):   # the editor's text icon would hide the words
        b.set_editor_property("visible", False)
    return a


def make_scenery(folder="Playground/Sky"):
    spawn(unreal.SkyAtmosphere, unreal.Vector(0, 0, 0), label="Sky Atmosphere", folder=folder)
    sun = spawn(unreal.DirectionalLight, unreal.Vector(0, 0, 2000), unreal.Rotator(0, -42, 35), "Sun", folder)
    sun.light_component.set_editor_property("atmosphere_sun_light", True)
    sun.light_component.set_intensity(8.0)
    sky = spawn(unreal.SkyLight, unreal.Vector(0, 0, 1000), label="Sky Light", folder=folder)
    sky.light_component.set_editor_property("real_time_capture", True)
    sky.light_component.set_editor_property("source_type", unreal.SkyLightSourceType.SLS_CAPTURED_SCENE)
    spawn(unreal.ExponentialHeightFog, unreal.Vector(0, 0, 0), label="Fog", folder=folder)
    spawn(unreal.PlayerStart, unreal.Vector(-1200, 0, 120), label="Player Start", folder="Playground")


def floor(centre, size_x, size_y, label, folder):
    plane = unreal.load_asset(PLANE)
    grid = unreal.load_asset(GRID)
    a = mesh_actor(plane, unreal.Vector(centre[0], centre[1], 0), scale=unreal.Vector(size_x / 100.0, size_y / 100.0, 1),
                   label=label, folder=folder)
    a.static_mesh_component.set_material(0, grid)
    return a


def clear_folder(prefix):
    gone = 0
    for a in actors.get_all_level_actors():
        if str(a.get_folder_path()).startswith(prefix):
            actors.destroy_actor(a)
            gone += 1
    return gone


def load_packs():
    packs = []
    for name in sorted(os.listdir(KITS)):
        if not name.endswith(".json"):
            continue
        with open(os.path.join(KITS, name), encoding="utf-8") as f:
            data = json.load(f)
        meshes = [m for m in data.get("meshes", []) if m.get("size")]
        if meshes:
            meshes.sort(key=lambda m: (ROLE_ORDER.get(m.get("role"), 9), -m["size"][0] * m["size"][1], m["name"]))
            packs.append((data["pack"], meshes))
    return packs


def place_on_floor(mesh, cx, cy):
    """Stands a mesh with its bounds centred on (cx, cy) and its bottom on z = 0."""
    b = mesh.get_bounds()
    o, e = b.origin, b.box_extent
    return unreal.Vector(cx - o.x, cy - o.y, -(o.z - e.z))


GIANT = 6000.0      # wider than 60 m: a landscape piece (mountains, cliffs), kept in its own field


def plan_block(meshes):
    """One pack's own layout, from the catalogue sizes: [(mesh, cx, cy)], its depth (X) and width (Y)."""
    area = sum((max(m["size"][0], 60.0) + GAP) * (max(m["size"][1], 60.0) + GAP) for m in meshes)
    width = min(BAND_WIDTH, max(2500.0, math.sqrt(area) * 1.15))
    spots, row_x, row_depth, y = [], 0.0, 0.0, 0.0
    for m in meshes:
        sx, sy = max(m["size"][0], 60.0), max(m["size"][1], 60.0)
        if y + sy > width and y > 0:
            row_x += row_depth + GAP + 120
            row_depth, y = 0.0, 0.0
        spots.append((m, row_x + sx / 2, y + sy / 2, row_x))
        y += sy + GAP
        row_depth = max(row_depth, sx)
    used_y = max((cy + max(m["size"][1], 60.0) / 2 for m, _, cy, _ in spots), default=0.0)
    return spots, row_x + row_depth, used_y


def build_gallery(only=None):
    """Lays every catalogued pack out east of the pad, packs side by side in a grid. Returns the gallery's bounds."""
    blocks, giants = [], []
    for pack, meshes in load_packs():
        if only and pack not in only:
            continue
        small = [m for m in meshes if max(m["size"][0], m["size"][1]) <= GIANT]
        giants += [(pack, m) for m in meshes if max(m["size"][0], m["size"][1]) > GIANT]
        if small:
            spots, depth, width = plan_block(small)
            blocks.append((pack, spots, depth, width))
    # Packs in rows along Y, rows stacked east, about as wide as the whole is deep.
    total = sum((d + 1500) * (w + 1500) for _, _, d, w in blocks)
    row_width = max(12000.0, math.sqrt(total) * 1.1)
    origins, x, y, depth = [], GALLERY_X, 0.0, 0.0
    for pack, spots, d, w in blocks:
        if y + w > row_width and y > 0:
            x += depth + 1500
            y, depth = 0.0, 0.0
        origins.append((x, y))
        y += w + 1500
        depth = max(depth, d)
    far_x = x + depth
    widest[0] = max([o[1] + b[3] for o, b in zip(origins, blocks)] + [row_width])

    placed = 0
    with unreal.ScopedSlowTask(sum(len(b[1]) for b in blocks) + len(giants), "Building the Playground gallery") as task:
        task.make_dialog(True)
        for (pack, spots, d, w), (ox, oy) in zip(blocks, origins):
            folder = f"Gallery/{pack}"
            text(pack.replace("_", " ").upper(), unreal.Vector(ox - 250, oy + w / 2, 30), size=170,
                 colour=unreal.Color(242, 163, 58, 255), folder=folder, label=f"Sign {pack}")
            role_shown = None
            for m, cx, cy, row_x in spots:
                if task.should_cancel():
                    return far_x
                task.enter_progress_frame(1, f"{pack}: {m['name']}")
                mesh = unreal.load_asset(m["path"])
                if not mesh:
                    continue
                mesh_actor(mesh, place_on_floor(mesh, ox + cx, oy + cy), label=m["name"], folder=folder)
                text(m["name"], unreal.Vector(ox + row_x - 30, oy + cy, 8), folder=folder + "/Labels", label=f"Label {m['name']}")
                if m.get("role") != role_shown:
                    role_shown = m.get("role")
                    text((role_shown or "other").upper(), unreal.Vector(ox + row_x - 30, oy + cy, 60), size=40,
                         colour=unreal.Color(120, 200, 255, 255), folder=folder + "/Labels", label=f"Role {pack} {role_shown}")
                placed += 1
        # The landscape pieces, in one line past the far end, each with its pack in the label.
        gx, gy = far_x + 6000, 0.0
        if giants:
            text("LANDSCAPE PIECES", unreal.Vector(gx - 400, 3000, 30), size=400, colour=unreal.Color(242, 163, 58, 255),
                 folder="Gallery/Landscape", label="Sign Landscape")
        for pack, m in giants:
            task.enter_progress_frame(1, f"{pack}: {m['name']}")
            mesh = unreal.load_asset(m["path"])
            if not mesh:
                continue
            sy = m["size"][1]
            mesh_actor(mesh, place_on_floor(mesh, gx + m["size"][0] / 2, gy + sy / 2), label=m["name"], folder="Gallery/Landscape")
            text(f"{m['name']}  ({pack})", unreal.Vector(gx - 60, gy + sy / 2, 20), size=120, folder="Gallery/Landscape",
                 label=f"Label {m['name']}")
            gy += sy + 3000
            placed += 1
    unreal.log(f"[Playground] gallery: {placed} meshes ({len(giants)} landscape pieces)")
    return far_x


def build(only=None):
    fresh = open_or_make_level()
    if fresh:
        make_scenery()
        floor((0, 0), 4000, 4000, "Build Pad", "Playground")
        text("BUILD PAD", unreal.Vector(-2050, 0, 30), size=120, colour=unreal.Color(242, 163, 58, 255),
             folder="Playground", label="Sign Build Pad")
    gone = clear_folder("Gallery")
    far = build_gallery(only)
    floor(((GALLERY_X - 1500 + far + 1500) / 2, widest[0] / 2), far - GALLERY_X + 3000, widest[0] + 3000, "Gallery Floor", "Gallery")
    unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
    unreal.log(f"[Playground] built (removed {gone} old gallery actors)")
