#!/bin/bash
# One new unrigged body, after its joints are fitted and checked (Tools/newbody_view.sh):
#   rig -> unify onto the crawler skeleton -> repose onto CJ's rest -> preview the game's clips.
#   Tools/newbody_chain.sh <Name> <height m>
# Reads  SourceArt/NewBodies/rig/<Name>_prep.glb + <Name>_joints.json
# Writes SourceArt/NewBodies/unified/SK_<Name>_New.fbx and SourceArt/NewBodies/check/<Name>/sheet.png (side | back).
# HEAD_Z=1.52 gives every vert above that height (metres, T-pose) to the head bone: for hats and tall hair.
# Every sleeve vert out past the shoulder is given to its own arm (Tools/arm_weights.py); ARMS=0 skips that.
# LEGS_Z=0.74 makes each trouser leg below that height follow its own leg only: for baggy trousers under a long shirt.
# SKIRT="0.30 0.95" (hem z, waist z) hangs a dress from the hips and thighs, never the shins (Tools/skirt_weights.py);
# use it with LEGS_Z at the hem so the shins below follow their own leg (Zoe, 2026-12-05).
# Hip joints: keep them near the middle (about 4.5 cm out) with the knees at the leg's centre, as fit_tpose_joints.py
# does on its own. Moving them out to the middle of each leg makes the idle a wide squat (CJ Take 2, 2026-12-05).
# REWEIGHT=1 runs weight_by_bones.py first (for a body whose automatic weights fail, like long loose hair).
N=$1; H=$2
R="C:/Users/kmett/Documents/Unreal Projects/DungeonCrawlerDenver"
B=/d/Blender/blender.exe
cd "$R"
D=SourceArt/NewBodies
OUT="$D/check/$N"
mkdir -p $D/pre $D/unified "$OUT"
$B --background --python Tools/rig_hiss.py -- "$R/$D/rig/${N}_prep.glb" "$R/$D/rig/${N}_joints.json" "$R/$D/rig/${N}_rigged.blend" </dev/null 2>&1 | grep -E "Error|Traceback|\[rig\]|heat|fall"
if [ "$REWEIGHT" = "1" ]; then
$B --background "$R/$D/rig/${N}_rigged.blend" --python Tools/weight_by_bones.py -- "$R/$D/rig/${N}_rigged.blend" --cut 0 --power 4 --keep 3 </dev/null 2>&1 | grep -E "Error|Traceback|\[weights\]"
fi
# FAR=0.30 drops weights from any bone further than that from the vert (Tools/far_weights.py): for the spikes a loose
# strap or string gets when rig_hiss falls back to envelope weights ("heat weighting left holes").
if [ -n "$FAR" ]; then
$B --background "$R/$D/rig/${N}_rigged.blend" --python Tools/far_weights.py -- "$R/$D/rig/${N}_rigged.blend" $FAR </dev/null 2>&1 | grep -E "Error|Traceback|far\]"
fi
# MIDLINE=0.50 cuts the faces that join the two legs below that height (Tools/cut_midline.py): boots that touch in the
# T-pose get bridged, and every stride stretches the bridge into a sheet between the feet (Pirate Scott, 2026-12-07).
if [ -n "$MIDLINE" ]; then
$B --background "$R/$D/rig/${N}_rigged.blend" --python Tools/cut_midline.py -- "$R/$D/rig/${N}_rigged.blend" $MIDLINE </dev/null 2>&1 | grep -E "Error|Traceback|midline\]"
fi
if [ -n "$HEAD_Z" ]; then
$B --background "$R/$D/rig/${N}_rigged.blend" --python Tools/head_weights.py -- "$R/$D/rig/${N}_rigged.blend" $HEAD_Z </dev/null 2>&1 | grep -E "Error|Traceback|head\]"
fi
if [ "$ARMS" != "0" ]; then
$B --background "$R/$D/rig/${N}_rigged.blend" --python Tools/arm_weights.py -- "$R/$D/rig/${N}_rigged.blend" </dev/null 2>&1 | grep -E "Error|Traceback|arms."
fi
if [ -n "$LEGS_Z" ]; then
$B --background "$R/$D/rig/${N}_rigged.blend" --python Tools/split_legs.py -- "$R/$D/rig/${N}_rigged.blend" $LEGS_Z </dev/null 2>&1 | grep -E "Error|Traceback|legs\]"
fi
if [ -n "$SKIRT" ]; then
$B --background "$R/$D/rig/${N}_rigged.blend" --python Tools/skirt_weights.py -- "$R/$D/rig/${N}_rigged.blend" $SKIRT </dev/null 2>&1 | grep -E "Error|Traceback|skirt\]"
fi
# BOXES="Spine02 -0.35 0.32 -0.25 0.25 0.62 1.75; Hips ..." makes everything in each box follow one bone rigidly
# (Tools/box_weights.py): a hard costume shell or a cape (the Supercan, 2026-12-07). Run --probe first to pick boxes.
if [ -n "$BOXES" ]; then
IFS=';' read -ra BOXLIST <<< "$BOXES"
for BOX in "${BOXLIST[@]}"; do
$B --background "$R/$D/rig/${N}_rigged.blend" --python Tools/box_weights.py -- "$R/$D/rig/${N}_rigged.blend" $BOX </dev/null 2>&1 | grep -E "Error|Traceback|box\]"
done
fi
$B --background --python Tools/unify_rig.py -- "$R/$D/rig/${N}_rigged.blend" $D/pre/SK_${N}_New.fbx --height $H </dev/null 2>&1 | grep -E "Error|Traceback|\[unify\]"
$B --background --python Tools/repose_to_shared_rest.py -- SourceArt/CJ_HockeyWings/fbx/SK_HockeyWings.fbx $D/pre/SK_${N}_New.fbx $D/unified/SK_${N}_New.fbx $D/pre/pose_clip_$N.fbx </dev/null 2>&1 | grep -E "Error|Traceback"
$B --background --python Tools/preview_body_clips.py -- $D/unified/SK_${N}_New.fbx "$R/$OUT/f" </dev/null 2>&1 | grep -E "Error|Traceback"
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
echo "[chain] $N done at ${H} m"
