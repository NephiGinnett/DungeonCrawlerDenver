"""Import WAV music into /Game/Songs/<Folder>, editor CLOSED (2026-12-01: the Resinator's boss tracks).

    UnrealEditor-Cmd.exe <uproject> -run=pythonscript -script="D:/Temp/music/import_music.py --src D:/Temp/music --dest /Game/Songs/Boss" -unattended -nosplash -nullrhi

Every .wav in --src becomes a SoundWave of the same name. Names ending in _Loop are set to loop. Convert to 16-bit first
(ffmpeg -sample_fmt s16); paths with spaces split the commandlet's argument, so stage them somewhere without.
"""
import argparse
import os
import shlex
import sys

import unreal


def args():
    raw = sys.argv[1:]
    if len(raw) == 1 and " " in raw[0]:
        raw = shlex.split(raw[0], posix=False)
    ap = argparse.ArgumentParser()
    ap.add_argument("--src", required=True)
    ap.add_argument("--dest", required=True)
    return ap.parse_args([a.strip('"') for a in raw])


def main():
    a = args()
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    for name in sorted(os.listdir(a.src)):
        if not name.lower().endswith(".wav"):
            continue
        stem = os.path.splitext(name)[0]
        task = unreal.AssetImportTask()
        task.filename = os.path.join(a.src, name)
        task.destination_path = a.dest
        task.destination_name = stem
        task.automated = True
        task.replace_existing = True
        task.save = True
        tools.import_asset_tasks([task])
        wave = unreal.load_asset(f"{a.dest}/{stem}")
        if wave and stem.endswith("_Loop"):
            wave.set_editor_property("looping", True)
            unreal.EditorAssetLibrary.save_loaded_asset(wave, only_if_is_dirty=False)
        unreal.log_warning(f"[music] {stem}: {'ok' if wave else 'FAILED'}{' (loops)' if wave and stem.endswith('_Loop') else ''}"
                           f"{' %.1f s' % wave.get_editor_property('duration') if wave else ''}")


main()
