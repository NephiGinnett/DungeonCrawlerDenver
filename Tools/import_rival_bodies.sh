#!/bin/bash
# Import forged rival bodies into the project (editor CLOSED).   Tools/import_rival_bodies.sh <seed> [<seed> ...]
# Each SourceArt/Rivals/unified/SK_Rival_<seed>.fbx -> /Game/DCC/Characters/Rivals/R<seed> (old folder removed first),
# then Tools/finish_rival_bodies.py gives every body in npcs.json its textures and NPC materials.
R="C:/Users/kmett/Documents/Unreal Projects/DungeonCrawlerDenver"
E="D:/UE/UE_5.8/Engine/Binaries/Win64/UnrealEditor-Cmd.exe"
cd "$R"
python Tools/rival_textures_prep.py
for S in "$@"; do
  rm -rf "Content/DCC/Characters/Rivals/R$S"
  "$E" "$R/DungeonCrawlerDenver.uproject" -run=pythonscript -script="$R/Tools/import_unified.py --src SourceArt/Rivals/unified/SK_Rival_$S.fbx --dest /Game/DCC/Characters/Rivals/R$S" -unattended -nosplash -nullrhi </dev/null > "Saved/rival_import_$S.log" 2>&1
  echo "[import] $S: $(ls Content/DCC/Characters/Rivals/R$S 2>/dev/null | grep -c uasset) assets, missing-bone errors: $(grep -c 'missing bones' Saved/rival_import_$S.log)"
done
"$E" "$R/DungeonCrawlerDenver.uproject" -run=pythonscript -script="$R/Tools/finish_rival_bodies.py" -unattended -nosplash -nullrhi </dev/null 2>&1 | grep -E "rivaltex\]" | grep -v LogInit | grep -E "no texture|no mesh|done" | cut -c40-200
