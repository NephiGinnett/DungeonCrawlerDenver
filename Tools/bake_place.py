"""
Bakes a code-built place (Fort Tiner, the Safe Room, a mine level...) into the Playground as real actors (2026-12-06).

Places like Fort Tiner exist only while a game runs: ADCCArcadeArena builds them from code. This copies one into
/Game/DCC/Playground/Lvl_Playground so it can be walked, looked at and noted in the editor without playing.

Run inside the editor, in two steps:

  1. Play (PIE), go to the place (F2 > Fort Tiner), stand in the middle of it, then:
         exec(open(r"<project>/Tools/bake_place.py").read()); grab("FortTiner", radius_m=35)
     writes Saved/Playground/FortTiner.json: every mesh, light, effect and sign within the radius, with its spot in the
     game world.
  2. Stop playing, then:
         exec(open(r"<project>/Tools/bake_place.py").read()); place("FortTiner")
     builds it west of the Build Pad in the Outliner folder Places/FortTiner. Colours become material instances under
     /Game/DCC/Playground/Baked/FortTiner. Placing again replaces that folder.

Each baked actor keeps its game-world location as an actor tag ("Game x y z") and in its label, so a note like
"move the well 3 m left" maps straight back to the code that builds it.
"""
import json
import os

import unreal

ROOT = r"C:/Users/kmett/Documents/Unreal Projects/DungeonCrawlerDenver"
OUT = os.path.join(ROOT, "Saved", "Playground")
LEVEL = "/Game/DCC/Playground/Lvl_Playground"
PLACES_ORIGIN = unreal.Vector(-9000.0, 0.0, 0.0)   # where the first place's middle lands
PLACE_SPACING = 9000.0                              # each further place 90 m further south


def _path(obj):
    return obj.get_path_name() if obj else ""


def _vec(v):
    return [round(v.x, 1), round(v.y, 1), round(v.z, 1)]


def _scale(v):
    return [round(v.x, 5), round(v.y, 5), round(v.z, 5)]   # thin slabs are a few hundredths of a unit thick


def _rot(r):
    return [round(r.pitch, 2), round(r.yaw, 2), round(r.roll, 2)]


def _material(m):
    """A material as data: a plain asset path, or a dynamic instance's parent plus the values set on it."""
    if not m:
        return None
    if isinstance(m, unreal.MaterialInstanceDynamic) or "Transient" in _path(m.get_outer()):
        parent = m.get_editor_property("parent")
        vecs = {str(v.parameter_info.name): [v.parameter_value.r, v.parameter_value.g, v.parameter_value.b, v.parameter_value.a]
                for v in m.get_editor_property("vector_parameter_values")}
        scalars = {str(s.parameter_info.name): s.parameter_value for s in m.get_editor_property("scalar_parameter_values")}
        textures = {str(t.parameter_info.name): _path(t.parameter_value) for t in m.get_editor_property("texture_parameter_values")}
        return {"parent": _path(parent), "vector": vecs, "scalar": scalars, "texture": textures}
    return _path(m)


