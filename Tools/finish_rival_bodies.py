"""Give each forged rival body its textures and materials (2026-11-29).

The FBX trip keeps no texture links (see CLAUDE.md), so after Tools/import_unified.py the bodies draw as plain white.
This is the commandlet version of the texture half of Tools/import_npcs.py: it reads SourceArt/Rivals/fbx/npcs.json,
shrinks each slot's diffuse to 1024 px, imports it, makes a material instance of the NPC master (M_NPCPart: texture colour,
alpha as an opacity mask for hair, lashes and brows, two-sided), and points the mesh's slots at those instances.

Run with the editor CLOSED, absolute script path:
  UnrealEditor-Cmd.exe <uproject> -run=pythonscript -script=<abs>/Tools/finish_rival_bodies.py -unattended -nosplash -nullrhi

Textures are shrunk first by Tools/rival_textures_prep.py (plain Python with Pillow; Unreal's own Python has none).
"""
import json
import os
import re

import unreal

W = unreal.log_warning
PROJECT = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
MASTER = "/Game/DCC/Characters/NPCs/Materials/M_NPCPart"
# DCC_NPC_SET=town finishes the Forge townsfolk (SourceArt/Townsfolk/cast.json -> /Game/DCC/Characters/Townsfolk/<folder>/SK_Town_<seed>),
# whose bodies drew white skinned in Fort Tiner (2026-11-30). Default: the rivals.
TOWN = os.environ.get("DCC_NPC_SET") == "town"
SET = "Townsfolk" if TOWN else "Rivals"
TOWN_FOLDERS = {"Shopkeeper": "Merchant"}


def where(person):
    seed = person["seed"]
    if TOWN:
        folder = "/Game/DCC/Characters/Townsfolk/" + TOWN_FOLDERS.get(person.get("id", ""), person.get("id", ""))
        return folder, f"{folder}/SK_Town_{seed}"
    return f"/Game/DCC/Characters/Rivals/R{seed}", f"/Game/DCC/Characters/Rivals/R{seed}/SK_Rival_{seed}"


def safe(s):
    return re.sub(r"[^A-Za-z0-9]+", "_", s).strip("_")


def main():
    master = unreal.load_asset(MASTER)
    if not master:
        W("[rivaltex] the NPC master material is missing")
        return
    people = json.load(open(PROJECT + f"SourceArt/{SET}/fbx/npcs.json", encoding="utf-8"))
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    for person in people:
        seed = person["seed"]
        folder, mesh_path = where(person)
        mesh = unreal.load_asset(mesh_path)
        if not mesh:
            W(f"[rivaltex] no mesh for {seed}")
            continue
        mats = list(mesh.get_editor_property("materials"))
        for i, slot in enumerate(mats):
            slot_name = str(slot.get_editor_property("material_slot_name"))
            key = next((k for k in person["materials"] if safe(k) == safe(slot_name)), None)
            src = person["materials"].get(key) if key else None
            stem = safe(os.path.splitext(os.path.basename(src))[0]) if src else None
            png = f"{PROJECT}SourceArt/{SET}/tex/{stem}.png" if stem else None
            if not png or not os.path.exists(png):
                W(f"[rivaltex] {seed}: no texture for slot {slot_name} ({key})")
                continue
            tex_path = f"{folder}/Textures/{stem}"
            if not unreal.EditorAssetLibrary.does_asset_exist(tex_path):
                task = unreal.AssetImportTask()
                task.filename = png
                task.destination_path = f"{folder}/Textures"
                task.destination_name = stem
                task.automated = True
                task.replace_existing = True
                task.save = True
                tools.import_asset_tasks([task])
            tex = unreal.load_asset(tex_path)
            mic_path = f"{folder}/Materials/MI_{stem}"
            mic = unreal.load_asset(mic_path) if unreal.EditorAssetLibrary.does_asset_exist(mic_path) else None
            if not mic:
                mic = tools.create_asset(f"MI_{stem}", f"{folder}/Materials", unreal.MaterialInstanceConstant,
                                         unreal.MaterialInstanceConstantFactoryNew())
                mic.set_editor_property("parent", master)
            unreal.MaterialEditingLibrary.set_material_instance_texture_parameter_value(mic, "BaseColor", tex)
            unreal.EditorAssetLibrary.save_loaded_asset(mic, only_if_is_dirty=False)
            slot.set_editor_property("material_interface", mic)
            mats[i] = slot
            W(f"[rivaltex] {seed}: {slot_name} <- {stem}")
        mesh.set_editor_property("materials", mats)
        unreal.EditorAssetLibrary.save_loaded_asset(mesh, only_if_is_dirty=False)
    W("[rivaltex] done")


main()
