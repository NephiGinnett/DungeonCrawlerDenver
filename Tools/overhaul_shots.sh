#!/bin/sh
# The graphics overhaul's fixed camera list (2026-12-05): Fort Tiner, then the mine with a torch lit. Same spots every
# run, so before and after line up. Usage: sh Tools/overhaul_shots.sh <name> [climb]
# URL="?Mountain=1?NoIntro=1" sh Tools/overhaul_shots.sh <name> runs Floor 1's Mountain instead of the Fourteener (the default, which the
# before shots used). The two build different peaks: the Fourteener's is two solid blocks, the Mountain's is hollow.
#
# "climb" instead: a pitched ledge camp on High Camp's shelf, then DCC.ClimbTest up the express face with a shot every
# 26 s. Its summary line ("[DCC ClimbTest] face 0 DONE ... camRock N/M frames") counts frames with the camera inside
# rock, the see-through-mountain bug (it was 1491/33693 before the climbing camera kept its wall check).
if [ "$2" = "climb" ]; then
  DCC_TEST_URL="${URL:-?NoIntro}" python Tools/run_test.py DCCClimbGameMode "DisableAllScreenMessages, DCC.Mountain camp 0 3, DCC.Later 30 DCC.ClimbTest 0" 16 12 26 "$1"
else
  DCC_TEST_URL="${URL:-?NoIntro}" python Tools/run_test.py DCCClimbGameMode "DisableAllScreenMessages, DCC.Mountain torch 0 6, DCC.Mountain use 0 7, DCC.Mountain npc 2 9, DCC.Mountain npc 0 12, DCC.Mountain npc 3 15, DCC.Belt 7 17, DCC.Mountain mine 0 18, DCC.Mountain mine 1 21, DCC.Mountain mine 3 24, DCC.Mountain mine 5 27, DCC.Mountain mine 6 30, DCC.Mountain mine 8 33" 8.2 10 3 "$1"
fi