def grab(name, radius_m=35.0, centre=None):
    """centre: [x, y, z] in the game world; by default the player's feet."""
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
    if not world:
        raise RuntimeError("Not playing: press Play and go to the place first.")
    me = unreal.GameplayStatics.get_player_pawn(world, 0)
    centre = unreal.Vector(*centre) if centre else me.get_actor_location() - unreal.Vector(0, 0, 90)
    r2 = (radius_m * 100.0) ** 2
    items = []

    def near(loc):
        d = loc - centre
        return d.x * d.x + d.y * d.y <= r2

    for actor in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor):
        if actor == me or actor.get_owner() == me:
            continue
        owner_label = actor.get_class().get_name()
        for c in actor.get_components_by_class(unreal.SceneComponent):
            if not c.is_visible():
                continue
            t = c.get_world_transform()
            item = None
            if isinstance(c, unreal.InstancedStaticMeshComponent):
                mesh = c.get_editor_property("static_mesh")
                for i in range(c.get_instance_count()):
                    it = c.get_instance_transform(i, True)
                    it = it[1] if isinstance(it, tuple) else it
                    if near(it.translation):
                        items.append({"kind": "mesh", "mesh": _path(mesh), "loc": _vec(it.translation),
                                      "rot": _rot(it.rotation.rotator()), "scale": _scale(it.scale3d),
                                      "materials": [_material(m) for m in c.get_materials()], "from": owner_label})
                continue
            if not near(t.translation):
                continue
            if isinstance(c, unreal.StaticMeshComponent):
                mesh = c.get_editor_property("static_mesh")
                if mesh:
                    item = {"kind": "mesh", "mesh": _path(mesh), "materials": [_material(m) for m in c.get_materials()]}
            elif isinstance(c, unreal.SkeletalMeshComponent):
                mesh = c.get_editor_property("skeletal_mesh_asset") if hasattr(c, "skeletal_mesh_asset") else c.get_skeletal_mesh_asset()
                if mesh:
                    item = {"kind": "skel", "mesh": _path(mesh), "materials": [_material(m) for m in c.get_materials()]}
            elif isinstance(c, unreal.PointLightComponent):
                col = c.get_editor_property("light_color")
                item = {"kind": "light", "intensity": c.get_editor_property("intensity"),
                        "colour": [col.r, col.g, col.b], "radius": c.get_editor_property("attenuation_radius")}
            elif isinstance(c, unreal.NiagaraComponent):
                asset = c.get_asset()
                if asset:
                    item = {"kind": "fx", "system": _path(asset)}
            elif isinstance(c, unreal.TextRenderComponent):
                col = c.get_editor_property("text_render_color")
                item = {"kind": "text", "text": str(c.get_editor_property("text")),
                        "size": c.get_editor_property("world_size"), "colour": [col.r, col.g, col.b]}
            if item:
                item.update({"loc": _vec(t.translation), "rot": _rot(t.rotation.rotator()), "scale": _scale(t.scale3d),
                             "from": owner_label})
                items.append(item)
    # Passing monsters, allies and summons are not the place.
    items = [i for i in items if not i["from"].startswith(("DCCEnemyCharacter", "DCCAlly"))]
    os.makedirs(OUT, exist_ok=True)
    path = os.path.join(OUT, f"{name}.json")
    with open(path, "w", encoding="utf-8") as f:
        json.dump({"place": name, "centre": _vec(centre), "radius_m": radius_m, "items": items}, f, indent=1)
    unreal.log(f"[Playground] grabbed {len(items)} things for {name} -> {path}")
    return len(items)


_mic_cache = {}


def _make_mic(place, m):
    """A saved material instance for a dynamic one, one per distinct parent + values."""
    key = json.dumps(m, sort_keys=True)
    if key in _mic_cache:
        return _mic_cache[key]
    parent = unreal.load_asset(m["parent"]) if m.get("parent") else None
    if not parent:
        return None
    folder = f"/Game/DCC/Playground/Baked/{place}/Materials"
    name = f"MI_{place}_{len(_mic_cache):03d}"
    if unreal.EditorAssetLibrary.does_asset_exist(f"{folder}/{name}"):
        unreal.EditorAssetLibrary.delete_asset(f"{folder}/{name}")
    mic = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, unreal.MaterialInstanceConstant,
                                                                  unreal.MaterialInstanceConstantFactoryNew())
    lib = unreal.MaterialEditingLibrary
    lib.set_material_instance_parent(mic, parent)
    for k, v in m.get("vector", {}).items():
        lib.set_material_instance_vector_parameter_value(mic, k, unreal.LinearColor(*v))
    for k, v in m.get("scalar", {}).items():
        lib.set_material_instance_scalar_parameter_value(mic, k, v)
    for k, v in m.get("texture", {}).items():
        tex = unreal.load_asset(v) if v else None
        if tex:
            lib.set_material_instance_texture_parameter_value(mic, k, tex)
    _mic_cache[key] = mic
    return mic


def _apply_materials(place, comp, materials):
    for i, m in enumerate(materials or []):
        mat = None
        if isinstance(m, str) and m:
            mat = unreal.load_asset(m)
        elif isinstance(m, dict):
            mat = _make_mic(place, m)
        if mat:
            comp.set_material(i, mat)


