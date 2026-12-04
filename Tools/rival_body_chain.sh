#!/bin/bash
# One forged body: unify -> repose onto CJ's rest -> preview the game's clips.   Tools/rival_body_chain.sh <seed> [height]
# Input:  SourceArt/Rivals/fbx/NPC_<role>_<seed>.fbx (Tools/npc_forge.py --export SourceArt/Rivals/fbx)
# Output: SourceArt/Rivals/unified/SK_Rival_<seed>.fbx and SourceArt/Rivals/check/<seed>/sheet.png (side | back).
# Height: given, or from npcs.json (sex and MakeHuman's height slider). The reference is ALWAYS CJ's rig (see CLAUDE.md).
SEED=$1
R="C:/Users/kmett/Documents/Unreal Projects/DungeonCrawlerDenver"
B=/d/Blender/blender.exe
cd "$R"
SRC=$(ls SourceArt/Rivals/fbx/NPC_*_$SEED.fbx 2>/dev/null | head -1)
if [ -z "$SRC" ]; then echo "[chain] no forged FBX for $SEED"; exit 1; fi
H=${2:-$(python -c "
import json
p=[x for x in json.load(open('SourceArt/Rivals/fbx/npcs.json')) if x['seed']==$SEED][0]
base=1.76 if p['sex']=='male' else 1.63
print(round(base+(p['macro'].get('height',0.5)-0.5)*0.35,2))")}
OUT="SourceArt/Rivals/check/$SEED"
mkdir -p SourceArt/Rivals/pre SourceArt/Rivals/unified "$OUT"
$B --background --python Tools/unify_rig.py -- "$SRC" SourceArt/Rivals/pre/SK_Rival_$SEED.fbx --height $H </dev/null 2>&1 | grep -E "Error|Traceback"
$B --background --python Tools/repose_to_shared_rest.py -- SourceArt/CJ_HockeyWings/fbx/SK_HockeyWings.fbx SourceArt/Rivals/pre/SK_Rival_$SEED.fbx SourceArt/Rivals/unified/SK_Rival_$SEED.fbx SourceArt/Rivals/pre/pose_clip_$SEED.fbx </dev/null 2>&1 | grep -E "Error|Traceback"
$B --background --python Tools/preview_body_clips.py -- SourceArt/Rivals/unified/SK_Rival_$SEED.fbx "$R/$OUT/f" </dev/null 2>&1 | grep -E "Error|Traceback"
python - "$OUT" <<'PY'
import sys
from PIL import Image
d=sys.argv[1]
clips=["A_DCC_OA_Alert","A_DCC_DW_Walking","A_DCC_DW_Running","A_DCC_ClimbLoop"]
halves=[]
for view in ("side","back"):
    rows=[]
    for c in clips:
        ims=[Image.open(f'{d}/f_{c}_{i}_{view}.png').crop((60,60,360,480)) for i in range(3)]
        row=Image.new('RGB',(900,420))
        for k,im in enumerate(ims): row.paste(im,(k*300,0))
        rows.append(row)
    s=Image.new('RGB',(900,420*len(rows)))
    for k,r in enumerate(rows): s.paste(r,(0,k*420))
    halves.append(s)
s=Image.new('RGB',(1800,halves[0].height)); s.paste(halves[0],(0,0)); s.paste(halves[1],(900,0)); s.save(f'{d}/sheet.png')
PY
echo "[chain] $SEED done at ${H} m"
