#!/bin/bash
# Fit joints to a new unrigged body and render the check view: Tools/newbody_view.sh <Name> <height m> [extra fit args]
# Reads SourceArt/NewBodies/lite/<Name>.glb, writes rig/<Name>_joints.json, rig/<Name>_prep.glb, rig/<Name>_view.png.
P="C:/Users/kmett/Documents/Unreal Projects/DungeonCrawlerDenver"
R="$P/SourceArt/NewBodies/rig"
N=$1; H=$2; shift; shift
if [ "$REFIT" != "0" ]; then
/d/Blender/blender.exe --background --python "$P/Tools/fit_tpose_joints.py" -- "$P/SourceArt/NewBodies/lite/$N.glb" "$R/${N}_joints.json" "$R/${N}_prep.glb" --height $H "$@" 2>&1 | grep -E "^\[fit\]|Traceback|Error"
fi
/d/Blender/blender.exe --background --python "$P/Tools/hiss_views.py" -- "$R/${N}_prep.glb" "$R/${N}_view" --joints "$R/${N}_joints.json" 2>&1 | grep -E "Traceback|Error"
python -c "
from PIL import Image
a=Image.open(r'$R/${N}_view_front.png');b=Image.open(r'$R/${N}_view_side.png')
s=Image.new('RGB',(2000,1000));s.paste(a,(0,0));s.paste(b,(1000,0));s.crop((0,60,2000,1000)).resize((1400,658)).save(r'$R/${N}_view.png')"