def place(name, slot=0):
    with open(os.path.join(OUT, f"{name}.json"), encoding="utf-8") as f:
        data = json.load(f)
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if not levels.get_current_level() or LEVEL not in _path(levels.get_current_level()):
        levels.load_level(LEVEL)
    folder = f"Places/{name}"
    for a in actors.get_all_level_actors():
        if str(a.get_folder_path()).startswith(folder):
            actors.destroy_actor(a)
    _mic_cache.clear()
    c = unreal.Vector(*data["centre"])
    origin = PLACES_ORIGIN + unreal.Vector(0, -PLACE_SPACING * slot, 0)
    made = 0
    with unreal.ScopedSlowTask(len(data["items"]), f"Placing {name}") as task:
        task.make_dialog(True)
        for it in data["items"]:
            task.enter_progress_frame(1)
            g = unreal.Vector(*it["loc"])
            loc = origin + (g - c)
            rot = unreal.Rotator(pitch=it["rot"][0], yaw=it["rot"][1], roll=it["rot"][2])
            scale = unreal.Vector(*it["scale"])
            kind = it["kind"]
            a = None
            if kind == "mesh":
                mesh = unreal.load_asset(it["mesh"])
                if not mesh:
                    continue
                a = actors.spawn_actor_from_class(unreal.StaticMeshActor, loc, rot)
                a.static_mesh_component.set_static_mesh(mesh)
                _apply_materials(name, a.static_mesh_component, it.get("materials"))
                label = mesh.get_name()
            elif kind == "skel":
                mesh = unreal.load_asset(it["mesh"])
                if not mesh:
                    continue
                a = actors.spawn_actor_from_class(unreal.SkeletalMeshActor, loc, rot)
                a.skeletal_mesh_component.set_skeletal_mesh_asset(mesh)
                _apply_materials(name, a.skeletal_mesh_component, it.get("materials"))
                label = f"{it['from']} {mesh.get_name()}"
            elif kind == "light":
                a = actors.spawn_actor_from_class(unreal.PointLight, loc, rot)
                lc = a.point_light_component
                lc.set_intensity(it["intensity"])
                lc.set_light_color(unreal.LinearColor(*it["colour"], 1.0))
                lc.set_attenuation_radius(it["radius"])
                label = "Light"
            elif kind == "fx":
                sysasset = unreal.load_asset(it["system"])
                if not sysasset:
                    continue
                a = actors.spawn_actor_from_class(unreal.NiagaraActor, loc, rot)
                a.niagara_component.set_asset(sysasset)
                label = f"FX {sysasset.get_name()}"
            elif kind == "text":
                a = actors.spawn_actor_from_class(unreal.TextRenderActor, loc, rot)
                a.text_render.set_text(it["text"])
                a.text_render.set_world_size(it["size"])
                a.text_render.set_text_render_color(unreal.Color(*[int(v) for v in it["colour"]], 255))
                label = f"Sign {it['text'][:30]}"
            if not a:
                continue
            a.set_actor_scale3d(scale)
            a.set_folder_path(f"{folder}/{it['from']}")
            a.set_actor_label(f"{label} @ {int(g.x)} {int(g.y)} {int(g.z)}")
            a.tags = [unreal.Name(f"Game {int(g.x)} {int(g.y)} {int(g.z)}")]
            made += 1
    # A grid floor under it, a little below its own ground (the game's valley floor is too big to copy).
    span = data["radius_m"] * 200.0 + 2000.0
    ground = actors.spawn_actor_from_class(unreal.StaticMeshActor, origin + unreal.Vector(0, 0, -3), unreal.Rotator(0, 0, 0))
    ground.static_mesh_component.set_static_mesh(unreal.load_asset("/Engine/BasicShapes/Plane.Plane"))
    ground.static_mesh_component.set_material(0, unreal.load_asset("/Game/LevelPrototyping/Materials/MI_PrototypeGrid_Gray.MI_PrototypeGrid_Gray"))
    ground.set_actor_scale3d(unreal.Vector(span / 100.0, span / 100.0, 1))
    ground.set_folder_path(folder)
    ground.set_actor_label(f"{name} ground")
    sign = actors.spawn_actor_from_class(unreal.TextRenderActor, origin + unreal.Vector(-span / 2 - 200, 0, 40), unreal.Rotator(0, 180, 0))
    sign.text_render.set_text(name.upper())
    sign.text_render.set_world_size(300)
    sign.text_render.set_text_render_color(unreal.Color(242, 163, 58, 255))
    sign.text_render.set_horizontal_alignment(unreal.HorizTextAligment.EHTA_CENTER)
    sign.set_folder_path(folder)
    sign.set_actor_label(f"Sign {name}")
    unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
    unreal.log(f"[Playground] placed {made} things for {name}")
    return made
