"""Finish a new crawler body after its two imports (2026-12-05, the Take 2 models from Zoe's Downloads).

A body made by Tools/newbody_chain.sh is imported twice, editor CLOSED:
  1. Tools/import_unified.py --src SourceArt/NewBodies/unified/SK_<Name>_New.fbx --dest /Game/DCC/Characters/New/<Name>
     (the skinned mesh on the shared crawler skeleton; the FBX road keeps only the colour map)
  2. Tools/import_glb_pbr.py --src <abs>/SourceArt/NewBodies/lite/<Name>.glb --dest /Game/DCC/Characters/New/<Name>/PBR
     (the same model, unskinned, through Unreal's glTF importer: every map, a proper material)
This script joins them: the skinned mesh wears the glTF material (repointed at the project's skeletal-safe master
M_GLTF_DCC), the leftovers from both imports are deleted, and textures are capped at 2048.

Gear sockets are not added here: UDCCOnboardingComponent::ApplyCrawlerLook calls DCCRivalLook::EnsureGearSockets, which
hangs the four sockets on any body that has none when it is first worn, copied from CJ's old mesh with the head one fitted
to the top of this body's head (the same code every forged rival uses).

    UnrealEditor-Cmd.exe <uproject> -run=pythonscript -script="<abs>/Tools/finish_new_body.py --name CJ" -unattended -nosplash -nullrhi
"""
import argparse
import shlex
import sys

import unreal

W = unreal.log_warning
MASTER = "/Game/DCC/Materials/Imported/M_GLTF_DCC"


def args():
    raw = sys.argv[1:]
    if len(raw) == 1 and " " in raw[0]:
        raw = shlex.split(raw[0], posix=False)
    ap = argparse.ArgumentParser()
    ap.add_argument("--name", required=True)
    return ap.parse_args([a.strip('"') for a in raw])


def main():
    a = args()
    lib = unreal.EditorAssetLibrary
    mel = unreal.MaterialEditingLibrary
    root = f"/Game/DCC/Characters/New/{a.name}"
    mesh = lib.load_asset(f"{root}/SK_{a.name}_New")
    if not isinstance(mesh, unreal.SkeletalMesh):
        unreal.log_error(f"[finish] no skinned mesh at {root}/SK_{a.name}_New")
        return
    pbr = [lib.load_asset(p) for p in lib.list_assets(f"{root}/PBR", recursive=True, include_folder=False)]
    inst = [x for x in pbr if isinstance(x, unreal.MaterialInstanceConstant)]
    if not inst:
        unreal.log_error(f"[finish] no glTF material under {root}/PBR")
        return
    mat = inst[0]
    master = lib.load_asset(MASTER)
    parent = mat.get_editor_property("parent")
    if master and parent and not parent.get_path_name().startswith("/Game/"):
        mel.set_material_instance_parent(mat, master)
        W(f"[finish] {mat.get_name()} now uses {MASTER}")
    for x in pbr:
        if isinstance(x, unreal.Texture2D):
            x.set_editor_property("max_texture_size", 2048)
            lib.save_loaded_asset(x, only_if_is_dirty=False)
    lib.save_loaded_asset(mat, only_if_is_dirty=False)

    slots = list(mesh.get_editor_property("materials"))
    for s in slots:
        s.set_editor_property("material_interface", mat)
    mesh.set_editor_property("materials", slots)

    lib.save_loaded_asset(mesh, only_if_is_dirty=False)
    W(f"[finish] {mesh.get_path_name()}: {len(slots)} material slot(s) -> {mat.get_name()}")

    # Leftovers: the FBX road's own material and textures beside the mesh, and the unskinned copy of the model.
    for p in lib.list_assets(root, recursive=False, include_folder=False):
        x = lib.load_asset(p)
        if isinstance(x, (unreal.Material, unreal.Texture2D)):
            lib.delete_asset(p)
            W(f"[finish] removed {p}")
    for x in pbr:
        if isinstance(x, unreal.StaticMesh):
            path = x.get_path_name().split(".")[0]
            lib.delete_asset(path)
            W(f"[finish] removed the unskinned copy {path}")


main()
