#!/bin/bash
# Check a fitted joints file: Tools/boythrob_view.sh <Name>   (front | side, 10 cm grid, red dots at the joints)
R="C:/Users/kmett/Documents/Unreal Projects/DungeonCrawlerDenver/SourceArt/Boythrob/rig"
N=$1
/d/Blender/blender.exe --background --python "C:/Users/kmett/Documents/Unreal Projects/DungeonCrawlerDenver/Tools/hiss_views.py" -- "$R/${N}_prep.glb" "$R/${N}_view" --joints "$R/${N}_joints.json" 2>&1 | grep -E "Traceback|Error"
python -c "
from PIL import Image
a=Image.open('$R/${N}_view_front.png');b=Image.open('$R/${N}_view_side.png')
s=Image.new('RGB',(2000,1000));s.paste(a,(0,0));s.paste(b,(1000,0));s.crop((0,60,2000,1000)).resize((1400,658)).save('$R/${N}_view.png')"
