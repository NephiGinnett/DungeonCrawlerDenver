"""Shrink the forged rivals' textures to 1024 px (2026-11-29). Plain Python with Pillow:  python Tools/rival_textures_prep.py

Reads SourceArt/Rivals/fbx/npcs.json, writes SourceArt/Rivals/tex/<name>.png (alpha kept, for hair, lashes and brows),
named the way Tools/finish_rival_bodies.py looks for them.
"""
import json
import os
import re

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# DCC_NPC_SET=town does the Forge townsfolk (SourceArt/Townsfolk) instead of the rivals (2026-11-30).
SET = "Townsfolk" if os.environ.get("DCC_NPC_SET") == "town" else "Rivals"
OUT = os.path.join(ROOT, "SourceArt", SET, "tex")


def safe(s):
    return re.sub(r"[^A-Za-z0-9]+", "_", s).strip("_")


os.makedirs(OUT, exist_ok=True)
people = json.load(open(os.path.join(ROOT, "SourceArt", SET, "fbx", "npcs.json"), encoding="utf-8"))
done = 0
for person in people:
    for slot, path in (person.get("materials") or {}).items():
        if not path or not os.path.exists(path):
            print("missing:", slot, path)
            continue
        stem = safe(os.path.splitext(os.path.basename(path))[0])
        target = os.path.join(OUT, stem + ".png")
        if os.path.exists(target):
            continue
        im = Image.open(path)
        im.thumbnail((1024, 1024))
        im.save(target)
        done += 1
print("wrote", done, "textures to", OUT)
