"""Import damage-skin digits made by Tools/cut_damage_digits.py as UI textures (2026-12-05).

Editor CLOSED (a commandlet; it saves what it makes):

    "D:/UE/UE_5.8/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "<project>.uproject" -run=pythonscript
        -script="Tools/import_damage_digits.py OreVein" -unattended -nosplash -nullrhi

SourceArt/DamageSkins/<Theme>/ui/T_<Theme>_<n>.png -> /Game/DCC/UI/DamageDigits/<Theme>/T_<Theme>_<n>, and the crit
burst and the entrance pictures (SourceArt/DamageSkins/ui_burst/T_Damage*.png) -> /Game/DCC/UI/DamageDigits/. Re-running
replaces them. The game finds a theme by that folder name (DCCDamageSkins.cpp, FSkin::Digits).
"""
import os
import sys

import unreal

DEST = "/Game/DCC/UI/DamageDigits"


def import_png(path, dest_folder, name):
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", path)
    task.set_editor_property("destination_path", dest_folder)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("automated", True)
    task.set_editor_property("save", False)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    tex = unreal.load_asset(f"{dest_folder}/{name}.{name}")
    if not tex:
        unreal.log_error(f"[import_damage_digits] {path} did not import")
        return False
    # Drawn on the HUD canvas: no mips, no streaming, UI compression keeps the soft rim clean.
    tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    tex.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
    tex.set_editor_property("never_stream", True)
    tex.set_editor_property("srgb", True)
    unreal.EditorAssetLibrary.save_asset(tex.get_path_name(), only_if_is_dirty=False)
    return True


def main():
    themes = [a.strip('"') for a in " ".join(sys.argv[1:]).split() if a.strip('"')]
    root = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
    art = os.path.join(root, "SourceArt", "DamageSkins")
    ok = True
    for fx in ("T_DamageBurst", "T_DamageGlow", "T_DamageRing", "T_DamageSparkle"):
        ok &= import_png(os.path.join(art, "ui_burst", fx + ".png"), DEST, fx)
    for theme in themes:
        for n in range(10):
            name = f"T_{theme}_{n}"
            ok &= import_png(os.path.join(art, theme, "ui", name + ".png"), f"{DEST}/{theme}", name)
    unreal.log(f"[import_damage_digits] done ({'all imported' if ok else 'SOME FAILED'}): {themes}")


main()
