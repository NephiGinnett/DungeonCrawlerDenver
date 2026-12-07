#!/bin/bash
# Import one finished new body (editor CLOSED):  Tools/newbody_import.sh <Name>
#   SourceArt/NewBodies/unified/SK_<Name>_New.fbx -> /Game/DCC/Characters/New/<Name>/SK_<Name>_New (shared crawler skeleton)
#   SourceArt/NewBodies/lite/<Name>.glb           -> its full PBR material (Tools/import_glb_pbr.py), put on the skinned mesh
# Scripts and the .glb are staged in D:/Temp/newbody because a path with a space splits a commandlet's argument.
N=$1
P="C:/Users/kmett/Documents/Unreal Projects/DungeonCrawlerDenver"
U="D:/UE/UE_5.8/Engine/Binaries/Win64/UnrealEditor-Cmd.exe"
S="D:/Temp/newbody"
mkdir -p "$S"
cp "$P/Tools/import_unified.py" "$P/Tools/import_glb_pbr.py" "$P/Tools/finish_new_body.py" "$S/"
cp "$P/SourceArt/NewBodies/lite/$N.glb" "$S/$N.glb"
run() { "$U" "$P/DungeonCrawlerDenver.uproject" -run=pythonscript -script="$1" -unattended -nosplash -nullrhi 2>&1 | grep -E "\[import_unified\]|\[import_glb_pbr\]|\[finish\]|Error: |Traceback" | grep -v "LogAudio\|LogHttp" | cut -c1-300; }
run "$S/import_unified.py --src SourceArt/NewBodies/unified/SK_${N}_New.fbx --dest /Game/DCC/Characters/New/$N"
run "$S/import_glb_pbr.py --src $S/$N.glb --dest /Game/DCC/Characters/New/$N/PBR"
run "$S/finish_new_body.py --name $N"
ls -la "$P/Content/DCC/Characters/New/$N" "$P/Content/DCC/Characters/New/$N/PBR" 2>/dev/null
