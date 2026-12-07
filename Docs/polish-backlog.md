# Polish backlog (2026-12-05)

Work a fresh session (Fable) can pick up. Zoe: "we need a bit more polish everywhere. Right now we have quite a few
leftover systems that are still present on menus." Read `CLAUDE.md` and the last few entries of `Docs/ROADMAP.md` first.
Rules that matter here: every in-game action is a button, never a new key; test runs write Zoe's real profile; build with
the editor closed; add a line to `Content/DCC/Data/PatchNotes.json` for anything players will notice.

Ordered by how much players feel it.

## 1. Leftovers players can trip over

- **The old lobby doorway in the Safe Room.** `ADCCArcadeLobby` still builds a doorway and pad to "THE OLD LOBBY"
  (`Arcade/DCCArcadeGames.cpp` ~778-885, `OtherRoomDoorCenter`, `bToOldLobby`). The pad does nothing any more (its
  status line says to use the Tab menu), and the opening is a hole in the wall that players fall out of. Decide with Zoe:
  wall it up and drop the pad, or make the pad work again. Either way, nobody should be able to leave the room through it.
- **The Tab menu's quick row** (`ADCCHUD::GetQuickActions`, drawn in `UI/DCCCharacterSheetWidget.cpp` `BuildNav`):
  LOOT BOXES, PARTY, CHAT, POSE BENCH, SEND ALLIES HOME, OPEN MIC WEEK, OLD LOBBY, MAIN MENU, QUIT GAME. Check each one
  still does something useful in every place it shows; hide the ones that do not apply (OLD LOBBY if the room goes, SEND
  ALLIES HOME with no allies).
- **Two ways to open loot boxes.** The loot box screen (`UI/DCCHUD_LootBoxScreen.cpp`) is the real one. The old in-world
  reveal (`ADCCCharacterBase::ClaimAndOpenAllLootBoxes`, a line of boxes in front of you) is still reached from
  `ADCCLootBoxStation`. Point the station at the loot box screen too, or retire it.
- **Tickets and points in spoken lines.** Gold replaced tickets, and climb points are gone, but recorded and written lines
  still say them: Ma Ore's "win yourself some tickets", `FT_MaOre_04` ("points"), and lines in
  `SourceArt/Voice/NPC/{fort_tiner,cillinan,rival,talkshow}_lines.json`. Rewrite the text (and `Tools/gen_fort_tiner_lines.py`)
  and list which recorded takes need a re-record in the Voice Studio. Do not delete recordings.
- **The torch is a diner lamp.** The rack's torch is the `Torch` row in `Docs/DT_DCCEquipment.csv`
  (`SM_lamp_02`, "Complimentary Table Torch"), and in the hand it is bigger than the crawler's head. Find a real torch mesh
  in the packs (`Docs/kits.md`), or shrink its grip on the pose bench.

## 2. The new character models (Zoe's Downloads, 2026-12-05)

`CJ Take 1/2`, `Scott`, `Kyle`, `Zoe`, `Marcel`, `Vaughn`, `Voldemortgage`, `Supercan` (`.glb`). All are unrigged with colour,
metal/rough and normal maps, which is the right export. But they are **0.8 to 3 million triangles each**; today's bodies are a
small fraction of that. Five players plus NPCs at that size will hurt the frame rate.

1. Decimate each to roughly 60-100k triangles in Blender first (or ask Zoe to export from Meshy with a lower polycount).
2. Rig onto the shared crawler skeleton: `Tools/rig_to_shared_skeleton.py` (automatic weights), then preview with
   `Tools/preview_body_clips.py` before importing. Import with `Tools/import_glb_pbr.py` so every map survives.
3. **Import the new CJ as a NEW asset. Never overwrite `SK_HockeyWings`.** CJ's old mesh is the reference for the rig
   tools (`unify_rig.py` reads `SourceArt/CJ_HockeyWings/fbx/SK_HockeyWings.fbx`) and for the sockets every forged body
   copies (`DCCRivalLook::EnsureSockets`). Zoe prefers **CJ Take 2**.
4. Give each new mesh the four gear sockets (`hand_rSocket`, `hand_lSocket`, `headSocket`, `spine_03Socket`), the head one
   fitted to the crown (see `FitToCrown` in `Characters/DCCRivalLook.cpp`). Then point `ApplyCrawlerLook`'s meshes at them.
5. Compare old and new in game with `DCC.ImportCompare`, and check held gear on the pose bench.

Pose bench: the 22 saved grips are for every body and sit relative to the sockets, so held items land close to where they
were once the sockets are placed. The only per-body entry is Zoe's `wraithEyesSocket`, which is keyed by her old mesh path
and will need placing again on the new Zoe. Expect small nudges, not a redo.

## 3. Finish the graphics overhaul

Started this session at Fort Tiner and Lucky Tuesday (`Docs/ROADMAP.md`, 2026-12-05 evening). Still drawn with code shapes:
look with `DCC.Unpainted 80` (static meshes still on the basic material) and `DCC.ScreenProbe`. Candidates: the mine levels
past the mouth, the summit, the Safe Room's pads and signs. Same rule as before: pack meshes and Niagara, same gameplay
geometry, before/after shots with `Tools/overhaul_shots.sh`.

## 4. Smaller things noticed along the way

- The knocked-teammate marker (`UI/DCCHUD_Knocked.cpp`) floats a little high over a body that lies close to the camera.
- Climb gold writes the profile on every gain (`DCCProfile::AddTickets`): fine now, but batch it if climbing ever hitches.
- `Docs/multiplayer-pitfalls.md` lists the guest-side traps; re-test trade, duel and Look Away across two PCs.

## Status after the first pass (2026-12-05, late)

Done, see `Docs/ROADMAP.md`'s entry of the same date: all of section 1 (the takes to re-record are listed there); the
new-body tool chain and CJ Take 2 from section 2 (`/Game/DCC/Characters/New/CJ/SK_CJ_New`, not yet switched on: Zoe
decides from the before/after picture in `Docs/shots/CJ_before_after.png`); from section 3, the Safe Room's two doors.

Left: the other five crawler bodies (Scott, Kyle, Zoe, Marcel, Vaughn) through `Tools/newbody_chain.sh`, then pointing
`CrawlerMeshes` at the accepted ones and re-placing Zoe's `wraithEyesSocket`; the summit and the Safe Room's food
station, suggestion box and tubes in section 3; all of section 4. New since: run `python Tools/check_cook_paths.py`
before every friend build (art the code loads by name is not packaged unless its folder is listed), and decide whether
Tower defense's Power Plant map (about 890 MB) goes in the build.
