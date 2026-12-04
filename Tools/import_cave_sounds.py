"""Import SourceArt/Audio/Cave/*.wav as /Game/DCC/Audio/Cave/<name> (2026-12-03). CC0 rock and cave sounds from OpenGameArt,
converted to mono WAV with ffmpeg (sources in CREDITS.txt). Editor CLOSED, staged without spaces:
    UnrealEditor-Cmd.exe <uproject> -run=pythonscript -script="D:/Temp/x/import_cave_sounds.py --src D:/Temp/x/cave" -unattended -nosplash -nullrhi
"""
import argparse, glob, os, shlex, sys
import unreal

raw = sys.argv[1:]
if len(raw) == 1 and " " in raw[0]:
    raw = shlex.split(raw[0], posix=False)
ap = argparse.ArgumentParser(); ap.add_argument("--src", required=True)
a = ap.parse_args([x.strip('"') for x in raw])
tasks = []
for f in sorted(glob.glob(os.path.join(a.src, "*.wav"))):
    t = unreal.AssetImportTask()
    t.filename = f; t.destination_path = "/Game/DCC/Audio/Cave"; t.automated = True; t.replace_existing = True; t.save = True
    tasks.append(t)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
for t in tasks:
    unreal.log_warning(f"[cave sounds] {os.path.basename(t.filename)} -> {list(t.get_editor_property('imported_object_paths') or [])}")
