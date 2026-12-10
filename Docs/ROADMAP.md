# Dungeon Crawler Denver: Roadmap and Progress Tracker

**This is the file to read first when coming back to the project.** It holds where we are, what is owed,
and where we're going. CLAUDE.md holds how things work. Add a dated line to the progress log at the end of
every session.

Started 2026-11-05, when we came back after two months away and agreed the project had got "lost in the
sauce" of map building. The fix is to build **a game loop people can play start to finish**, the way Elyra's
Tales already has one, and to stop adding geography until that loop exists.

---

## 1. The vision, in three products

| # | Product | What it is | Status |
|---|---|---|---|
| 1 | **The game** (UE 5.8) | 5-player co-op crawler. Wake up at home, the World Dungeon opens, fight alone, regroup in the safe room, descend. | Systems are deep. The loop was missing; it's being built now (§3). |
| 2 | **Crawler Companion** (`Companion/`) | Desktop app: log in as your crawler, DCC-format character sheet, your 3D model doing basic actions, and an optional desktop buddy. | **v0.1 working** (§4). |
| 3 | **The Table** (future) | A Foundry/Roll20-style top-down page that shows every crawler's token moving live as the game plays. | Planned (§5). Architecture choices made now so it stays possible. |

Later: a hosted **brain** (a local LLM on Zoe's PC or a server) that generates items, classes and flavour.
That's deliberately out of scope until the loop is fun without it. See §6.

---

## 2. What we learned from Elyra's Tales (why that game works and this one didn't yet)

Elyra's Tales (`Downloads\TheFamiliar\game`, Godot) has a game loop. This project had systems. What
Tales does that we should copy:

1. **One clear spine.** Go down, and every fifth floor you surface in a town. You always know the next step.
2. **Short runs that pay.** One tale a day pays in full. A run is a session, not an evening.
3. **Gear you can see.** Wand, robe and charm, always on screen, with upgrades from chests and bosses.
4. **Companions who fight beside you**, each with one recognisable trick.
5. **Hubs with people in them.** The towns have shops, missions boards and people to talk to.
6. **Little minigames for variety**: sparring (parry left/right/overhead), the rank trial (a 30-second timed
   arena), chests that bite.
7. **Failure is forgiven, by the narrator.** "She rewrites the story to save you, 1 to 3 times a tale."
   That maps exactly onto DCC's **AI Favor** (a reroll or an extra action from the audience).

What it means here: **Floor 1 becomes a 30-minute run with a hub.** Safe room, then 3 to 4 rooms, then a
boss, then a loot box, then back to the safe room. The towns (Tailings) and the mine are content for
later floors. They don't come first.

---

## 3. The game: the first ten minutes (being built now)

The flow Zoe asked for, beat by beat, and the piece of code that does each one:

| Beat | What the player sees | Built by | State |
|---|---|---|---|
| Wake up | Their own bedroom, decorated as theirs. **No HUD at all.** | `ADCCOnboardingSettings` (StartingFeatures = 0) + bedroom PlayerStarts tagged `CJ`, `Scott`... | Code ✅, level ❌ |
| Personal item | It glows and bobs somewhere in the room. Walking into it picks it up and equips it: CJ's board game, Scott's lacrosse stick... | `ADCCPersonalItem` + `DT_DCCEquipment` rows | Code ✅, rows ✅ (3 of 6), placement ❌ |
| The announcement | A few seconds later the System speaks for the **first time in the game**: the World Dungeon is open. | `WorldDungeonAnnouncement` window + voice | Code ✅, text ✅, voice ✅ |
| The arrow | A ridiculous 20 m golden arrow hangs over the dungeon entrance from the moment they wake, so the street ends on it. It hides once they go in. | `ADCCSkyBeacon` | Code ✅ |
| Entering | An isekai-style System window ("You Have Been Registered"), then "The Rules, Abridged". | `ADCCDungeonEntrance` + `WelcomeCrawler`/`TheRules` | Code ✅, voice ✅ |
| Alone | Each player gets their own trial room. A random encounter is rolled from a weighted table of 11 tongue-in-cheek fights. | `ADCCSoloTrial` + `DT_DCCRandomEncounters` | Code ✅, data ✅, rooms ❌ |
| After the fight | Two glowing pillars open: **SAFE ROOM** or **ONWARD**. | `ADCCSoloTrial` exits | Code ✅ |
| Safe room | Vitals appear, then the full interface is issued. Each menu page explains itself the first time it opens, with a voice line. | `ADCCOnboardingTrigger` + `SafeRoomWelcome`/`InterfaceIssued`/`Tab_*` | Code ✅, voice ✅, placement ❌ |

**Design rules that are already in the code:**
- **No onboarding actor in a level means no gating.** Sandbox and test levels keep the full HUD.
- **ONWARD and the plaza arch open the generated World Dungeon** (`ADCCTaleFloor`, 2026-11-06). Three short floors, then the stairs send you home. `DCC.EnterTale` does the same from the console.
- **A tale floor is a run, not a corridor** (2026-11-12, Elyra's `run.gd` cut down). Each floor cleared pays 25×floor gold and 60×floor XP and heals the party by 30%. Clearing floor 3 adds 100 gold, 150 XP and 5 Favor. Everyone in the run gets a results window. Empty seats, up to 3 in total, are filled by AI **stand-ins** (the ally crawler classes, minus whoever a player is). They follow the party along the grid and leave when the run ends.
- **Nobody dies for good on a tale floor.** When a downed crawler's death saves run out, the System **rewrites** it (2 per crawler per run: back up at 50% HP, +2 Favor). Once both are spent, the crawler is sent home alive with everything they have. When the last player leaves, by dying out or by the SURFACE pad, the run ends.
- **Quick play skips onboarding.** `DCC.QuickPlay` in the console sends every connected crawler to floor 1 with the full HUD. Set `dcc.AutoQuickPlay 1` and every crawler does that automatically 1.5 s after they spawn.
- **Home Street is a canyon** (2026-11-06). `ADCCOnboardingSettings` dims the bedroom and street lights at BeginPlay and raises 18 m walls around the street, so the camera is not drawing the city. The arrow is visible from the waking stage. The entrance trigger sits in front of the east wall.
- Stages are **per crawler**: five people never wake up in the same order.
- Taking **ONWARD** still issues the HUD. Nobody plays a floor without a health bar for being brave.
- A respawn keeps your progress: the game mode remembers each player's stage.
- A sixth player, or a missing table, never strands anyone. There's an overflow destination, and an empty
  trial opens its exits straight away.

### Owed in the editor (needs Zoe at the keyboard, or an MCP session with the editor open)

Do these in order; each one is quick:

1. **Start the editor** (the code is built, Development Editor, no hot-reload DLLs).
2. **Fix the stretched crawlers (§7):** run `DCC.FixCrawlerRetargeting` in the console, then save `SK_DCCCrawler_Skeleton`.
3. **Import the two DataTables** from `Docs/` with `create` → `add_rows` → `set_rows` (see CLAUDE.md):
   - `/Game/DCC/UI/DT_DCCSystemWindows` (row struct `DCCSystemWindowDef`) ← `Docs/DT_DCCSystemWindows.json`
   - `/Game/DCC/Onboarding/DT_DCCRandomEncounters` (row struct `DCCRandomEncounterRow`) ← `Docs/DT_DCCRandomEncounters.json`
   - Re-import `Docs/DT_DCCEquipment.csv` (3 new personal-item rows, same `add_rows` + `set_rows` path).
4. **Import the voice lines:** `SourceArt/Voice/SystemAI/thehouse/VO_*.wav` → `/Game/DCC/Audio/SystemAI/` with the same names (§8).
5. **Build the Home wing.** Five bedrooms well away from the existing map (it's World Partition, so
   distance is free). Furnish each from `Modern_House_V1` / `Beach_house` / `Modern_villa_kit`.
   In each room put a `PlayerStart` with **Player Start Tag** = the crawler's name, plus an
   `ADCCPersonalItem` (Owner Crawler Id + Equipment Item Id + a mesh). Add **one** `ADCCOnboardingSettings`
   anywhere in the level.
6. **The street and the entrance.** A doorway out of the wing to a plaza, with an `ADCCDungeonEntrance` and an
   `ADCCSkyBeacon` about 30 m above it.
7. **Five solo trial rooms.** Five `ADCCSoloTrial`s at least 3000 units apart (enemy aggro radius is up to
   2000), each with floor + `NavMeshBoundsVolume`. Set **Safe Room Destination** to a `TargetPoint` in the
   safe room. Add them to the entrance's **Trials** array.
8. **The safe room.** Two `ADCCOnboardingTrigger`s just inside the door: the first with
   `MinimumStage = FirstFightWon`, `bAdvanceStage → SafeRoom`, `WindowRows = [SafeRoomWelcome]`; the
   second, a step further in, with `WindowRows = [InterfaceIssued]`, `bAdvanceStage → Complete`.
   **Ideal safe room: `GymEAP`** (it's already installed). That covers "working out and practicing" literally.
9. PIE with 2 players, check the flow end to end, then `save_assets` + Ctrl+Shift+S (World Partition actors).

### Known gaps (honest list)
- **Personal items for Vaughn, Kyle and Zoe aren't decided.** Rows exist only for CJ (board game), Scott
  (lacrosse stick) and Marcel (lucky dice, my guess from his model; confirm it). Tell me theirs.
- The personal items need meshes. Nothing installed is obviously a lacrosse stick or a board-game box. Meshy
  props, or a box mesh with a texture, would do for now.
- The existing `ADCCIntroDirector` (bedroom → door → building collapse cutscene) overlaps this flow. Recommended:
  keep the collapse as the **announcement moment**: the System speaks, the city falls, the arrow appears.
  That needs one hook from the director into `AdvanceTo(Announced)`, and it's a decision for Zoe.
- If you die *inside* the solo trial, the trial room isn't reset for your respawn yet.
- Seen-tutorial flags are per session (they aren't saved to disk), so a returning player sees the page
  explainers again after a restart.

---

## 4. Crawler Companion (`Companion/`)

**Run it:** `cd Companion && npm start` (first time: `npm install`).

What v0.1 does, verified by screenshots on 2026-11-05:
- **Login screen**: pick your crawler (optional PIN in `data/roster.json`).
- **DCC-format sheet**: identity (crawler #, race, class, level, floor, AI Favor), Health slots, Mana,
  Evade/DR/Move/Carry, five stats (unenhanced score, enhanced value, banded modifier), gear slots, attacks,
  skills (with the "used" mark), spells, inventory, buffs/debuffs, pet and mount, three sponsor boxes, notes.
  Clicking a stat or a row rolls `d20 + rank + mod` as the books describe. It autosaves to
  `Companion/data/sheets/<id>.json`, and you can only write your own sheet.
- **Your model**: loaded straight from the Meshy source art, with 15 actions: stand, walk, run, cast, attack,
  shoot, work out, practice, stance, climb, nod, show off, three dances. **Every crawler can play every clip**
  (§7 explains how this works without stretching anyone).
- **Desktop buddy**: a transparent always-on-top window. Your crawler wanders along the bottom of the screen,
  works out, practises, casts, dances, and makes occasional System-flavoured remarks. Drag to move it.
  Pressing an action on the sheet makes the buddy do it.
- Models: CJ, Scott, Marcel, Kyle, Zoe, and Vaughn (converted from FBX this session with `Tools/fbx_to_glb.py`).

The sheet layout follows the official sheet as far as it's publicly described (identity, five stats, Max Mana
and AI Favor, attacks, skills, gear, inventory, pet, mount/vehicle, three sponsor boxes). Field names follow
the community Obsidian plugin's schema, so export is possible later. **The core rulebook isn't out until
2026-11-23.** When it is, check the Health and Evade formulas (still our placeholders, in both
`Companion/src/ruleset.js` and `Stats/DCCRuleset.cpp`) and the full sheet layout.

Next for the Companion:
- [ ] Achievements and loot boxes on the sheet (read from the game's tables).
- [ ] Portrait/token capture: render the model to a PNG and use it as the Table token.
- [ ] A DM view: every sheet at once, read-only.
- [ ] Phase 2 sync (§5).

---

## 5. The Table: getting to a live top-down map

The idea's viable as long as it's built in this order. Each phase is useful by itself.

| Phase | What | How | Size |
|---|---|---|---|
| 1 | Local sheets + buddy | Done (v0.1) | ✅ |
| 2 | **Shared sheets.** Everyone sees the party; the DM sees everything; dice rolls show up for the whole table. | `Companion/server/table-server.js` ("Start The Table.bat"): a WebSocket relay on Zoe's PC. Sheets sync (newest wins), shared dice log, presence, a DM key, and a game key for pushing chatter and tokens. | ✅ 2026-11-05, tested end to end |
| 3 | **The map.** A top-down image of each floor with a token per crawler. | Render each floor once from above (SceneCapture or `CaptureViewport`, orthographic) and save the PNG plus its world bounds. The Companion draws tokens over it. | 1 session |
| 4 | **Live tokens.** Tokens move as the game plays. | UE's `WebSockets` module: the server game mode sends `{id, x, y, yaw, hp}` 4 times a second to the relay, and the relay fans it out. Positions are already server-authoritative, so there's nothing to reconcile. | 1 to 2 sessions |
| 5 | Tabletop sessions without UE | The same map and tokens, moved by hand by the DM, for nights without the game. | later |

Choices made now so this stays possible: crawler identity is a stable string (`CJ`, `Scott`...), the same
in the game (`UDCCOnboardingComponent::CrawlerId`, joining with `?Crawler=CJ`) and in the Companion. The
sheet is plain JSON keyed by that ID.

---

## 6. The brain (later, optional)

Same rule as the narrator (`Docs/ai-narrator-integration.md`): **the LLM proposes and the game decides.**
Generated items and classes are JSON rows validated against the DataTable structs, and they wait in a DM
approval queue before they exist. Never in a live fight. The Familiar's brain (`brain/`, Python + KoboldCpp)
is the working reference for running a local model on this PC.

---

## 7. "The character models look distorted": diagnosis and fix

**Root cause (found 2026-11-05):** every Meshy clip keys **translation on all 24 bones**, not just rotation.
A translation key is a bone length. The crawlers share one skeleton and share every clip, so whenever Marcel
plays a clip that was authored on CJ, Marcel's bones are pulled to CJ's lengths. The August Blender rig-fit
corrected each mesh's bind pose, but translation keys overwrite the bind pose the moment any animation plays.

A second, related finding: the bone transforms in Meshy's `.glb` files are **the first frame of some clip,
not the bind pose**. They differ between characters by as much as 130° at the hip. Only the skin's
inverse-bind matrices hold the real rest pose. Anything that reads "rest pose" from the nodes is wrong.

**Fixes:**
- **UE:** `DCC.FixCrawlerRetargeting` (new console command, `Characters/DCCRetargetFix.cpp`) sets the
  shared skeleton's per-bone translation retargeting: Hips = AnimationScaled, everything else = Skeleton.
  The standard UE remedy: bone lengths come from each mesh, motion comes from the clip. **Run it once,
  save the skeleton, PIE-check all four allies.** ~~Not yet run.~~ **2026-11-13: it HAD been applied.** A smoke
  test logged that the skeleton asset already carried these modes, and CJ's spine is still bent, so this was
  not the (whole) cause. It is now also enforced at runtime (`DCCRetarget::EnsureForMesh`). The bent spine is
  still open; next suspects are each mesh's bind pose versus the pose the clips were authored against.

**The bent spine / twisted hips: real root cause (found 2026-11-13).** The Meshy rigs share bone *names*,
not bone *axes*. Each auto-rig orients its bones differently at rest. Measured against CJ's rig (the source
of `SK_DCCCrawler_Skeleton`): Scott's Hips are rotated 144°, Spine02 143°, the upper legs 153°, and the feet up to
47°. Kyle and Marcel are similar. A clip stores each bone's local rotation in its own rig's axes, and UE plays
it verbatim. So any clip played on a body from another rig spins Hips, Spine02 and the legs by the axis
difference. Every crawler idles in Scott's `A_DCC_OA_Alert`, so CJ was always bent. Translation retargeting
cannot help, because it never touches rotation. Bodies were affected too: only `SK_HockeyWings` and
`SK_OfficeAirplane_Fixed` are on CJ's axes. `SK_ArmsOut_Fixed`, `SK_DiceWinged_Fixed`, Vaughn, Zoe and every
`_Shared` mesh except Scott's are 130–140° off at the hips.

**Fix: put everything on CJ's axes.**
- `Tools/rebake_clip_to_shared_rest.py` re-bakes a clip onto CJ's rest: per bone, the source's world-space
  change from rest is applied to CJ's rest, and Hips height is scaled. All 20 non-CJ clips are re-baked into
  `SourceArt/Shared_Rebaked/A_DCC_*.fbx`. `--render` writes before/after PNGs.
- `Tools/rebind_mesh_to_shared_frames.py` turns a body's bones onto CJ's axes while keeping its own joint
  positions, weights and vertices. At rest, no vertex moves. Output is in `SourceArt/Shared_Rebound/`.
- Checked in Blender. Scott's Alert re-baked on CJ matches Scott's own body playing it. Re-baked clips on
  rebound Kyle and Zoe, played the way UE plays them, stand straight.
- **In UE (done 2026-11-13, built and seen in game):** all 24 clips are in
  `/Game/DCC/Characters/Shared/AnimsFixed/`. The 20 non-CJ clips are re-baked, and CJ's 4 are copied unchanged. Bodies
  `SK_{ArmsOut,DiceWinged,OfficeAirplane,Vaughn,Zoe}_Rebound` all sit directly on `SK_DCCCrawler_Skeleton` (no more
  per-body `_Fixed_Skeleton`), with materials and sockets copied from the old meshes. C++ (anim set, onboarding looks,
  allies, Nuclear Family, crowd) points at the new assets. The player and ally Blueprint defaults were re-pointed and
  saved. The gear bench hides the old `Shared/Anims` folder. Before/after: `Docs/images/cj-spine-before-after.png`.
- **Left over:** 8 placed actors in `Lvl_ThirdPerson` (the old RPG level) still store the old clips and meshes as
  per-instance overrides. MCP cannot save World Partition actors. Fix: open the level in the editor, select the
  `BP_DCCEnemy_*` allies and reset Mesh and animation fields to default, then save. The old `Shared/Anims`,
  `*_Shared` and `*_Fixed` assets can be deleted once nothing references them. Socket transforms were copied as-is,
  so expect held props to need a nudge on the bench.
- **Also found:** importing a mesh onto the shared skeleton reset its per-bone translation modes to `Animation`.
  The asset was restored from git, and `DCCRetarget::EnsureForMesh` enforces the modes at runtime anyway. FBX
  armatures must be named `Armature`, because any other name becomes an extra root bone in UE.
- **Rule from now on:** a new Meshy clip goes through `rebake_clip_to_shared_rest.py`, and a new Meshy body goes
  through `rebind_mesh_to_shared_frames.py`, before either is imported against the shared skeleton.
- **Companion:** borrowed clips are retargeted rotation-only, relative to each rig's inverse-bind rest pose,
  with Hips motion scaled to body height. Verified by screenshot against each clip played on its own crawler.

---

## 8. The System AI's voice

Generated offline with Kokoro (borrowed from The Familiar's `voices/`) by `Tools/gen_onboarding_content.py`.
That script is the **single source of truth** for every System window and encounter line; edit the wording
there and re-run it.

Four candidates, each reading the same two lines, are in `SourceArt/Voice/SystemAI/_audition/`:

| Voice | Blend | Character |
|---|---|---|
| concierge | bf_emma + af_nova, 1.06× | Hotel front desk that knows your blood type. Corporate cheer over menace. |
| gameshow | am_puck + am_michael, 1.08× | Daytime TV host, all teeth |
| **thehouse** (chosen 2026-11-05) | bm_george + bm_fable, 0.96× | Friendly Stakes' The House: slower, lower, already knows how this ends |
| hostess | bf_isabella + af_bella | Warmer, the friendliest possible threat |

**Zoe picked The House.** It's now `DEFAULT_VOICE`, and all 24 lines are rendered in
`SourceArt/Voice/SystemAI/thehouse/`. **Import that folder**, not `concierge/`. The concierge renders are
left on disk for comparison and can be deleted. To re-render after editing the wording, run
`python Tools/gen_onboarding_content.py --voice`.

---

## 9. Content suggestions: what we can build with models we already have

Everything here has an **existing model in `Content/` or `SourceArt/`** unless it's marked 🆕 (needs a Meshy
generation). The guide is the tone bible: corporate cheer over menace, Denver-specific, punch at the
format, not at grief.

### Enemies (tongue-in-cheek, mostly ready)
| Name | Model | Gimmick |
|---|---|---|
| Miller Moth (Seasonal) | Swarm08 ✅ | Denver's real June moth plague. Swarms the lights; break the lamps to scatter them. |
| Kombucha Mother | Slime ✅ | Splits when hit; the babies are "the culture". |
| Storage Unit Lot #4471 | ChestMonster ✅ | Mimic. The System auctions it before the fight; winning the bid gives it +HP and better loot. |
| Xeriscape Enforcement Officer | Cactus ✅ | Fines you (gold) for standing on grass tiles. |
| Recreational Mushroom (Unlicensed) | Mushroom ✅ | Spore cloud reverses your controls for 3 s. |
| HOA President (Snapping) | TurtleShell ✅ | Turtles up; only hits from behind (a "variance request") count. |
| Smart Doorbell, Always Recording | Beholder ✅ | Ranged; records your moves, then announces your next one to the audience. |
| Goblin Tax Preparers | Smilestory_Goblin ✅ (FBX, import) | Come in threes and "file" for half your gold unless killed in order. |
| Skeleton Crew (Minimum Staffing) | Smilestory_Bonecrawler ✅ | Only ever two of them; kill one and another clocks in. |
| Parking Enforcement Sentinel | Smilestory_TombSentinel ✅ | Boots your feet in place (root) for overstaying in one spot. |
| DoorDash Hound | MotorcycleDog ✅ (static, needs rigid anim) | Fast hit-and-run; leaves a bag behind that might be food (heal) or might bite. |
| Rental Scooter Ostrich | RobotOstrich ✅ (static) | Charges in straight lines; you can ride it after you beat it (the Rover system already exists). |
| Sprinkler Heron (Denver Water) | MechanicalHeron ✅ (static) | Turret that soaks the floor, and wet floors conduct the next spark. |
| LIQUIDATOR Energy Mascot | Super_Can_Mascot ✅ | Sponsor mini-boss; drinking its drop gives you +speed and −sleep. |
| Influencer Seraph | Paragon Muriel ✅ (fully animated) | Boss: heals whoever has the most AI Favor, including you. |
| Wellness Coach | Paragon Zinx ✅ | Boss: "buffs" the party with mandatory positivity that drains mana. |
| Lava-Spitting Llamas | 🆕 | Classic DCC energy. A llama-trek company from the foothills. Spit leaves lava puddles. |
| The Hoarder of Aurora | 🆕 boss | **Arena made of junk**: every prop is a throwable pickup (the carry/throw system already exists). He throws furniture; you throw it back. |
| Zoo Escapee Monkeys | 🆕 | Steal your equipped trinket and run. Chase them to get it back. |
| Casserole Neighbours | Nuclear Family ✅ | Already built: "They brought a casserole. They brought it at you." |

### Places (each pack is already installed)
- **Home wing:** `Modern_House_V1`, `Beach_house`, `Modern_villa_kit` (bedrooms, kitchens, garages).
- **Safe room:** `GymEAP` (gym, for workouts and practice) or `Diner` (hot food, a bartender who becomes the Game Guide).
- **Floor themes:** `NY_Subway` → *RTD Light Rail, Forever* · `Thai_Market` → *Federal Blvd Night Market* ·
  `Modular_Sewer_Kit` → *Cherry Creek Storm Drains* · `Dam_city` → *Chatfield Reservoir* ·
  `Synthwave_city` → *Colfax After Dark* · `Viking_village` → *Renaissance Faire (Larkspur)* ·
  `Egyptian_Temple_kit` → *Museum of Nature & Science, After Hours* · `Ice_Station` → *A-Basin, Closed for the Season*.

### Items and loot
- Personal items (one per crawler, equipped from the start).
- Denver consumables: Green Chile (fire resist), Altitude Adjustment (oxygen can, +stamina), Rockies
  Bobblehead (trinket, nods at every crit), Light Rail Day Pass (one free teleport to the safe room),
  Lift Ticket (one free climb).
- Real weapons from `Weapon_Pack` and `Atris_swords`; class icons from `RPGClassIcons` for the sheet and hotbar.
- Loot boxes already exist (Bronze → Celestial). Give each a System unboxing line.

### Game-y things (the Elyra's Tales lessons)
- **Rank Trial**: the 100-man gauntlet already exists. Turn it into a timed score attack with S/A/B ranks
  and a leaderboard read out by the System.
- **Sparring minigame** in the safe room gym: an NPC swings left/right/overhead; parry by direction. It levels
  Martial Arts and costs no art.
- **Mission board** in the safe room: the three quest tiers from `next-evolution-plan.md`, offered as cards.
- **AI Favor saves**: at 0 HP with Favor available, the System "rewrites" the death once a floor, live, for ratings.
- **Daily** (session) challenge, read out at session start: "Today's sponsor would like to see someone die
  to a mushroom."

---

## 10. A much wider animation library (Zoe's request, 2026-11-05)

**The problem:** each crawler shipped with 3 to 8 Meshy clips, so the whole party shares 24, with no real idle,
no hit reaction, no death, no sitting, no emotes beyond a nod and three dances. The Companion now plays any clip
on any crawler correctly (rest-pose-relative retarget, §7), so **every clip we add is immediately usable by
everyone**. The game side needs `DCC.FixCrawlerRetargeting` run first.

Sources, best fit first:

| # | Source | Size | Fit with our rigs | Cost | Notes |
|---|---|---|---|---|---|
| 1 | **Meshy's own animation library** | several hundred presets (IDs run 0 to 696); Fighting alone is 146 | **Perfect**: the same auto-rig that made our 24-bone skeletons, so zero retargeting | Mostly Pro (a few free per category) | Auto-rig a crawler in Meshy, pick clips in the Animate panel, export. Also an API (`action_id`, up to 10 clips a request), and the catalog is public JSON, so a script could pull a curated set for all six crawlers at once. **Start here.** |
| 2 | **Mixamo** | thousands | Very close: `mixamorig:Hips/Spine/Spine1/Spine2/LeftArm...` map almost 1:1 onto Meshy's `Hips/Spine/Spine01/Spine02/LeftArm...` | Free (Adobe account) | Needs a name map (about 24 lines). Good for idles, hit reactions, deaths, sitting and emotes. |
| 3 | **Quaternius Universal Animation Library 1 + 2** | about 260 clips | Retarget needed: a 65-bone UE5-style skeleton, and we use the 24 bones it shares with ours | **CC0** (Standard free, Pro $9.99) | Clean, game-ready locomotion and combat. Safe to ship anywhere. |
| 4 | **UE5 mannequin animations** (Game Animation Sample, the Third Person template) | 500+ | Game side only, through UE's IK Rig + IK Retargeter (manual chains, since the auto-retargeter doesn't know Meshy rigs) | Free | High-quality locomotion for in-game movement, where blending matters most. |
| 5 | **Our own mocap** | unlimited | Through a BVH/VRM pipeline | Free | **XR Animator is already installed** (The Familiar folder) and turns webcam video into motion. Act a move out, capture it, retarget it. Best for signature moves (CJ's Fire Fingers, Scott's lacrosse wind-up). |

**Plan:**
1. Pick a shortlist of about 40 clips that fill real gaps: idle, idle variants, a hit reaction, a death, a stagger,
   a sit, a cast, a two-handed swing, a block, a dodge roll, a cheer, a taunt, a facepalm, a shrug, a point, a wave,
   a sprint and a crouch-walk.
2. Pull them from Meshy (#1) for one crawler. Because all six share one skeleton, one download covers everyone.
3. Companion: add the `.glb` to `animationLibrary` and the actions to `roster.json`. They're in the wheel the same day.
4. Game: split with `Tools/split_glb_anims.py`, import against `SK_DCCCrawler_Skeleton`, and finally build the
   proper AnimBlueprint (idle/walk/run blend plus montage slots) that CLAUDE.md has wanted since August.
5. Mixamo (#2) for whatever Meshy lacks; write the bone-name map once and reuse it.

## 11. Progress log

- **2026-11-05**: Came back after two months. Built the onboarding systems in C++ (`Onboarding/`:
  per-crawler stages, HUD gating, Solo Leveling-style System windows, personal items, sky beacon, dungeon
  entrance, solo trials with a weighted random encounter table, safe-room triggers), plus crawler identity
  in the game mode (`?Crawler=CJ` or tagged bedroom starts). Development Editor build ✅ (two builds, no
  numbered DLLs). Diagnosed the stretched-model bug (translation keys on shared clips) and added
  `DCC.FixCrawlerRetargeting`. Wrote all onboarding text and 24 System AI voice lines (Kokoro, offline) with
  4 audition voices. Built Crawler Companion v0.1 (login, DCC sheet, 3D model with 15 actions, desktop
  buddy). Converted Vaughn to `.glb`. **Not yet done:** anything in the editor (§3 list); nothing committed.
- **2026-11-05 (later)**: Zoe chose **The House** as the System AI's voice. All 24 lines were re-rendered in it.
- **2026-11-05 (later still)**: Zoe heard the first House take as slow and robotic. Two causes: it was spoken one
  sentence at a time (which resets the intonation every sentence), and it was slowed to 0.96×. Synthesis now
  works a paragraph at a time, and four faster House takes (`house_*`) are in `_audition/`, waiting for a pick
  before re-rendering. Companion: a real standing idle (`Idle_Stand`, built from Agree_Gesture's neutral first
  frame plus a breath; "Alert" is now "Look around"); a middle-click-drag action wheel, like The Familiar's, on
  both the sheet and the buddy; and an audience chatter feed behind the model, from the game's own
  `DT_DCCChatterLines.csv` with the same bucket odds and running gags. That feed is rolled locally for now;
  `pushLive()` is the hook for real in-game chatter once the relay exists.
- **2026-11-05 (evening)**: Zoe decided to **voice the System AI herself**, processed, rather than use any TTS
  voice. Built the System Voice Studio (`cd Companion && npm run studio`): live monitoring through the effects,
  a 24-line teleprompter, recording, a glitch button (live, or marked onto a take), synthesised boot-up and
  shutdown intro/outro, six presets, and export straight to `SourceArt/Voice/SystemAI/zoe/`. Offline renders
  were verified by measurement (no clipping, after adding an output trim). **The mic and live paths have not been
  tested; they need Zoe at a microphone.** The §3 import step should use `zoe/` once she has recorded.
- **2026-11-05 (night)**: Added one-click launchers (desktop shortcuts with icons, folder launchers that set
  themselves up, and a shortcut maker for friends), then a real **installer**: `npm run dist` builds
  `Companion/release/Crawler Companion Setup 0.1.0.exe` (240 MB, every model bundled). Verified by running the
  packaged app as Scott. Packaging bug found and fixed: electron-builder strips `examples/` from node_modules,
  which silently removed three.js's model loader. Added an animation-expansion plan (§10).
- **2026-11-05 (late)**: **The Table, phase 2 of §5, is done.** A WebSocket relay (`Start The Table.bat`), plus a
  Companion **Table** button, a Party panel, a shared dice log, sheet sync and live chatter. Tested end to end:
  server, a scripted "Scott" and a scripted "game", with CJ in the real Companion. CJ saw Scott online, saw Scott's
  natural-20 roll, and the game's chatter line arrived in CJ's feed. Installer rebuilt with it. **Next for the
  Table:** phase 3, the top-down map image, and the UE side pushing chatter and tokens (needs the editor and a
  `WebSockets` module dependency, which is a reflection-free C++ change).
- **2026-11-05 (later still): THE INTRO IS PLAYABLE IN PIE.** Editor started, then over MCP:
  - Imported `DT_DCCSystemWindows` and `DT_DCCRandomEncounters`; added the 3 personal-item rows to `DT_DCCEquipment`.
  - Built the whole area (`Tools/build_onboarding_wing.py`, 159 actors under outliner `DCC/Onboarding`, around
    x=-30000 y=30000): six furnished bedrooms with tagged starts and personal items, Home Street, the plaza with
    the archway entrance and sky arrow, six solo trial arenas with nav, and the safe room with both triggers.
  - **Real bug found and fixed:** `BP_ThirdPersonGameMode` was parented to plain `GameModeBase`, so
    `ADCCGameMode` (spawn selection, late-joiner routing, DCCHost, and now crawler identity) had **never run in
    play**. Reparented to `DCCGameMode`; its pawn, HUD, GameState and controller settings were kept, verified by
    read-back.
  - `Tools/pie_test_onboarding.py` walked the flow and verified each beat: spawned as CJ in CJ's bedroom with HUD
    0, the board game equipped as a trinket, the announcement, the door teleported him alone into Trial 1, and the
    encounter rolled "Off-Duty Mall Cops", correctly renamed. The System windows render in game.
  - **Not tested yet:** killing the trial enemies through to the exits, the safe room and the HUD unlock (no input
    injection; needs a real play), and two players at once.
  - **Waiting on Zoe (the editor needs a human for these):** (1) click **Import** on the "24 changes to source
    content" prompt (the voice lines); (2) **File > Save All**, because the World Partition actors and the
    equipment rows exist only in memory until then; (3) console: `DCC.FixCrawlerRetargeting`, then save
    `SK_DCCCrawler_Skeleton`. The skeleton's `BoneTree` is read-only over MCP; every bone currently reads
    "Animation", which confirms the stretching diagnosis.
  - **Next:** the player pawn uses one mesh for everyone (Zoe's), so CJ looks like Zoe. The crawler's own mesh
    should follow `CrawlerId`. The bedrooms are overexposed (point light plus auto exposure in a white box).
  - Gotcha: the editor throttles itself when it isn't the foreground window, so game time runs roughly 4x slower
    than real time. Wait on state in scripts, never on fixed sleeps.
- **2026-11-05 (night 2): each crawler wears their own body in game.** Zoe did the three editor steps (voices
  imported, Save All, retarget fix run and saved). Added `UDCCOnboardingComponent::CrawlerMeshes` (an editable
  CrawlerId-to-mesh map: CJ→SK_HockeyWings, Scott/Kyle/Marcel→their `_Fixed` rig-fit meshes, Vaughn→SK_Vaughn_Shared,
  Zoe→SK_Zoe) and `ApplyCrawlerLook()`, which runs on the server and through `OnRep_CrawlerId` on clients. It swaps
  the mesh, re-hangs gear (`UDCCEquipmentComponent::RefreshAttachments`), sets the nameplate name, and restarts the
  loop animation (`ADCCCharacterBase::RestartLoopAnimation`; without it the swapped body stood in T-pose because
  the loop cache still said "idle"). PIE-verified: spawned as CJ in `SK_HockeyWings`, animating, board game
  equipped, intro through to a Collections Agents fight.
  - Investigated and **ruled out** a suspected identity race: the restore succeeds on its first attempt, in game
    time. A backgrounded editor barely ticks PIE (one "next tick" took 17 real seconds), which made it look late.
    The restore now retries until possessed anyway, as insurance.
  - The bedroom lights are warmed (900 intensity, warm colour). **In memory only: needs Save All.**
  - Not yet seen: the body swap on a second, networked client (the OnRep path), and the jersey texture at full
    resolution (the test screenshot caught it still streaming).
- **2026-11-06: the World Dungeon is a generated floor, and a fight on it is real.** Ported Elyra's room-and-corridor
  layout (`Rooms/DCCDungeonGrid`, `Rooms/DCCTaleFloor`) instead of placing more geography or porting the Godot
  bestiary. Enemies are the ones already in the project (Debt Eater, Beholder, Thornback, mold, Shell Company,
  intern, notary, and the rest of that roster). They walk the grid with movement input, because a runtime floor
  has no navmesh and `MoveToActor` was the reason generated fights stood still. The far room holds The Interim
  Manager (Voldemortgage on floor 3) plus Debt Eaters, and those stairs stay locked until that room is clear.
  Three floors, then home. Development Editor build was a real link (`UnrealEditor-DungeonCrawlerDenver.dll`
  17:30, no numbered DLL). PIE: the plaza arch dropped CJ onto floor 1 (6 rooms, 361 open cells, one chest, eight
  enemies, feet stayed on the floor). A Debt Eater closed 600 units, then a Debt Eater and a Beholder hit CJ
  for real (misses against Evade 14, Last Call fizzled and spent its mana). CJ went down to death saves because
  the test stood him in that fight. **Not seen:** walking to the stairs, floor 2, or floor 3. The editor was
  closed before that check. To play: reopen, finish the trial and take ONWARD, walk the plaza arch after the
  first fight, or run `DCC.EnterTale`.
- **2026-11-06 (evening): the opening was drawing the city, and CJ's room was blown out.** The bedroom bulbs were
  still the engine default (5000, unitless) in white boxes, and the third-person camera looked over the 3 m
  houses at the rest of the map. Lumen and ray tracing are unchanged. At BeginPlay the onboarding settings dim
  every point light in the home wing (rooms 500, the street 250, warm, no shadows) and raise an 18 m dark
  canyon around Home Street that stops just past the plaza arch. The sky arrow shows from the moment they wake,
  and its light is 1800. Tale-floor blocks no longer cast shadows, and those room lights are 4000. Development
  Editor link at 18:14 (`UnrealEditor-DungeonCrawlerDenver.dll`, 3,762,176 bytes, no numbered DLL). **Not seen
  in PIE** — the editor was left closed. Reopen to play. Still not seen from earlier today: walking the dungeon
  stairs, floor 2, or floor 3.
- **2026-11-12: the World Dungeon is a playable run.** Zoe asked for "Elyra's Tales, but DCD". The floor layout
  was already ported, so this pass ported the run loop on top of it (all in `Rooms/DCCTaleFloor`):
  - Pay per floor, a heal on the stairs, a finale bonus, and a results window.
  - AI stand-ins in empty party seats. Allies now follow along the grid (`TickFollowLeader`), because a runtime
    floor has no navmesh.
  - Narrator rewrites in place of permanent death (`ADCCCharacterBase::ReviveQuietly`, hooked in `RollDeathSave`).
    Before this, a crawler who bled out on a tale floor stayed dead for the rest of the session, because nothing
    respawns players.
  - `DCC.QuickPlay` and the `dcc.AutoQuickPlay` cvar, so a run no longer waits on the owed bedroom and trial
    placement.

  Development Editor build was a real link (`UnrealEditor-DungeonCrawlerDenver.dll` 16:43, 3,796,480 bytes, no
  numbered DLL). **Not seen in PIE.** To test: open the editor, press Play, and type `DCC.QuickPlay`. Walk to
  the blue room and kill the boss and its adds, which opens STAIRS DOWN. Repeat for floors 2 and 3, and check
  the results window. Still owed after that: gates (`gate_mode.gd`: wave-hold arenas, a board in the hub).
- **2026-11-12 (later): item pop-ups.** Zoe asked for Elyra's item system as "a video game style pop up". It is
  ported from `notices.gd`, with rarity colours after `enchanting.gd`, in `UI/DCCHUD_ItemToasts.cpp`. A card
  slides in on the right for each new thing: a bag item, an equipped piece, a potion, a loot box, or gold
  (several coins in a row fold into one card).
  - Each card has a drawn icon in a rarity frame, the name in the rarity colour, the rarity and slot, and stat
    lines. Gear also gets a comparison against what is in that slot: green UPGRADE, red Weaker, or "Replaces X".
  - Up to three show at once and the rest queue. Cards time out on real time, so they still clear during a
    pause.
  - The HUD diffs the owning crawler's replicated state each frame instead of using an RPC, so every source gets
    cards with no new plumbing: pickups, chest and corpse loot, tale payouts, achievement boxes, and the personal
    item. It shows even before the HUD is issued, because picking up your personal item in the bedroom deserves
    a card.

  Development Editor link with no numbered DLL. **Not seen in PIE.**
- **2026-11-12 (evening): a party menu, and the World Dungeon works for clients.**
  - **F2 opens the party menu** (`UI/DCCSessionMenuWidget`, plain C++ Slate, no widget asset; helpers in
    `Session/DCCSession`). It does these things:
    - Pick your crawler. This is remembered in GameUserSettings and sent as `?Crawler=` when you join; the host's
      pick applies to their pawn at once.
    - **Host this game**: `UWorld::Listen` opens the running game on port 7777 without a reload, falling back
      to `open <map>?listen`.
    - **Invite codes**: IPv4 and port packed into Crockford base32 (`K7M2Q-9TB4X`), one per reachable address,
      Tailscale first, then the same-Wi-Fi one. Each has a Copy invite button.
    - **Join** takes a code or a plain address.
    - **Who's here**: crawler, player name and ping.
    - **Start the run (everyone)** for the host. It becomes "Bring everyone into the run" while a floor is live,
      and it skips anyone already on the floor.
    - **Leave game** for clients.
  - A launched (non-PIE) game opens on the party menu. So does any session after a failed join or a dropped
    connection, which shows the reason. `DCC.Party` toggles the menu from the console.
  - **The tale floor replicates a layout, not geometry.** `ADCCTaleFloor` is now replicated (`LayoutSeed`,
    `LayoutFloor`, `bLayoutLive`). Every client rebuilds the same floors, walls, lights, signs and crates from the
    seed (`BuildGeometry`, and `SpawnRoomDressing` on its own random stream). Only enemies and chests come from
    the server. Before this, a client would have got blocks with no colours, blank signs, and possibly no floor
    collision.

  Development Editor link, no numbered DLL. **Not seen in PIE.** To test: Play with Number of Players = 2 (Listen
  Server), press F2 on the host, then Start the run. Still owed for friends on other PCs: **a packaged build**.
  Nobody else has a copy of the game yet.
- **2026-11-12 (night): first packaged build.** `D:\Builds\DungeonCrawlerDenver-2026-11-12.zip` contains the
  Development Win64 build, the VC++ prerequisites and `HOW_TO_PLAY_TOGETHER.txt`. BuildCookRun took 1h 10m and
  the build is 3.0 GB unzipped.
  - `DefaultGame.ini` now has packaging settings: cook `Lvl_ThirdPerson`, and always cook `/Game/DCC` and the
    Ice_Station crates, which are loaded by path at runtime. The project name is now "Dungeon Crawler Denver".
  - **The first cook crashed on a real bug.** Console names are case-insensitive, so the `dcc.QuickPlay` cvar
    and the `DCC.QuickPlay` command collided, which is fatal at startup. The editor would have hit it too. The
    cvar is now `dcc.AutoQuickPlay`.
  - Smoke test: the exe launches, the map loads in 2 s, there are 0 errors in the log, and the game mode is the
    DCC one (`[DCC Spawn]`), with CJ's body applied.
  - Not checked: the party menu on screen, and a real two-PC connection.
- **2026-11-12 (late): the loot box screen.** **O** opens it; the code is `UI/DCCHUD_LootBoxScreen.cpp`, with
  input captured by `UI/DCCLootScreenInput`. It is modelled on a hero-shooter loot box screen:
  - **The row:** every sealed box sits in a row along the bottom as a gift box in its tier colour, cheapest
    first. The selected box is bigger and bobs. Choose with A/D, the arrow keys, the mouse wheel, or a click.
  - **Opening:** hold Space (or hold the mouse on the selected box) for 0.75 s. The box shakes harder and a bar
    fills. Keep holding and the next box starts charging once the reveal lands, so one long hold opens a stack.
  - **Open all:** hold R for 1.2 s to open everything at once, as one burst with a grid of cards (32 shown,
    then "+N more").
  - **The reveal:** the box shakes itself apart, then a flash and rays in its tier colour. The contents fly out
    as cards with the item pop-ups' rarity colours and drawn icons, plus the name, rarity, slot and stats.
  - **Server side:** `ADCCCharacterBase::Server_OpenLootBoxBatch` opens one box or a batch. Gear goes into the
    **bag**, not onto the floor (`TryOpenLootBox` now takes a looter), gold goes into the purse, and boons apply
    at once. It replies with `Client_LootBoxReveal(FDCCLootBoxReveal)`.
  - **Where boxes open (a rule change):** a Safe Room, **or anywhere nothing hostile is within 25 m**
    (`CanOpenLootBoxesHere`). The World Dungeon has no Safe Room, so a cleared room counts.
  - Item pop-ups pause while the screen is open, because it shows its own reveal.
  - `DCC.GiveBoxes [n]` gives everyone n boxes of each tier, for testing or for the DM.
  - The older Tab-menu "claim all" reveal, a line of box props in the world, still exists and is untouched.

  Development Editor link, no numbered DLL. **Not seen in PIE.**
  - **Content gap:** `DT_DCCLootBoxTables` holds only 2-3 item entries per tier, drawn from about 30 equipment
    rows and 8 boons, so reveals will repeat a lot. More box content is the obvious next step.
- **2026-11-13: loot content, batch 1.** `Tools/gen_loot_content.py` is now the source of truth for box loot.
  Running it writes the JSON in `Docs/` and a readable `Docs/loot-catalogue.md`, and it refuses to write if any
  mesh path or table reference is wrong.
  - **43 new pieces of gear** across all six tiers: Bronze 9, Silver 8, Gold 8, Platinum 7, Legendary 7,
    Celestial 4. Every one uses a real mesh from an installed pack (forge swords and hammers, Atris blades,
    Weapon_Pack, Viking helmets and shields, gym weights, a kettle, a grenade). Two are cursed
    (Customer of the Month Plaque; Sponsor's Signet). Two have reach (a spear and a halberd). The grenade is
    thrown, and three glow. The voice follows tone bible section 5, and every Legendary item cites its terms of
    service.
  - **12 new boons**, 20 in total.
  - **Rarity for the 28 existing items.** The CSV never had a Rarity column, so all existing gear read as
    Common, with no colour in the pop-ups or the loot reveal.
  - **All six box tables rewritten.** Each has 10-17 gear entries, mostly from its own tier, some from the tier
    below, and a long shot from the tier above. A box averages about 2 pieces of gear plus 0.5-1.8 boons, plus
    gold that scales from 5-25 (Bronze) to 600-1200 (Celestial).
  - **Owed, with the editor open:** `python Tools/import_loot_content.py`. It adds and writes the new gear,
    then applies rarity by **reading each existing row and writing it back whole**, because set_rows may
    replace rather than merge. It then rewrites the boons and box tables, reads back a few rows to check, and
    saves. Nothing has been imported yet.
  - Grip offsets are zero, so new weapons may sit oddly in the hand until they are nudged.
  - **The bag holds 12 items** (`UDCCInventoryComponent::Capacity`), so a stack of boxes overflows it fast. The
    overflow lands at the crawler's feet and nothing is lost, but the bag may want to be bigger.
- **2026-11-13: the gear bench (F3, or `DCC.Bench`).** This is DCD's version of The Familiar's pose bench. Code is in
  `Source/.../Bench/`.
  - **What it does:** an orbit camera on your own crawler, plus a left-hand panel.
    - **Body:** swap to any crawler's body.
    - **Animation:** every clip on that body's skeleton, found through the asset registry, with a filter box.
      Play, pause, scrub, step a frame, and speed.
    - **Gear:** equip any row of DT_DCCEquipment.
    - **Nudge:** move, turn or scale one of four things:
      - an item's grip on every body;
      - an item's grip on this body only (this wins over the every-body grip);
      - a socket on this body (it moves everything held there);
      - a bone on this body, layered on top of whatever animation plays.
    - The selected socket or bone gets an axis gizmo. Changes show at once; **Save** writes them.
  - **Where the numbers live:** `Content/DCC/Bench/DCCBench.json`. It is staged into packaged builds as a plain
    file (`DirectoriesToAlwaysStageAsUFS`). A packaged build cannot write into its own pak, so it saves to
    `Saved/DCCBench.json` instead and reads that first; copy that file over the Content one to keep it.
  - **How the game uses them (`Bench/DCCBenchData`):**
    - Grips replace the DataTable's GripOffset in `UDCCEquipmentComponent::RebuildVisuals`, and add a scale the
      table never had.
    - Sockets are written onto the body's mesh asset when it is loaded or put on.
    - Bones are applied in `USkeletalMeshComponent`'s bone-transforms-finalized callback, bound on every
      character in BeginPlay. That callback runs after the pose is evaluated and before socket attachments and
      rendering read it, so a nudged hand carries its sword. Ragdolls are skipped.
    - The DataTable and mesh assets themselves are never edited.
  - Development Editor link, no numbered DLL. **Not seen in PIE.**
- **2026-11-13: saves, the hub and shops, and skill gear.**
  - **Saves** (`Session/DCCSaveSystem`, `UDCCCrawlerSave`): each crawler's progress lives on the host as
    `Saved/SaveGames/DCC_<Crawler>.sav`.
    - **What's kept:** level, XP, gold, ability scores, skills and ranks, Favor, bag, pack, stowed remains,
      loot boxes, equipped gear, achievements, class, and onboarding stage.
    - Properties are exported by name through reflection, so new fields on those structs are saved
      automatically. Unknown keys are skipped and missing ones keep their defaults.
    - **Load** happens when identity is restored on possession. **Save** happens every 60 s (a world
      subsystem), on Logout, when a run finishes, after a shop trade, in pawn EndPlay, and at world shutdown.
    - Only the pawn that loaded a crawler may write that crawler's save. That stops a fresh pawn or a respawn
      corpse from clobbering it.
    - Console: `DCC.Save`, `DCC.WipeSave <Crawler>`.
  - **Concourse Zero** (`Rooms/DCCHub`): Denver International, repossessed, reopened as Crawler Services.
    - Built at runtime and deterministically, so every machine builds the same walls locally.
    - Contents: a Safe Room volume, two shopkeepers (`Dialogue/DCCHubVendors`, with stock in constructors so
      clients agree), a Departures gate into the World Dungeon, the sponsor kiosk sign (O), and signs.
    - Quick play (`DCC.QuickPlay`, or the `dcc.AutoQuickPlay` cvar) now lands here. Every run, and the
      SURFACE pad, returns here. The party menu's Start the run uses `ADCCTaleFloor::EnterEveryone`.
  - **The shop screen** (`UI/DCCShopWidget`) opens automatically when Shop is picked on a vendor, replacing
    the old scroll list.
    - Buy cards show rarity, slot, stats, an upgrade/weaker comparison, and the item's skill with your Rank.
    - Buying puts gear in the bag (the old menu force-equipped it). Selling pays half value.
    - Server-checked via `Server_ShopBuy` / `Server_ShopSell`.
  - **Skills, per the Crawlers Preview** ("the name of the weapon is also the name of the Skill"):
    - **Weapons:** `FDCCEquipmentDef::WeaponSkillId`. Rank adds to the attack roll, and Rank 5 adds a damage
      die. Untrained attacks roll at Disadvantage and call `RecordUntrainedAttempt`, which is how skills are
      learned.
    - **Explosives** (`SplashRadius > 0`, `ADCCCharacterBase::ThrowExplosive`):
      - Before the throw, an Int handling check with `HandlingSkillId`. A natural roll at or under
        `FumbleOnNatural` detonates at your feet (Goblin Explosives 1-4, or 1-3 at Rank 5). A fail is a dud.
      - Then a Throwing attack. A miss scatters by the margin in feet.
      - The blast hits everyone in the radius, party and thrower included, at half damage at the edge.
      - Sparks, smoke and fire Niagara effects plus a light flash.
      - Each explosive has a cooldown (`AttackCooldownOverride`).
    - **First Aid:** `FDCCConsumableDef::LinkedSkillId` / `HealPerSkillRank`, an Int check that adds heal per
      Rank.
  - **Content** (`Tools/gen_loot_content.py`):
    - 18 skill items: a weapon for every Attack Skill, plus 9 explosives across Explosives Handling, Goblin
      Explosives and Incendiary Device Handling.
    - 3 First Aid kits and 12 book-skill rows.
    - Weapon skills tagged on existing and batch-1 gear. The batch-1 grenade is now a real explosive.
    - Explosives added to the box tables.
  - **Owed, with the editor open:** `python Tools/gen_loot_content.py`, then
    `python Tools/import_loot_content.py`. Until then, shop rows whose items are not in the tables are simply
    hidden, and weapons have no skill.
  - Development Editor link, no numbered DLL. **Nothing here has been seen in PIE.**
- **2026-11-13 (later): roguelike runs, and the arcade.**
  - **The World Dungeon is an endless roguelike** (`Rooms/DCCTaleFloor`).
    - There is no last floor. Clearing a floor grants every player a box on a climbing ladder: floors 1-2 Bronze,
      3-4 Silver, 5-6 Gold, 7-8 Platinum, 9-10 Legendary, then Celestial. Gold and XP are paid too.
    - Each floor deeper: enemy level +1 (and +1 more every two floors), STR/CON/DEX +1 every two floors, one
      more fight room every three floors, bigger groups, and better chests. Every fifth floor is a boss floor
      (Voldemortgage).
    - The stairs carry a sign that says what clearing this floor pays and the threat below.
    - The SURFACE pad means cashing out: +20 gold per floor cleared and a little Favor. Dying out gets no
      cash-out bonus. That is the push-your-luck.
  - **Skills grow by use:** every floor clear runs `UDCCSkillComponent::RunSkillAdvancement`. Marked skills roll
    to rank up, and skills tried untrained may be learned.
  - **Per-game profiles** (`Session/DCCProfile`): `Profile_<Player>.sav` on the host, one number per game per
    stat. The stats are `Crawler.BestDepth/Runs`, `Climb.BestHeight/Summits/FastestSummit`,
    `Kart.BestLap/Races/Wins` and `Neon.BestDistance/Runs`. These are separate from the DCD character save,
    and the player's name is the key.
    - `ADCCGameMode::RestoreOnboarding` now makes name and crawler agree: after travel the crawler is recovered
      from the name, the host falls back to their party-menu pick, and the name is then set to the crawler.
  - **The arcade** (`Source/.../Arcade/`):
    - **The Den** is the lobby. Stand on a game's pad to vote. When everyone has voted it starts in 5 s; once
      anyone has voted, it starts in 20 s at most. The panel shows every game's leaderboard.
    - The games:
      - **Dungeon Crawler Denver:** the main level.
      - **Fourteener:** co-op climbing up a ledged peak to "14,115 ft".
      - **Repo Rally:** three laps in rovers against four autopilot repo men.
      - **Neon Mile:** endless streamed synthwave road with seeded traffic; a crash or leaving the road sends
        you back to the start, and there is a 150 s limit.
    - Each non-DCD game runs on `/Engine/Maps/Entry`. It is chosen with `?game=` (`DCCArcade::Travel`, server
      travel, seamless) and builds its world, sky and PlayerStarts at runtime. Each one returns to the lobby
      by itself.
    - A launched (non-PIE) game starts in the lobby once (`-nolobby` skips this). The party menu has an Arcade
      lobby button for the host. `DCC.Arcade [Game]` travels from the console.
    - `/Engine/Maps/Entry` was added to MapsToCook.
  - Development Editor link, no numbered DLL. **None of this has been seen running.** If server travel
    misbehaves in Play-in-Editor, try `net.AllowPIESeamlessTravel 1`, or test in a standalone or packaged
    build.
  - **The originals rule:** these are original games in those genres (co-op climbing, kart racing, synthwave
    driving), not recreations of specific games. Keep their names, characters and art our own.
- **2026-11-13 (evening): new direction. An arcade of minigames, with DCD as gate roguelike runs.** Zoe: rather than
  a long-term RPG, use the gates for roguelike runs and prefer other minigames.
  - **Arcade DCD now starts in Concourse Zero.** The travel URL carries `?Hub=1`, and `ScheduleQuickPlay` skips
    the bedroom and city. That makes DCD shop, then gate, then endless run.
  - **Dead Air** (`Arcade/DCCArcadeHaunt`) is an original found-footage minigame. The crew films the old
    mansion on Capitol Hill for a paranormal stream.
    - **The house:** the dungeon generator's layout from a replicated seed, roofed and dark, with flickering
      bulbs, a flashlight on every crawler (built locally), and drifting cold-light anomalies. The thing in the
      deepest room is worth the most. One monster per room walks the grid.
    - **Recording:** V toggles `ADCCCharacterBase::bRecordingFootage`, which is replicated. Footage per 0.2 s
      is the sum, over subjects in a 25° cone within 25 m with clear line of sight, of value × centredness ×
      closeness.
      - Subject values: anomaly 4, the deep thing 15, monster 10, a monster attacking someone 25, a teammate
        hurt in the last 2 s 30, a teammate downed 20.
      - Each player has 120 s of tape. Dying halves your footage.
    - **Upload:** after 5 minutes, only crew alive inside the van (the foyer) upload. Views = footage × 137.
      Profile stats: `Haunt.BestViews/TotalViews/Plays`.
    - **HUD:** a body-cam overlay while recording (REC, tape, a live shot-quality meter, views on tape), plus
      the arcade panel.
  - **All arcade games now respawn dead players** after 6 s (`ADCCArcadeArena`). Nothing else in the project
    respawns players.
  - The lobby now has five pads: DCD, Dead Air, Fourteener, Repo Rally and Neon Mile.
  - Development Editor link, no numbered DLL. **Not seen running.**
- **2026-11-13 (night): character select before the Den.** A launched game now opens on the **front door**:
  - `ADCCFrontDoorGameMode` and `ADCCArcadeFrontDoor` run on the Entry map: a lit stage with your crawler on it.
  - `UDCCCharacterSelectWidget` lists the six crawlers down the left, with each one's best records from `DCCProfile`.
    Click a name or press Up/Down to swap the body on stage. Enter, or the button, travels to the Den.
  - The pick is remembered, so a returning player just presses Enter.
  - `DefaultEngine.ini` now sets `GameDefaultMap=/Engine/Maps/Entry` and `LocalMapOptions=?game=...DCCFrontDoorGameMode`.
    The editor startup map is unchanged. A launch on any other level still goes through the front door (`MaybeStartInLobby`).
  - New `DCCSession::SwitchCrawler`, now also used by the F2 party menu. It saves the old crawler, then sets the body
    **and the player name**. Before this, an F2 switch changed only the body, and it reverted on the next travel
    because identity follows the name.
  - Development Editor link, no numbered DLL. **Not seen running**: the camera framing and lighting are untested.
    In PIE, try `DCC.Arcade FrontDoor`.
- **2026-11-13 (night, later): the main menu. No typing needed.** Zoe asked that every action be a polished button.
  The front door's character select is now a main menu (`UDCCCharacterSelectWidget`):
  - Six crawler chips. The body on the stage swaps as you pick.
  - **PLAY** goes to the Den.
  - **HOST A PARTY** listens, then goes to the Den. The party menu opens there with the invite ready to copy.
  - **JOIN A PARTY** joins the invite on the clipboard. `DCCSession::FindInviteIn` finds the code inside the
    whole pasted message.
  - **REJOIN LAST PARTY**, **POSE BENCH** (opens the F3 gear bench on the stage), and **QUIT**.
  - The invite text now says to copy the message and click JOIN A PARTY. The F2 party menu gained
    "Join the invite I copied" and "Main menu" (solo) buttons.
  - **Smoke-tested** by launching `-game` and taking screenshots. It boots into the menu, CJ is on stage, and
    the buttons render. Host, join and play travel were not clicked through.
- **2026-11-13: the pose bench as its own program.** This follows The Familiar's `Pose bench.lnk` pattern.
  - Double-click **`Pose bench.lnk`** in the project folder. It runs `Tools/pose_bench.bat`, which starts the engine in game mode
    on `ADCCBenchGameMode`: the front door stage with the gear bench open and nothing else.
  - Save writes `Content/DCC/Bench/DCCBench.json`, the same file the game reads.
  - The bench's new Quit button (or Esc) exits. It warns once if there are unsaved changes. In game, the same
    button reads "Close".
  - Verified by launching the shortcut. The bench opens on CJ and the log shows `DCCBenchGameMode`.
  - Startup takes about 70 s, because it is the editor's engine running uncooked content.
- **2026-11-13 (spine fix)**: Found the real cause of the twisted hips and backwards-S spine: the Meshy rigs disagree on
  bone axes, not just bone lengths (§7). Re-baked 20 clips and rebound 5 bodies onto CJ's axes, repointed code and
  Blueprints, built, and confirmed CJ standing straight on the gear bench. Not committed.
- **2026-11-13: playtest fixes (Zoe played Neon Mile).**
  - **The party menu stopped opening at every level load.** Before, every launched-game level opened it, so it appeared
    at the start of every minigame. Now it opens on its own only after a failed join, or once after HOST A PARTY with
    the invite.
  - **Front door: crawlers faced away.** The stage now turns the body to the camera every frame. A start rotation was
    not enough, because something turns the pawn after it spawns.
  - **Neon Mile, spaced for the loose rover handling:**
    - The road is wider (half-width 1150, lanes 680 apart).
    - Traffic is at most one car per 1000-unit slot, so cars are about 750+ units apart and never block all three lanes.
    - Traffic starts at chunk 3 and fills from 30% to 75%. From 1.2 km a slot can hold two cars side by side, with one lane open.
    - A smaller crash margin.
  - **Neon Mile, decorated:**
    - The traffic looks like cars: cabin, tail lights and underglow.
    - A neon grid ground, glowing posts, palms, and a skyline of towers with neon rims.
    - A neon arch with the distance every 1 km.
    - A striped retro sun that stays at the end of the road.
    - Thinner fog.
    - Scenery uses a new `bCollide=false` `Block()` option.
  - The DebugGame compile succeeds. The Development Editor build waits for the game window to close. **Not seen in game yet.**
- **2026-11-13: pickups, gauges, moving traffic.**
  - **Personal items (CJ's board game and the others) now go into the bag**, with a feed line and the item card.
    They used to equip themselves silently. If the bag is full, the item is equipped instead, so it is never lost.
  - Ground gear also gets a feed line now, plus a notice when the bag is full. Before, a full bag left the item on the
    floor without a word.
  - **New vehicle instrument cluster** (`UI/DCCHUD_VehicleGauges.cpp`), replacing the rough tick dial:
    - a speed arc in km/h (cm/s x 0.036), with a scale and a needle cap;
    - a boost ring and a status label;
    - an altimeter tape on a log scale (a ground trace from under the rover), with climb rate;
    - Slate fonts, so the text stays crisp.
  - **Neon Mile traffic now drives.** New `ADCCNeonTrafficCar` (a reflection change, so the editor must restart):
    - It moves at about 50 km/h. Only its start, start time and speed replicate. Each machine moves it from the
      shared server clock.
    - The server keeps the stretches 7 to 11 chunks ahead of every rover stocked with traffic.
    - Boost pads (glowing chevrons) are on about two in five stretches. They are checked on the driver's machine and
      on the server, and both call `GrantBoost`.
  - The DebugGame compile succeeds. The Development Editor build waits for the editor to close. **Not seen in game.**
- **2026-11-13: Fort Tiner, points, tickets, the prize counter, round-end vote, editor tool.**
  - **`Tools/editor_ctl.py`** has five commands:
    - `status`: what is running, whether MCP is up, whether PIE is running.
    - `shot`: captures only the Unreal windows, via PrintWindow by handle; never the desktop.
    - `save`: saves through MCP `save_assets([])`.
    - `close [--nosave]`: a normal close; the editor asks about unsaved work itself.
    - `kill`: only on request.
  - **Tickets** are the arcade's own money (profile `Arcade.Tickets`). Payouts:
    - Fourteener: points become tickets.
    - Repo Rally: by finishing place.
    - Neon Mile: 1 per 25 m of each run.
    - Dead Air: views / 100.
  - **Cosmetics**: `Arcade/DCCCosmetics` has 13 items across Head, Back, Armor and Aura, built from engine shapes.
    Each item follows a head or back socket but is placed in the character's own facing.
    - `UDCCWalletComponent` on every crawler mirrors the profile, replicates what you wear, and handles buy, wear
      and take-off requests on the server.
    - The **Prize Counter** is a gold pad in the Den, plus a PRIZES button on the main menu.
  - **Round-end vote** (arena base): PLAY AGAIN or BACK TO THE DEN buttons. Majority wins; a tie or no votes
    goes to the Den. It is decided once everyone votes, or after 20+ s. Used by Fourteener, Repo Rally, Neon Mile
    and Dead Air.
  - **Fourteener points**:
    - 1 per 100 ft of new height;
    - summit 100;
    - first up 50;
    - beat-the-clock bonus;
    - whole crew up 50 each.
  - **Fort Tiner** (base camp at the foot):
    - a log palisade with its gate facing the peak, two watchtowers;
    - a trading post, bunkhouse and assay office;
    - a flickering campfire, a flag, a well, and the goat (the mayor);
    - players start around the fire.
    - **Four townsfolk** (`ADCCFortTinerNPC`): Sheriff Dusty, Ma Ore, Old Gus and Banjo Bea. Their lines live in
      `Tools/gen_fort_tiner_lines.py`, which also writes the Voice Studio script.
  - **NPC voice lines without import:** the studio exports to `SourceArt/Voice/NPC/<Speaker>/VO_<Row>.wav`.
    `ADCCDialogueNPC::PlayVoiceFor` plays the file at runtime (`Dialogue/DCCVoiceLines`, 16-bit PCM, about
    25 m falloff) and keeps the text up for as long as the line plays.
    - Packaged builds: copy `SourceArt/Voice/NPC` to `<Game>/Voice/NPC`. This is not automated yet.
  - **Bug found by the Fourteener smoke test: every arcade game spawned players at `/Engine/Maps/Entry`'s own
    PlayerStart near the origin**, which is inside the mountain in Fourteener. With nobody in the world yet, every
    start ties on clearance and the first one iterated wins. `ADCCArcadeArena::SpawnStarts` now removes any start
    it did not place.
  - **Verified by `-game` launch and window screenshot:** CJ starts inside Fort Tiner by the campfire, and Sheriff
    Dusty and Banjo Bea stand at the gate in their ten-gallon hats.
  - **Not verified:** the Den shop, the round-end vote, the ticket payouts, and a recorded line actually playing.
    The Voice Studio changes passed a syntax check only.
- **2026-11-13: hold-to-climb, fall damage, and Fourteener hazards, routes and co-op.**
  - **Climbing works Zoe's way now, everywhere:**
    1. Equip Climbing (hotbar).
    2. Hold the left mouse to grab the wall in front and climb. Holding while walking into a wall also grabs it.
    3. Release the button, or run out of stamina, and you drop. Right mouse held climbs down.
    - Without Climbing equipped, a wall is never grabbed; clicking one shows a hint.
    - `ADCCCharacterBase::TickHoldToClimb`, `TryGrabWallAhead` and `HintEquipClimbingIfWall`.
  - **Fall damage** (`ADCCCharacterBase::Landed`, server): free up to 6 m, then it rises to all of your HP at 20 m.
    `FallSafeUntil` suppresses it.
  - **Fourteener mountain:** ledges on every face.
    - The express face (toward the fort) has one every 12 m and double the rockfall.
    - The three switchback faces have one every 6 m, staggered, plus ice.
    - **High Camp** (the shelf at mid height) is a checkpoint, and you respawn there (`OnRespawned`).
  - **Hazards:**
    - **Rockfall:** replicated as start and time. A rock shakes at the top for 1.5 s, then falls and stops at the
      first ledge. A hit costs 15% HP and knocks you off.
    - **Gusts:** a 3 s warning, then 4 s of triple climb cost on one face.
    - **Ice:** double climb cost.
  - **Co-op:**
    - Standing on a ledge above a climber ropes them in: cheaper climbing, no fall damage, and +1 point per 2 s
      for the belayer. A rope is drawn between you.
    - Two or more resting on one ledge for 3 s pitch a camp: +25 each, double stamina regen there, and it becomes
      the team checkpoint.
  - **Not verified with real input:** the hold-to-climb feel, the hazards hitting climbers, belays and camps.
    The launch test shows the round running with no errors.
- **2026-11-13: climbing smoothness, a climb test, Fourteener art, and editable NPC lines.**
  - **`DCC.ClimbTest [0-3|all]`** (`Arcade/DCCClimbTest.cpp`) automates a climb:
    - It climbs each face to the summit with infinite stamina and hazards off (`dcc.ClimbHazards 0`).
    - It logs jumps, stuck time, drops, frames with the capsule in rock, and frames with the camera in rock.
    - Run it with `-ExecCmds="DCC.ClimbTest all"`.
  - **Root cause of the top-of-ledge glitches:** generic walls got an unrotated 5 m `ADCCClimbPoint` box centred on
    the surface. That box blocked Visibility traces (so you could grab or stand on air), climbers were held against
    the box rather than the rock, the top was capped 18 m above the grab, and the box's top and bottom never
    replicated. The fix:
    - Plane-mode climb points (`WallNormal`/`WallPoint`, replicated, no collision).
    - The lip is found to the centimetre with no cap.
    - The dismount goes over the lip.
    - Swept climbing.
    - Easing onto the wall (`ClimbStepToward`, 7 m/s) removed an 81 cm grab snap and a 191 cm High Camp snap.
  - **Ledges are crawled over** (`BeginLedgeCrawl`): out along the underside, round the lip, onto the top. The path
    runs on the server and on the climber's own machine. The hidden ledge collision is as deep as the boulder.
  - **Climbing camera:** pulls out, faces the wall, skips collision tests, and eases back afterwards.
  - **HUD:**
    - The chat starts minimized.
    - The arcade status box shows for 60 s, then only alerts (`!`-prefixed lines) as a slim banner.
    - NPC speech wraps, and the nearest speaker's line shows as a subtitle.
  - **Fourteener art** (`ADCCArcadeArena::Prop`/`Paint`, real pack meshes, cook dirs added in `DefaultGame.ini`):
    - Mountain: rock outcrop ledges; cliff-rock tiles on every face; no summit overhang; tents and supplies at
      High Camp; a cairn and brazier at the summit; boulders; pines; grass; a distant range.
    - Fort Tiner: Viking log cabins, wooden watchtowers with flags, braziers, a blacksmith (forge, anvil, bellows,
      grinder, rack), carts, a pulley, tables, crates, barrels and tents.
  - **NPC lines live in `SourceArt/Voice/NPC/fort_tiner_lines.json`.** The game reads them every round.
    - The Voice Studio has Edit line, New line and Delete line, saving straight to that file (with a .bak).
    - `gen_fort_tiner_lines.py` now seeds the JSON and refreshes the compiled fallback `.inl` from it.
  - **Verified:** the climb test passes all four faces with no jumps or drops; screenshots of the fort, the climb
    and the summit; the studio starts with no errors.
  - **Not verified:** the studio's line editing has not been clicked through.
- **2026-11-13 (later): Fourteener items, a bigger mountain, a trimmed HUD, and the trailer.**
  - **The mountain is twice the size:** 96 m tall (`TopZ` 9600), base faces 24 m wide (`WideHalf` 1200), the
    upper half 14 m (`NarrowHalf` 700). High Camp is at 48 m. Fort Tiner moved out to match (`FortCenter`).
  - **Climbing items** (`Arcade/DCCClimbItems`), all Fourteener-only:
    - Tools, used with **Q** and cycled with **T**: Grappling Hook (pulls you up to the ledge above), Piton (a
      private rest point on the wall), Trail Mix (refills stamina).
    - Boosts, which last the round: Chalk Bag (cheaper climbing for a while), Crampons (ice does not slip), Wind
      Cloak (gusts do not shove), Hard Hat (absorbs one rock), Safety Line (one free fall).
    - Artifacts are trophies kept in the profile (`Trophies`), banked only if you **survive the round**: the
      Ceremonial Knife (evidence to stall the mining company, a keepsake for the main game), Platinum Ore
      (sold at the Prize Counter for 150 tickets), the Assay Ledger and the Claim Lantern.
  - **Chests** (`Arcade/DCCSupplyChest`): random climbing items on the ledges, an Outfitter's Crate at base
    camp with every item, and artifact caches high up and at the summit. Each player can loot each chest once.
  - **Prize Counter:** a trophy vault with SELL buttons for anything that has a ticket value.
  - **Minimal minigame HUD:** no chat feed, quest tracker or Tab hint in arcade games. Health shows only where
    the game can hurt you; stamina, hotbar and the tool panel only in Fourteener.
  - **Lighting:** the sun and summit light were softened (they washed out the crawlers). Trailer bots no longer
    show "personCharacter" nameplates.
  - **Gear bench: Save now writes only the entry on screen** (that item's grip, or that socket or bone). Other
    entries in `DCCBench.json` stay as they were on disk; Quit still warns about other unsaved changes.
  - **Trailer pipeline:** `DCC.Trailer capture <dir>` plus `Tools/make_trailer.py`, which renders frames at
    30 fps and has ffmpeg (`D:\Tools\ffmpeg`) add the letterbox, title and `Content/Songs/Swept Away.mp3` into
    `D:\Builds\Fourteener_Trailer.mp4`. Waiting on Zoe's hat fixes before the final render.
- **2026-11-13 (evening): summit celebration, climbing tuning, bench cosmetics, ice.**
  - **Summit:** `Arcade/DCCFireworks` plays a synthesized fanfare for everyone, shows a big "<NAME> REACHED THE
    SUMMIT!" banner, and sets off ten bursts of fireworks over the peak (lit instanced sparks plus synthesized
    pops; no pack has firework art or sounds). The climber gets +150 XP and a Climbing skill mark. There is also
    +2 XP for every new 100 ft climbed.
  - **Climbing is harder and rewards Rank** (`DCCRuleset`). Cost per second is `17 - 0.6*Rank` (min 6), and speed
    is `70 + 8*Str + 14*Rank` cm/s. A Rank 1 novice spends about 70% of a Con 4 bar on a 6 m pitch; Rank 10 about
    a quarter, at twice the speed.
  - **Ledge fixes:**
    - Climbing up beside an outcrop now crawls over it.
    - The crawl-over no longer treats a chest's pickup sphere as "in the way". That was the face 0 stall.
  - **Gear bench:**
    - Category buttons (All, Hats & cosmetics, Main Hand, Off Hand, Head, Body, Trinket), a search box, and A-Z
      sorting.
    - The arcade cosmetics (hats, packs, shoulders, auras) are listed and can be tried on and nudged. They save as
      grips keyed `Cosmetic.<Id>`, and the wallet applies them everywhere.
  - **Ice patches** are now rounded glazes painted with `Ice_Station/MI_ice_01`, not blank pale rectangles.
  - **Climb test:** stays on the summit 8 s, walks across ledges and High Camp, logs what is above any stall, and
    reports stamina per 6 m pitch. Faces 0, 1 and 3 summit. Known: the bot can grab a ledge slab's outer face
    from below and drop back about 5 m (harmless, but worth a look). Face 2 has not been rerun since the fixes.
- **2026-11-13 (night): cosmetics follow the head, and the bench can take things off.**
  - Hats and other head cosmetics now turn and tilt with the head bone, and packs with the upper spine (auras
    stay level). The wallet compares each anchor bone's current rotation with its rest pose, so it works on every
    Meshy body even though their bones point different ways.
  - Gear bench, **ON THIS BODY**: click the body (or the Show/hide button) to list everything it has on, gear and
    cosmetics, each with **Nudge** and **Remove**.
  - Not yet seen with an animation playing. If a hat sits tilted on one body, a "Grip: this body" nudge fixes it.
- **2026-11-13 (late): Repo Rally got a Fourteener-style kit.** Chosen because the race was the thinnest of the
  arcade games (oval, four repo men, laps, tickets by place) and a race maps cleanly onto that kit. Dead Air
  already has its footage loop. Neon Mile was just playtested and already has traffic and boost pads.
  - **Items** (`Arcade/DCCRallyItems`), all Repo Rally:
    - Tools, used with **Q** and cycled with **F** (the car's **T** is the radio): Tow Cable (slows the car
      ahead), Wheel Boot (a clamp dropped behind you), Lien (spins out the car leading you).
    - Boosts, which work the moment you drive over them: Nitro (a long boost), Studded Tires (the next wall,
      spike strip, boot or tow truck does not stop you), Quiet Plates (the repo men stop shoving you).
    - Seized goods in the infield: Pink Slip and Lot Manifest are keepsakes; Seized Chain sells for 80 tickets
      and the VIN Plate for 45. They bank into the profile's `Trophies` only if you **finish** (place above 0).
      A DNF, and the lot keeps what you were carrying.
  - **Pads** are per driver, so friends never race for the only copy. Orange pads restock every 18 s. The cyan
    pit crate, a step in from the start, hands out one of everything once. The gold infield pad is the seized
    goods, once. The repo men do not pick items up.
  - **The kit lives on the rover**, mirrored from the arena. While driving, the controller possesses the car
    and the crawler is unpossessed, so a wallet on the crawler would not replicate to the driver. Ticket
    notices during the race leave from the car the same way.
  - **Hazards**, replicated as where and when so every machine draws the same thing: a tow truck crosses a
    straight after a three-second warning, and a spike strip covers part of a straight (the other side is
    clean). The repo men shove when they pull alongside. Two players in a line draft: both a little faster,
    and the leader banks up to 40 extra tickets.
  - **The lot is dressed** with impounded synthwave cars, a fence, lamps and a Mile High Impound office.
    Scenery does not collide, so a detour is not a trap. The infield goods sit far from the racing line.
  - **Payout** is one notice: DNF 10 tickets, else 60 / 45 / 35 / 25 by place, plus the draft bonus, plus 25
    if you brought cargo home. The standings panel stays up for the whole race. The prize counter sells
    seized goods that have a ticket value.
  - **Verified:** DebugGame of the standalone game target compiled and linked
    (`DungeonCrawlerDenver-Win64-DebugGame.exe`). That binary is not what the editor runs.
  - **Not verified in game.** New `UFUNCTION`s, `UPROPERTY`s and `FDCCRallyBoot` need the editor closed and a
    Development Editor build before they exist in PIE. Live Coding will not pick them up.
- **2026-11-13 (late, again): the impound has a staff, and the grid fits the party.**
  - **Lot Boss Rhee, Clerk Jan and Flagger Diaz** (`Arcade/DCCImpoundNPC`, lines in
    `SourceArt/Voice/NPC/impound_lines.json`). The Voice Studio lists them under **Mile High Impound**,
    recorded on the Clean preset (your voice, no robot). Exports land in `SourceArt/Voice/NPC/<Speaker>/`.
    They stand off the asphalt
    beside the grid. Rhee says what the race is, Jan says what the pads and the seized goods are, Diaz says
    what the tow truck and the spike strip do. A driver hears whoever is nearest. The first line is the one
    that lands before the flag; the lights wait 22 seconds so there is time for it. No recordings yet, so the
    lines are text until someone records them.
  - **Multiplayer:** the party travels together (listen server, up to 16). Everyone gets their own car, their
    own pads and their own tickets. Four of you start in the front rows with the repo men right behind, which
    is the race as it was. A fifth and onward push the repo men back a row, so nobody spawns in the same
    square. Drafting is between two players. The repo men still do not pick items up.
  - **Not verified in game.** Same editor restart as the kit.
- **2026-11-13 (night, later): Repo Rally is a city shift.** Zoe corrected the "it is a race, not a repo" pass.
  The job is repossessing cars across a city, and the race is who nabs them fastest.
  - **The reel.** Drive up on a marked car and press **Q**. Stay with it. Fatigue fills faster the slower
    the mark is actually moving, and being hooked drags the mark down, so it gets easier as it tires.
    A net, traffic, or a second truck on the same hook all speed that up. If the line stretches too far, it snaps,
    and a mark you let go of catches its breath. Two trucks finish one car faster. Splitting up covers more of
    the city. A nab's value is higher when it was quick, and the crew on the hook splits it.
  - **The city** is a 5-by-5 industrial grid, about 800 m across, built from blocks: warehouses, stacks,
    sodium lights, two street gas stations, and a dispatch yard in the southwest block. Heavy traffic is
    ghost cars that steal your speed when you drive through them, and that slow a mark you herd into them.
    Amber columns (and a percent once the reel has started) mark the targets. The minimap is bottom left.
  - **Roles, this shift only, not saved.** Bays by the gate: Runner (faster, weaker hook), Net (Q throws a
    net after you switch to it with F), Winch (longer line, harder pull), Tank (fuel lasts, boosts last).
    You start with a tab of 48. Street gas and the bays bill the tab, and the tab can go red. The yard pump
    is free until you owe, then Jan closes it. In debt, Night Shift hunts you and a second debtor pulls the
    other crew off the marks. A rival who does more of the reeling than you do takes the car.
  - **Three minutes.** Tickets are by banked score, plus a place bonus. Rhee, Jan, and Diaz say the rules.
    Jan's party hat is gone. The lines are in `impound_lines.json` (Voice Studio, Clean preset, no new gear).
  - **Look.** Grungy industrial blockout. The synthwave car meshes are not used. The shopping list, with
    scale and import paths, is `Docs/RepoRally_Models.md`. Style shots are in `SourceArt/RepoRally/reference/`.
  - **Not seen in game.** New rover fields (`RallyDuty`, `RallyPlate`, `RallyStrain`, plus the earlier
    `RallyEngine` / `RallyBoostExtra` / `RallyBody`) need the editor closed and a Development Editor build.
    DebugGame of the standalone target does not deploy into a running editor.
- **2026-11-13 (night, later still): the hook is a shot, and the drop is at the yard.** Zoe replaced the fatigue reel. The city, gas, debt, roles, nets, beacons, and minimap stay.
  - **The shot.** Right mouse raises a short aim camera (the mouse owns it; it does not recenter). Q fires along that camera. The server sweeps from the truck. A marked car starts a reel onto the back bumper. Any other car is a fine (score and tab). A wall or a miss is just a miss. A miss that passes close to a skittish car spooks it.
  - **The tow.** The line pulls the mark onto the bumper. It pulls faster when the mark is slow, and a net still slows a runner. Pulling through the cars boxed around a mark scars it and drags. Boosting while it is on the bumper scars it too. Q in the yard, while it is docked, drops it. Q anywhere else cuts the line and pays nothing. Pay is speed from hook to drop, plus condition. A wreck (damage over 80) pays poorly.
  - **The waves.** The shift starts with parked cars. Around 40s they are boxed in, around 85s they drive, around 130s some of them leave the ground when a truck gets close or a hook misses. One line per mark. A second truck nets, blocks, or takes a different car. Rival crews only hunt debtors. They do not take marks.
  - **Words.** The gate, the rules board, the status lines, the kit blurbs, the lobby pitch, and Rhee, Jan, and Diaz all say aim, bumper, yard. Lines regenerated into `impound_lines.json`. No new recordings.
  - **Not seen in game.** `Server_FireHook` and `bRallyHeld` are new reflected fields, on top of the city fields that were already waiting on an editor restart. DebugGame of the standalone target does not deploy into a running editor.
- **2026-11-13 (late): prop textures fixed; Fourteener feel, sound and light (compiled, NOT yet deployed).**
  - **Black prop textures fixed and saved:** Dune Popcorn, Pokemon Master Trainer, Minion Eyes, Scott's lacrosse
    stick, the water bottle. Cause: Meshy's unnamed glTF materials all imported as one `Material_0` (see
    CLAUDE.md). Each now has `Props/<Name>/M_<Name>` with its own texture; the original meshes point at them.
  - **Falling** (`Arcade/DCCClimbAmbience.cpp`): gravity x1.75, air control 0.12, lateral friction while falling.
  - **Climbing look:**
    - Climbers sit 18 cm further off the wall (faces were sinking into the cliff tiles).
    - The crawl-over arc clears the lip by 6 cm instead of 25.
    - The body tilts with the path over a ledge (`TickClimbTilt`), belly to the rock, up to 80 degrees.
  - **Edge detection:** with no rock behind you at chest or waist height, you let go and fall (no more climbing on
    air past the mountain's corners).
  - **Hazards are heard, not read:**
    - `Warn()` no longer posts text.
    - Rocks crack loose and land where they are in the world (synthesized, 3D, audible up to about 120 m).
    - A landing within 20 m shakes the screen (`AddScreenShake`, zero-sum control-rotation wobble).
    - A gust whooshes past, loud on its own face.
  - **Ambience:**
    - Endless synthesized wind, louder with height and gusts.
    - Birds below 45% height.
    - StarterContent fire crackle at the campfire and the summit brazier.
    - `Swept Away` six seconds in, then again every few minutes.
  - **Light, every arena:**
    - Sun x1.5 and sky fill x0.55 (real shading instead of flat).
    - Fog x0.3 (it was bleaching everything past a few metres).
    - A post-process volume: exposure -0.4, bloom 0.25, contrast 1.08, saturation 1.1, slight vignette.
  - Needs: editor closed, Development Editor build, then a look in game. The tilt shows only for the climber
    and the host (other players see the crawl without the lean).
- **2026-11-13 (night 2): climb pace and loop, taller mountain, hotbar, Den decor.**
  - **Fourteener is 160 m** (`TopZ` 16000, High Camp at 80 m), with ledges every 8 m (express 15 m), 4.2 m deep.
    The round is 15 minutes.
  - **Overhangs between ledges:** 45-degree wedges you cannot crawl over, so you traverse around them.
  - **Climbing pace:**
    - Speed is `25 + 4*Str + 5*Rank` cm/s (a Rank 1 novice moves about 46 cm/s); stamina cost per second is
      `5.2 - 0.18*Rank`.
    - The climb clip's play rate follows real vertical speed (`TickClimbAnimRate`; 29 cm/s = 1x). It pauses when
      you hang still and runs backwards on the way down.
    - The ledge crawl moves at 2.2x wall speed.
  - **Seamless climb loop:** `A_DCC_ClimbLoop`, made by `Tools/make_seamless_loop.py` from the re-baked stair clip.
    The hips drift (85 cm up, 33 cm forward per cycle) is removed, and the last 12 frames ease into the first.
    `DCCCrawlerAnimSet` prefers it, and falls back to the stair clip.
  - **Hotbar:** 1 = first skill, 2 and 3 = quick items, 4 and 5 = next skills. Quick slots start empty and fill
    with the first useful pickups (Fourteener tools via `GiveItem`, consumables via `AddConsumable`). The key uses
    the item; an empty item frees its slot.
  - **Arcade hands:** hand-socket gear is hidden in the arcade arenas. The save is untouched.
  - **The Den:** each vote pad is dressed as its game (`Arcade/DCCDenDecor.cpp`).
  - **Gust:** no text any more (it bypassed `Warn`); fixed in code, needs a build.
  - **Repo Rally:** reviewed and functional in code (hook, reel, tow, drop, waves, debt, roles, payouts). Zoe wants a
    vaporwave city, dense decor, solid traffic to steer around, a tow camera that frames both cars, and an
    on-screen drop prompt. Not started: Grok was mid-edit in the same files.
  - **KMHR 5280 AM radio show** (*Altitude Sickness* with Dale Brandvold): a conspiracy call-in show with sponsor ads
    that keep cutting in. The script and cut guide are in `Docs/radio-show-altitude-sickness.md`. All 102 lines are in
    the Voice Studio under "KMHR 5280 AM" (`SourceArt/Voice/NPC/radio_lines.json`). `Tools/radio_mix.py studio`
    turns recorded lines into radio-processed segments under `SourceArt/Voice/Radio/out/`, for the rover's
    `RadioTracks`. Nothing recorded yet. The rover still plays only `RadioTracks[0]`; shuffling needs a small code change.
- **2026-11-13 (night 3): Repo Rally taken over from Grok (Zoe's call); arcade hotbar trimmed.**
  - **The city is vaporwave:**
    - Synthwave and Cyberpunk towers and domes (with collision).
    - Neon lane edges and centre dashes, lamps (1 in 4 lit) and palms along every curb.
    - Billboards, a hologram and a light on every block corner.
    - A neon arch gate and a glowing drop pad.
    - The big striped sun and mountains past the wall, under a pink dusk sky.
    - Seen in game, with no missing meshes.
  - **Traffic you steer around:**
    - Three traffic cars per street (was one). They are solid to trucks but pass through each other
      (`ADCCRover::TrafficShell`).
    - Two parked cars per street segment, in the lanes, with hidden collision.
  - **Tow camera:** while a car is hooked, the boom lifts and pulls back (up to 36 m) and centres on the midpoint
    between the truck and the car.
  - **Drop prompt:** centred, while a car is on the line. "[Q] DROP IT" in the yard (it pays); otherwise
    "BRING IT TO THE YARD" or "REELING IT IN...", with "[Q] cuts it loose (no pay)".
  - **Not seen yet:** the camera, the prompt and the traffic collision. They need someone driving, and no input
    can be faked here.
  - **Arcade hotbar:** shows only 1 to 3. The main game keeps 4 and 5.
  - **Voice Studio character voices:** the VOICE rack now has Pitch (0.1 st steps), Nasal, Deep / chest and Breathy / airy
    (`Companion/src/studio/chain.js`). On a cast line, tuning any of them saves to that speaker's `voice` in its
    `*_lines.json` (the game ignores the field), and picking any of their lines loads it. "Reset voice" clears it. The
    KMHR cast has starting voices; the Fort Tiner and impound casts start neutral.
  - **KMHR reader scripts:** `python Tools/radio_sides.py` writes one sheet per reader to `Docs/RadioScripts/`
    (casting in `SourceArt/Voice/Radio/cast.json`; Zoe has Dale, the Announcer and Marjorie). Lines are numbered like
    3.05, recorded ones are ticked. Friends name files by number; `python Tools/radio_mix.py import <folder>` files them
    for the studio and never overwrites an existing take without `--replace`.
- **2026-11-13 (late night): Fourteener hunger and strands; Repo Rally traffic, briefing and night.**
  - **Fourteener:**
    - Stamina drains `7.8 - 0.25*Rank`/s, about one 8 m pitch per bar for a novice.
    - The climb clip plays at 1x for 70 cm/s, so it is no longer faster than you move.
    - **Hunger:** drains over about 6 min (twice as fast on the wall). It caps max stamina at 35-100%, and
      starving halves recovery.
    - **Food:** Granola Bar, Green Chile Burrito, Jerky, Apple, and Trail Mix (which now feeds you too). Every
      ledge without a chest has a food cache, and there are three at the fort. Food fills quick slots.
      Everyone has a kit from the start, so hunger always runs.
    - **Gusts:** shove you ~1 m/s along the face, can tear you off below 20% stamina (a Wind Cloak halves the
      shove and holds you on), and roar on your own face with a slight shake.
    - **Sound:** far rockfall is quieter (falloff 250/5000).
    - **Shape:** ledges are 5.6 m deep and 9 m wide. Four winding strands (spires stepping round the trunk to
      64/80/112/144 m) and three rock layers (40/110/135 m). Overhang wedges are slimmer, with 2.4 m of
      headroom over the ledge below.
    - **Signs:** the route board and a new inner gate sign face the fort; the backwards outer sign is gone.
    - **Crawl fix:** the "is there a top?" trace starts just above what you bumped into, and ignores
      start-inside hits. Before, a start point inside the next rock gave a fake flat top. Tops must be under
      ~30 degrees of slope.
    - **Climb test:** every face is clean (no jumps, drops or rock clipping). The bot now stops under wedges by
      design: it climbs straight up, and wedges are meant to be traversed around.
  - **Repo Rally:**
    - **Play-again vote:** works while driving (`ADCCRover::Server_ArcadeVote`).
    - **AI cars move** (traffic, crews, running marks). They had no controller, so the floating-pawn movement
      ignored them. They get an AIController (`TickTraffic`), and the rover's keyboard branch now requires a
      PlayerController.
    - **Traffic:** drives the grid in the right-hand lane, turning at crossings with no U-turns, from load.
      Verified in the log.
    - **Parked cars** sit curbside.
    - **Low fuel** (<35%): pulsing green beams at both stations, and an edge arrow with the distance.
    - **Briefing:** from load to 12 s after the flag, a "TONIGHT'S MARKS" panel, pulsing markers or edge arrows
      on every mark, and Dispatch's `RR_Disp_Brief` on the radio. The pre-flag rules text is cut to the
      countdown.
    - **Hook aim:** zoomed view (58 FOV) and a pulsing green lock ring with plate and distance. Q fires at the
      locked mark.
    - **Ramps and boosts:** kicker ramps, two 9 m neon skyways with boosted descents, and chevron boost pads.
    - **Night:** sun below the horizon, stars, a moon, pinned exposure, more bloom.
    - **Sound:** city rumble and hum, pass-bys, horns, sirens. `/Game/Songs/Repo_Rally` is timed to end with
      the shift.
    - **Voice:** 22 new lines in `impound_lines.json`, including a Dispatch radio voice (`RR_Disp_*`, played
      when recorded). `gen_impound_lines.py --merge` adds rows without touching studio edits.
    - **Start camera:** the crawler spawns behind the truck, not inside it.
  - **Voice studio:**
    - Imported takes are saved as raw takes now (they were lost on restart).
    - A line shows done whenever its exported WAV exists. Gus's four lines were exported but unmarked.
  - **Trailer for Repo Rally:** held until Zoe says it is polished enough.
  - **Terry is an AI voice:** `python Tools/radio_tts.py <Character>` voices a KMHR character's unrecorded lines
    with Kokoro (offline), with their studio voice applied, into the studio's folders. Terry's 20 lines are done
    and listed in `SourceArt/Voice/Radio/ai_takes.json`. Segments 1 and 3 now mix complete.
- **2026-11-13 (night, later): Repo Rally street life, and the ad.**
  - **Street life** (`ADCCArcadeKart::DressStreetLife`): courtyards (garden, plaza pad, a landing pad and a
    hover car), a storefront in the sidewalk gap of each block face, and a fence around the yard with the
    gate left open. Nothing in the pass collides, and it stays off the lanes. The towers already fill the
    corners, so the new props sit only in the gaps those towers leave.
  - **The ad** (`DCC.RallyTrailer`, `Tools/make_trailer.py --rally`): the same 45-second still-frame cut as
    Fourteener. The gate and the city, the four bays, Kyle on a hook, Zoe on the skyway, the drop. Song is
    `Content/Songs/Repo Rally.mp3`. Output `D:\Builds\RepoRally_Trailer.mp4`.
- **2026-11-14: Fourteener stamina made fair and hard; sideways and wind fixed.**
  - **Why one bar lasted the mountain:** Fourteener used the crawler's real DCD stats. A levelled crawler's bar is
    ~360 (Constitution and gear), three times the 120 it was tuned for, and higher Strength also climbs faster.
  - **Fair bar** (`ADCCCharacterBase::ClimbStaminaReferenceMax`, set to 120 by Fourteener):
    - Climbing costs and recovery scale by `MaxStamina / 120`.
    - The up-climb is charged per metre (speed / 46 cm/s x 0.70).
    - Everyone gets about one 8 m pitch plus the crawl over the ledge per bar, and a rest takes ~9 s for everyone.
    - Measured in the climb test: 77% of the bar per pitch, plus about 25% for the crawl.
  - **Sideways on the wall** cost nothing and ran at 6 m/s (flying mode's default speed). It is now 70% of your
    climb speed, brakes hard, and costs climbing stamina.
  - **Gusts** now push you 1.7 m/s along the face (0.85 with a Wind Cloak), faster than you can traverse against.
    The push is applied on the server and the climber's machine alike (`FDCCClimbAmbience`), so prediction no
    longer erases it. Below 30% stamina a gust can tear you off.
  - **Getting into a car is immediate.** The "getting in" beat was the 3-4 s agree-gesture clip, played rooted.
  - Not started (Grok is on Repo Rally): the 1-in-3 angry owner who bails out and fights.
- **2026-11-14 (later): the repo truck's look, glowing marks, camera.**
  - **The truck looked mangled** for two reasons:
    - **The UV channel.** Grok's import put its lightmap on UV channel 0, the texture channel (`LightMapCoordinateIndex` 0).
      Clean re-imports of the same FBX pieces are in `DCC/Vehicles/RepoTruck/Clean/` (lightmap on channel 1), and the
      rover uses those.
    - **A magenta Fresnel rim** in `M_RepoTruck` lit nearly every face of the faceted mesh.
    - **New material:** `M_RepoTruckClean` (base colour, normal, metallic and roughness from Meshy's maps, plus a
      gentle "NeonMarkings" emissive at x5).
    - Neon underglow (pink sides, cyan ends, two small lights under the chassis).
  - **Marks glow:** `M_MarkGlow` (additive, unlit, Fresnel rim) as an overlay material, each mark in its own colour
    from its plate (`ADCCArcadeKart::MarkColour`). It pulses and brightens as the reel closes. The beacon, the
    briefing list and the hook lock use the same colour.
  - **Mark markers persist all shift** (only the "TONIGHT'S MARKS" text panel ends after the briefing).
  - **Camera:** firing the hook leaves the aim view. The aim zoom returns to a fixed 90 FOV (a shared static could
    get stuck narrow). The tow camera pulls back and up behind the truck instead of recentring between the two
    cars. The wrecker gets a longer, higher chase.
  - **Trailer:** `python Tools/make_trailer.py --rally` (Grok's `DCC.RallyTrailer`) with `Content/Songs/Repo Rally.mp3`,
    written to `D:\Builds\RepoRally_Trailer.mp4`.
- **2026-11-14 (night): full-detail repo truck, the camera bug, and the Repo Rally ad.**
  - **Full-detail truck:** the truck is now Meshy's original, not Grok's ~51 k-vertex simplification.
    `Tools/resplit_repo_truck.py` fits the 1.6 M-vertex original onto Grok's pieces (scale 5.9, a 90-degree turn),
    hands every face to the nearest piece, and exports Body/Boom/Magnet around Grok's pivots, in centimetres.
    They are imported to `DCC/Vehicles/RepoTruck/Full/` with Nanite and `M_RepoTruckClean`, and the rover uses them.
  - **Truck lights:** a key light and a rear fill (the paint is near-black at night), plus headlights.
  - **Camera bug, mine:** the aim-zoom FOV block had been inserted between the camera's if / else-if branches, so
    the chase and tow cameras never ran. After a hook shot the view stayed in the aim pose. It is moved after the
    chain. The wrecker's chase arm is 14 m, raised 4 m. Measured with a temporary `[DCC Cam]` log (removed).
  - **Ad:** `D:\Builds\RepoRally_Trailer.mp4` (1080p, 57 MB) plus `_720p.mp4` (8 MB), with `Repo Rally.mp3`.
    The close pass along the truck's side is still darkish.

### 2026-11-14 (later): Repo Rally brighter, towing that respects walls, real menus
- **Brighter night.** The street grade is now pinned at EV100 -0.5 (was 0.3..1.2 with a -0.6 bias) and the sky fill is 2.6
  (was 0.22). `DCC.RallyExposure <ev>` changes it live for tuning (lower is brighter).
- **Towed cars no longer clip into buildings.** On the bumper, the mark used to be snapped every frame to a point 7 m behind
  the truck with no collision check, so every turn swung it through the roadside. It is now a trailer: its nose hangs under
  the magnet, its body trails along the truck's path, the move is swept and slides along walls. The reel-in is swept too.
- **Menus** (`UI/DCCHUD_RallyMenus.cpp`; Repo Rally no longer uses the shared centred status box):
  WORK ORDER before the flag (marks with distance, the four steps with key caps, what pays, controls, a big countdown);
  during the shift the clock + wave top middle, THE BOARD (marks, state, reel bar, scars) top left, CREW standings top right,
  YOUR TRUCK (fuel, tab, banked, tool, what is on the line, radio) bottom right, the map restyled to match;
  SHIFT REPORT at the end (drops, fastest, fines, tab, banked, tickets, your own line) above the vote buttons.
  Data: replicated `ADCCArcadeKart::Crew`, `Board`, `FlagAt`, `RallyWave`, filled in `RefreshBoard`.
- Not hands-on tested: towing around a corner (code only). Screens checked in a solo round.

### 2026-11-14 (afternoon): Repo Rally owners fight back, truck hull, graffiti, menu polish
- **Owners fight back** (`Arcade/DCCRallyThug.*`, `Arcade/DCCRallyThugs.cpp`). About one hook in three (never in the first 20 s):
  a parked or boxed-in mark's owner comes out of the building. A Brawler (Quinn body) runs at the truck and punches it; a
  Shooter (Manny with the boilerplate rifle) stops at ~32 m and fires. Driving into one above ~30 km/h knocks it flat.
  A driving mark's driver instead stays in and shoots at the truck that has the line, until the drop. Tracers, muzzle
  flashes and a synthesized bang/thud (`ADCCRallyThug::PlayHit`, via `ADCCArcadeKart::Multicast_RallyHit`).
  The HUD tags them ANGRY OWNER / ARMED OWNER with whose car it was.
- **Truck hull.** `FTruck::Hull` 0..100, replicated on the crew row. Owners, shots and rival rams (12) take it. Under 50 the
  truck slows; at 0 it is WRECKED: the magnet lets go of the tow and will not fire. **Sitting at a gas station repairs
  20 hull a second** (free; the yard pump repairs too unless you owe). The station roof hides while your own truck is under
  it, because the chase camera sits above it. A red screen edge flashes when you take a hit.
- **Graffiti.** The Cyberpunk pack's vandalism decals, sprayed on the real tower faces (a trace from the street finds the
  wall), Brutalist wall grime, puddles in the gutters, tags on the station aprons. The sidewalk kiosks, benches, bins,
  columns, tag boards and courtyard planters now collide.
- **Menu polish.** Panels have a shadow, a tinted header and corner brackets. THE BOARD: numbered colour tiles, state pills,
  distance plus an arrow toward each mark, the reel bar, scars. CREW: place medallions, hull and fuel bars per driver,
  a DEBT tag. YOUR TRUCK: hull and fuel bars, tab and banked chips, REPAIRING / WRECKED status. The work order lists the
  owners and the hull.
- **Ad fix.** The drag-out shot ended 20 m too far and drove the truck into the far planter; it now stops mid-street.
- Dev check: `DCC.RallyTrouble brawler|shooter|hurt|station [delay]`.
- Not hands-on tested: running an owner over, and a driver shooting from a hooked runner (code only).

### 2026-11-14 (later still): HUD polish pass ("huds and meters should be the easiest to nail")
- **Crisp text.** Repo Rally's panels drew the engine's bitmap fonts scaled up (soft). They now draw Slate text from the
  engine's Roboto asset (`ADCCHUD::RallyText` / `RallyTextSize`, drop-in for DrawText / GetTextSize). Found on the way:
  Canvas draws **nothing** for `FCoreStyle::GetDefaultFontStyle` (no font asset behind it), so the speedometer's number
  had never been showing. The gauge uses the Roboto asset now too.
- **Speedometer** (`UI/DCCHUD_VehicleGauges.cpp`, every vehicle game): a solid dash pod on the bottom edge with a neon
  rim, 34 lit speed segments with a glow, a 20-segment boost row, the number and BOOST READY - LMB inside. Drawn with
  solid triangles (`DCCGauges::Band`; `RenderCore` added to Build.cs for `GWhiteTexture`), not stacks of lines. The
  altimeter only slides in while you are in the air (it used to sit there reading 0).
- **CITY map:** dark blocks between neon streets, the yard in green, G stations, marks as diamonds in their board
  colour and number, crews and angry owners in red, other players cyan, you as an arrow that turns with the truck,
  and a legend inside the panel.
- **Marks in the world** carry the board's number tile and colour; off-screen marks are a solid chevron with the number
  and distance (no more names piling up on the screen edge); tags push down instead of overlapping. Low fuel uses
  the same chevron and a GAS pill.
- **Toasts** are a card with an amber edge, under the shift clock in Repo Rally (off the road). The tow prompt is a card
  with a Q key cap. The hook lock label is a pill. The work order's marks use the numbered tiles; its bottom rows
  no longer collide with the footer.

### 2026-11-14 (evening): NPC Forge, item placeholders, character shade
- **NPC Forge** (`Tools/npc_forge.py`, Blender + MakeHuman's MPFB 2.0.18). A seed and a role (casual / worker / office) give
  the same person every time: MPFB's randomizer for the body (kept to adult ranges), a skin matching age, sex and
  ancestry, hair recoloured by ancestry and greying with age, dyed plain tops, a role outfit, sometimes a hat or glasses.
  The 13 CC0 MakeHuman asset packs (~1 GB) are in `D:\Assets\MakeHuman\zips` and installed into Blender's MPFB user data.
  `--preview` renders a lineup, `--export` writes FBX + `npcs.json`. The first 12 (seeds 300-311) are in
  `/Game/DCC/Characters/NPCs/` (`Tools/import_npcs.py`: one shared skeleton, textures at 1K, master `M_NPCPart`).
- **Retarget:** `DCC.NpcRetarget` (editor only, `Arcade/DCCNpcRetarget.cpp`; run with
  `UnrealEditor.exe <project> -ExecCmds="DCC.NpcRetarget"`) builds `IK_DCC_Manny`, `IK_DCC_NPC` and `RTG_Manny_To_NPC` in
  code and batch-retargets 12 mannequin clips (idle, walk, jog, three punches, two deaths, rifle idle/jog/fire, hit) into
  `NPCs/Anims` as `NPC_*`. Build.cs adds UnrealEd/IKRig/IKRigEditor for editor builds only.
- **Repo Rally owners are NPC Forge people now** (picked from the plate), on the retargeted clips; the mannequins are the fallback.
- **Item placeholders:** 31 models built in Blender (`Tools/build_item_placeholders.py`, contact sheet in
  `SourceArt/Placeholders/sheet.png`), imported to `/Game/DCC/Equipment/Placeholders` with flat-colour instances of
  `M_DCCPlaceholder` (`Tools/import_item_placeholders.py`, `Tools/colour_item_placeholders.py`). Guns, crossbow, nail
  and flare guns, hard hat, goggles, hairnet, headset, bifocals, crown, halo get `Mesh`. Clothing and trinkets get the new
  **`FDCCEquipmentDef::GroundMesh`** (folded garments, a ring in its box, a cheque...) so they show on the floor but
  nothing is bolted to a body. SecuritySidearm uses UnrealBucket's revolver. Every DT_DCCEquipment row now has a model.
  Grips and head offsets are untuned (F3 bench).
- **Loot batch imported:** `Tools/import_loot_content.py` (owed since 2026-11-13) ran; it needed `rv()` to unwrap the
  JSON string `get_rows` returns. DT_DCCEquipment is now 106 rows.
- **Character shade** (Zoe: characters looked "washed out grayscale... brighter and fluorescent than their surroundings").
  `ADCCArcadeArena::ApplyCharacterShade` puts `M_CharacterShade` (translucent, unlit) on every character as an overlay:
  a blend toward the scene's own colour and a soft rim in its light. Automatic from each arena's FSky (darker scene =
  stronger; tint and rim from FogColour); `FSky::ShadeStrength` / `ShadeRimStrength` override it, 0 turns it off.
- **Gotchas found:** Blender FBX for Unreal must be centimetres natively (scene unit 0.01, scale x100, apply): metres
  make Unreal scale the root bone x100, the mesh looks fine and every retargeted clip flings the body out of sight.
  Static meshes: `apply_unit_scale=False, FBX_SCALE_NONE`. A material used as a skeletal overlay or on a skeletal
  mesh needs `bUsedWithSkeletalMesh` set in the editor, or it does not draw in the game.
- Not checked yet: grips on the new guns, head items on the five crawler bodies, owners up close.

### 2026-11-14 (night): Stress Test, a damage check in the Den
- **Dead Air** was already the haunted-house game (found footage in the Capitol Hill mansion, `Arcade/DCCArcadeHaunt`). It is on a vote pad. It has not had a play pass.
- **Stress Test** (`Audit`, `Arcade/DCCArcadeAudit`) is new. Forty seconds on The Quarterly, a construct that records damage and does not fall down. Fists, weapons, spells, throws and explosives all count. The party total is the rating (80 / 180 / 340 per crawler: Meets, Exceeds, Standing Ovation). Tickets pay the rating plus a little for what you personally landed. The Den board keeps `Audit.BestDamage`.
- The Den's room is wider so the sixth pad fits. `DCC.Arcade Audit` goes straight in.
- Not seen in game yet. This needs the editor opened on the build from this session.

### 2026-11-14 (later): angry owners yell, Fourteener stamina eased
- **Repo Rally owners.** Hooking a car brings someone out. Most of the time they only scream (a Yeller): they run up, shake a fist, and leave. About one hook in three, after the first 20 seconds, they still fight (brawler or rifle) or, if the car was driving, shoot from the seat. Driving over any of them still knocks them flat. Yellers do not take hull.
- **The words** are six lines for Pryce, Nia and Holt in `SourceArt/Voice/NPC/impound_lines.json`. The Voice Studio lists them under **Repo Rally · Angry owners**. The same plate always gets the same line. Text shows on a toast and over their head before anyone records. A recording at `SourceArt/Voice/NPC/<Name>/VO_<Row>.wav` is heard on the next hook. `DCC.RallyTrouble yeller` spawns one.
- **Fourteener stamina** drains 15% slower. `ClimbStaminaMultiplier` now starts at 0.85, so ice, gusts, a belay and chalk ease off by the same amount.

### 2026-11-14 (later): PLAY into the Den accepts input again
- Play (dev) loads the front door, and PLAY seamless-travels to the Den. The menu sets the viewport to ignore input. Travel swaps in a new controller before the old HUD can undo that, so the Den draws and ticks while WASD and the mouse are dropped.
- The new HUD's BeginPlay, on any world that is not the front door, puts the viewport back in game input and hides the cursor. The Den's own pads still open the prize counter and the chop shop when you step on them.

### 2026-11-14 (night): a package the party can join
- `Tools/package_game.ps1` cooks a Development Win64 game, copies `SourceArt/Voice/NPC` in beside it, and zips it without the debugger symbols. The cook itself lands in `D:\Builds\DCD\Windows`. An older folder next to that is the November 12 game, and the script used to zip that by mistake.
- **Send** `D:\Builds\DungeonCrawlerDenver-2026-11-14.zip` (3.71 GB). `D:\Builds\SHARE_THIS.txt` says the same thing. Everyone unzips and runs `DungeonCrawlerDenver.exe`. You click **HOST A PARTY** and paste the invite. They copy that message, type the crawler password (it starts as `bidet`), and click **JOIN A PARTY**.
- Cook directories now include the mannequin clips, the Repo Rally street props, the graffiti decals, and the other art the games load by path. A launch of this build reached the front door (`DCCFrontDoorGameMode`, map up in half a second). A second PC has not joined it yet.

### 2026-11-14 (night, later): outline marks, a bigger city, a truck and gear that do something
- **Marks.** They stay on for the whole shift as a coloured rim (`M_MarkGlow`, strength about 0.4, a little thicker while the line strains). Nothing sits over the roof. Rival wreckers still have a short red column. The minimap diamonds are the same.
- **City.** Streets are 240 m apart and three blocks out from the middle. The asphalt is 36 m wide, with four cars on each street. Marks park on the sidewalk. Extra gardens, holos and lamps fill the faces. Kiosks, benches, bins and columns still stop a truck. The new dressing does not.
- **Hull.** A real wall takes hull, about 8 from a bump and about 28 from a hard hit. Chop Shop plating cuts that, and it shortens the shake. Studded tires still shrug one hit. A gas station still patches the truck.
- **Chop Shop.** Each level is larger: plating and the tank 20%, the engine 15%, the line 25%, the pit 50%. The engine also raises flight speed, the tank makes a flight last longer, and plating shortens a flight crash. YOUR TRUCK lists the five levels.
- **In and out.** Repo Rally and Neon Mile start with you beside the vehicle. E gets in. The end of a round puts you back on your feet. Enter or Escape closes the work order for that flag, and the next shift brings it back. On foot, the corner says E get in your truck.
- **Ticket booth.** The hobby jetpack hops, then hovers until a short burn runs out. The trail pack eases a climb, the cape shortens a fall, the miner's helmet is a lamp, the shoulder plates turn some of a hit, the halo regens stamina faster, and the sponsor orbs walk a little faster. Hats stay looks. The counter also sells the confetti crossbow (80), the nail gun (120) and the flare gun (100). Fists still reach 2 m. Martial arts was left as it is.
- Linked into `UnrealEditor-DungeonCrawlerDenver.dll` at 9:27 PM (one DLL, no hot-reload copy). Not seen in a round yet. The friend zip from earlier tonight does not include this.

### 2026-11-14 (night, later still): Meet the Whoops, a spare can, the Arrears Coach
- **Radio.** `Meet the Whoops` joins the KMHR playlist once `/Game/Songs/Meet_the_Whoops` exists. [T] still turns the station on and off. [C], while it is on, goes to the next song already in progress. On foot, [C] is still the selfie.
- **The show.** *Altitude Sickness* is not on the cab. The Voice Studio has the 102 lines and recorded takes, and `SourceArt/Voice/Radio/out/KMHR_full_show.wav` (13 Nov, plus segment files, no S06) is the mixed show. The rover's playlist is still the songs.
- **Yard.** Rhee, Jan and Diaz already stay at the impound for the shift. They do not walk. Jan sells one spare can for 14 on the tab. It dumps itself when the tank hits empty. The Chop Shop long-range tank also holds 30 more per level.
- **Arrears Coach.** One a shift, about half a minute after the flag. It pays about two and a half times, and a stock engine tows it at under half pace. Engine level 3 is close to normal. It does not respawn.
- Source is written. Play (dev) was open, so this is not in the DLL she is running.

### 2026-11-14 (night, last): a longer climb, a heavier truck, a little more city
- **Fourteener.** Climbing lasts about 15% longer than the last ease (`ClimbStaminaMultiplier` 0.85 to 0.74). Stamina does not come back in the air or during a stall. It starts again after you have been on the ground for just under a second. A ledge you reached refills slowly. A camp still refills fast.
- **The truck.** It sits on its tires (the hover offset was being overwritten every frame). Throttle catches harder, the wind-up to cruise is a little longer, lifting off coasts less, and a hard corner scrubs a little speed. Jumps come down a bit sooner.
- **The city.** Six cars on each street, still in the lanes. A higher deck runs along the south street. Crossing arches and a few more parked flyers are decoration and do not collide.
- **Also in this link,** because the game was closed: Meet the Whoops on the cab (`/Game/Songs/Meet_the_Whoops`), [C] for the next song, Jan's spare can, the bigger tank, and the Arrears Coach. The radio show is still not on the cab.
- Future plans are in `Docs/grok to do.md`. Nothing on that list was started.
- Linked into `UnrealEditor-DungeonCrawlerDenver.dll` at 10:45 PM (one DLL, no hot-reload copy). Not seen in a round. The friend zip does not include this.

### 2026-11-14 (late): the prize counter redone, passwords, skill bar, Chop Shop, birds, a menu style
- **Menu style.** `UI/DCCMenuStyle` is one shared look for the System's windows: dark glass, rounded corners, a neon edge, spaced capitals, and glass buttons that light up on hover. The prize counter, the main menu and the party menu (F2) use it. New menus should use `DCCMenu::Window`/`Header`/`Button`, not flat `WhiteBrush` panels.
- **Item pictures.** `Tools/render_item_icons.py` (Blender) renders 29 icons to `SourceArt/UI/Icons`. `Tools/import_item_icons.py` (MCP) brings them in as `/Game/DCC/UI/Icons/T_Icon_<Id>`. Menus load them by name with `DCCMenu::IconBrush(Id)`, so a new icon needs no code.
- **Prize counter.** It has tabs (Cosmetics, Trophies, Chop Shop), tiles with pictures, and a detail panel with a large picture and the one action button. Grok's booth guns are kept in the Cosmetics tab.
- **Passwords.** Every crawler has one, and it starts as `bidet`. The host checks it on join (`?Pw=` carries a hash, never the password). Each PC remembers a password once it has been typed. CHANGE is on the main menu and in the party menu.
- **Skill bar.** A small bar shows while a skill is used (climbing, driving, shooting) and fills toward the next Rank.
- **Chop Shop.** It is paid in scrap, earned in Repo Rally the way tickets are. It has a booth and pad in the Den and a tab on the counter.
- **Guides once.** Work orders, the rover guide and the tutorial explainers show once for each player on each PC (`DCCSession::HasSeenGuide`).
- **Fourteener birds.** Two giant birds circle the peak. From 45 s in, every 11 to 18 s, one of them dives at a climber above 9 m (a red aim line first, 12% max HP, knocks you off the wall) or drops a rock. Test it with `DCC.BirdAttack [drop]`. `dcc.ClimbHazards 0` turns them off.
- **Package.** A new friend zip with all of the above, and everything Grok linked tonight, was started at 11:35 PM. Check `D:\Builds\package_status.txt`.

### 2026-11-15 (just after midnight): build stamp, guns kept, a cluttered city with people in it
- **Build stamp.** The main menu shows `BUILD <stamp>` at the bottom. `Tools/package_game.ps1` writes `[DCCBuild] Stamp=yyyy-MM-dd.HHmm` into `Config/DefaultGame.ini` before it cooks, and the zip is named after it. A host refuses a join from a different build ("Your game is a different version from the host's ... Get the latest build"). The editor reports `dev`, and a `dev` host lets anyone in, so testing is never blocked. Code: `Session/DCCBuildStamp`, the check is in `ADCCGameMode::InitNewPlayer`.
- **Booth guns are kept.** Buying a gun used to put one row in the bag and the gun in your hand. Buying a second gun replaced the first, and the first was gone. Guns are now owned on the profile like cosmetics. The counter says EQUIP for a gun you own and IN YOUR HANDS for the one you hold. Zoe's save holds the flare gun. The confetti crossbow she bought before this fix was lost and has to be bought again (or granted).
- **Repo Rally city.** `Arcade/DCCRallyClutter.cpp` puts a shopfront row on every block face (it collides), signs and AC units on the walls, bags, boxes and crates against them, alleys, and wires over the streets. About 6,700 pieces as instanced meshes (one component per mesh, not one actor per prop). 78 NPC Forge people walk the sidewalks and break into a jog when a truck comes close. They are local to each machine (cosmetic, not replicated).
- `DCC.Peek x y z yaw pitch [delay]` (dev) puts a still camera at a point relative to the arena. The first Peek of a run gets overridden while the round starts, so give it a later delay. It is for screenshots and trailer framing.

### 2026-11-15 (night): Gate Run, a new minigame
- **What it is.** A shining gate (the Alien_Portal pack's portal, lights and sparks) opens over a dark plaza after 8 s. Walk into it. Inside is a run of 3 to 10 connected rooms. The layout is `UDCCDungeonGrid`, the World Dungeon's own, built from a replicated seed on every machine. The room count sets the rank (3-4 E, 5 D, 6-7 C, 8 B, 9 A, 10 S), and the rank sets enemy levels and stats.
- **Rooms.** FIGHT. TRIAL: step in the ring for three waves 9 s apart, then a chest. VAULT: either a 140 kg pressure plate (two crawlers, or one plus the keg in the room) or a Lights Out breaker row, opening an `ADCCPuzzleDoor`. Forcing with E always works and costs Favor. A solved vault scores more and drops a chest. TREASURE: a guarded chest. THE GATEKEEPER is in the farthest room: The Interim Manager (Voldemortgage at rank A and S), scaled up, with Debt Eater adds. Killing it opens an exit portal in its room. Step through to clear the gate.
- **The clock** is 2.5 min plus 45 s a room. If it runs out the gate collapses, and what was cleared still pays. Score is room points plus 2 per second left. Tickets go to everyone (6 to 90). Profile stats are `Gate.BestScore`, `Gate.Clears`, `Gate.BestRank` and `Gate.Runs`. A death respawns you in the entry room.
- Held gear shows here (`ADCCArcadeArena::ShowsHeldGear`). Every other arcade game still hides it, so a bought gun is invisible in the Den and the other minigames.
- Code: `Arcade/DCCArcadeGate.h/.cpp`, `ADCCGateGameMode`, and a row in `DCCArcade::Games()`. The Den picks it up automatically.
- **Dev.** `DCC.GateIn [room] [delay]` and `DCC.GateClear [room] [delay]` (no argument means every room). An argument starting with `-` is eaten by `-ExecCmds`, and the first command in an `-ExecCmds` list is often lost, so lead with a throwaway one.
- **Verified 2026-11-15** in a -game run: the plaza, the portal, the enemies in the boss room, all clears (two vaults, fights, trial, treasure, Gatekeeper), the exit, tickets, the end vote, and back to the Den with the record on the board. That test wrote 84 tickets and a 2,354-point Gate record onto Zoe's profile. Not tested by hand yet: real fights, the plate puzzle and the breaker puzzle.
- **Seen, not fixed.** The Gatekeeper (HockeyWings body) and the Debt Eaters stood in a T-pose. Their clips are assigned, so `CanPlayOnThisSkeleton` is probably refusing them after the rig-fit skeleton change. That would affect the World Dungeon too.

### 2026-11-15 (later): gates pay as you go, one hat at a time, chests creak, enemies off the crawlers' bodies
- **Gate tickets.** Every room pays the party as it falls: fight 3, treasure 2, vault 4, trial 6, Gatekeeper 12, each plus the rank (0 for E up to 5 for S). Kills pay 1 each, batched every 5 s ("+10 tickets: 10 gate kills"). The finish pays less than before (4 to 60, from the time bonus and the rank), because the rooms already paid. Verified in a run.
- **One thing on your head.** A cosmetic hat going on puts Head-slot gear (hard hat, crown, hairnet...) in your bag, and Head gear going on takes the cosmetic hat off. Cosmetic hats already replaced each other. This is `UDCCWalletComponent::StowHeadGear` / `OnGearChanged`. Built, not tried in game.
- **Chest sound.** `Items/DCCChestSound` synthesizes a latch click followed by a wooden hinge creak. It plays when a Fourteener supply chest opens for you and when the loot menu opens on any loot chest (not on a body). Built, not heard yet.
- **Enemies are not crawlers any more.** The Interim Manager (the Gatekeeper's body) wore CJ, and the Nuclear Family wore three other crawlers. They are now NPC Forge people (`Characters/DCCForgeBody`: an office worker in a suit at 1.3x, two casuals, and a kid at 0.72) with the Forge clips.
- **Fixed the T-pose and the floating.** C++-spawned enemies (the World Dungeon's and the gate's) never had a Blueprint set up their body. They stayed in anim-Blueprint mode with no Blueprint (a T-pose), with the mesh at the capsule's centre (a metre in the air). `ADCCCharacterBase::BeginPlay` now switches a body with clips but no anim Blueprint to single-node, and drops a body left at the capsule centre to the capsule's feet. Seen in a run: the Gatekeeper punches, the Debt Eaters move, and both stand on the floor.
- The Repo Rally walkers now use all twelve Forge bodies.
- **Test leftovers on Zoe's profile.** The gate tests added about 136 tickets and a Gate Run record.
- **Weapons show everywhere again** (Zoe: "we don't need to hide weapons anymore. I just didn't want them distracting in the beginning"). `ADCCArcadeArena::ShowsHeldGear` now defaults to true. Seen: the flare gun is in hand in the Den.

### 2026-11-15 (morning): Dead Air moves underground
- **The place.** Dead Air is now filmed in the Lucky Tuesday, a silver mine under the mountain (shaft No. 2, closed 1893, the shift never came up). It is still the dungeon layout from a replicated seed, and the scoring, tape, deaths and uploads are unchanged. It only looks and sounds different.
- **Drifts** have rails and ties down the middle and a timber set every other cell. **Stopes** have a cart (Desert_cave), barrels and crates (Cave_Camp), spoil rocks against the walls (kept small; a 3 m boulder blocked the camera), stalactites from the roof, and timber props in the corners. Lanterns gutter warm orange. The deepest stope is red.
- **The cage** replaces the van: an iron frame with a waist rail, a crossbar and the hoist rope, plus the sign. Footage uploads only for crew standing in it when the clock runs out. The text says cage everywhere ("until the cage goes up", "GET BACK TO THE CAGE", "tape left in the mine").
- **Ghost miners** are in about two out of three stopes. Each is a Forge worker on a slowed idle, lit cold blue, with a blue-tinted rim overlay (`M_CharacterShade` MID). It flickers in and out and vanishes if you get within 4.5 m. It is worth 9 on camera, but only while it is actually showing.
- **Sound.** Three knocks in the rock (synthesized) somewhere near you every 14 to 30 s.
- **Helmet lamps** replace the flashlights: on the helmet, carbide yellow, dimmer (4500).
- **Dev.** `DCC.MineGo <stope|driftN|ghost> [delay]` puts everyone there. Seen in -game runs: the cage, stopes, the deepest stope, a ghost miner standing in its light, and monsters closing in. Not seen yet: how the blue overlay reads on a ghost, and the knock sound. A third-person camera in a one-cell drift gets pushed in close, so a drift may feel cramped. Worth a hand test.
- The Den's Dead Air pitch now reads "a silver mine under the mountain ... Be in the cage when it goes up."
- **Wider drifts** (Zoe asked for them): Dead Air's cells are 5.6 m (`TileSize` 400 to 560) and the roof is 4.8 m, so the third-person camera has room. The cage signs now face the crew when they spawn (they read backwards before).
- **The plan for traps and ghost stories is in `Docs/dead-air-mine-plan.md`.** Ten traps, each with a warning and a way past (rotten planks over a winze, firedamp and blue lamps, hanging-wall rockfalls signalled by three knocks, a runaway cart, a flooded sump, powder crates, blackdamp, the phantom bell, the lamp-snuffer, the cave-in clock). Five ghost stories told through notes on bodies (The Platinum Man, The Knife in the Lunch Pail, The Tommyknockers' Due, The Canary, The Bell at 4:15), plus loose notes and a three-phase build order. Not built yet.

### 2026-11-15 (late morning): Dead Air's notes, stories and first traps (phases 1 and 2 of `Docs/dead-air-mine-plan.md`)
- **Bodies with notes.** Each round, 3 of the 5 stories are in the mine (all of their notes), plus 3 loose notes. Bodies are placed from the seed on every machine, so no new replicated actor is needed. A body is a Forge worker laid flat on its back (the death clip ends kneeling, so a frozen idle pose is turned 90 degrees), with a paper scrap and a faint warm light. Walk within 2.3 m to read it. A parchment card shows the story title, how far into it you are, and the note (`ADCCHUD::DrawMineNote`, 10 s). Reading while recording is +25 footage. The note text lives in `Arcade/DCCMineNotes.h`.
- **Stories.** The status panel shows "Notes: <story> 2/5 ...". When the crew has read every note in a story, the System's line goes to the event log, and a payoff ghost (or, for The Canary, a small warm light) stands still in plain view, worth 30 on camera. It appears in the deepest stope, the cage or a middle stope, depending on the story.
- **Rockfalls warned by three knocks.** The knocks are no longer random ambience. Each one is a rock coming down 3.5 s later, where the knocks were, with a dust column first. A rock that lands on you costs a quarter of your health. Rocks fall every 20 to 35 s near a random crawler, never in the cage, and every 4 to 7 s in the last 45 s (the cave-in). Rubble is cleared after 25 s.
- **The phantom bell.** Every 80 to 120 s (while more than 50 s are left) the cage bell rings three times and the status line insists the cage is going up. It lies. Finishing The Bell at 4:15 makes it honest: it rings once, at 30 s left.
- **Dev.** `DCC.MineGo body` stands you at the first body, and `DCC.MineGo readall` reads every note (story completion).
- **Seen in -game runs:** notes reading (Platinum Man 1/5, Knife 1/5), the card, the status line, a body lying in the lamplight, a rock landing, and three stories completing with their lines and "(told)". **Not seen yet:** the payoff ghosts on screen, the bell ringing (it first rings after 70 s or more), and the dust overlay on the bodies (it did not visibly grey them).
- **Still to build (phase 3 of the plan):** rotten planks and the sump level, the runaway cart, powder crates, firedamp with a lamp toggle, blackdamp and the canary that leads to good air, the tommyknockers' ledge (food for earlier warnings), and the lamp-snuffer.

### 2026-11-15 (midday): Dead Air as a dark cave inside Mount Fourteener, and the rest of the traps
- **Mount Fourteener.** The mine is now "the Lucky Tuesday mine, inside Mount Fourteener" (title, Den pitch, a MOUNT FOURTEENER sign over the cage). Marks left by everyone who came after the miners are on the tunnel walls: a 1931 USGS bench mark, a 1967 School of Mines field study, SPOOKSEEKERS WUZ HERE 04, a resort survey stake, a 1988 Alpine Rescue grid, Rourke's 1892 claim, "TO FORT TINER VIA No. 1 ADIT (COLLAPSED)", and "the 14,115 ft summit is 3,960 ft above you". There are seven new loose notes from later visitors (the 1931 survey finding the mountain taller inside than out, a 1958 uranium co-op, a 1967 field trip, a 1988 rescue tag, a 2004 ghost show, a 2009 resort survey, an altimeter reading 15,600). Four loose notes a round.
- **Dark textured cave.** The walls are lined with Cave_Camp boulders, flattened against the faces (instanced, one component per mesh). The floor is one paper-thin `MI_rock_02` tile per cell (long strips smeared the texture). The fog is darker. Some crystal-like streaks remain on the floor: polish.
- **Corridors are two cells wide** (`UDCCDungeonGrid::Dig`). That is why earlier tunnel dressing and trap placement found nothing (they looked for one-wide drifts). `ADCCArcadeHaunt::CorridorSpan` finds the middle line of a straight two-wide stretch. Rails, timber sets, carts, planks and gas all use it. `TileSize` went back to 440 (tunnels 8.8 m wall to wall, about 7 m between the rocks). The 560 from this morning made them 11 m halls.
- **Traps** (all in `DCCArcadeHaunt.cpp`, all replicated as `FDCCMineEvent`s, so everyone sees the same moment):
  - **Rotten planks** (2 a round). Two crawlers on them, or one standing still for 2 s, and they give way: 15% damage, and you land in **the sump**, a flooded tunnel under the mine with a ladder that puts you back beside the hole. Seen working.
  - **Runaway cart.** On the longest straight stretch of rails, every 40 to 60 s when someone is near: 3.5 s of rumble and squeal, then it runs the length. A hit is 20% for crew (and hurts monsters), a knockback, and it sets off powder crates. Marked "ORE RUN, STAND CLEAR". The run is laid out; the cart's run was not seen.
  - **Powder crates** (3, "CLEAR CREEK GIANT POWDER"). A fight beside one (35% a hit), a rock landing near it, or the cart sets it off: 30% to crew and 80 to monsters within 4.5 m, a knockback, a flash and a boom. Chain reactions too. Not seen yet.
  - **Firedamp** (2 pockets). Lit lamps burn blue inside one, and the HUD warns. Four seconds of a lit lamp and it flashes (20%, knockback), then it is quiet for 25 s. **L** switches your helmet lamp (`UDCCWalletComponent::Server_SetMineLamp`, replicated `LampsOff`). Seen: the blue-lamp warning and the flash.
  - **Blackdamp.** One stope is marked BAD AIR. The HUD's canary goes quiet, the edges of the screen darken, and after 8 s it costs 4% a second.
  - **The canary** (when its story is down here). A small warm light leads toward the nearest unread note. Seen.
  - **The knockers' ledge.** A tin plate "for the knockers". Stand at it 3 s to leave your crust, and every rockfall warns 2 s earlier for the rest of the round (+15 footage on camera).
  - **The lamp-snuffer.** Every 60 to 90 s a ghost blows out the lamp of someone near it for 8 s, and stays visible while it does (a good shot). Seen firing.
  - Trap moments on camera (a blast, a flash, the cart, the planks going, a ghost at a lamp) score as footage.
- **Dev.** `DCC.MineGo plank|cart|crate|gas|ledge|badair|body|ghost|readall|driftN|<stope>`.
- **Not seen yet:** the cart actually running, a powder blast, blackdamp damage, the ledge, and the payoff ghosts. Damage stacks up when everything happens at once (Zoe dropped to 25/125 in one test), so tuning should follow a real playtest.

### 2026-11-15 (afternoon): Mine Outfitters, depth and air, lightsticks, and traps you can see
- **Credits and the Outfitters.** Dead Air pays **credits** at the end of a round: uploaded views / 150, plus 1 for every note you read, plus 8 for every story the crew finished (`UDCCWalletComponent::AwardCredits`, profile `Mine.Credits`). They are spent at the **Mine Outfitters**, a fourth tab on the counter (OUTFITTERS, with a CREDITS balance). It opens from a pad inside the cage, or from the Den and the main menu's PRIZES. The upgrades sit in `DCCChopShop` with `bMine = true`, so they share the Chop Shop's levels, pricing and level pips:
  - **Air Tanks** (3): how deep you can go. Depth is walking distance from the cage, 0 to 1. Base reach is 45%, then 65%, 85% and all of it. Past your reach the AIR gauge drains over 12 s, and empty costs 5% a second. Red lanterns on timber posts mark each air line in the tunnels ("AIR LINE: 2 TANKS PAST HERE").
  - **Better Lamp** (3): carbide, brighter carbide, an electric cap lamp (white), an arc lamp. Brighter, further and wider each level.
  - **Lightsticks** (3): 2 + 2 a level each round. **G** throws one in an arc. It glows green where it lands for the rest of the round (SoulCave's glowstick material), and a ghost within 9 m of one stays in frame.
  - **Hard Hat** (2): -30% a level from rock, carts and blasts. **Rope & Harness** (1): planks give way and the rope catches you, so no sump. **Gas Meter** (2): level 1 reads firedamp distance on the HUD, level 2 halves gas and bad-air damage. **Spare Reels** (3): +30 s of tape a level.
  - Icons were rendered in Blender (`Tools/render_item_icons.py`) and imported; the editor was opened for the import and closed again.
- **HUD:** DEPTH n% (your tanks reach n%), an AIR gauge, LIGHTSTICKS n [G], the gas meter, and the lamp and canary lines.
- **Traps you can see:** planks are Cave_Camp plank models. Firedamp pockets drift with spores (Alien_Cave_biome NS_spores) in a faint blue light. The bad-air stope has a low murk (NS_Smoke_01) and a sickly light. Dust (NS_smoke) falls from the roof before a rockfall. Powder blasts throw fire, sparks and smoke (Legendary_Forge). Firedamp flashes are fire. A snuffed lamp gets a puff of cold breath. A crust appears on the knockers' plate once someone leaves one.
- **Dev:** `DCC.Credits <n>`, `DCC.MineGo stick`, `DCC.Counter 3`.
- **Seen in -game runs:** the Outfitters tab with icons, the HUD (depth 68% against a 45% reach, air draining, the low-air warning naming the Outfitters), a lightstick throw (2 to 1), spores at a gas pocket with the blue-lamp warning, and the bad-air vignette. **Not tested:** buying an upgrade with credits, a round's credit payout, the harness, or the hard hat's damage cut.

### 2026-11-15 (late afternoon): the REC light, data extraction, and the Scroller
- **REC light.** A small red bulb with a red glow blinks over the head of anyone who is recording. It is drawn on every machine (from the replicated `bRecordingFootage`), so the crew can see who is filming. Built, but not seen with someone recording.
- **Data extraction.** When the clock runs out the monsters are cleared, and for 6 s everyone in the cage gets a green EXTRACTING n% bar over their head, under a DATA EXTRACTION banner, with a pulsing light in the cage. Anyone who did not make it gets TAPE LOST. Seen.
- **The Scroller** (Zoe: "use the scroller app program to just flick through scenes on a fake social media"). The feed idea comes from The Familiar's `scroller/` (one video fills a phone, it loops, you flick, it auto-scrolls). It is rebuilt in the game rather than reused, because that app plays real video files in a browser; no code or content was copied. There is one post per uploaded tape, best first, each in a phone frame:
  - The "video" is the player's best moment (the recording stretch that scored most), replayed through their own camera. Every machine records the round ten times a second (bodies and each crew member's camera; `Arcade/DCCHauntReel.cpp`), and stand-ins replay it into a portrait scene capture with a lamp. Trap moments (blasts, flashes) replay on cue, and each post loops.
  - On the post: #1 TRENDING (or #n ON THE FEED), likes, comments and shares counting up, a viewer comment drifting past, @name, what it was (GHOST MINER, RUNAWAY CART...), tags, and what the rank paid, plus a progress bar.
  - **Popularity** = views x (1 + 0.08 x Charisma) + AI Favor x 25 + 400 a note read + 1,500 a story told (+ a little luck). **Rank pays** tickets 30 / 20 / 12 / 6 and credits 15 / 10 / 6 / 3, on top of the normal payout.
  - The mouse wheel, arrows or J/K flick between posts, and the feed auto-scrolls every 10 s. Then the trending board shows in the status panel, and the vote.
- **Dev:** `DCC.MineGo end` gives everyone a little footage and ends the round at once.
- **Seen in a -game run:** extraction, a one-post feed (Zoe #1, 1.2K likes, +30 tickets, +15 credits), the trending board, the vote. **Not seen:** a feed with several posts and flicking, a post with a real ghost or trap in it, or the REC light. The reel's multi-camera code is still in `DCCHauntReel.cpp` (posts use one camera).

### 2026-11-15 (evening): the status panel moves down, a Dead Air ad, and the Repo Rally ad gets a fight
- **The location/status panel** now sits just under the health bar (`ADCCHUD`, panel and slim banner at Y=84).
- **Dead Air ad** (`Arcade/DCCHauntTrailer`, `DCC.HauntTrailer [capture <dir>]`, `python Tools/make_trailer.py --haunt`). 64 s, all five crawlers together in a real Dead Air round: the cage, a walk down the rails, a ghost miner, the runaway cart (everyone dives off the rails), a fight by the powder and the blast, firedamp turning every lamp blue, three knocks and a rockfall, back to the cage, DATA EXTRACTION, then the Scroller with each crawler's post and comments piling up. Song: `Content/Songs/Platinum Dust Mine.mp3` (Zoe's). Out: `D:\Builds\DeadAir_Trailer.mp4`.
  - The mine is built before ExecCmds run, so a fixed layout comes from the command line: `-MineSeed=N` (or the `dcc.MineSeed` CVar). Seed **9001** has a cart run, powder, firedamp and a ghost.
  - The frames include the HUD (`FScreenshotRequest` with UI), because the extraction bars and the feed are HUD. `ADCCHUD::bTrailerMinimal` draws only those while it rolls.
- **Comments now stack on Scroller posts in the real game too**: a new one every ~1.1 s, newest at the bottom, up to five.
- **Cart runs are in most mines now.** A run needed 3+ straight span cells, which almost no layout had (5 of 6 seeds tested had no cart). It now needs 2, and each end reaches a tile further.
- Puppets without a player (the trailer's crew) record and upload under their display names.
- **Repo Rally ad** is 52 s now: a new 34-42 s beat in the street. The mark's owner charges Kyle's wrecker and yells (red caption over his head), his friend fires two shots at the truck, Kyle shoots back and drops him, and the owner runs. The drop moved to 42-52 s.

### 2026-11-15 (evening, later): ghosts that look like ghosts, and solid props
- **Ghost miners** wear the hologram material now (`Cyberpunk_City/.../M_hologram`, `bUsedWithSkeletalMesh` switched on and saved, same for `Ice_Station/.../M_hologram_effect`): see-through, glowing pale blue, faint scan lines, no clothes showing. They float a hand's width off the floor, bob slowly, and their glow swells and thins with the flicker instead of switching on and off. Falls back to the old cold overlay if the material is missing.
- **Things you can see are things you bump into.** `ADCCArcadeArena::Prop` now gives a fitted box to any mesh asked to be solid that ships with no collision shape (logged once per mesh as `[DCC Solid]`; none of the current props needed it). Made solid:
  - Dead Air: spoil heaps, the runaway cart (parked or running), and the rock faces and loose stone along every wall.
  - Fourteener: the summit camp (tents, barrels, crates, rock pile, brazier, scree), the abandoned cart, the forge's bellows, rack and pulley, the braziers by the flags.
  - The Den: the chest, weapon rack, braziers, crates, statues, TV, trees, tent, car, wheel, palm and lamp.
  - Left alone on purpose: Repo Rally's street dressing (trucks would snag on it), the Gate portal (you walk into it), ladders, flags, small sacks and pebbles, distant mountains.
- **The "solid block" in the ghost was an anomaly orb**, a chest-high glowing cube in the same stope, drawn from the same random cells, so it often landed inside him. Ghosts now avoid any orb's cell and its neighbours (the random stream is drawn the same number of times either way, so every machine still agrees), and orbs are glowing spheres (cold spots) instead of cubes. Note: this shifts later random draws, so a given `-MineSeed` lays out a little differently than before; 9001 still has every trap.

### 2026-11-15 (night): Gate Run rooms and its boss, Fort Tiner's Trading Post, hunger on the stamina bar
- **Gate Run has four new room kinds and a real boss** (`Arcade/DCCArcadeGate`, `Characters/DCCEnemyCharacter_Gate`). New gate cast on NPC Forge bodies:
  - **The Gatekeeper**: boss of every gate, violet-tinted, boss charge.
  - **Champions**: gold-tinted, with rolled names like "Two-Hat Ernie, Employee of the Month".
  - **Gate Shades**: see-through violet hologram figures, fast and weak.
- Rooms (each appears once before anything repeats; a 10-room gate holds all of them):
  - **THE CHAMPION**: one named fighter in a gold ring with banners; a chest when it falls.
  - **QUIET ROOM**: an abandoned break room, until someone reaches the middle and shades come out of the walls.
  - **REST SHRINE**: the Warden (a Forge body by a pillar of light) heals and refills the whole party, once.
  - **THE GAUNTLET**: 2 m floor tiles glow amber, then burn red, in diagonal waves (server clock, the same on every machine). Cross on dark tiles to the green pad.
- **The Gatekeeper's hall**: pillars, fire bowls and a rune circle, plus a boss bar. Its slam picks someone, a red disc closes in for 1.6 s, then a white flash, damage and a knock-up for anyone still inside. It slams faster and calls shades at two-thirds and one-third health.
- **A boss bar any arcade game can use**: `ADCCArcadeArena::BossName` / `BossHealth`.
- **Testing aids**: `-GateSeed=N` fixes the gate (13 = rank B, 8 rooms, every new kind). `DCC.Tp x y z [yaw] [delay]` moves the local player relative to the arena.
- **Fort Tiner's Trading Post sells kit for tickets.** Stand on the lit pad by the Trading Post and the counter opens on a new TRADING POST tab, shown only in Fourteener rounds. It has the 12 climbing tools, boosts and food (2-22 tickets), which go straight into this round's kit (`UDCCWalletComponent::Server_BuySupply`, prices in `DCCClimbItems::SupplyPrice`). 11 new item icons were rendered and imported.
- **Hunger lives on the stamina bar.** It eats in from the right as a dark notched amber band (red when starving), labelled peckish / hungry / STARVING. The separate food bar is gone.
- **Bug fixed: hunger drained about 15 times too slowly.** `TickKits` runs four times a second but used one frame's delta, so "six minutes to starving" was about an hour and a half. It now uses the real step, so expect to actually need food in Fourteener.
- Verified in -game runs (seed 13): gauntlet tiles, shrine heal, champion ring, the boss hall, slam disc and flash, boss bar, ambush shades, Trading Post pad and tab. Not verified: a full boss kill with phases 2-3, buying an item by clicking, and hunger over a long climb.

### 2026-11-15 (late night): internet invites, itch.io updates, credits, and a content check
- **Internet invite with no accounts** (`Session/DCCUPnP`). When you host, the game asks the home router (UPnP) to forward UDP 7777 to this PC and to say the house's public address. The party menu then shows an "Internet" invite, after Tailscale and before same-Wi-Fi, plus one line saying what the router answered. It talks only to the router, on a background thread; nothing goes to an outside service. It falls back with a plain reason when the router has UPnP off, refuses, or the provider uses carrier-grade NAT (then use Tailscale). The forward is removed on quit. Not yet tried against a real router from outside the house.
- **Updates through itch.io.** `Tools/publish_itch.ps1` packages, then `butler push`es `D:\Builds\DCD\Windows` to the page in `Tools/itch_target.txt` (`user/project:windows`), with the build stamp as the version and no .pdb files. Only changed parts upload. Players install with the itch app, which updates them. Butler lives at `D:\Tools\butler` (`butler login` once). The package now ships `CREDITS.txt`, `.itch.toml` (tells the itch app to launch DungeonCrawlerDenver.exe) and a how-to that covers the internet invite and updates.
- **`CREDITS.txt`** (project root): Zoe, each crawler by name, the games, music, voices (Kokoro), art sources (Meshy, MakeHuman/MPFB, Epic's Paragon, every Fab pack by name) and the Unreal notice. Composers of the songs other than P Worthy are not named; fill them in.
- **NSFW check, all clean.** Text in Source, Docs, Config, Tools, SourceArt and Companion (the only hits were "breastplate" and the NPC Forge's sex field). Asset names in Content. A rendered thumbnail of every skeletal mesh in the project (89; the other 16 are Epic's Paragon skins). The city packs' billboard, poster and sign textures. All 12 NPC Forge people are fully dressed. Not adult, but worth knowing: DonMinion/BuffMinion look like *Despicable Me*'s Minions, so replace them before anything goes public.
- **First itch.io build is up:** build 2026-11-15.1756 on `zoebubble/dungeon-crawler-denver:windows` (4.02 GiB; future pushes send only the changes). The packaged game was launched and reached the main menu. The publish script skips the build's local `Saved` folder (test saves and logs) and the manifest files. Packaging's zip step now calls Windows' own `tar` by full path, because Git Bash's `tar` read `D:` as a remote host and failed.

### 2026-11-16: first real session (Zoe and Anke), network fixes, and this week's plan
- **Joining from the same house failed** until Anke's firewall allowed the game for Public networks. The how-to now says to tick both. Xfinity's gateway does not offer UPnP, so the automatic internet invite cannot work on Zoe's network; the router check no longer repeats every 3 s (`DCCUPnP::Start` runs once per game).
- **Guests froze on the host** (walking and driving). On foot: arena floors and props are built separately on each PC, so a guest's "I'm standing on X" named something the host did not have, and the host threw the moves away (`TimeStamp expired` and `Unable to resolve default guid` in the log). `ADCCCharacterBase::SetBase` now never uses a locally built piece as a movement base. Driving: `UFloatingPawnMovement` never sent anything to the host. The driver now sends the truck's position ~20/s (`ADCCRover::Server_DriveSync`), and the host corrects the driver with `Client_ForceTransform` when it teleports the truck itself.
- **Profile sync** (`DCCProfile::MergeFromClient` / `AdoptFromHost`, `UDCCWalletComponent::Server_SyncProfile`): a guest's profile travels with them. The host adds what changed since the copy the guest last received (amounts by difference, bests by best, levels by max, items by union) and sends the merged copy back every few seconds while it changes. A revision number decides which copy is stale.
- **Fourteener eased:** climb stamina x0.5 (was 0.74), hunger drains half as fast, and birds only attack climbers past a quarter of the way from High Camp to the summit, every 35-55 s (first after 90 s).
- Verified with two copies on one PC: no movement rejections, profile sent and merged. Driving needs a real session.
- **The plan for the week is `Docs/week-plan-2026-11-16.md`:** next session works first time; Dead Air (a real cage that is safe from everything, leaving early, a clean end when all are down, the camera explained, a selfie camera); a style guide and an original enemy roster; bird shadows.

### 2026-11-16 (later): Dead Air cage, early ride up, dressing passes, style guide, bird shadows
- **The cage** (`ADCCArcadeHaunt::BuildCage` / `TickCage`): a real mine cage in the middle of the first room, with bars on four sides, a gate toward the way out, a grated floor and roof, and hoist cables. It is the "made it back" zone now (`VanBox`); the whole room is `FoyerBox`, which traps and drifts avoid. Inside, `Stats->bInvulnerable` is on, so claws, traps, blasts, gas and rock all stop at the bars. Monsters never target anyone in it, and one that gets through the gate is put back outside.
- **Leaving early:** once the crew has been out and everyone standing is back inside, a SEND THE CAGE UP panel (`UDCCCageVoteWidget`, `UDCCWalletComponent::Server_CageVote`) ends the round when all agree.
- **Everyone down:** when every crawler is down, the round ends 3 s later with "EVERYONE'S DOWN".
- **Camera card** for the first minute of a round until you record (V, the red light, what rates, tape, X, C, L, G, the cage). **Selfie cam on X** (`ToggleFacingCamera`): the camera swings round to film your face while you keep moving. The old C pose-selfie stays.
- **Dressing passes** (`Arcade/DCCHauntDressing.cpp`, all instanced, from the seed). Textures: rock on every roof cell and wall face, wet seep patches, wood on the timbers. Props: wall clutter (barrels, crates, rope coils, cases, baskets, wheels, sacks), tools and ladders tipped against the rock, canvas vent ducts, air and water pipes, hanging lamps on chains every few sets, company signs, pulleys and rope. The stopes get scaffolds, the shift boss's table, ore heaps, boulders, stores, roof beams and drips. Filler: pebbles, papers, bottles and plates in every cell.
- **Packaging fix:** an audit of every asset the code loads by name found folders missing from `DirectoriesToAlwaysCook` (Alien_Portal's floor material and portal meshes, smoke and spore effects, diner props, Serath's animations). They are added, along with the dressing's folders.
- **Unity builds off** for the module (`bUseUnity = false`): many files keep same-named private helpers, and adding a .cpp kept gluing them together into compile errors.
- **Style guide** (`Docs/style-guide.md`) and **arcade enemy roster** (`Docs/enemy-roster-arcade.md`). The three Minion look-alike bodies (Intake Manager, Notary, Security) are NPC Forge people now.
- **Fourteener birds** cast a shadow that sweeps down the rock onto their target instead of a red line.
- **Join timeouts** explain the firewall fix in the menu.
- **Trailers:** the Repo Rally skyway shot is a high chase from behind instead of the truck's side, and the rifleman shot ends a second sooner (51 s). Dead Air was re-rendered with the cage and the dressing.

### 2026-11-16 (night): new-player guide, starter kits, a linear mine, mine audio, Den music, signs on boards
- **New-player guide** (`ADCCHUD::DrawNewPlayerGuide`): a red dot and a pulsing hint walk a new crawler through opening the menu (Tab), opening a loot box, then equipping something. Progress is per crawler in `GameUserSettings.ini` `[DCCGuide]`. It shows in the Den and the World Dungeon, not inside the minigames.
- **Starter kits** (`Session/DCCStarterKits`, `UDCCStarterKitWidget`): the first time a crawler enters the World Dungeon they pick BRUISER, TANK, MAGIC, HEALER or RANGER. Each kit is a weapon, gear, sometimes a skill, a stack of potions, and 25 tickets, equipped at once. The choice is stored in the profile (`Dungeon.StarterKit`), so it is offered once.
- **Entering the World Dungeon** records `EDCCAchievementStat::EnteredWorldDungeon`. **Still owed in the editor:** a `DT_DCCAchievements` row for it (Threshold 1).
- **Fort Tiner's dev chest** is gone.
- **Dead Air's mine is linear now** (`UDCCDungeonGrid::FStyle`): small stopes (2 to 3 cells) strung on one winding drift, no loops, no shortcut. The World Dungeon keeps the old shape. `-MineSeed=9001` logs the layout as ASCII under `[DCC Mine]`.
- **Mine audio** (`Arcade/DCCHauntAudio.cpp`): a generated rumble bed that deepens with depth, plus drips, timber creaks, distant rumbles and knocking. *Platinum Dust Mine* plays under it very quietly, **once `Content/Songs/Platinum Dust Mine.mp3` is imported** as `/Game/Songs/Platinum_Dust_Mine` (editor step, still owed).
- **Tape warnings:** "30 seconds of tape left", "10 seconds", and "TAPE FULL", each said once.
- **The Den** rotates four songs.
- **No more floating text.** `ADCCArcadeArena::Sign` puts every sign on a dark board. A free-standing sign also gets two posts down to the ground, found by tracing; a wall sign gets none. Signs that already have a board pass `bBoard = false`. Dead Air's wall marks hang on planks. Repo Rally's graffiti is painted flat on its billboards and on plywood sheets tied to the yard fence. The tags that floated over the fence, on the sidewalks and at the gas stations are gone; the decal graffiti covers those places.

### 2026-11-16 (day): spray tags, and Dead Air's own creatures
- **Spray tags** (`Arcade/DCCSpray`, `ADCCSprayTag`). The Prize Counter sells a **Spray Can** (60 tickets). Buying it opens the Windows picture picker; the picture is cropped square, cut to 48 x 48 and banded to six levels per colour, then kept on that PC (`Saved/Sprays/Mine_<name>.rgb`). CHANGE PICTURE is free after that, and the counter shows your tag. **Z** sprays it where you look, on foot or from the truck (`UDCCWalletComponent::Server_Spray` / `ADCCRover::Server_Spray`). The server spawns a replicated decal (the Cyberpunk graffiti material, its `Decal` texture swapped), so everyone sees it. A tag on something that moves rides along with it. The host keeps each arena's tags (`Saved/Sprays/World_<arena>.json`, 60 per arena, oldest painted over) and puts them back next session. The host sees **CLEAR ALL SPRAYS** at the counter (two clicks). Checked: a tag sprays, comes back after a restart, and reads upright and unmirrored (quadrant test). Dev: `DCC.Spray <picture> <yaw> <pitch> [delay]`.
- **Dead Air creatures** (`Characters/DCCEnemyCharacter_DeadAir`), replacing the dungeon wildlife in the stopes: the **lamp-eater** (violet, see-through, only hunts crawlers whose lamp is on, via the new `ADCCEnemyCharacter::AcceptsTarget` hook), **Tommyknockers** (never move; knock three times and drop rock where you stand, via `ADCCArcadeHaunt::QueueRock`), **slag dogs** in threes (the Slime body, soot-black with ember edges; no dog exists in the packs), and **the shift boss** in the deepest stope (big, slow, d10, red lamp). Checked: all spawn on seed 9001. Not yet checked in a fight.
- **Owed in the editor:** the mine dressing's rock and prop materials need *Used with Instanced Static Meshes* (MI_Cave_Rock_Small, MI_Cave_Rock_Small_Moss, M_Cave_Chain, MI_medium_rock_01, MI_small_rock, MI_props, MI_tools, MI_brasero, MI_water_01). The editor patches this when it runs the game, but a packaged build draws them in the default material.
- **Repo Rally trailer, tag beat** (`ADCCRallyTrailerDirector::SprayBeat`, 24-34 s, replacing the skyway shot): Marcel sprays the dispatch office wall twice and Vaughn tags a rival crew's tow truck, each tag popping on, then the camera pulls back on the finished wall. The tag is an original pixel doodle, a little guy peeking over a wall above "(YOUR JPG HERE)" (`SourceArt/Itch/tag_your_jpg_here.png`). The music crossfades from *Repo Rally* to *FREAKS* at 24 s; FREAKS starts at 60.5 s so its big hit (62.1 s) lands on the first tag (`make_trailer.py`: `song2`, `switch_at`, `song2_start`, `song2_gain`). `DCCSpray::DecodePicture` and `PaintTag` were split out so the trailer can paint without a purchase.
- **Trailers live in Google Drive** ("Dungeon Crawler Denver - Trailers", in the connected zoes21bots account): the latest Fourteener, Dead Air and Repo Rally ads. `make_trailer.py` now also writes a 720p copy under 7 MB (`D:\Builds\Web\<Name>_drive.mp4`), the size Claude's Drive upload accepts; each new render replaces the old file there. The Repo Rally ad was re-rendered with the tag beat and the switch to FREAKS.
- **Tags that mean something** (`ADCCArcadeArena::OnTagged`, called by `DCCSpray::ServerSpray` with the painter, or the truck's driver). **Dead Air:** a tag on the cage (within a stride of `VanBox`) pays **+25 footage**, once a round each, and the achievement *Property Defacement*. **Fourteener:** a tag in the top tenth of the climb (local Z at least 0.9 x `TopZ`) earns *Proof of Summit* **once ever** (Zoe: not every round): a crawler who already has it gets no achievement and no announcement. Checked across a save and restart. Both announce to everyone. Checked in game: the cage tag paid out; a summit tag counted, and a mid-mountain tag did not.
- **Editor session done** (Claude opened and closed the editor): `DT_DCCAchievements` has *Welcome Aboard* (EnteredWorldDungeon), *Property Defacement* and *Proof of Summit* (also in `Docs/DT_DCCAchievements.csv`); the five base materials behind the mine dressing (`M_Master_Props`, `M_water_02`, `M_Cave_Rock_MASTER`, its moss variant, `M_Cave_Chain`) are *Used with Instanced Static Meshes*; *Platinum Dust Mine* is imported at `/Game/Songs/Platinum_Dust_Mine` (from a WAV, via `UnrealEditor-Cmd -run=pythonscript`, since no MCP tool imports sound). A mine run now logs neither warning.

### 2026-11-16 (afternoon): textures, bounties, balance, an equipment plan, and a simplification pass
- **Texture pass, Fourteener:** the fort's ground and the trail are packed soil laid in 4 m tiles (one big block smeared the texture); the palisade logs and gate posts are bark (Ancient Civilization's kit material, which has no wind, so the posts do not sway), with darker bark tips; the gate lintel, the route board, the sign backings, the tower decks, the Trading Post counter and the well's beam are planks; the well is stone. Three pack folders added to `DirectoriesToAlwaysCook`.
- **Bounties** (`Arcade/DCCBounties`, the Prize Counter's new **BOUNTIES** tab): seven cross-game goals, each paid once in tickets: Dressed for It, High Camp, Souvenir, Proof (summit tag), Going Viral, Property Defacement (cage tag), Shift's Over. Most are read off the profile; the tags and the shift boss going down set a flag. The wallet re-reads them every 2 s on a server timer (its tick is off when nothing cosmetic is worn) and tells you when one finishes. Checked: the tab shows, and High Camp and Going Viral read DONE from existing records. Not checked: CLAIM paying out.
- **Balance:** slag dogs (about 15 to 7 damage a second for a pack of three), Tommyknocker every 18-26 s.
- **Equipment plan:** `Docs/equipment-plan.md` (currencies, what each game gives, gaps, and the next step: mountaineering levels at the Trading Post).
- **Simplification:** the creature tint, hologram and glow helpers were copied in both the Gate Run and Dead Air enemy files; they are one shared `Characters/DCCCreatureLook` now.
- **Test pollution, flagged:** dev test runs on this PC play as Zoe and paid into Zoe's real profile (tickets went from 384 to 1,638; Fourteener best height 14,115 ft came from teleport tests). A copy of the profile before any cleanup is at `Saved/SaveGames/Profile_Zoe.backup-2026-11-16.sav.bak`.
- **Hit stutter** (`ADCCCharacterBase::HitStutterSeconds`, 0.08 s): whoever is hit stops dead for a beat before the flinch and the shove (Zoe, after Elyra's Tales' hit-stop: "a small stutter / pausing the defender ... otherwise leave it as is"). Per character through `CustomTimeDilation`, run from the hit-reaction multicast, so everyone sees it and nobody else's game pauses. Checked: 25 hits in a Gate Run fight, nothing stuck frozen.
- **Profile tools (dev):** `DCC.Profile <Key>` lists a profile, `DCC.ProfileFix <Key> <Game.Stat> <Value|->` sets or removes one record. Used to undo today's test runs on Zoe (tickets back to 384, the teleport Fourteener records removed).

### 2026-11-16 (evening): reactions, and the grappling hook on everyone's belt
- **Reactions** (`Characters/DCCReactions`, Zoe: "players could have more expressive forms maybe? It's a bit dull"): a pixel-art speech bubble pops over a crawler's head, often with a move to match. Eight: Cheer (star), Alert (!), Confused (?), Love (heart), Tired (sweat drop), Down (skull), Party (note), Cold (snowflake). The bubbles are drawn from masks in code, no imported art. They fire on their own at the big moments: a kill, the summit, an achievement, a finished bounty (Cheer); an enemy picking you as its target, the ghost that snuffs your lamp in Dead Air (Alert); a revive (Love); a hard fall, running out of breath (Tired); going down (Skull); spraying a tag or dancing (Party); now and then above High Camp (Cold). Automatic ones wait out a 3 s cooldown so a fight is not a storm of bubbles. **B** opens the reworked menu: the eight reactions with their icons first, then the moves with readable names ("Boom Dance", not `A_DCC_HW_BoomDance`). Bubbles are drawn last, over every panel. Checked in the Den: they pop and the moves play. Dev: `DCC.React <1-8> [delay]`.
- **Belt grappling hook** (Zoe: "always on your belt and just on cool down after use and gets better with upgrades"): on Fourteener, **G** while climbing yanks you up the wall and the line winds back in. Level 0: 6 m, 40 s. Three levels at the Trading Post for tickets (60, 120, 180), each +2 m and 8 s faster, kept forever (`DCCChopShop::Grapple`, the shop's new ticket currency, `bTickets`). The HUD shows "[G] Grappling Hook ready" or the countdown. The one-use hook is gone from the Trading Post; one found in a chest winds your belt hook straight back in. Checked: a throw lifted the auto-climber to the next ledge, a second throw 3 s later was refused, a throw after the cooldown worked. Not checked: buying a level. Dev: `DCC.Grapple [delay]`.
- **SETTINGS tab** in the Tab menu (Zoe: "can you make it all adjustable to different keys / different emotes showing up at those moments?"). **Keys** (`UI/DCCControls`, saved in GameUserSettings.ini `[DCCKeys]`): grappling hook (G), spray your tag (Z), the reactions menu (B), and eight quick-reaction hotkeys (unbound). Click a key, press the new one, Esc cancels; keys the game already uses elsewhere, or that another remappable action has, are refused with a note saying what has them. The HUD reads these keys every frame, so a change works at once, and works from the truck. **Reactions** (`DCCReactions::EMoment`, saved in `[DCCReactions]`): for each moment (a kill, a big win, spotted, revived, hurt or winded, going down, a tag sprayed, cold up high) a button cycles the bubble (or none) and another cycles the move (12 moves, or none). The choices go to the host (`Server_SetReactionChoices`), so you react your way in anyone's game; a moment set to no bubble and no move is off. Reset to defaults puts both back. Checked: the tab draws and fits at 720p. Not checked: clicking (setting a key, cycling a choice). Dev: `DCC.MenuTab <index> [delay]` (10 is SETTINGS).
- **The Den's panel is a strip now** (Zoe: "Do you see how long this menu is? ... add the high scores somewhere else and just add a small logo for each game and the number of players underneath"). `ADCCHUD::DrawDenStrip`: one pixel-art logo per game (`UI/DCCGameLogos`, drawn in code: a sword, a ghost, a peak, the tow magnet, a bolt, rising bars, a portal arch, each on a tile in the game's colour) with the number of players on its pad underneath; the leading game glows; one countdown line under it when a game is about to start. The Den replicates `PadVotes`, `PadRecords`, `CountdownLine` and `LeadingPad` instead of building text lines. **Records** moved onto each game's pad board in the Den, under its description ("most views: Zoe 5,480 views"), kept current as people play. `ADCCArcadeArena::Sign` now returns the text actor so a sign can change. Checked: the strip, a vote lighting Dead Air with a 1, the countdown line, and the record on Dead Air's board.
- **The Den strip slides** (Zoe: "have the strip come down from (off) the top of the screen when a player steps on the platform and then have it roll back up when they step off"): it comes down while **anyone** is on a game's pad (so a friend's vote is never a countdown you cannot see) or a game is about to start, and rolls back up off the top when every pad is empty (~0.3 s each way). **The pads press down** ("make it so that the platforms depress when you stand on them"): each pad is a 14 cm dais (was 6) with no collision; under a player it sinks 10 cm quickly and springs back slower when they step off, and the Den dressing lying on it rides with it (`ADCCArcadeLobby::TickPads`, local on every machine, so it is instant). Checked: the strip hidden, down, then rolling up; a pad pressed from a low angle.

### 2026-11-16 (late): the loot box screen, with a real chest and the real items
- **A real chest** (Zoe: "an actual chest that shakes and then glows instead of the icon, and similarly show the actual items awarded instead of just an icon"). `UI/DCCLootStage` is a small photo studio the HUD spawns 2 km above the world (local only): a turning chest for the row of boxes, a reveal chest that shakes harder and harder, glows in the box's colour, hops, and bursts into the open chest (`SM_Chest` / `SM_Chest_Open`), and six booths that photograph each item from its real model (the ground model if it has one, else the worn one; the old icon only when there is no model). Each camera writes a texture the HUD draws.
- **Why it hangs above the world, and why it looked broken at first:** height fog thickens exponentially downward, so a studio 600 m underground was solid fog colour; the cameras also skip the arena's sky light, bounce light, fog and grain, and each one draws only its own subject plus a black wall on its own lighting channel (a lit floor or wall caught the glow and showed as a hard square). Lamps are in candelas and placed relative to each shot, so a ring and a chest are lit alike. Exposure is `DCC.LootExposure` (10).
- **Text:** card lines wrap to the card's width instead of running off it, a long description ends in "..." at the card's bottom, and cards narrow so six (or a batch row of seven) always fit the screen; "1 BOX OPENED" instead of "1 BOXES".
- Checked at 720p: the row of chests, the shake and glow, the burst, cards showing a scroll, a sword, a hammer, a badge and an axe, a 7-item batch row on screen. Dev: `DCC.LootOpen [delay]` (gives boxes if you have none: **this writes Zoe's real profile**), `DCC.LootDump [delay] [suffix] [exposure]` saves each studio camera's picture to `Saved/LootDump`, `DCC.LootSource 1` shows plain colours.

### 2026-11-16 (late night): fewer keys - the belt, the B menu, and buttons
- **Why** (Zoe: "I feel we have 1000 different keys and could better consolidate a few into a selected item + click rather than a dedicated key"): on foot a crawler had about 27 keys. Two clashed in Dead Air: L turned the lamp off *and* cycled the log filter, and the lightstick was hard-wired to G, the grappling hook's (remappable) key.
- **The belt** (`ADCCCharacterBase::GetBelt`, `FDCCBeltEntry`, drawn by `ADCCHUD::DrawHotbar`): the number keys 1-9 reach every slot, built fresh from what you have in this game. Skills arm as before (in the arcade only where used: Climbing on Fourteener). Things you **aim** (a lightstick, the spray can, a throw) arm with their number and the **next left click** uses them once; right click puts them away; the prompt line says "<item> ready: click to use it". Everything else (Fourteener tools and food, the grappling hook, Dead Air's lamp and body cam, stow in bag) works **on its number**. On a wall every slot works on its number, because the left mouse is the climb. Slots show a count, a cooldown, on/off/REC, or "aim"/"click!". Fourteener: Climbing, Hook, each tool. Dead Air: Body Cam, Lamp, Lightstick. Anywhere you own one: Spray Can. Carrying something: Throw, Stow in bag.
- **Keys gone on foot:** Q, T (tools), G (hook, lightstick), L (lamp), V (body cam), R (throw), F (stow), Z (spray; it still works from a truck), C and X (now rows in the **B menu**: "Photo pose" and "Selfie camera: on/off"; Esc cancels the photo pose), O, K, L (now **buttons under the Tab menu's tabs**: LOOT BOXES, PARTY, POSE BENCH, FEED, LOG). F2 and F3 still work as shortcuts. **P and M** do nothing in the arcade games (they belong to the dungeon runs). **Y/N questions** take a click for yes and a right click for no. The truck keeps its own keys. SETTINGS hides the retired hook key and calls Z "Spray your tag from a truck"; its taken-key list knows the belt and the truck keys.
- Hints rewritten everywhere they named an old key (Fort Tiner's board, supply chests, the spray can, the Concourse kiosk, loot box toasts, the new-player guide, Dead Air's body cam card and lamp lines, the climb kit panel).
- Checked in game: Dead Air's belt (Body Cam, Lamp, Lightstick x2, Spray Can); slot 1 turned the body cam to REC; the lamp slot turned the lamp off; the lightstick armed, showed its prompt, and a click threw it (2 left -> 1); the B menu with the two camera rows; Fourteener's belt (Climbing, Hook, Spray Can); the Tab menu buttons; the Den (Spray Can only). **Not checked:** Throw and Stow with something in hand, Fourteener tools on the belt (none were carried), clicking the Tab menu buttons, answering a climb question by click. The scroll wheel picks aimed belt slots (see 2026-11-17).
- Dev: `DCC.Belt <1-9> [delay]` presses a belt key, `DCC.Click [delay]` a left click, `DCC.Emotes [delay]` opens the B menu. **`Tools/run_test.py`** runs one game with dev commands, takes window-only shots into `Saved/TestShots/<name>/` with a contact sheet, and closes only the game it started.

### 2026-11-17 (overnight, Grok)
- **Scroll wheel** (`ADCCCharacterBase::HandleScroll`, `CycleBeltAim`, dev `DCC.Wheel`). With no menu open and the interaction list empty, the wheel steps aimed belt slots and can put the last one away. An armed skill still blocks it. Seen in `Saved/TestShots/wheel`: the lightstick armed, the next step armed the spray can, and the click sprayed. That spray wrote Zoe's profile (Property Defacement, +250 tickets, views to 3425).
- **Fourteener outfit** (`ADCCArcadeClimb::GiveFullKit`, dev `DCC.Outfit`). Seen in `Saved/TestShots/tools` and again in `tools2`: nine belt slots, the piton refused near the ground and stayed at 1, Trail Mix was eaten and the later slots closed up. The kit is for the round. Quick slots are not in the crawler save.
- **Throw and stow** (`DCC.Bottle`, `DCC.Interact`, belt slots). Seen in `Saved/TestShots/carry`: House Tequila picked up, Throw armed, a click threw it, a second bottle, Stow cleared the belt. `stowsave` saw Stow again. The crawler save on disk did not change in those runs. The harness kills the process, so the exit save does not run, and `DCC.Save` has no delay so it fired at startup. A stowed bottle surviving a real exit was not checked.
- **Dead Q/T climb tools removed.** `UseClimbTool`, `NextClimbTool`, `Server_UseClimbTool`, `Server_NextClimbTool`, `ClimbToolIndex`, and `ADCCArcadeClimb::NextTool` are gone. `UseTool`, `UseToolId`, `GiveItem`, `GiveFullKit`, and `ClimbTools` stay. Development Editor build at 8:01 PM, Result: Succeeded, no numbered DLL. `tools2` still passed. Rally's truck keys were left as they are.
- **Dead Air, one fight each.** `ADCCArcadeHaunt::DebugGoTo` now stands 160 units west of the nearest living monster and, if `TeleportTo` fails, forces the move and logs `[DCC Mine] dev go`. Before that fix the lamp run and the first dogs run never left the cage (`Saved/TestShots/lamp`, `dogs`). Lamp-eater: one miss while the lamp was on, at the cage bars, then the lamp went off and it stopped. Slag dogs after the fix (`dogs2`): in the stope, they hit her, she retired one, then she went down. Tommyknocker (`tommy2`, lamp off): she hit it for 6 and 8 and retired it; it hit her for 4. A roof knock has no log line, so a knock was not confirmed. The first tommy try (`tommy`) had a lamp-eater walk in while the lamp was on. Shift boss (`boss`): he hit her (13, 13, 13, 11, 6, 7, then 7) until she went down. Her clicks opened the note "The Bell at 4:15", so she never landed a hit on him. Each downed round ended and added 1 Haunt play, with 0 views.
- **Gatekeeper** (`ADCCArcadeGate::DebugEnterAll`, same teleport fallback, log `[DCC Gate] dev in`). Seen in `Saved/TestShots/gate` and `gate2`: rank D, 5 rooms, she arrived in the boss room. She hit the Gatekeeper, it called the shades, it raised its hands for the charge, that charge was interrupted, and slams were logged. The shades then put her down. The second phase line did not appear in either run. No gate kills, so no gate tickets, and the round did not wrap. The first gate run crossed the 60 second autosave and rewrote `DCC_Zoe.sav` at 8:19:55 PM. Hit points are not in that save (load refills them). The exported fields are still her crawler: level 5, 1500 XP, the flare gun equipped, no bottle.
- **Comments.** Belt comments that still named Q or T now say the belt. They rode in the 8:01 PM build. Left as written: the rally truck's [Q] and [F] lines, and the hint "Equip Climbing (hotbar) and hold the left mouse button to climb."

### 2026-11-17: one food slot on the belt
- Zoe: "make food sit on one spot and make it so you can press a button ... to cycle through what you have". All food and drink (Fourteener food and pack drinks/snacks) now share **one belt slot**. Its number eats the food it shows; the **middle mouse button** picks the next one. The slot reads "x1  2/5" (how many of this one, which of how many) with a small pixel mouse in its corner, middle button lit gold, as the button prompt (Zoe: "show a diagram type symbol of the mmb like other games might"; `MiddleMouseIcon` in DCCHUD.cpp, drawn in code). When the last of one is eaten, the slot moves on to the next food, not back to the first. `ADCCCharacterBase::GetFoods`, `CycleFood`; dev `DCC.NextFood [delay]`.
- Checked on Fourteener with a full kit: 5 foods in slot 4 (the belt went from 9 slots to 5), the middle button stepped Trail Mix -> Granola Bar -> Green Chile, pressing 4 ate the chile and the slot showed Jerky 3/4. This test run wrote Zoe's profile (one Fourteener round started).

### 2026-11-17: the summoning tubes (a friend gacha in the Den)
- Zoe: "tubes that come down from the ceiling ... use tickets (100 for now) to summon an ally (an ai controlled copy of one of the friends at base level) that comes down the tube ... assign each player a rarity based on their popularity score ... a fun gacha system where allies are sometimes spawned as rarer varieties that glow slightly or come with different weapons."
- **Where:** four glass tubes along the Den's south wall between the Prize Counter and the Chop Shop, hanging from a neon canopy (the Den has no ceiling), each on a three-tier gold and plum base with studs and a glowing landing disc. A podium stands front-right of each tube, so you watch the tube, not your own back. `ADCCArcadeLobby::BuildTubes`, `TickTubes`.
- **A pull:** stand at a podium, **E** opens the panel: your tickets, your allies (x of 2), every friend with their rarity, their chance and their shiny chance, and **SUMMON - 100 TICKETS** / **CLOSE** buttons (Esc closes; walking away closes it). The tube lights in the rarity's colour, a beam runs down it, the friend floats down inside (2.4 s), lands, and walks out to you. Then a banner: the name big in the rarity colour, "LEGENDARY  *  SHINY  *  armed with ...". The whole Den sees the tube, and the log says "Zoe summoned a SHINY Legendary CJ from the tubes."
- **Rarity is popularity** (`DCCSummons::ComputeTiers`): Dead Air total views + 1500 per win (Fourteener summits, gate clears, Repo Rally wins), from the host's profiles. The most popular friend is Legendary, the next Epic, two Rare, the rest Common. A pull rolls the rarity first (Common 55, Rare 28, Epic 13, Legendary 4), then a friend of it; you never pull yourself.
- **Variants:** Shiny (a glow and tint in the rarity colour; 8% for Common up to 26% for Legendary) and Armed (18%: a random main-hand weapon from the gear table). Non-shiny Rare and up carry a faint light of their colour.
- **The allies** (`ADCCSummonedAlly`): a level 1 copy in that friend's own body, following whoever summoned it (`ADCCEnemyCharacter::FollowOwner`). At most 2 each. They come with you into Gate Run and Dead Air (spawned beside you when the game starts, `DCCSummons::TickArena`) and last until they go down. Kept on the host for as long as the party plays (not saved). In the Den they walk straight to you (no navmesh there, `bFollowStraight`); in Gate Run and Dead Air they use the rooms' grid (`GetChaseGrid`).
- Checked in game: the panel and odds; free test pulls of Kyle (Common, armed with a Contractor Sledgehammer), a Shiny Legendary CJ (gold glow), Marcel and Scott (Rare); the beam, the descent and the banner; both allies walking out and following when the player moved away; both arriving beside the player in Gate Run after travelling there. **Not checked:** a paid pull (the ticket path), clicking SUMMON with a real mouse, a joined player's view, allies fighting in Gate Run or Dead Air, arriving in Dead Air.
- Dev: `DCC.Podium <1-4> [delay]` (stand at a podium, panel open), `DCC.SummonFree <1-4> [delay]` (a pull that costs nothing, so tests leave the profile alone), `DCC.GoTo <Game> [delay]` (travel mid-test).

### 2026-11-17 (later): tube cut-outs, the fast drop, Shiny and Shadow, and the gacha ad
- **The tubes** are fourteen curved glass panes now, with three left out as a doorway facing the room, gold posts either side and a lintel over it (Zoe: "come out of a cut out in the glass"). A friend **shoots down** the tube (0.55 s, speeding up), bounces as they land, and walks out through the gap (`ADCCArcadeLobby::TubeExit`, `ADCCSummonedAlly::ExitDirection`). The beam, the light and the busy time are shorter to match (2.8 s); the banner appears as they land.
- **Variants** (Zoe: "shining variants and shadow versions, just the regular models but with a shiny overlay"): `DCCSummons::EVariant`. **Shiny**: the regular body with a glowing shimmer overlay in the rarity's colour (`DCCCreatureLook::Shimmer`, the hologram material as an overlay rather than a replacement) plus a light. **Shadow** (10%): the regular body under a near-black overlay with lit edges, plus a violet light. Armed can come with either. Banners read "RARE * SHINY *" or "COMMON // SHADOW //". The panel lists the shadow chance.
- Banners are queued, one per pull, each shown when its friend lands, on game time (quick pulls each get a turn).
- **The ad** (`Arcade/DCCGachaTrailer`, `DCC.GachaTrailer [capture <dir>]`, `python Tools/make_trailer.py --gacha`): 40 s, FREAKS from 49.1 s so its big hit lands on the button-mashing. Marcel walks up, presses, Kyle shoots down and steps out, Marcel turns to a heap of gold coins and ticket rolls and nods, then mashes the button: fifteen friends rain down all four tubes (Shadow Vaughn, Shiny CJ, armed Kyle, Shiny Scott, Shadow Zoe, Shadow Kyle, Shiny Zoe, Shiny Vaughn, Shadow CJ...), follow him in a conga line, and dance round him; the camera rises for the title. Full quality `D:\Builds\Gacha_Trailer.mp4`; the 720p copy is in Drive ("Summoning Tubes Trailer (2026-11-17).mp4" in the Trailers folder).

### 2026-11-17 (evening): F.I.A.T., louder Shiny, themed cards
- **Renamed** (Zoe: "Don't call it the summoning tubes, maybe more like, FIAT - Friend in a tube"): the Den's sign reads **F.I.A.T.** over "FRIEND IN A TUBE - 100 tickets: a friend comes down to fight beside you"; the panel is "F.I.A.T. - FRIEND IN A TUBE - TUBE n"; the log says "Zoe pulled a SHINY Legendary CJ out of F.I.A.T."; the ad's subtitle is "F.I.A.T. - FRIEND IN A TUBE. 100 tickets. one more pull." (Code names stay DCCSummons / the tubes.)
- **Shiny, louder:** a much brighter shimmer, a strong light in the rarity's colour, and a white-gold halo light over the head.
- **Themed name cards:** Shiny is gold with a double pulsing rim, a glint sweeping across, the name glowing, twinkling stars, "* S H I N Y *". Shadow is near black with violet edges, scanlines, the name glitching in magenta and cyan, "// S H A D O W //". Plain pulls keep the rarity-coloured card.
- **The ad:** Marcel's pile of gold and tickets is spent from the top down as he pulls, gone by the last one; once he starts mashing, his hand plays at 2.8x. Now `D:\Builds\FIAT_Trailer.mp4`; in Drive as "FIAT - Friend In A Tube Trailer (2026-11-17).mp4" (the earlier "Summoning Tubes" copy is in Drive's trash).

### 2026-11-18 (Grok, short-term plan)

Night is finished. Development Editor link succeeded (`UnrealEditor-DungeonCrawlerDenver.dll`, no numbered DLL). Shots are under `Saved/TestShots/`. Driving numbers are still inline in `DCCRover.cpp`, not one tunables struct.

- **A1 Safe Room.** Player-facing "Den" on the lobby sign, the arena title, the front-door sign, menus, hints, credits, and the package script now say Safe Room. Code names stay (`DrawDenStrip`, `VotesDen`, `ADCCArcadeLobby`). Shot `achieve_night`: the neon sign reads THE SAFE ROOM, and the pads read NEON MILE, REPO RALLY, FOURTEENER, DEAD AIR. Front door, round-over, and the recorded voice line were not shot. The wav still says Den until it is re-recorded.
- **A2 Unequip.** Cause: the inventory click only calls Equip, which replaces a slot. Nothing called Unequip. `DrawEquipment` on the Character tab lists Main Hand, Off Hand, Head, Body, Trinket, with UNEQUIP (`Off|<slot>`) on a filled row. `DCCUnequipSlot` removes the item and refuses a cursed one. It does not put the item back in the bag. Shot `menu_night` b01: after `DCC.Hit Off|0`, every slot read empty. Log: `[DCC Equip] unequip slot 0 'FireAxe' removed`.
- **A3 Achievement popup.** `DCCHUD_Achievements.cpp` `DrawAchievementPopups`. Slides in 0.35s, holds to 4.0s, out by 4.40s, one at a time. Reward is the real one (XP, favor, loot name). Shot `achieve_night`: "First Light" / +40 XP, then "Still Standing" / +25 XP +2 favor. Glass is the crystal tint, readable on the sky, a little pale.
- **A4 Dead Air posts.** `DCCHauntReel.cpp` `BuildReel`. Every player is an uploader. One player gets 4 posts, two get 2, three or more get at least 1. Clip length 5s, each post stays up 10s. Rank pay is still 30/20/12 then 6 tickets and 15/10/6 then 3 credits. Solo is 68 tickets and 34 credits. Shot `haunt_night`: body-cam card includes "What you upload shows on the Social tab." Then 1/4 RUNAWAY CART (+30 tickets, +15 credits), 2/4 GHOST MINER, 3/4 IT WENT FOR THEM, 4/4 THE DEEPEST STOPE (+6 tickets, +3 credits), each with a card (ghost, monster, trap, notes, stories, views, likes). Log: `[DCC Scroller] 4 posts` all Zoe. A second player was not in the test, so the 2-and-2 split was not seen. This round had views (5,480), so a zero-view post was not seen. Wrote `Saved/SaveGames/Profile_Zoe.sav`.
- **A5 Far mountains.** `ADCCArcadeClimb::GetSky`: fog density 0.008 to 0.045 (0.0024 to 0.0135 after the 0.3 multiply), fog start 14000, volumetric fog off so the start distance works. Opaque filler blocks inside the five range shells. No Content edits. Log `[DCC Range]` once. Shot `climb_night` b01: the peak face is a solid cliff. A close peek of one far shell still showed the black inside of the one-sided mesh, with a dark fill block in it. A hazy view from the fort was not a clean shot.
- **B1 Social.** Menu tab 11 (Settings stays 10). Chatter, Allies, and Whispers are off the tab bar. Shot `menu_follow` b00, after the Dead Air round: CHANNEL 1.7k subscribers, 21.9k views, best post 5.4k, and the four uploads (Deepest Stope, It Went For Them, Ghost Miner, Runaway Cart). Friends: Zoe, Scott, CJ, Marcel, Vaughn, Kyle. Shot `menu_night`: whisper thread "With Scott" / "Zoe: hey". Log `[DCC Social] whisper to Scott: hey`.
- **B2 Attack styles.** `DCCAttackStyle.cpp`. Knife stabs, axe is overhead, empty hands punch. Every style still borrows a clip. Log `menu_night`: ChefsKnife Stab rate 1.45 borrowed `A_DCC_DW_ChargedSlash`; FireAxe Overhead rate 1.00 same clip; none Punch rate 1.00 `A_DCC_OA_BoxingWarmup`. The swing was behind the menu, so the motion was not judged by eye. Mixamo is still yours.
- **B3 Truck.** No boost meter. While the line is docked, Q holds the car overhead and spins it. A and D move the magnet and do not steer the truck during a hold or a struggle. Tilt drifts at 28 deg/s away from level, and the magnet pulls back at 90 deg/s. Under 25 degrees it scores. Q on a clean hold banks `clamp(score/100, 0.15, 2.5)` onto the drop pay and adds 12 fuel (cap 1.6 times the rated tank). Past 70 degrees for 0.35s it drops. First test launched the wrecker to z 4332 because the ground trace treated the held car as the road. `UpdateGroundAndAir` and `ProbeGroundAhead` now ignore `RallyTow`. Reshoot `rally_overhead`: the white car is up over the crane, tilted like a board, and four seconds later it is steeper. Truck z stayed 176. Log `rally_flip`: pose flip, then struggle held, then `flip dropped tilt 100 score 277`. Shot `rally_flip` b02 is that steep drop, the underside filling the frame. Fuel log: start 100 to 160, rated tank stays 100. Eight gas cans placed (+28, cap 1.6x). Not driven, so these were not felt: weight (cruise 5.8s to 9.4s, coast 1.6 to 0.48, steer 1.25 at a stop to 0.38 at cruise, scrub 0.12 to 0.04), drift (grip falls to 0.22 at 0.55/s, back at 1.6/s, slide up to 0.78), wall scrape (a hit under 0.62 keeps sliding), picking up a can, the clamp close-up, the struggle bar while seated, and the pay multiplier at the yard.
- **B4 Slabs.** Ledge rocks are uniform height 320 and sunk into the face. Overhangs are unstretched and have a rock under them. The hidden collision slabs stay. Log `[DCC Slab]` for every face. Shot `climb_night` b01: rocks sit on the cliff, and one small object still reads as floating. Nobody climbed, so the wrap onto the next face was not seen. No before-shot of the old pancakes.
- **B5 Sheet and looks.** `DrawStats`: STR INT CON DEX CHA, score in the box, banded modifier in a gold token (Zoe's were 14, 14, 16, 10, 12, all +4). Health, mana, stamina, evade, level, XP, can lift, and a WEAPON line. Skills show rank, mana, cooldown, and a BELT button that reorders the skill to the front of the belt. No new key. LOOK in Settings: CRYSTAL, NEON, TABLETOP, saved as `[DCCUi] Style` 0/1/2, ids UiCrystal, UiNeon, UiTabletop, not gated. Shot `menu_night`: crystal sheet and the three LOOK buttons, CRYSTAL lit. Shot `menu_follow`: skills with BELT on each row after the first, then tabletop parchment on the skills page and the character page (FireAxe, Overhead, stand-in clip, UNEQUIP). Log `[DCC Ui] style 2 cosmetic UiTabletop`. Neon was not clicked. Inventory was not opened in each look. The BELT button was not clicked. The test left LOOK on Tabletop. Click CRYSTAL to put the frost back.

### 2026-11-18 (later): leave, practice swing, allies, bag

Development Editor link succeeded. No numbered DLL.

- **Safe Room button.** Tab menu quick row, and the F2 party menu. Two clicks inside 6 seconds. The whole party travels. Hidden in the Safe Room, on the front door, and in the pose bench. Log `bail_room`: `bail armed`, then `Zoe bailed back to the Safe Room`, then travel to the lobby. Second shot is the neon SAFE ROOM sign. The first shot is the rally work order, which covered the button row. The click still landed. Wrote `DCC_Zoe.sav`. `Profile_Zoe.sav` was not touched. F2 was not shot on its own. A second player was not in the test.
- **Practice swing.** A left click with nobody in reach plays the weapon clip. No damage, no roll, no skill mark. A real hostile in range is still a real attack. Log `swing_bag`: `[DCC Swing] practice, no target and no damage`, axe overhead clip. The pose itself was not a clear frame. Cooldown, Climbing equipped, and a real fight were not checked.
- **Gear back in the bag.** Taking a piece off, or equipping over it, puts the old piece in the bag. A full bag still takes that one piece. A missing gear row still comes back, named by its id. This covers the bench, the shop, and booth guns, not only the Tab button. The A2 note above (unequip does not bag the item) is the old behavior. Log `swing_bag`: `FireAxe back in the bag (9 now)`, then `ChefsKnife back in the bag (10 now)` and `unequip slot 0 'ChefsKnife' removed`. The inventory page showed both rows.
- **Allies follow.** A summoned friend comes into every game and stands with you until they go down. A fall or a car can still lose one, and that death forgets them. Log `ally_follow`: free pull (no tickets) of Common Kyle with a Confetti Crossbow, then travel to Dead Air, then `Zoe's Kyle came along`. The cage shots show a second body at the right edge. The lobby frame caught the tube, not Kyle walking out. Wrote `DCC_Zoe.sav` again at 8:52 PM. `Profile_Zoe.sav` is still 11/17 9:07 PM.

### 2026-11-18 (later): item cards once

The flash cards were treating the save load as a fresh gain. A new space spawns an empty body, the HUD noted that empty bag, then the save filled it and every owned piece announced again. Cards now wait until that carry-in has sat still, remember those gear ids for the session, and flash an id only the first time it is gained or equipped after that. Log `item_cards`: lobby settled `8 in the bag, 1 worn`, travel to Dead Air, settled again with the same line, and no `[DCC Item] NEW ITEM` / `EQUIPPED` / `GOLD` lines. Travel rewrote `DCC_Zoe.sav` at 9:06 PM (same size). `Profile_Zoe.sav` was not touched. A brand-new pickup during play was not staged.

### 2026-11-18 (later): yard run and trick chain

While a mark is overhead, the truck drives itself along the streets to the turn-in yard and eases to a stop inside it. A and D stay on the magnet. A level hold (under 25 degrees) plays a flip on its own, about every couple of seconds: front flip, barrel roll, back flip, corkscrew, then it repeats. Space pops the next one early. The chain adds to the same payout Q already banks. Q while level banks it (then Q drops it if you are in the yard). Q while tilted, or a tilt past about 70, still drops the car. The chain pauses when you go past 25 and is lost if it falls. Log `rally_yard`: seated at the street crossing, `yard path dist 37947` down to `yard path in the lot, dist 6898`, and `trick 1 Front flip`. Nobody was on the magnet, so the tilt ran away and the log then says `flip dropped`. The 9:31:00 frame is the YARD RUN card on the neon street. The 9:31:12 frame is the car pitched over the truck, TOO TILTED, still rolling. A clean mid-flip pose was not a separate frame. Did not rewrite `DCC_Zoe.sav` or `Profile_Zoe.sav`.
- **Itch.** `Tools/publish_itch.ps1` cooked and butler pushed build **2026-11-18.2135** to `zoebubble/dungeon-crawler-denver:windows` (butler build #2433612, 129.94 MiB patch). Zip: `D:\Builds\DungeonCrawlerDenver-2026-11-18.2135.zip`. The previous live build was 2026-11-18.0617.

### 2026-11-18 (night): the yard run stops for parked cars

The outer-lane probes no longer drive up a ramp. Log `rally_lane` held the road (Z stayed about 202) from the Ix=+1 crossing down to Y=33780, then `cap 0` forever in front of a parked car. Zoe stopped that test. A parked car does not move, so a full stop there never ends. Not rebuilt tonight. Next path is a curb crawl: ride the empty strip outside the parked cars (about 19 m off the centre, sidewalk furniture is out near 27 m), step further out to pass one car, and reverse a few metres instead of waiting. Side changes only near a crossing, and only to get off a skyway's ramp side.

Queued from the same night. Built the next day. See the 2026-11-19 log. The yard curb crawl was not part of that build.

### 2026-11-19: series, mountain, gates, bodies, phone, camp

Development Editor link succeeded twice. The DLL is `UnrealEditor-DungeonCrawlerDenver.dll`, 8,074,240 bytes, 12:34 PM. No numbered DLL and no patch DLL. Not playtested. Not published. The yard path was not touched.

- **Unlocks.** Fourteener, Neon Mile, and Dungeon Crawler Denver stay open. Dead Air and Stress Test open after `Climb.Summits` is at least 1. Gate Run and Repo Rally also need `Haunt.BestViews` above 0 and `Audit.BestDamage` above 0, so a wipe or a miss does not open them. A player named Zoe can stand on any pad. A locked pad does not count as a vote, the logo dims, and the wallet says why.
- **Quest line.** For about the first 80 seconds of a round, a gold banner states the goal. Finishing it once writes `Quest.<game>` and grants XP: Fourteener +80 on top of the existing 150, and Dead Air, Stress Test, Gate Run, and Repo Rally +120. Repo Rally pays at the 10th delivered car. Neon Mile shows a line and pays no quest XP.
- **Fourteener rocks.** The ledge slab and the overhang wedge are no longer hidden, and they take `Mi_rock_cliff_02`. This is the likely invisible stump. Nobody has climbed it since the link.
- **Gate Run paint.** Plaza, rooms, walls, and the boss trim use concrete and tile materials already in the project. Fort Tiner's own gate was not repainted.
- **Dead Air bodies.** Three stories, first and last note only, plus one loose note, spaced farther apart. Warm rim and a note light until this player has found that note (`Haunt.Found0/1/2`). First find is +12 XP. Filming one adds footage. Not seen in a round.
- **Body cam.** While recording, the wheel zooms and the wheel click is the selfie. Food cycle stays on the wheel when the cam is off. A spray, an emote, a reaction, a death in frame, and a hit on the camera are meant to reach the reel. Not filmed in a round.
- **Phone.** A friend's name on the Social page opens that profile's posts. Whisper is a button on that page. Posts exist only if that `Profile_<Name>.sav` is on this machine.
- **Camp.** Fort Tiner's JSON has two new lines each from Dusty, Ma Ore, Gus, and Bea about the drones and the climb. After a summit, one more line each tells Vaughn finding the Lucky Tuesday under the pasture. Those four stay silent until `Climb.Summits` is at least 1. The first summit also puts a camp-radio line on the Fourteener alert for 20 seconds. This is talk and a radio call, not a staged scene of Vaughn walking into a hole.

### 2026-11-19 (afternoon): combat swings and aimed shots

Development Editor link succeeded. The DLL is `UnrealEditor-DungeonCrawlerDenver.dll`, 8,094,208 bytes, 2:05 PM. No numbered DLL and no patch DLL. Not playtested. Not published.

- **Aim.** Right mouse still zooms a ranged weapon. Left click fires only while that button is held. A click without aim asks you to hold right mouse, and it does not shoot. A friend under the cursor still gets a greeting. Until you aim, the mark is small and reads "Hold right mouse to aim." While aiming, the crosshair tightens and turns red on a target.
- **Swings.** From the two zips in `Content/Unsorted`: stab, outward slash, greatsword overhead, baseball strike, sword-and-shield impact, spell cast, and a wave. Axes and hammers idle, walk, and run with the greatsword. Swords use the sword-and-shield loops. Guns and throws still use the archery shot. Punches still use the boxing warm-up. Death stays a ragdoll.
- **Left aside.** Sitting Talking, Sitting Laughing, and Female Standing Pose were not imported. They fit Elyra's Tales better than a fight.
- **Import.** All 13 sequences saved under `/Game/DCC/Characters/Shared/AnimsFixed` and bound to `SK_DCCCrawler_Skeleton`. Not seen on a body.

### 2026-11-20: startup crash in the skeleton check

Development Editor link succeeded. The DLL is `UnrealEditor-DungeonCrawlerDenver.dll`, 8,093,184 bytes, 8:41 AM. No numbered DLL. A Den launch stayed up past the old crash and showed Zoe in the Safe Room. Not published.

- **Crash.** After character select the first locomotion tick called `CanPlayOnThisSkeleton` on the hammer's greatsword idle and read address `0xffffffffffffffff` while building a soft object path. The same check had also been handed the nameplate and the capsule, which are not animations. A static clip cache was keeping raw `TObjectPtr`s the garbage collector does not see, so after a travel those slots could come back as components.
- **Fix.** The check now ignores anything that is not a live animation and any skeleton pointer that is not a live `USkeleton`, and tries again next tick. Weapon clips are loaded fresh instead of cached. Retargeting refuses to write bone modes until `BoneTree` is the same length as the reference skeleton, because that write has no bounds check.

### 2026-11-20: jobs, bleed-out, quests, gate rooms

Development Editor link succeeded. The DLL is `UnrealEditor-DungeonCrawlerDenver.dll`, 8,125,952 bytes, 10:49 AM. No numbered DLL. Den and Gate Run were opened. Zoe did not pick a job and did not go down. `Profile_Zoe.sav` is still 11/19 1:34 PM and `DCC_Zoe.sav` is still 11/19 5:21 PM. Nothing was earned or spent.

- **Classes.** The starter kit is the class. Seven Earth jobs, one per game: Repo Driver (melee), Ridge Hand (hits taken), Call Sign (spells), Line Coach (heals), Mile Runner (ranged shots), Gate Warden (a smaller mix of melee and soaking), Floor Walker (a little of swings, shots, spells, and heals). Each level up to 5 teaches the next real skill. The percent grows with level and covers that whole kind of action. The Character page lists them. She has not picked one, so the page showed the seven rows. Picking one is once, from that page or the dungeon cards, and it still grants the kit gear and 25 tickets.
- **Bleed-out.** While downed, Space or the button on the down screen fails the death saves immediately. A tale floor can still rewrite that ending. Friends can still press E if you wait. Not staged, because that would record a death on Zoe.
- **Quests.** Every game, including the dungeon, uses the same one-line banner and the same 100 XP. Neon Mile completes at 500 metres. The dungeon completes when a floor is cleared.
- **Floors.** The Den and Neon Mile roads are 4 m synthwave tiles on the old collision slab. Stress Test is concrete tile. Rally asphalt was left flat.
- **Gate Run.** Four new rooms: the Toll (hold the booth), the Outage (lights, then two waves), the Clock (three waves that stack), and the Holding Pen (clear the ring; the fence burns). A gate with two or more middle rooms always includes at least one of them, and a longer gate includes about half. Log `gate_rounds2`: rank D, 5 rooms, seed 36450, `start fight gauntlet clock boss`. She stayed in the plaza.
- **Itch.** `Tools/publish_itch.ps1` cooked and butler pushed build **2026-11-20.1051** to `zoebubble/dungeon-crawler-denver:windows` (butler build #2448724, from #2433612, 132.49 MiB patch). Zip: `D:\Builds\DungeonCrawlerDenver-2026-11-20.1051.zip`. The previous live build was 2026-11-18.2135.

### 2026-11-20 (afternoon): combat idle and walk stood upright again

Selecting a crawler who is holding an axe, hammer, or sword played the new Mixamo loops, and those loops were leaning the body off the capsule. One-shot swings looked fine because the camera follows them. The skeleton asset and the body meshes were not part of it. `SK_DCCCrawler_Skeleton.uasset` is still 12,733 bytes from 11/13 9:01 PM.

The 11/19 rebake divided the crawler's hip height by the Mixamo hip's Z. Mixamo's armature is pitched 90 degrees, so that Z is 0 and the hips landed billions of units away. Idle, walk, and run also kept the source combat stance, which is what skews a selected character once hip translation is stripped at runtime.

`Tools/rebake_mixamo_batch.py` now scales by the longest hip axis (ratio about 0.70). The first repair turned every bone back to the bind pose. That bind pose is a T-pose (arms straight out), so a selected crawler slid around in it while the capsule still walked. The bake now turns the whole pose by one rotation, taken from the first frame's hips, so the hips stand upright and the arms keep the weapon hold. Attacks still keep the swing and the lunge. Walks step. `DCC.ImportCombatAnims` replaced all 13 sequences again at 3:07 PM, on `SK_DCCCrawler_Skeleton`.

### 2026-11-20 (evening): greatsword hands were over the head

The 3:07 PM greatsword idle put both wrists above the head. Mixamo's armature object is pitched 90 degrees, and the arm deltas were taken in that armature's own axes, so "arms down" landed as "arms forward and up." The source clip holds the sword low, in front of the hips, with the upper arms pointing down.

`Tools/rebake_mixamo_batch.py` now takes those deltas after both poses are in the crawler's space. A locomotion clip whose wrists start above the shoulders fails the bake. On the rebaked idle the wrists are at 0.25 and 0.34 above the hips, shoulders at 0.61. They sit in front of the waist. These arms are shorter than Mixamo's, so the hands do not reach the thighs. Seen on CJ's mesh in Blender, front and side. `DCC.ImportCombatAnims` replaced all 13 sequences at 8:39 PM, each on `SK_DCCCrawler_Skeleton`, and saved them. Not seen in the running game. The editor was closed for the import.

### 2026-11-20 (evening): loot boxes lean toward your skills

Opening a box still rolls the tier's table. Gear whose weapon skill or handling skill the opener already knows is more likely, and the rest of the gear in that box gives up the difference, so the box does not get bigger. Gold and anything with no skill stay at the authored chance. Rank 5 is a bit over three times the pull of a skill they do not have. The event log adds "It leaned toward your Axe." when a box had a lean. Development Editor link succeeded. The DLL is `UnrealEditor-DungeonCrawlerDenver.dll`. No numbered DLL. Not opened in a box yet.

### 2026-11-20 (evening): greatsword hold taken back off axes and hammers

Zoe rejected the Mixamo greatsword idle, walk, and run. Axes, hammers, sledges, and mallets use the body's own loops again, the same ones they used before those clips were added. Sword-and-shield idle, walk, and run stay. The overhead swing stays `A_DCC_Overhead`. The greatsword assets are still on disk under `AnimsFixed` and are no longer selected. Development Editor link succeeded in 18.79 seconds. The DLL is `UnrealEditor-DungeonCrawlerDenver.dll`, 8,130,560 bytes, 3:52 PM. No numbered DLL. Not seen on a body yet.

### 2026-11-20 (evening): Casino Cascade, off the Safe Room

The Den is the Safe Room. The class is still `ADCCArcadeLobby`. The sign already said THE SAFE ROOM.

Development Editor link succeeded. The DLL is `UnrealEditor-DungeonCrawlerDenver.dll`, 8,248,832 bytes, 5:00 PM. No numbered DLL. A `-game` look as Zoe opened the Safe Room, then `DCC.CasinoGo` stood her in the east doorway. Shots are in `Saved/TestShots/casino_room/`. She did not sit at a table. `Profile_Zoe.sav` is still 11/19 1:34 PM, 8,906 bytes.

- **Room.** A ceiling covers the Safe Room and the casino, so the sky stays outside. The synthwave floor tiles are gone. Both rooms are carpet, with a gold square on every other tile. The east wall is a door. Casino Cascade is through it.
- **Tables.** Skee-Ball, air hockey, roulette, blackjack, and a wheel. Six seats at each. A hand is whoever sat down. Two people can play blackjack. The rest of the room can keep voting. Someone in a seat does not count as a missing vote. If the vote does finish, the whole party still travels, seats included.
- **People.** Lane, Puck, Vale, June, Otto, and Bud at the bar. E on one of them is Play game, Request rules, or Shop. Shop is Cascade Cola (2), House Red (4), and Legal Bud (6). Roulette, blackjack, and the wheel stake 5 tickets, or the house comps a broke crawler. Skee-Ball and air hockey do not stake. While you are sitting, the wheel and E run the table, Esc stands you up, and everyone else sees dots over your head.

### 2026-11-20 (night): Casino Cascade, games on the walls

The five games sit on the walls and the aisle from the door to the east wall stays open. Development Editor link succeeded. The DLL is `UnrealEditor-DungeonCrawlerDenver.dll`, 8,278,016 bytes, 9:46 PM. No numbered DLL. A `-game` look as Zoe used `DCC.CasinoGo` and `DCC.CasinoSpot` 0 through 4. Shots are in `Saved/TestShots/casino_pass3/`. She did not sit. `Profile_Zoe.sav` did not change (8,933 bytes, 6:45 PM).

The installed packs have no skee-ball lane, air-hockey table, roulette wheel, or prize wheel. Those play surfaces are built in the room, and they move from the replicated hand (a skee ball, the puck, the roulette ball, the wheel). This look did not play a hand, so the throws and the paid spins were not on screen. Around them, the furniture is from the packs: the diner bar, stools, bottles, glasses, mugs and plates, beach ceiling lamps, the couch, plants, and the neon strips.

- **Skee-Ball.** Six lanes on the north wall. Each has a ball waiting and a ring target (50 in the centre, out to 10). The sign says "Three balls. The rings pay 10 to 50." This is the one that reads from across the room.
- **Air hockey.** Southwest, off the door. Wood cabinet, pale ice, gold and blue rails, a goal at each end, a puck and two mallets. Visible from the aisle. The shot puts it to the side of the frame.
- **Roulette and blackjack.** Diner stools on the open side, a wood top, green felt. Vale's sign is "Red, black, or green. Five tickets." June's is "June deals. Five tickets, or the house comps." June's table reads. The roulette pockets are still small next to the sign.
- **The wheel.** A large gold disc on the east wall, north of the CASINO CASCADE sign, with colored bars and Otto beside it. The bars lie flat on the disc and idle. They are not pie slices yet, and the pays are hard to read from the door.
- **The bar.** Diner counter along the south wall, stools, bottles and glasses on the top, purple neon, and the BAR AND BUD sign. Bud stands at the open end.

### 2026-11-20 (night): Play a casino game from the table

Walk up to a game and press E. That sits you and opens the same panel as before. The next E confirms the highlighted row. The wheel changes the row. Esc stands you up. Looking at Lane, Puck, Vale, June, Otto, or Bud still opens their menu, so rules and Bud's drinks stay where they were. Standing in the aisle does not sit you. Sitting does not take tickets. Roulette, blackjack, and the wheel still stake 5 when the hand actually starts, or the house comps a broke crawler.

Development Editor link succeeded. The DLL is `UnrealEditor-DungeonCrawlerDenver.dll`, 8,280,576 bytes, 10:08 PM. No numbered DLL. A `-game` look as Zoe stood in the doorway (no prompt), pressed E on a skee lane (the panel opened on Roll), scrolled to Leave, and stood back up. The lane then read `[E] Play Skee-Ball`. The middle of the room stayed quiet. At the wheel the prompt read `[E] Play The Wheel`. Shots are in `Saved/TestShots/casino_play/`. She did not roll and she did not stake. `Profile_Zoe.sav` did not change (8,933 bytes, 6:45 PM).

The wheel and the roulette wheel still need a visual pass. This change does not touch them.

### 2026-11-20 (late): Casino Cascade song, pit achievements, Esc and Tab

`Content/Songs/Casino Cascade.mp3` is imported as `/Game/Songs/Casino_Cascade` (157.6 seconds). It is not on the Den playlist. The Den playlist (`Meet_the_Whoops`, `Swept_Away`, `Repo_Rally`, `Platinum_Dust_Mine`) plays at volume 0.10. Inside the pit, including the doorway, that track is muted and only Casino Cascade plays, at 0.34. Walking back into the Den stops the casino song and starts the next Den track.

Development Editor link succeeded. The DLL is `UnrealEditor-DungeonCrawlerDenver.dll`, 8,302,080 bytes, 11:06 PM. No numbered DLL. A `-game` look as Zoe stood in the doorway, then teleported back to the Den. The log is `Saved/Logs/casino_song2.log`: Den volume 0.10, Casino Cascade on (158 s, 0.34), then song off and `Meet_the_Whoops` at 0.10. She did not sit and she did not stake. `Profile_Zoe.sav` was already 9,038 bytes at 10:25 PM before these runs, and it did not change.

The prize disc now faces the room and spins as a wheel, and the roulette pockets are taller. A close standing look of the slices and pockets was not taken on this DLL.

- **Achievements.** Six rows are added in code, so they count before the live DataTable is reimported. Tickets the house pays add up: On The Board at 25 (40 XP, 5 favor), Hot Table at 100 (80 XP, 10), The Room Noticed at 500 (150 XP, 20). Hands that beat the table: Against The House at 1 (40 XP, 8), Regular At The Pit at 10 (100 XP, 15). Skee-Ball scores pay tickets and do not count as a hand. One payout of 50 or more is The Loud One (80 XP, 20). A push does not count. None of these were earned in the test.
- **Menus.** Esc and Tab close whatever is in front. The character sheet, the emote list, talk lists, the loot list, and the vendor list say so on the footer. A casino panel says "Esc or Tab to stand." If the sheet is open while you are seated, the first press closes the sheet and leaves you in the seat. The cosmetic shop, the gear bench, Bud's shop widget, and the party menu also take Esc and Tab in code. Those four screens were not opened in this look. The sheet and the emote list were: Esc closed the sheet, Tab closed the emote list without opening the sheet, and the next Tab opened it. Shots are in `Saved/TestShots/casino_song/`.

### 2026-11-20 (late): friend build on itch

`Tools/publish_itch.ps1` cooked, zipped, and pushed. Cook log: 0 errors, 30 warnings, AutomationTool ExitCode=0. Zip is `D:\Builds\DungeonCrawlerDenver-2026-11-20.2312.zip` (4,619,186,810 bytes). Butler reused 93% of the previous upload and sent a 137 MiB patch. The windows channel is build #2454381, version `2026-11-20.2312`, and itch has finished processing it. The main menu shows that stamp. A host on this build will refuse a join from `2026-11-20.1051`.

### 2026-11-21: Gate Run's way home stands dark until the floor is clear

The exit ring in the Gatekeeper's hall is built with the rooms (`DrawPortal` frame only). The shine, lights and sparks come on when `bExitOpen` is set, which is still the Gatekeeper going down. Stepping through still waits for that. A dull WAY HOME board marks the cold ring. Not seen in a run yet.

### 2026-11-21: OBJECTIVES shows the starter quest lines

The OBJECTIVES card reads `DCCArcade::BoardSteps`. A new profile gets THE ASCENT (leave Fort Tiner, then High Camp, then the summit), and beside it THE STRIP (just drive the Neon Mile) and THE RUN (take Departures). After a summit the card moves to THE TAPE and THE AUDIT, then THE GATE and THE YARD. Inside a game the card is only that game's current step, or a one-line handoff while the next door is still shut. A finished line goes quiet. Floor quests stay on the same card in the Den, the hub, and a live dungeon run. Repo Rally draws the card mid-left. The gold QUEST line for the first 80 seconds repeats the current step. Development Editor link succeeded. The DLL is `UnrealEditor-DungeonCrawlerDenver.dll`, 8,318,976 bytes, 1:35 AM. No numbered DLL. Not seen in a run yet.

### 2026-11-21 (Claude): a simplification pass - less text everywhere
Zoe: "perform quite a bit of polish on this game to make it a little less over-engineered", and of Dead Air's cage: "this for example is way too much. So much text on top, on bottom, on the walls outside the cage". The rule now: if you already know how to play, nothing should be reading at you.
- **Top of the screen:** the multi-line status panel is one slim line, the game's name then its key numbers ("FOURTEENER  Zoe 9,002 ft  14:51 left", "DEAD AIR  4:50 to the cage  0 views", "GATE RUN  8:28 left  rooms 0/7"). Warnings ("!" lines: the bell, the roof, rockfall, debt, everyone up) still pop in an amber strip under it. Each game's timer moved onto its key line.
- **How-to text is a one-time tip** (`ADCCArcadeArena::GetTip`, `ADCCHUD::DrawArcadeTip`): one line, ten seconds, once per game per session. Fourteener, Neon Mile, Dead Air, Gate Run and the Audit have one. Dead Air's eight-line body cam card is retired (the tip says it).
- **Health bar** only when you are hurt or were hit in the last six seconds. Mana and XP meters (dungeon runs) are untouched.
- **Dead Air's corner:** just the AIR gauge; "deeper than your tanks reach", the gas meter and the canary only when they are telling you something. LAMP ON and LIGHTSTICKS are gone (the belt shows them).
- **Walls:** the cage's sentence-long boards are gone ("THE CAGE", "LUCKY TUESDAY MINE", "MINE OUTFITTERS" stay). The Safe Room pads lose their one-line pitch; name and record stay.
- **OBJECTIVES** is one line in the Safe Room, "NEXT  THE YARD: Tow 10 cars in one shift.", and nothing inside a game. The leftover dungeon-onboarding quests ("Orientation") no longer show in the arcade: floor quests show only in a real dungeon run.
- **The menu: five tabs** (CHARACTER, SKILLS, SOCIAL, ACHIEVEMENTS, SETTINGS) instead of nine, and two buttons (LOOT BOXES, PARTY, plus SAFE ROOM when you can leave) instead of five. CHARACTER has the bag in a second panel beside the sheet; the class is one line. SOCIAL has the party under the channel; identical uploads fold into one row with "x3". SETTINGS has MORE (pose bench, feed, log) at the bottom, and hides quick-reaction key rows with no key until asked.
- **Bug fixed:** Fourteener's belt showed Martial Arts instead of Climbing (the arcade showed whichever skill was first in the list, and the BELT button had reordered it). The arcade's skill slot is now Climbing when you know it.
- Repo Rally's work order: "YOU KNOW THE JOB" is two lines, not four.
- Checked in shots: Dead Air, Fourteener, Gate Run, Neon Mile, Repo Rally's work order, the Safe Room, and CHARACTER / SOCIAL / SETTINGS. Not checked by hand: clicking the new SETTINGS buttons, a warning strip during a real bell, the health bar appearing on a hit. Grok's earlier work is committed separately (78949e0) before this pass; this pass is not committed yet.
- Noticed, not changed: the bag reads "Stowed 14 / 12" (over capacity); a phantom "DESKTOP-..." crew entry in Dead Air's status data (no longer shown).

### 2026-11-21 (Claude): Casino Cascade's show games rebuilt, and Gate Run's textures fixed
Zoe: "The wheel and roulette both need work, and ski ball could use a bit more, like seeing the ball go up the table instead of just thrown. It should all be a lot more fun." And: "The gates have a weird stone floor for the main area and then no texture updates elsewhere."
- **The Wheel:** twelve slices (each pay twice), four bands each, a gold frame, twelve brass pegs, a red flapper that kicks and clicks on every peg, and 24 glowing rim bulbs (chase while spinning, flash on the winner). The spin runs 5.6 s with a long slow crawl at the end. The winning slice blinks. Bust thuds, a win chimes. The seats moved back (radius 820) so you can see the whole wheel.
- **Roulette:** a 37-pocket wheel in the real order (red and black alternate, one green 0), a wooden bowl with staves, a track, eight brass diamonds, and a turning brass cross. The ball runs the track the other way for seven laps, drops over the diamonds, bounces pocket to pocket with clacks, and settles in the pocket the server rolled, which then blinks.
- **Skee-Ball:** each lane is a cabinet now. The ball rolls up a sloped lane (slowing as it climbs), hops a lip, flies to a target tilted back at 38 degrees, and drops into the hole for its ring. Five rings around the 50, each with its hole. A thud on landing, a chime for 40 or 50. You stand beside your lane, not on it, so the over-the-shoulder camera sees the roll.
- **Payout waits for the spin.** Roulette and the wheel used to pay (and say the result) the instant the server rolled, so the ticket pop spoiled the spin. Now the line reads "No more bets." / "The wheel is turning." until the spin stops (`RevealAt`, `PendingPays` on `ADCCCasinoCascade`).
- **Sitting turns the camera to the game** (`Sit` calls `ClientSetRotation`, with a pitch per game). Before, sitting at the wheel left you looking back across the room.
- **Sounds:** procedurally synthesised ticks, clacks, rolls and chimes (`CasinoSound`). Each one stops after its length. Procedural waves otherwise run forever, and the first try piled up voices until the casino song restarted every frame.
- **The room:** the rainbow tile carpet became one deep wine field with a small navy-and-gold motif. Two explanatory wall signs removed.
- **Gate Run:** `ADCCArcadeArena::TiledBlock` builds a slab from patches so a pack texture repeats at its real scale. `Paint` stretches one texture across a whole cube, which is why the plaza showed one giant stone tile and room floors read as flat colour. The plaza is now a tiled Ice Station floor, the towers are stacked in storeys, room floors are tiled per cell, walls are one panel per cell, and the dungeon ceiling is a plain dark lid. Room lights are softer and half white, so the floor textures show.
- Dev: `DCC.CasinoSit <table> [delay]` sits the local crawler at a game.
- Checked in shots: the wheel spinning, slowing and landing; roulette from the seat; a skee ball landing in the 40 hole and its ring flashing; the plaza, two rooms and the walls. Not checked: the sounds (test runs have no ears), a full skee roll frame by frame (the screenshots are slower than the ball; the log traced its path), and other players watching. Test runs played as Zoe and spent 5 tickets a hand at the wheel and roulette. Not committed.

### 2026-11-21 (Claude): a lever for the wheel, slot machines, and Mother Lode scratchcards
Zoe: "It'd be nice if you actually got to pull a lever to spin the wheel or something. Or if we could have scratchcards and reels."
- **The wheel's lever:** a brass post with a red glowing knob in front of the wheel. The menu's last play row is "Pull the lever"; picking a wedge no longer starts the spin. The arm swings down, the wheel takes off as it bottoms out, and the arm springs back. The table waits 40 s for a pull (it was 6 s).
- **Four slot machines** on the north wall between the skee lanes and roulette. Walk up and press E (2 tickets). The lever on the right swings, three reels spin, and they stop left to right with a clack each and a little kick back. Symbols: cherries, lemons, bells, BAR, diamonds, 7. Three alike pays 3x to 50x (three 7s is the jackpot); a pair pays 1x (two cherries 2x). The sign shows WIN n or NO LUCK, a win flashes the topper and chimes. The server rolls the reels and pays only when the last reel stops.
- **Mother Lode scratchcards** from the teal machine beside the slots (2 tickets). A card opens on screen with nine silver cells; hold the left mouse button and rub to scratch (a brush of 26 px; most of a cell gone and the rest flakes off). Three alike pays that many tickets (1, 2, 5, 10, 25 or 100). The server deals the card whole (45% winners, every other amount at most twice, so losing cards tease). Buttons: SCRATCH ALL, LATER/DONE. An unfinished card pays out when you close it or buy the next. Mouse look is frozen and clicks never swing while the card is up.
- No comps on the machines: a free pull that can pay would be a ticket tap.
- New verbs on the existing `Server_CasinoAction` (5 pull, 6 buy a card, 7 settle a card), so no new RPCs. State: `Slots` and `Scratchcards` on `ADCCCasinoCascade`.
- Dev: `DCC.CasinoMachine <0-3 slot, 4 cards> [delay]` walks up to a machine and uses it.
- Checked in shots: two pulls (WIN 4 with two cherries, WIN 2 with two sevens), a card bought, revealed (no three alike) and closed, and the wheel lever pulled from a seat (landed on 1, paid 5). Not checked: rubbing with a real mouse (only SCRATCH ALL was clicked by the test), and two players at one machine. Test runs played as Zoe: spent 4 tickets on reels and 2 on a card, won 6, plus the wheel stake and win. Not committed.

### 2026-11-21 (Claude): sprays now stay put between games
Zoe: "I had hoped that sprays might persist between games! Is that currently possible?" It was meant to (the host saves each arena's tags in `Saved/Sprays/World_<arena>.json` and puts them back when the arena loads), but almost nothing was ever kept:
- **The bug:** a tag painted on something Movable was attached to it as if it were a truck, and attached tags are not saved. Every wall, floor and prop the arcade builds at runtime is a Movable mesh, so every tag was "riding a vehicle" and dropped at save. Only one tag (on a Dead Air prop) had ever survived.
- **The fix:** a tag rides along only on a pawn (the trucks, the traffic) or something under physics. Tags go back 4 s after the arena loads, when the runtime walls exist, and each is checked against a real surface first, so last run's Gate dungeon tags are not hung in the air. A spray made before the old tags are back now brings them back first instead of saving over them.
- Checked: sprayed a test tag on the Den floor, quit, relaunched: "1 tag(s) put back" and the tag was on the floor. Zoe's spray files were backed up before and restored after, so the test tag is not in her Den. Tags lost before this fix are not recoverable (they were never written). Not committed.

### 2026-11-21 (Claude): companions play Repo Rally (first of the "full AI players" games)
Zoe: "How about companions joining games with you? I've seen the bots join a game of repo rally with me but I'm not sure they have proper controls and like, guidance to play through each game." Asked what companions should be outside the fight games, she chose **full AI players**: they play each game themselves. Before this, a F.I.A.T. companion had one brain everywhere ("walk at my owner, hit what is hostile"), so in Repo Rally it ran on foot after your truck.
- **Repo Rally:** each summoned companion gets its own wrecker in the next yard bay (its body rides in the cab, out of sight, and its walking brain rests while attached). `ADCCArcadeKart::TickCompanions` is its head: pick the nearest free mark (companions do not double up, and switch to a much nearer one on a replan), drive the streets to it (row then column, crossing to crossing, out through the yard gate first), lead a running mark, fire the magnet inside 2200 (its line), crawl away while reeling so the mark trails onto the bumper, hold the clamp struggle (a steady hand: the balance is capped inside the safe band), tow home through the yard gate onto the drop pad, and drop. Same `FireHook` / `UseTool` / `Deliver` as a player, so scoring is the same.
- It says what it is doing on its player's truck radio: "Going after Hot Check.", "Hooked Hot Check.", "It's on the hitch. Taking it to the yard.", "Dropped Hot Check at the yard."
- It is on the CREW board and the shift report under its own name. It does not take a place in the ticket payout; instead its player gets **4 tickets per drop** it made.
- Stuck against a ramp, a pillar or traffic for ~4 s: it hops 25 m on along its own route. The city has a few spots where this happens (one is the skyway ramp near x -22800, y -60000).
- A log line per companion every 10 s (`[DCC Rally] companion ...`) for test runs.
- Checked: two full shifts, each with one companion: Kyle and Marcel each hooked, held the clamp, towed across the city and dropped a car (Marcel topped the report, 1 drop in 46 s, 85 banked). Seen: 3 to 6 stuck hops per shift. Not checked: two companions at once (the second free summon in the test did not land), and a companion working beside a real driving player. Not committed.
- Next games (not started): **Neon Mile** (race their own car on the racing line), **Dead Air** (ride the cage down, film creatures, back before the bell), **Fourteener** (climb their own line to the summit). Gate Run and The Audit already suit the fighting brain; to check that companions keep up between rooms.

### 2026-11-22 (Claude): companions play Dead Air
- **Errands for allies** (`ADCCEnemyCharacter::bHasErrand` and friends, `TickErrand`): a game can send an ally to a spot (over the grid where there is one) and have it face something, in place of following its player. Fights still come first, unless `bErrandAvoidFights`. Pushing against clutter for 2 s it hops; at 5 s it steps past. The leash to its player is off while on an errand.
- **Dead Air** (`ADCCArcadeHaunt::TickMineCrew`): each companion gets a camera and its own row on the footage board. It picks the best anomaly in reach that it has not filmed (and no other companion is on), walks out through the cage gate (the bars are not on the grid), films from about 6.5 m for 7 s, and moves on. It films a creature in plain sight from 10 to 18 m for up to 8 s, then leaves the creatures alone for 15 s. Tape only rolls with the subject in sight. A shot it gets no closer to in 10 s is given up. It heads for the cage when the clock (plus the walk back), a full tape, or 30% health says so, and says why on its player's feed.
- It is a camera, not a pick: it does not start fights, the mine's monsters do not hunt it (and drop it if they had locked on), and it only runs from one that is actually after it. The cage protects it like a player. Blasts and carts treat it as crew (`IsCrawler`), not as an 80-damage monster.
- Footage: scored by the same camera code as a player's (`Score` now loops players and companions), at 35%. It uploads only if it made the cage; its player gets 1 ticket per 100 views, at most 40 a round.
- Bugs found on the way (each from a test run): hazards one-shot it as a "monster"; it sat in the cage filming a creature through the bars; monsters camped the gate because they were hunting it; its sight check hit the creature it was filming, so tape never rolled; it walked into clutter on the way home and missed the cage.
- Checked: a full round with the test player sent into a stope (`DCC.MineGo 4`): CJ went 46 m into the mine, filmed, came back with 29 s left and uploaded 57,205 views. It still gives up on about a dozen unreachable shots a round. Not checked: two companions at once, or alongside a real player filming. Not committed.
- Navigation in general (Zoe, 2026-11-22: "Grok was also really struggling with the navigation"): the runtime-built arenas have no navmesh, so AI uses a coarse grid (Dead Air, Gate) or straight lines (Den, Rally trucks on autopilot). That is the common root of the stuck NPCs and stuck cars. A runtime navmesh would be the real fix for walkers.

### 2026-11-22 (Claude): Voice Drop, a link anyone can record lines on
Zoe: "I'd really like players to be able to upload their voice lines and even friends who haven't played the game ... a program I can host on railway ... have the game award those tickets ... when the voice line is shipped to the game (I can port them over. I just need it to notify me that they've uploaded)".
- **`VoiceDrop/`** (Node 18+, express and multer, no database: one JSON file and a folder of takes under `DATA_DIR`). The page: name, the name you play as, an optional contact, a consent tick, pick a character, then record each line in the browser (MediaRecorder) or upload a file, listen back, send. `[bracketed]` directions show in amber. Up to 40 takes an hour per address, 15 MB each.
- **Notifications** per upload: a Discord webhook (`DISCORD_WEBHOOK_URL`) and/or a phone push through ntfy (`NTFY_TOPIC`).
- **`/admin`** (password `ADMIN_TOKEN`): listen, download, set the tickets and the in-game name, Approve / Mark shipped / Reject / Delete.
- **`Tools/voice_inbox.py`**: `catalog` builds the character and line list from `SourceArt/Voice/NPC/*_lines.json` (characters cast in `cast.json` are left off; lines with no recording show first) and `--push` sends it to the live site. `pull` brings every approved take into `SourceArt/Voice/NPC/<Speaker>/VO_<row>.wav` (the `radio_mix.py import` chain), writes a credit to `Content/DCC/VoiceCredits/credits.json`, and marks it shipped.
- **The game** (`DCCVoiceCredits` in `DCCWalletComponent.cpp`): on the host, each credit is paid once to the player whose name matches ("+25 tickets: your voice line shipped (Brad from LIQUIDATOR: ...)"), remembered in their profile (`Voice/Credit_<id>`). A visitor is paid only after their profile has merged. `Content/DCC/VoiceCredits` is staged into packaged builds.
- Deploy steps are in `VoiceDrop/README.md` (Railway: root directory `VoiceDrop`, a volume at `/data`, the variables).
- Checked locally: catalog (14 characters, 81 lines), a take uploaded, a bad line refused, the admin password enforced, the notification fired (to the log, no webhook set), approve, `pull` converted it and wrote the credit, the site showed it shipped, the game paid it once and not again. The test take and credit were removed afterwards; Zoe's profile kept the 1 test ticket. Not deployed: that needs Zoe's Railway account. Not tested: recording in a real browser with a mic (the page loads and lists lines; the recorder is standard MediaRecorder), Discord and ntfy for real. Not committed.

### 2026-11-22 (Claude): a real navmesh in the arcade arenas
- The arenas are built at runtime on an empty map, so there was never a navmesh: walkers used a coarse grid (Dead Air, Gate) or walked straight at their target (the Den), and got stuck. Now `RecastNavMesh` generates at runtime (`RuntimeGeneration=Dynamic` in `DefaultEngine.ini`), and each arena registers navmesh bounds around its own geometry 3 s after it starts and again as it grows, for 40 s (`ADCCArcadeArena::UpdateNavBounds`). The bounds volume gets its size from a box collision shape, because the brush a volume normally uses is only built in the editor.
- Repo Rally and Neon Mile opt out (`WantsNavmesh`): huge maps, and their AI drive.
- Decoration with no collision no longer affects navigation, so the casino's spinning parts never dirty the mesh.
- AI (`ADCCEnemyCharacter::CanUseNavmesh`, checked once a second): with a navmesh under it, following, chasing and errands use `MoveTo`. With none, or when a navmesh route fails (then for 8 s), the old grid or straight line.
- Checked: bounds registered in the Den, Dead Air and Gate Run (plaza and dungeon in one box). A Dead Air companion walked by navmesh, filmed its whole tape and was back at the cage with 101 s left (29 s on the grid). Gate creatures still reached and downed the test player. Not checked: frame rate with the mesh building (it is async), creatures in Dead Air now preferring the mesh over the grid in a long round, the Den's followers. The Repo Rally trucks still drive by street routes; a navmesh does not help cars. Not committed.

### 2026-11-22 (Claude): Dead Air's footage has sound
Zoe: "can you make sure that our game properly captures audio and includes it in the dead air filming?" The reel's posts are not video: every machine records positions and camera angles ten times a second and re-stages the clips with stand-ins through scene captures (`DCCHauntReel.cpp`). No sound was ever recorded, so every post was silent.
- **The round's sound is logged** (`ADCCArcadeHaunt::SoundLog`, every machine, like `Recording`): the knocks (rockfall, planks), the cart, the powder blast, the firedamp flash, the bell, and any character sound played through `PlayCharacterSound` (via the new `ADCCArcadeArena::OnWorldSound` hook).
- **The creatures have a voice now.** They had none: their `AttackSound` was never set, so a fight was silent live and on tape. Every machine is told of each attack (`ADCCArcadeArena::OnAttackSeen`, called from `Multicast_PlayAttack`); in Dead Air a monster's lunge snarls (three generated voices) and a blow that lands thumps. Heard live, and logged.
- **The reel plays it back.** While a post plays, the sounds logged inside its stretch play again on cue, placed as the clip's camera heard them and carried over to the viewer's ears (`ReelToListener`): a blast to the left of the shot is to your left. A post that loops plays its sounds again.
- **The mine's air under it.** During the feed, the mine's bed (at the depth of the clip's camera) and its drips, creaks, taps and rumbles play around that camera. The song stays off: found footage.
- Dev: `DCC.HauntEnd [delay]` runs the clock out now.
- Checked by log (test runs have no ears): a 70 s round with the test player in a stope, filming. Before the creature voices, 4 sounds were logged and only one post had any. After, 54 were logged and every post replays 4 to 6, each post with its camera as the ear. Not heard by anyone yet: worth a listen in a real round. Not checked: two players (each machine logs and plays its own, so it should match). Not committed.

### 2026-11-22 (Claude): Voice Drop shows what is taken
Zoe: "I approved 7 of Anke's for Flagger Diaz yet they still seem to be showing as if they're available. Also, it's just not that clear what's been done and what hasn't". The site only knew the catalog's static "wanted" flag, so approved takes changed nothing on the public page.
- **Status comes from the takes now** (`progress()` in `server.js`): each line is open, in review (a take is waiting), taken (approved), or done (shipped). `/api/catalog` sends it; `/api/admin/progress` too.
- **Casting:** the first reader approved or shipped for a character is its voice. That character's remaining lines are reserved for that name; anyone else sees "Reserved for X" with no record button. Typing the cast name unlocks them.
- **Public page:** characters with open lines first, badges ("Open for anyone", "Voiced by X", "Complete"), counts, a progress bar, and lines grouped: still to record, waiting for review, taken, in the game. The ticket box hides when nothing is left for the viewer.
- **Admin:** a Progress tab (now the default): every character, who voices it, a bar, and each line's state. A line in review opens the New tab.
- Checked locally with test data: Anke's 7 Diaz takes approved, Diaz reads Complete and Voiced by Anke, no record buttons; a shipped Jan line cast Jan to Lee (0 buttons for others, 7 for "Lee"); a waiting Rhee take reads in review. Needs a push and a Railway redeploy to go live.

### 2026-11-22 (Claude): Gate Run gets themes, hazards and contracts; the level cap goes to 20
Zoe: "Please build out the gate run quite a bit for me :) we need much more stylized arenas, variety, etc." and "it kind of seems like I start at level 5 and never move from there ... I'd like to see balance and how rewarding finishing quests actually is."
- **Why levels stood still:** `UDCCStatsComponent::MaxLevel` was still the Floor 1 tutorial cap of 5, so every XP point past it was thrown away. It is 20 now (the HUD no longer says "tutorial cap"). The one-time series quest XP went from 100 to 250.
- **Themes** (`Arcade/DCCGateThemes.h/.cpp`): every gate rolls one of seven from its seed. Each has its own floor, wall and trim materials, light tint, ceiling, pillars, wall clutter, a centrepiece in fight rooms, ambient effects, a floor hazard and a favoured set of creatures (60% of spawns). The plaza board and the status strip name it, and the fog and sun take its colour.
  - THE DATA CENTER (Ice Station, live cables), THE STORM DRAIN (sewer kit, sludge), THE FOUNDRY (forge, slag), THE MAUSOLEUM (Egyptian and Sun temples, curse glyphs), THE AFTER HOURS (synthwave club, laser floor), THE OVERGROWTH (jungle ruins, thornbeds), THE HIVE (alien biomass, spore beds).
- **Hazards:** 1 to 3 patches in the open fight rooms (never in doorways or the middle). They cycle: live 3.5 s, quiet 2 s, a 1 s flicker before going live. A lit rim shows when one is live. They hurt crawlers a little and foes more, so walking a crowd through one is the play.
- **Contracts:** three side goals a run, picked from the seed among those the rooms allow: Exterminator, Lure Job (3 foes die in the hazard), Untouched, Beat the Clock (40% of the time left), Full Sweep, Clean Hands (solve a vault), Belt Holder (the Champion), Hot Feet (the gauntlet unburned). Each pays every crawler in the gate 60 + 30 x rank XP and 4 + rank tickets. A CONTRACTS card sits top right and ticks them off.
- **XP in the gate:** every room pays XP as it falls (18 + 7 x rank; the Gatekeeper 90 + 35 x rank), on top of tickets and the killer's own kill XP. At the end each player sees one line: "GATE CLEARED +501 XP from rooms and contracts (1 of 3 contracts) Level 6".
- **Foes are pitched at the party:** level max(their own, 1 + rank, party average - 2 + rank / 2), the boss 2 more, so a high-level crawler still gets a fight and real XP.
- **Testing:** `-GateTheme=N` (0-6) fixes the theme; `DCC.GateIn 100` puts you at the first hazard. `Tools/run_test.py` takes extra flags in `DCC_TEST_ARGS`.
- Checked in -game runs: all seven themes built (shots of Storm Drain, Foundry, Mausoleum, After Hours, Overgrowth, Data Center; Hive by log), the contracts card ticking and failing, a gate cleared with the summary line, XP landing and saving across games, a hazard rim lit. **Zoe's profile:** the test runs took her crawler from level 5 to level 6 (about 1,000 XP in) and added gate tickets. Not checked: a full hand-played run for balance, hazard damage on foes in a real fight, Lure Job completing, the theme board's position on the plaza at every rank.

### 2026-11-22 (Claude): level-ups - an XP bar, stat points, class spells to 20, a System window
Zoe: "the classes and level ups need a bit more work. Like an exp bar, stat raises between levels, new spells, isekai style pop up boxes like the inventory".
- **XP bar in every game** (`ADCCHUD::DrawXpStrip`): a slim gold bar along the bottom with LV, "401 / 2800 XP", a rising "+120 XP" flash when XP lands, and "3 STAT POINTS [Tab]" while points wait.
- **Stat points** (`UDCCStatsComponent::StatPointsSpent`, saved): 1 a level past the first, 1 more every fifth level (23 by level 20). Only what was spent is stored, so crawlers who levelled before this have theirs waiting. The Character page shows "N STAT POINTS TO SPEND" and a green + on each score (`Server_RaiseAbility`, +1 to the Unenhanced score; health and mana ceilings move, current values do not refill).
- **Class lessons to level 20** (`Classes/DCCBasicClasses`): each class now teaches a spell at 7, 10, 13, 16 and 20 (its ultimate). Class bonuses grow at full rate to 5, half rate after (level 20 counts as 12); Ridge Hand's damage cut is capped at 45%.
- **23 new spells** (`Skills/DCCSpellBook`): defined in code; `UDCCSkillComponent::FindSkill` falls back to them when DT_DCCSkills has no row of that id (a table row wins, so one can be retuned in the editor). All Damage or Heal, cone / area / single target, with pack VFX. Repo Driver: Final Notice, Hostile Takeover, Total Repossession. Ridge Hand: Avalanche Warning, Whiteout. Call Sign: Feedback Loop, Radio Silence, Interference, Station Identification. Line Coach: Timeout, Penalty Flag, Two-Minute Drill, Halftime Speech. Mile Runner: Hot Lap, Photo Finish, Slipstream, Victory Lap. Gate Warden: Lockdown. Floor Walker: Clean-Up on Aisle Five, Customer Service, Grand Reopening. Shared: Second Wind, Hold the Line.
- **Spells on the belt in Gate Run** (`ADCCArcadeArena::ShowsSpellBelt`): the three newest Damage/Heal spells. Before this no arcade game but Fourteener put any skill on the belt.
- **The level-up window** (`ADCCCharacterBase::HandleLevelUp`, `Characters/DCCCharacterLevelUp.cpp`): every level from any source (kills, rooms, contracts, quests) opens the gold System window: LEVEL UP, the new level (or "Level 6 > 8"), max health before and after, the stat point, the lesson just learned, the class bonus, and the next lesson. A burst of levels within 0.6 s is one window. E dismisses it.
- Dev: `DCC.Xp <amount> [delay]`.
- Checked in a -game run (After Hours gate): 2000 XP took the test crawler from 6 to 7, learned Second Wind, the window showed every line, the Character page showed the + buttons and 7 points, the XP strip showed LV 7 and the points. That run was not saved (killed before any travel), so Zoe's save is still level 6, 540 XP. Not checked: clicking a + (the hit box is the same kind the class picker uses), casting a new spell in a fight, the window popping during a fight.

### 2026-11-22 (Claude): Gate Run chests roll real loot; hazards placed more often
Zoe: "make sure that loot is randomized from appropriate tables. It seems like I've gotten the same chest on the first level of gate run several times".
- **Why:** `ADCCArcadeGate::SpawnChest` picked one curated chest class by rank (rank E and D always got the Emergency Equipment Locker), and the curated chests hold the same three items every time.
- **Now** (`Items/DCCGearRoller`): any of the five chest models, filled from DT_DCCEquipment: 1 to 4 different items, rarity weighted by the gate's rank and the chest's grade (treasure room 0, trial and Champion 1, a forced vault 1, a solved vault 2, the Gatekeeper 3), plus gold that scales the same way. Rows with no model are skipped. The chest is named for its best item ("Legendary Cache"). Celestial only turns up in the best chests of high gates.
- **The Gatekeeper drops a grade 3 chest** beside the way home. It dropped nothing before.
- **Hazards** were too fussy about placement (most gates rolled none). They now only avoid the doorway cell itself and the middle 4.7 m.
- Checked by log over five random gates: six chests, 17 different items, best rarity from Gold to Legendary; hazard counts 4 and 6 in the bigger gates. Not checked: opening one of the new chests by hand.
- **Asked about, not done:** the spells all share one cast animation and six generic pack effects (fire, sparks, smoke, snow, motes, the hit flash), and class lessons are a straight line, not a branching tree. Zoe asked for an itch.io update only if both were true, so nothing was uploaded.

### 2026-11-22 (Claude): every spell has its own show; class perk trees
Zoe: "Do the spells have different animations / spell effects? ... if classes actually have interesting skill trees please update to itch", then "make sure our skill tree options are humerous, in the tone of dungeon crawler carl / the TTRPG".
- **Spell shows** (`Skills/DCCSpellFx`): a local, unreplicated actor every machine spawns from `UDCCSkillComponent::PlaySkillEffects`. Each spell is built from glowing shapes (the Megastructure pack's emissive master; the Cyberpunk hologram drew nothing) that fly, grow and fade: Beam, a jittering feedback beam, Bolt, a giant rubber Stamp slammed down from above, Fan, shockwave rims, a Cage of bars, a Dome of stacked rings, hail (Rain), Orbit, Pillars of light, confetti (Fountain), Broadcast. Each has its own two colours, a point-light flash, and a comic word over the caster ("PAST DUE", "SOLD!", "REPOSSESSED", "SKREEEE", "YOU'RE LISTENING TO DCC-FM", "FLAG ON THE PLAY", "WET FLOOR", "GRAND REOPENING"...). The table's old spells got looks too (Static Burst, Ball Lightning, Fire Fingers, Lien Enforcement, Mark and Collect, First Aid).
- **Cast moves:** `Multicast_PlayCast` now carries the skill id. Each spell plays its own clip from Shared/AnimsFixed (overhead slam, charged slash, air squat, spin jump, archery shot, call gesture, agree gesture, boom dance, cardio dance, all-night dance, boxing warm-up), squeezed to about a second.
- **Mana costs rescaled:** mana is the INT score (usually 3 to 14), and the table's own spells cost 0 (cooldown-gated), so the spell book's 8 to 26 were uncastable. Now 2 to 4, and 6 for the level 20 finishers.
- **Perk trees** (`Classes/DCCClassPerks`): every basic class has four tiers (levels 4, 8, 12, 16), two perks each, 56 in all, written as the System AI's commentary, most a trade (Aggressive Collections: melee +15%, heals -10%: "You no longer knock. Your Yelp rating has entered a death spiral."). Effects: melee, ranged, spell, heal, damage taken (still capped at 45% overall), mana cost, cooldowns, spell area, HP per kill, XP. Picked on the SKILLS tab (click; click the other to swap, free). Saved on `UDCCClassComponent::Perks`. Applied in `DCCBasicClasses` percents, `UDCCSkillComponent::FindSkill` (cost, wait, area), the kill XP path (XP and heal) and Gate Run's XP. The level-up window and the XP strip say when a perk is waiting.
- Dev: `DCC.Cast <SkillId> [delay]` (teaches it, fills mana, casts at the nearest foe), `DCC.Perk <tier> <option> [delay]`. Film effects with `slomo 0.15` in the command list.
- Checked in -game runs: Final Notice, Hostile Takeover, Whiteout, Grand Reopening, Lockdown, Station Identification, Victory Lap and Second Wind each drawn as designed (shots at slow motion); the perk tree on SKILLS with two picks; the merged level-up window. Not checked by hand: clicking a perk with the mouse, a spell's look on a remote client.
- **Itch:** this build was packaged and pushed with `Tools/publish_itch.ps1` (see the next entry for the result).

### 2026-11-22 (Claude): friend build on itch, 2026-11-22.1718
`Tools/publish_itch.ps1` packaged (PACKAGE_OK, zip `D:\Builds\DungeonCrawlerDenver-2026-11-22.1718.zip`, 4,619,317,509 bytes) and pushed. Butler reused 93% and sent a 131 MiB patch; windows channel build #2472046, version `2026-11-22.1718`. It carries Gate Run's themes, hazards, contracts and rolled chests, the level cap of 20, the XP bar, stat points, the class spells, perk trees and spell shows. A host on this build refuses a join from `2026-11-20.2312`, so everyone needs the update. Not committed to git.


### 2026-11-22 (late, Claude): after the first night online with Vaughn
Zoe hosted, Vaughn joined over Tailscale (a shared machine plus a grant that lets shared users reach only UDP 7777). The notes from that night, and what was done:
- **The Integrity Office** (`Session/DCCIntegrity`). Where the money came from: Mother Lode scratch cards paid back 2.14 tickets on a 2-ticket card (45% win rate), so buying them as fast as possible printed tickets (1,440 cards in one night, about 3 a second at peak). Vaughn's stat edits were memory edits on his own PC; the host never accepted them (the log has no admin action and no level or score change from him). One real hole: F1's DM panel opened for guests, and its server calls (gold, level, invulnerable, spawn, refill, equip, grant skill) had no host check. Now:
  - Cards win 38% (pays back 1.81, the house keeps ~10%, like the slots at 0.90).
  - DM panel and its server calls: the host's own crawler only (`IsHostsOwnCrawler`). A guest gets "The DM panel belongs to the host", and a strike if their game calls one anyway.
  - Rate limits (`DCCIntegrity::Allow`) on casino actions (6/s, burst 12), summons, loot boxes, shops and stat points. Over the limit: refused, one strike per 30 s of spam.
  - Every 5 s a guest's game reports its own scores, level, gold and tickets (`Server_IntegrityReport`). Higher than the host's numbers, three reports in a row with the host's numbers not moving: a strike ("editing their own Strength (99 on their screen, 4 on the books)").
  - A visiting profile may bring at most 3,000 tickets on a first visit and 1,500 earned away since the last; more is capped and a strike.
  - Punishment, never a ban: strike 1 a public notice and a 10% fine; strike 2 a 25% fine and five minutes of garnished winnings; strike 3+ half the tickets, ten minutes garnished, and CHEATER on the nameplate (UNDER REVIEW before that). Strikes persist in the profile (`Integrity.Strikes`).
  - Achievements: **Tampering With The Evidence** (1 strike, +25 favor, 0 XP) and **Repeat Offender** (3).
  - **Audit button** in the F1 panel (host only, two clicks): level 1, every score 2, no gold, 10 tickets, and the profile revision jumps 1000 so the host's copy wins the guest's next merge.
- **Vaughn reset** on Zoe's PC (`D:\Itch Games\...\Saved\SaveGames`): `DCC_Vaughn.sav` deleted (fresh crawler next visit), `Profile_Vaughn.sav` patched in place (tickets 2,316 -> 10, Dead Air credits 546 -> 0, revision 25 -> 1025 so this copy beats his PC's). Backups: `D:\Builds\SaveBackups\2026-11-22-before-vaughn-audit`.
- **Gate Run audio** (`Arcade/DCCGateAudio.cpp`): a room tone per theme (hum, air, a throb), a pack ambience loop per theme (hallway, drips, steam vent, cave wind, slum interior, fountain, sparks), theme details (server chirps, drips, an anvil, bass through a wall, birds, chitter), footsteps for everyone by stride and body size, a thump where a blow lands and a whoosh on a miss, a sizzle near live hazards, and a drum pulse while a hostile is near (faster for the Gatekeeper). Made in code like Dead Air's mine. Not heard by anyone yet: the test runs prove it runs, not how it sounds.
- **Bleed out** now rolls the remaining death saves about a second apart instead of counting as three failures. The prompt reads "SPACE roll the death saves now".
- **One-handed swings:** `DCCAttackStyle::FromId` gives the two-handed clips (greatsword overhead, bat swing) only to two-handed gear (sledge, Thunder Hammer, fire axe, halberd, longsword, bat, lacrosse stick, kettlebell). Hatchets, hammers, mallets, pans, maces, skillets and the rest use the one-handed slash (`Chop`, the body's own loops); knives, chisels and the spear stab.
- **Repo Rally radios:** every truck's radio is near-silent unless this machine's player is driving or riding in it (`ADCCRover::UpdateRadioListener`).
- **Climbing bounce (guest):** the host stops correcting a guest's position while they climb or crawl a ledge (`bIgnoreClientMovementErrorChecksAndCorrection`); both machines move the body the same way, and the corrections in between were the bounce. **Jetpack (guest):** only the owner's machine thrusts, and the host accepts their position while airborne. Both need a second player to confirm.
- **Gacha ten-pull:** 900 tickets (ten for nine), at least one Rare or better, a pick screen of ten cards, keep up to your free ally slots, the rest evaporate. Dev: `DCC.SummonTenFree <tube> [delay]`. **Casino regulars' card:** every 100 tickets played pays 8 back.
- Checked in -game runs: the ten-pull screen (pick two, keep, both came down the tube), a Gate Run fight with the new audio code and the new downed prompt. Not checked: anything that needs a guest (the strikes, the report, the radio, the climb and jetpack fixes), and the audio by ear. Development Editor build succeeded, no numbered DLL. Not on itch yet, not committed.

### 2026-11-23 (Claude): the audience, the trick ring, practice, readable menus, and sound fixes
Zoe's notes after the Vaughn night, round two. All built (Development Editor, no numbered DLL); checked in -game runs as noted.
- **Live audience** (`Arcade/DCCAudience`). `ADCCGameState::LiveViewers` and `Hype` (replicated), ticked every 0.5 s on the server. Moments (kill, down, revive, trick, perfect trick, jackpot of 25+, achievement, level up, Gate room clear, Gatekeeper down) raise viewers and hype, give the crawler a little AI Favor, and set chat off with reaction lines written in `DCCAudience.cpp`. Between moments the chat keeps talking from the existing `DT_DCCChatterLines` table (every 9 s cold, 2.5 s hot). At full hype a sponsor tips whoever set it off 5 tickets, at most once per 90 s each, and the hype drops to 75%. The HUD draws LIVE, the viewer count, the hype bar and the last four chat lines bottom right in every game (moderated lines stay in the Chatter tab). Chat no longer quotes feed lines with code names in them. Seen in a Gate Run and the Den ("LoanOfficerLarry: ding" on a level up).
- **Repo Rally trick ring.** While a car is overhead a ring closes on a target; Space or a click as they meet. Within 0.07 s is PERFECT (1.5x points), within 0.17 s NICE, else MISS. Each hit lands the next rung: Front Flip 15, Barrel Roll 25, Back Flip 40, Corkscrew 60, Double Corkscrew 90, The Helicopter 130, The Full Repossession 180. A miss drops back to the first rung and keeps the points. The style points become the pay multiplier only at the yard (1 + style/250, at most x5). Gone: the tilt that could drop the car, mid-tow banking, four trick keys. The guest's own screen times the press, clamped to 300 ms behind the host's clock. Companions press on the beat. Checked by log (five PERFECT presses climbing the ladder); the ring graphic itself is not yet seen in a screenshot, because the test driver could not be seated in a truck.
- **Rally Practice**: a new Den pad (`ADCCKartPracticeGameMode` / `ADCCArcadeKartPractice`). No shift clock, no fuel burn, no tickets, scrap or quest. Leave from the Tab menu.
- **Perks commit.** The first pick in a tier is free; changing it costs 60/120/180/240 gold (`DCCClassPerks::SwapFee`). The SKILLS page draws each perk as a card with PICK, KEPT or SWAP Ng.
- **Stat points count.** `UDCCRuleset::GetScorePowerMultiplier`: +5% damage or healing per point of the deciding score above 4, on melee (`ResolveAttack`) and spells. The CHARACTER page lists what each stat does and the score where its bonus next steps up. Enemies' raised scores in Gate Run hit a little harder too.
- **Menus scale with the screen** (`FUiScaleScope`, `AddUiHitBox`): the Tab menu, the DM panel, System windows, the F.I.A.T. panel and the ten-pull grow with screen height (over 700 px), times SETTINGS > MENU SIZE (small, normal, large, huge).
- **Sound.** Chests: a chunky latch, the creak, the lid thud, coins and a rising chime (`DCCChestSound`). Footsteps: a quiet scuff every stride for everyone in every game (`DCCFootsteps`, in `Characters/DCCSynthAudio`). NPC voices 1.8x louder with a wider full-volume radius. `DCCSynth::PlayPcm` stops a code-made sound when its samples run out (they never end by themselves; footsteps and hits would have piled up). Gate Run's sounds go through it.
- Dev: `DCC.ClickAt <x> <y> [delay]` clicks the canvas through the real hit test; `DCC.RallyTrick <n> [delay]` now presses the ring n times on the beat.
- Not on itch yet, not committed.
- **Fame replaces sponsor tips** (same day, Zoe: "a progress / exp bar that awards prizes or lootboxes at various levels progressing in rarity"). Each audience moment earns Fame (kill 3, trick 3, perfect trick 8, room 6, revive 12, jackpot 10, achievement 8, level up 10, Gatekeeper 40), doubled at full hype, at most 150 a minute. Level n needs 100 + 60n. Rewards, as loot boxes into the crawler's own boxes: Bronze, Bronze, Silver, Silver, Gold, Silver, Gold, Platinum, Gold, Legendary, then Celestial every 10th level, Legendary every 5th, Platinum or Gold between (`DCCAudience::FameReward`). Saved on the arcade profile (`Audience.Fame`, `Audience.FameLevel`), mirrored to the owner's wallet for the HUD. The LIVE corner shows FAME, the bar and the next box; a level-up shows the achievement toast and a SponsorDesk chat line. Seen: three level-ups filled the bar about 40% (the test wrote ~40 Fame to Zoe's profile). Not seen yet: a Fame level-up paying a box.
- **Damage numbers by player, and damage skins** (Zoe: "color code the damage numbers ... maybe we could even have damage skins"). `ADCCCharacterBase::NoteDamageDealtTo` now multicasts the hit with its dealer (`Multicast_DamageNumber`, unreliable), and `ADCCFloatingText::SpawnDamage` matches it to the plain number from the health change, so a hit shows once. Each player's numbers are their colour (`DCCDamageSkins::PlayerColour`: CJ orange, Scott blue, Marcel green, Vaughn purple, Kyle yellow, Zoe pink, anyone else from their name); your own are a size bigger; a summoned ally's are its summoner's colour, a little dimmer. Damage skins are prize-counter cosmetics in a new Numbers slot (`UI/DCCDamageSkins`): Inferno, Frostbite, Toxic Waste, Gold Standard, Neon Mile, Dead Air, Past Due, 250 to 500 tickets, each with a colour, a glow layer behind, a prefix or suffix, and its own motion (flicker, drift, wobble, pop, glitch, stamp). Dev: `DCC.TrySkin <Id> [delay]` wears one unsaved. Seen: Inferno numbers ("17!") in a Gate Run fight.
- **Open season on cheaters**, one way (Zoe: "the cheater should only be able to take damage and not give it"): any player may hit a player with the CHEATER tag (3+ strikes); the cheater cannot hit other players (`IsHostileTo`). Allies and mobs do not join in. The full-audit announcement says so. Not tested (needs two players).
- **PRIMETIME with Hiss Cranson** (Zoe: "a talk show NPC with many voice lines ... introduce the players and show them the fame meter"). A stage at the west end of the Den (`ADCCArcadeLobby::BuildTalkShow`): platform, back wall, the Dam City desk, the Beach House couch, PRIMETIME and ON AIR signs, and a FAME BOARD that lists everyone by Fame level, refreshed every second (`TickTalkShow`; `UDCCWalletComponent::FameLevel` now replicates to everyone). Hiss (`Arcade/DCCTalkShowHost`, an NPC Forge office body) runs a segment when you are within 13 m: an opener, each crawler introduced by name with a Fame reaction (or a CHEAT line when they have strikes), two Fame explainers, a tip about something new, a sign-off; a quip 30 s later, the next segment after 75 s. 70 lines in `Tools/gen_talkshow_lines.py` -> `SourceArt/Voice/NPC/talkshow_lines.json`, tagged OPEN / INTRO_<name> / INTRO_ANY / FAME_LOW / FAME_MID / FAME_HIGH / CHEAT / FAME / TIP / CLOSE / IDLE, all voiced with Kokoro (`--voice`; machine takes listed in `ai_takes.json`, replaceable by a friend's recording). Seen in a Den run: the opener, Zoe's intro, her Fame reaction and an explainer, each with its voice.

- **The host is Hiss Cranson** (renamed from Vance Primetime the same day): speaker id `Hiss`, voices in `SourceArt/Voice/NPC/Hiss/`, his self-introduction rewritten and re-voiced ("I'm Hiss Cranson, and yes, the hiss is silent. Except when it isn't."). The show is still PRIMETIME.
- **Voice Drop rewards audit.** The game side is sound (credits load from `Content/DCC/VoiceCredits/credits.json`, pay once per player name on the host, remembered in the profile). The reason nobody has been paid: nothing was ever pulled on this PC. There is no `Saved/VoiceDrop.json` (site address and admin token), no credits file, and Anke's 7 approved Diaz takes are not in `SourceArt/Voice/NPC/Diaz`. Fix: create `Saved/VoiceDrop.json`, run `python Tools/voice_inbox.py pull`, set each take's game name to the crawler they play as, then ship a build.
- **OPEN MIC WEEK, the Hiss Cranson audition, and the Hot Mic** (Zoe: "the gold box and nameplate should be the highest reward and then Hiss Cranson's voice will be the only one to get the Hot Mic ... let players only submit one voice line for him ... the rest stay locked until a player is chosen. Then I manually unlock the section").
  - **Voice Drop site** (`VoiceDrop/server.js`, `public/index.html`, `public/admin.html`): a weekly track (Monday to Sunday, UTC) counted from each player's approved and shipped takes: 1 line a Bronze box, 3 a Silver box and 50 tickets, 6 a Gold box and the OPEN MIC nameplate. `/api/event?name=` and a banner with milestones, a bar and days left. A catalog speaker with `audition` (Hiss: sample row `TS_Open_01`, prize the Hot Mic) takes the sample line once per person; every other line is locked. In /admin, each audition take has "Choose X as the voice"; the Progress tab has "Unlock the rest for X" and "Clear the choice" (`/api/admin/auditions`, stored in `auditions.json` under DATA_DIR). Once chosen the audition closes; once unlocked only the chosen voice can record his lines. The holder gets a Hot Mic clip upload on the page (`/api/clip`); clips are approved like takes.
  - **`Tools/voice_inbox.py pull`** now also writes event milestone credits (`evt-<monday>-<player>-<n>`, with `box`, `tickets`, `title`), the audition prize (`cast-Hiss-<player>`, `item: HotMic`), and turns an approved clip into `SourceArt/Voice/NPC/_Clips/<player>.wav` (first 4 s). The catalog marks machine takes as wanted, so Hiss's 70 Kokoro placeholders are open for real voices.
  - **Game:** credits can pay a loot box, a nameplate title (shown under the name for everyone, `UDCCWalletComponent::NameTitle`) and the Hot Mic (granted as an owned id on the profile). **The Hot Mic** is a belt slot: press to go live (a feedback whine), and the next damage or heal spell within 8 s is 40% stronger over a 30% wider area and plays the holder's clip (or an air horn) for everyone; 45 s between uses (`Server_HotMic`, `ConsumeHotMic`, `Multicast_HotMic`).
  - Checked end to end on a local copy of the site with test data: one audition per person, other Hiss lines refused, the audition closing once a voice was chosen, the clip refused for a non-holder, Hiss lines opening only for the chosen voice after unlock, Marcel's week at 3 of 6; `pull` wrote 3 line credits, Bronze, Silver + 50 and the Hot Mic; the game (playing as Marcel) paid all of them once, put Hot Mic on the belt, and going live then casting Whiteout played the clip. Test files, credits and Marcel's test saves were removed afterwards. `Tools/run_test.py` takes `DCC_TEST_URL` (e.g. `?Crawler=Marcel`) to test as another crawler.
  - **To go live:** push the repo and redeploy the Railway service (the site's code changed), then `python Tools/voice_inbox.py catalog --push` (needs `Saved/VoiceDrop.json`).
- **Model import, fixed** (Zoe: "Meshy's output by the time it reaches our game ... is just a little unpolished. Maybe we aren't doing it right."). Two findings and a new path:
  - Every rigged Meshy file on disk (all six crawlers, the wraith) carries only a colour map and an emissive map: Meshy drops the normal and metal/roughness maps from its rigged and animated exports. The unrigged "texture" exports have them all. So part of the flat look was decided in Meshy.
  - The old road (glb -> Blender -> FBX -> MCP import) kept no material links; we rebuilt colour-only materials.
  - **`Tools/import_glb_pbr.py`**: Unreal's glTF importer (Interchange) run as a commandlet with the editor closed. It brings every map in, and repoints the materials at `/Game/DCC/Materials/Imported/M_GLTF_DCC`, a project copy of the engine's glTF master with the skeletal-mesh flag on (without it the game drew the grey default material: "missing usage flag SkeletalMesh"). `--compare` also makes a colour-only copy. `DCC.ImportCompare` stands both in front of you with a white key light.
  - Tested on `Downloads/Meshy_AI_Character_output.glb` (an alchemist, rigged, 101k triangles, 2K colour, normal, metal/roughness and emissive): both versions drawn side by side in the Den (shots in `Saved/TestShots/importcmp3`). The new one has real metal on the buckles and flasks and depth in the coat; the old one is flat. Test assets are in `/Game/DCC/ImportTest` (about 60 MB) and can be deleted.
  - Not done: rigging an import onto the UE Mannequin (the next step for Hiss), and re-doing the existing crawlers, whose source files never had the maps (that needs Meshy's textured exports of the same models).
- **Cillinan at the prize counter** (Zoe: "Can you import that character into the game as a shop keeper ... at the prize counter? His name is Cillinan"). The Meshy alchemist, imported with full PBR to `/Game/DCC/Characters/Cillinan` (`Tools/import_glb_pbr.py`), stands behind the counter on a hidden 30 cm step (Zoe: "perfect where he is ... behind the counter there is great"; do not move him forward), facing the gold pad, in his own sculpted pose with a slow breathing bob (no Mannequin rig yet). `ADCCShopkeeperNPC` (`Arcade/DCCShopkeeperNPC`): walk within 7.5 m and he greets you, pitches two things and drops a quip; then a mutter now and then, a fresh pitch after 45 s. 18 lines in `Tools/gen_cillinan_lines.py` -> `SourceArt/Voice/NPC/cillinan_lines.json` (GREET / PITCH / QUIP), voiced with Kokoro (an older British voice), green captions. Seen and heard in a Den run.

### 2026-11-23 (late): first Slate screen
- The Tab menu's CHARACTER page is now Slate (`UI/DCCCharacterSheetWidget`), shown by `ADCCHUD::ShowCharacterSheet` while that tab is open; the Canvas page stays as a fallback. Three looks (`DCC.SheetLook 0-2`: System Glass, Neon Arcade, Broadcast) with OFL fonts in `Content/DCC/UI/Fonts` (staged via DefaultGame.ini). Waiting on Zoe's pick of a look and/or a Fab UI kit before porting the other pages.
- Same night: the whole HUD now paints through Slate (`UI/DCCHudPaint`): `ADCCHUD` hides AHUD's DrawRect/DrawText/GetTextSize/DrawLine/DrawTexture and records them; a click-through Slate layer replays them in the look's fonts with rounded panels. Canvas-only parts (gauge, minimap, mine reel, loot box screen) use `FCanvasOnly`. One look for everything (`UI/DCCLook`, the SETTINGS style: Glass, Neon, Broadcast; Tabletop retired). Subtitles are styled by speaker (`DCCLook::VoiceFor`: Hiss gets a lower third, the System cyan, Cillinan green). Item icons are rendered from each item's mesh by `DCC.MakeItemIcons` into `Content/DCC/UI/ItemIcons/<Id>.png` (106 of them); a hand-made `T_Icon_<Id>` still wins.
- Later the same night: **loot box rarities look different** (`ADCCHUD::DrawTierAura`: halo for all, turning rays from Gold, sparkles from Platinum, colour-cycling Celestial; procedural textures in `UI/DCCFxTextures`). **OPEN MIC WEEK page** (`UI/DCCEventPanelWidget`, Tab menu button OPEN MIC WEEK, `DCC.EventPanel [delay] [lines]`), in the purple-and-gold gacha style Zoe sent; weekly counts come from `credits.json` "week", written by `voice_inbox.py`; the RECORD A LINE button needs `[DCCVoiceDrop] Url` in DefaultGame.ini. **Pose bench FIT** buttons (Smaller/Bigger/Slimmer/Wider/Taller/Shorter/Thinner/Deeper, Auto-fit sizes head and body pieces to the body's shoulders). **Dead Air rebuild plan**: `Docs/dead-air-primetime-plan.md` (Hiss's show, segments, interview, send-offs), waiting on Zoe's answers.
- **PRIMETIME first playable** (Dead Air rebuilt as Hiss's show, `Docs/dead-air-primetime-plan.md`): `Arcade/DCCHauntPrimetime.cpp` adds the show to `ADCCArcadeHaunt` (on unless `dcc.DeadAirClassic 1` / `-DeadAirClassic`). Opening in a studio built 300 m above the mine; 4 levels down the Lucky Tuesday (Gauntlet, Lights Out, Hold Out, then the finale in the deepest stope); after each, survivors go up to the couch and answer Charm / Banter / Defy (`Server_PrimetimeAnswer`); Hiss's per-guest mood gives Producer's Pet or Marked, the team's average gives a Blessing (Overtime, Lighting Department, Extra Takes) or a Twist (Special Guest, Tight Schedule, Budget Cuts). The out sit in the studio audience among NPC Forge extras and watch a surviving crewmate. 86 new Hiss lines (P_ tags in `talkshow_lines.json`, Kokoro). HUD in `UI/DCCHUD_Primetime.cpp`; Hiss's voice is a broadcast (`ADCCHUD::ShowBroadcast`). Dev: `DCC.Primetime <0-3>`, `DCC.Answer <0-2>`. Fixed on the way: a teleport counted as a fall (`ADCCCharacterBase::ForgetFall`). Not yet tried with a second player, nor the audience view after dying.
- 2026-11-25 (night): **the uniform bone maker.** `Tools/unify_rig.py` rebuilds an already-rigged model on the crawler skeleton (Biped, Mixamo, Mannequin, Meshy rigs), `Tools/import_unified.py` imports it headless, and `ADCCEnemyCharacter_Unified` subclasses give it the crawler animation set. First two: **Mushroom Demon** and **Demon Bull** (`/Game/DCC/Characters/Unified/`), seen walking and fighting in the Safe Room via `DCC.SpawnEnemy`. The Mushroom Demon's textures did not come through (its material references a texture folder the blend does not link); the bull's did. New Fab packs added tonight are listed in `Docs/fab-library-audit-2026-11-24.md`; `Polytope_Studio/.../T_Quinn_01_CCRCCPlastic_MSK.uasset` was unreadable at import time (likely mid-download).

### 2026-11-25 (Grok): two new Den games, compile-checked only

Dungeon Crawler Tower Defense (`Siege`) and The Champions' Ring (`Ring`) are in the arcade list and always open. E talks to the arena (towers, posts, the ring's three pads). No new keys. Spell and melee damage pick up the tower-defense buffs. The Safe Room and Casino Cascade grew caption TVs. SETTINGS has a Credits button. Pack copy record: `Docs/fab-copies-2026-11-25.md`.

The balance script (`Tools/gen_siege_waves.py`) says a solo crawler loses the wall on wave 13, two players on wave 21, five on wave 33. Those DPS numbers were not measured with `DCC.Fight`. Ring ladder is 50 stages in `Content/DCC/Ring/ladder.json`.

Compile-checked with the standalone DebugGame target, then the Development Editor DLL was linked at 8:36 (`UnrealEditor-DungeonCrawlerDenver.dll`, no numbered hot-reload DLL). The old DLL was left beside it as `UnrealEditor-DungeonCrawlerDenver.dll.stuck-old` because the leftover mushroom-demon `-game` still had it open. That process is gone. No playtest, so nothing was written to Profile_Zoe.sav. PRIMETIME and the Fab spell catalogue (plan A1-A2) are still waiting. The crystal cannon and the announcer are the only new-pack effects wired in.

**Update 2026-11-25 morning (Claude):** the Development Editor build is done (06:38, clean link, no numbered hot-reload DLLs). The stuck pid 30704 was Claude's own Mushroom Demon test run. It had exited but Windows kept its handles, so it still held the Live Coding lock and the DLL file. The build used `-NoHotReloadFromIDE`, and the old DLL was renamed to `UnrealEditor-DungeonCrawlerDenver.dll.stuck-old` so the link could write a new one. Delete the `.stuck-old` files after the next reboot. Siege and Ring are now in the editor's code.

**Playtested 2026-11-25 (Claude, one crawler, as Zoe: +2 and +3 tickets, +250 XP from the Ring's series quest).** Siege: waves 1-3 marched (Mushroom Demons among them), the wall held, the crawler fought at the wall. Ring: E on the center podium started stage 1, cleared in ~8 s, paid. Fixed: the gold QUEST box sat under the title strip whenever the health bar showed (every arcade game, `DrawSeriesQuestBanner`); the Ring's planet hologram was full size 4 m from the podium and swallowed the camera (now 3 m, by the banner); the Ring title read "Stage 1  Stage 1". Still open for Grok: all 50 ladder stages are named "Stage N" (`Content/DCC/Ring/ladder.json` wants real names); towers, ally posts, the crystal, camps and the tournament were not exercised.

### 2026-11-25 (Claude): groundwork for world-making
- `Tools/kit_catalogue.py` lists every mesh (size, triangles, role) and map in 23 place and prop packs: `SourceArt/Kits/*.json`.
- `Arcade/DCCSets`: stream a pack's finished sample map into a game as a ready-made room, stripped of its sun and sky, with
  its bounds. Dev preview `DCC.Set`, `DCC.SetView`, `DCC.SetWalk`; `run_test.py` gained `DCC_TEST_WAITFOR`.
- Toured 15 sets in game. Ready to use whole: the Broadcast Studio (PRIMETIME), the Metro, the Command Center, the sci-fi
  interiors and hallways, the engineering bays, the Power Plant hall (tower defense), Elderboom village, the Inferno lava
  crater (Ring champion stage). Showrooms, pieces only: Old Mine, Saloon, Clinic. Verdicts and grids: `Docs/kits.md`.
- Also this session: the QUEST box no longer sits under the arcade title when the health bar shows; the Ring's hologram
  is shrunk and moved; the Ring title no longer says "Stage N  Stage N".

### 2026-11-25 (Claude): tower defense moves into the Power Plant
- `ADCCArcadeSiege::BuildLocal` now streams the Abandoned Power Plant level in as the map (`DCCSets::Load`, turned 90
  degrees). Enemies form up in the yard, file in through the annex's side doorway, cross the annex and snake through the
  32 x 22 m hall to the Wall at the far end. Two towers in the annex, two in the hall; camp 1 is the annex's dead end,
  camp 2 the yard nook through the annex's other doorway. Players start beside the Wall, off the road (on it, marchers
  stop to fight and never reach the Wall). Work lights down the hall; fog 0.02 -> 0.006 (it was soup indoors).
- **For Grok:** the layout is in set coordinates (`HallPoint(U, V)` in `DCCArcadeSiege.cpp`); `GetStartTransforms`,
  `BuildLocal`'s first half and `GetSky`'s fog changed. Gameplay code is untouched. Move a tower or camp by editing
  its `H(U, V, Z)`; the comment above `HallPoint` says where the walls, doorways and pillars are.
- `DCCSets` fixes found on the way: the ready callback was reading its own captures after clearing its timer
  (options came through empty, then a crash); actors are destroyed after the scan, not during it; the floor is the most
  common lowest surface, not the one under the middle (basement holes); probes trace the Pawn channel.
  New option `RemoveMeshes` (the Power Plant's closed doors block walking, so they are removed).
- Seen in test runs: waves walk in, cross the hall and hit the Wall; the camps sit where planned. Not yet checked:
  allies on posts and the crystal from the new tower spots, a full multiplayer round, and the first-load shader wait.
- Evening: **working doors in every set** (`UDCCSetDoorComponent`, on by default). They open as anyone walks up and
  shut 2 s after; narrow ones swing, wide ones slide along the wall. The Power Plant's 6 doors work, and a wave opens
  the side door on its own. Grok's plan has Part I for the rest of the simple things (door sounds, lockdowns, loose
  props, seats, lamps that flicker).

### 2026-11-25 (Claude): Epic Online Services, for joining from anywhere
- `Session/DCCOnline`: each PC signs in to EOS by itself (an anonymous device id, no Epic account, no login screen).
  HOST A PARTY lists the party; JOIN A PARTY shows open parties as buttons (REFRESH, USE A COPIED INVITE as backup);
  the game runs over EOS's relay, so nobody forwards ports or installs Tailscale. The main menu shows whether EOS is
  signed in. Built on the engine's `OnlineServicesEOSGS` + `SocketSubsystemEOS` (plugins enabled in the .uproject;
  config in `DefaultEngine.ini`: `[OnlineServices.EOS]`, `[OnlineServices.Lobbies]`, the GameNetDriver definition).
- **Owed:** the Client Secret in `DefaultEngine.ini` (`ClientSecret=PASTE_CLIENT_SECRET_HERE`). Until then the menu
  says "Online is not set up yet" and everything runs as before over IP (tested: hosting falls back to IpNetDriver).
- **Not tested yet:** sign-in, the party list and a real join. Two copies of the game on one PC share one device id,
  so the first real test needs a friend on another PC. Dev: `DCC.Host [delay]` hosts from wherever you are.
- The first editor build of that file failed with C3861 on `EOS_Platform_GetConnectInterface(*Platform)`. MSVC drops the
  extern "C" getter instead of using the handle's conversion. `DCCOnline::Start` now copies the handle out first.
  Sign-in itself is still untested.

### 2026-11-25 (Grok): spell pass

The morning note that the Fab spell catalogue was still waiting is out of date. Part A of `Docs/grok-plan-2026-11-25-fab-packs.md` is in.

- **Catalogue** (`Docs/vfx-catalogue.md`): 137 Niagara systems in the six effect folders. Spline systems and projectiles are listed and not used as a point cast. There is no point-spawn ice system, so ice spells wear the air aura and a shockwave.
- **One table** (`Skills/DCCSpellBook.cpp`). `ApplyPresentation` fills cast, impact and height after the skill table or the book is resolved, and before class perks. A DataTable row still wins on numbers. No new scale property on the skill row. Scales are plain floats, applied when the system is spawned. Looping auras are switched off after 1.4 s, impacts after 1.8 s. The 2026-11-22 mesh spell show still plays on top.
- **Starters in the book:** Static Burst, Ball Lightning, Lien Enforcement, and Mark and Collect were not in `DT_DCCSkills`. They are in the book now, so a class that teaches them has a cast. A later table row of the same name still wins.
- **Hits and deaths (A3).** Weapon hits spawn a puff and skip it past about 25 m: fire uses `NS_Explosion_Small`, piercing uses the magic slash, blunt and fists use the concrete impact. Debt Eaters and the unified bone-maker monsters (ragdoll off) pop the small explosion instead of portal smoke. World explosions use the Free Spells explosion when they are fire, and the small dirt blast otherwise.
- **Sheet.** `DCC.ShowFx` spawns one system on the local pawn and cuts it off after 2.2 s. Thirty systems on the pose bench: `Saved/TestShots/spell_fx2/sheet.png`. The first pass (`spell_fx`) put them behind her while shaders were still compiling, so that sheet is not the one to read. At scale 1, a fire aura, a lightning buff and Level Up fill the room. A shockwave and the slash are about two body-heights. The small explosion is a loose sparkle. Ordinary casts were pulled down near 0.3 after that. The level-20 shows (Total Repossession, Whiteout, Station Identification, Halftime Speech, Victory Lap, Lockdown, Grand Reopening) stay large. The Free Spells explosion itself was still compiling on the sheet, so its size is still a guess.
- Linked into `UnrealEditor-DungeonCrawlerDenver.dll` at 16:05 (9,796,096 bytes). No numbered hot-reload DLL. `DCC.ShowFx` pays nothing. `Profile_Zoe.sav` is still the 08:35 file, 15,137 bytes. This was not a combat playtest.

Claude's later notes were read and not started. Ring stages are still named "Stage N" (Part H5). Part I after the doors Claude already built (door sounds, lockdowns, loose props, seats, flickering lamps) is still open.

### 2026-11-25 (Grok): friend build 2026-11-25.1640

Git `433845f` is on `main` (tower defense, the Ring, the spell pass, set doors, EOS parties). The Fab sample heroes stayed off git. The friend build is stamped `2026-11-25.1640` and was pushed to `zoebubble/dungeon-crawler-denver:windows`.

The first cook failed on one empty file, `Content/Polytope_Studio/Demo/Characters/Mannequins/Textures/Quinn/T_Quinn_01_CCRCCPlastic_MSK.uasset` (0 bytes, the same as the vault copy; the night log already called it unreadable). It was replaced from that pack's Modular Armors copy (12.4 MB, a real package). Nothing else in `Content` was empty. The second cook succeeded. Zip: `D:\Builds\DungeonCrawlerDenver-2026-11-25.1640.zip` (about 4.5 GB). EOS sign-in is in this build and still needs a friend on another PC.

### 2026-11-25 (Grok): the Snick Tape, and Ring names

Claude had the first Primetime short rendering when this session picked it up. Hiss interviews CJ and Vaughn about the snicks, they deny it, and the tape of the two of them plays. Capture finished at 1,737 frames. The cut is `D:\Builds\Primetime_SnickTape.mp4` (1080p, 57.9 s, voices, captions, the VHS look on the tape, end card). Captions that ran off the right edge now wrap. `Tools/snick_tape.py` passes the filter graphs on the command line, because this ffmpeg build has no `filter_complex_script`.

The Drive folder can only take a small file from here, so the short is eight pieces in "Dungeon Crawler Denver - Trailers", named `Primetime - The Snick Tape (2026-11-25) part 1 of 8` through part 8, plus a read-me. Play them in order. The full file stayed on this PC.

H5: the Ring ladder no longer says "Stage N". `Tools/gen_ring_ladder.py` names the forty-five ordinary stages (Late Notice through Breaker). The five champions keep their names. The title strip shows "Stage 12  Unpaid" and so on. Not played.

### 2026-11-26 (Grok): door sounds and lockdowns

Part I1 and I2. A set door plays when it starts to open and when it shuts. The packs have no creak, so a swinging leaf uses the sci-fi door close and a sliding leaf uses the sci-fi door open. It is quiet, at the door, and at most once a second. `DCCSets::LockDoorsNear` locks leaves near a point. In tower defense, waves 2, 6, 10, and 14 lock the annex side door. Bodies still outside walk back to the yard for 15 seconds. The line is "LOCKDOWN. The side door is staying shut." Then the door opens and they come on. Played in the Power Plant hall: six working doors, the side door locked, the banner up, the leaf shut. The test did not rewrite `Profile_Zoe.sav`.

### 2026-11-26 (Grok): Ring pay, clear prizes, achievements

A full Ring climb pays 958 tickets (10 + Stage/3 each card, plus 50 when the House falls). A two-player tournament pays 750 and the title. A solo exhibition pays 200 and the flare gun. The ladder, the champions, and the mallet are unchanged.

The first clear of each minigame puts one existing piece of gear in the bag: fire axe, nail gun, complaint folder, ceremonial sword, sidearm, bar gun, shield, chef's knife. The Ring's prize is still the mallet at stage 50. Driving finds the crawler on the rover, so Repo Rally and Neon Mile can actually grant it.

The OBJECTIVES card is ACHIEVEMENTS. It keeps the one clear you have left and adds rows from the crawler's own achievement table. The Prize Counter tab is Achievements too. The gold line names the prize and drops the word QUEST. It goes away once that clear is paid.

Crafting is written up in `Docs/crafting-benches.md` and not built. Alchemy and Mechanics. Salvage is the material. The Prize Counter stays a ticket shop. The planning list for work is `Docs/planning-at-work-2026-11-26.md`.

Editor DLL `UnrealEditor-DungeonCrawlerDenver.dll`, 9,873,408 bytes, 9:36 PM. No numbered hot-reload DLL. Not playtested. `Profile_Zoe.sav` was not rewritten.

### 2026-11-27 (Grok): the Safe Room, and the snapshot

`NARROW_THE_BASE.md` (Downloads) is the milestone plan: one Mountain broadcast instead of a lobby of minigames. Before any of that, local work since the 2026-11-25.1640 friend build was committed as `33731bc` and pushed to `main`. An itch cook of that same tree was started so friends keep the current game while the reshape is tried.

The Den players walk into is now `ADCCDescentDen`. It is the same room (casino, prize counter, Chop Shop, tubes, Hiss) with no vote pads. The north wall and the one pad read ENTER THE WORLD DUNGEON. Standing there takes the party to the crawler hub, on the old vote countdown. The voting Den is still `ADCCArcadeLobby`, opened with `DCC.Arcade VotingDen`. Not playtested. Not in the itch build that was cooking.

### 2026-11-27 (Grok): the door goes to The Mountain

Zoe played the Safe Room as herself and the pad loaded `Lvl_ThirdPerson?Hub=1`. That map hands out the first bedroom, so she arrived as CJ. The pad now travels to `/Engine/Maps/Entry` with `DCCClimbGameMode` and `?Mountain=1`, and passes `?Crawler=` from the host's name. Seamless travel stays on the empty arcade map, so the bedroom assignment does not run.

On that option the climb is titled THE MOUNTAIN. Fort Tiner is the start. Hiss's opening is one announcement line. Three pads sit on the face toward the fort: Lucky Tuesday Adit (ILL-ADVISED), High Camp (SPICY), Upper Workings (SENSIBLE). Standing on one writes that gate on the HUD. There is no daylight payout and no return to the Den. The corridors, the Mayor, the button, the eruption, and the rival crews are not built. Fourteener itself is unchanged when the option is absent.

Editor DLL `UnrealEditor-DungeonCrawlerDenver.dll`, 9,895,936 bytes, 8:36 PM. No numbered hot-reload DLL. Not playtested after this redirect. Itch is still 2026-11-27.1943.

### 2026-11-27 (Grok): old lobby door, Cillinan buys, bags on the floor

The Safe Room's south doorway reads THE OLD LOBBY. Standing there uses the same 20 s / 5 s countdown and travels to the voting Den. That room has the same doorway, labeled THE SAFE ROOM, which comes back. The gold pad still enters The Mountain.

Cillinan buys whatever is in the bag, from a row on the prize counter, at half the item's gold value. Dumping a stowed body puts that body on the ground in front of you as a crate you can open. A full bag no longer swallows gear: the overflow goes into a Dropped bag at your feet, and several pieces from one loot share one crate.

Editor DLL `UnrealEditor-DungeonCrawlerDenver.dll`, 9,923,072 bytes, 10:15 PM. No numbered hot-reload DLL. Not playtested. Itch is unchanged.

### 2026-11-27 (Grok): quieter mountain, a real south door, rival crawlers

Zoe played the gold pad into The Mountain as herself. The wind loop and the footstep scuff were too loud. Both are turned down. The wind sample is rebuilt when the new code runs, because the old loop was clipped and a volume change alone would have stayed harsh.

The south doorway could not be walked into. It was a frame in front of a solid wall, sitting inside the FIAT tubes. The wall now has an opening east of the prize counter, and the pad is in that opening. The same opening is in the old lobby, labeled back to the Safe Room. The room is built when you enter it, so this shows up after leaving and coming back.

Six other crawlers are on the face toward the fort: Peck, Juniper, Sal, Nia, Ott, and Brin. They climb. Inside about 9 m they come for you, and in reach they fight. At 18:00, which is when a rival crew would press the button, they head for the nearest of the three gates and go through. The button, the lava, and the corridors are still not built. Not playtested. Itch is unchanged. Live Coding can pick this up. The editor was open, so it was not linked.

### 2026-11-28 (Grok): the party service was asking for the wrong name

The client secret is in git and in the running config. The menu said "EOS did not start" because the game asked for a service named EpicGame, and this engine only registers Epic. `DCCOnline` now asks for Epic. `DefaultServices` matches. Live Coding compiled it, then a new Play (dev) launch loaded the old DLL and the line stayed. A real editor link at 11:34 PM put it in `UnrealEditor-DungeonCrawlerDenver.dll`. The front door no longer draws the ACHIEVEMENTS card. Not playtested in this package yet. Zoe confirmed Online works from Play (dev) and asked for an itch push. This cook also grants each crawler 10 free tube pulls once (they spend before tickets; a ten-pull is free while 10 remain) and adds a VOLUME row on the Tab settings page (Off, Low, Med, High, Full), saved on that PC. The front door no longer draws the mission card.

### 2026-11-28 (Grok): shared pose bench, online climbing, ally idle

A friend's pose-bench save was writing `Saved/DCCBench.json` on their machine only. Joining a party, or hitting Save while online, now sends the difference from the shipped file. The host keeps it for the session and hands it to everyone else. One player's file does not wipe another's keys. Bones update on the next pose. Sockets and grips are rebuilt on every body in that game.

Online climbing let go on the same frame it started. Each crawler could climb alone, because that machine is the host and the body is already on the wall. In a party the host's copy of a guest sits a step back, the chest trace misses, and the climb drops. A guest who is close enough is pulled onto the face, and the let-go check waits until they are there. The host also stops correcting that body before the next movement tick.

Guests were seeing summoned allies in the ref pose while the host played idle and walk. The single-node player is built again once the mesh exists, on every machine.

Editor DLL `UnrealEditor-DungeonCrawlerDenver.dll`, 9,971,200 bytes, 1:09 AM. No numbered hot-reload DLL. Not playtested. Itch is still `2026-11-27.2347`, which does not have these three.

### 2026-11-28 (Grok): the night list, linked at 1:37 AM, mountain crew at 7:38 AM

Zoe left two party-menu shots in `Error Messages/`. Marcel dropped off the list when Vaughn joined, then came back. The engine closed one EOS connection after a refused send (`SE_ECONNREFUSED`). The host banner was telling her to fix a firewall and use Tailscale. That text now says one friend dropped and can rejoin. Joins, leaves, travel, and those drops append to `Saved/Logs/DCCPlay.log`.

Source now also: party pose nudges save to `Saved/DCCBenchParty.json` and load next time; shiny allies use a pulsing rim instead of the hologram; SEND ALLIES HOME; booth guns go into the bag; OLD LOBBY is two menu clicks; POSE BENCH and CHAT sit on the top menu row; class cards list their lessons; right mouse pulls the camera onto a ranged weapon; Ctrl crouches, and Ctrl while sprinting slides. Nameplates fall back to the player-state name when the display name is empty.

Editor DLL `UnrealEditor-DungeonCrawlerDenver.dll`, 10,006,016 bytes, 1:37 AM. No numbered hot-reload DLL. Not playtested. Not cooked. Itch is still `2026-11-27.2347`. The mountain gates, inky workbench blueprints, and friends' D&D bench NPCs are not built. Their names are not in the notes. The plan is `Docs/session-plan-2026-11-28.md`. Play (dev) picks this up the next time it is opened. Friends on the itch build do not have it yet.

**Mountain crew (2026-11-28).** Editor DLL `UnrealEditor-DungeonCrawlerDenver.dll`, 10,018,304 bytes, 7:38 AM. Real link, no numbered hot-reload DLL. Not playtested. Not cooked. Itch is still `2026-11-27.2347`. The peak is 260 m (was 160) and 38 m across at the base (was 24). Nineteen other crawlers are on the four faces. Five of them lower a rope: stand under it while climbing and it spends less stamina and gives some back. Four of them shove: they brace, then knock you off the wall. A few name a real class (Repo Driver, Line Coach, Mile Runner, Gate Warden, Ridge Hand, Call Sign, Floor Walker). A shot or a hit on any of them makes them lose the rock and fall. The birds have a hit sphere. Two hits drop one. Aim and fire, or swing when one is in your face. The doors, the button, and the lava are still the next cut. Play (dev) picks this up the next time the editor is opened.


### 2026-11-28 (Claude): the Steel menu, and the last road to CJ

**Why players still turned into CJ.** The old voting lobby still had a "Dungeon Crawler Denver" vote pad. It loaded `Lvl_ThirdPerson`, which hands out the first bedroom (CJ). `DCCArcade::Travel` now sends every `Crawler` request to The Mountain, the same as the gold door. `DCC.EnterTale` still opens the old generated floor for testing.

**The Tab menu, from Grok's "Broadcast Steel" mockups.** CHARACTER, SKILLS and INVENTORY are one full-screen Slate shell (`UI/DCCCharacterSheetWidget`). The other tabs are still the Canvas menu. INVENTORY is back on the tab bar (six tabs). A fourth look, **STEEL**, is the new default (Bebas, Barlow, brass on worn black). Every PC moves to it once (`[DCCUi] StyleVersion=2`), and picking a look in SETTINGS after that sticks.
- CHARACTER: crawler card and vitals; scores with base vs gear and the banded modifier; the class. With a class: its bonus, its lessons and spells as a ladder (LEARNED / NEXT / LOCKED), and the perk tiers as cards. Without one: every class as a card, the ones that match skills you already use first. Click one to see its whole ladder, then confirm. Grok's class cards had gone onto the Canvas CHARACTER page, which the Slate page hides, so nobody could see them.
- SKILLS: all skills in the table (62 for Zoe), grouped (attacks, support, movement, checks), with filters. Clicking a skill shows what it does at your rank, your roll, the practice bar with the real use counts (`PracticeTicksBase` + `PerRank` x rank), which classes teach it, how to learn it, and PUT ON THE BELT.
- INVENTORY: the five slots plus a weapon card, the bag as a 4-wide grid with an upgrade/downgrade number and a hover card that compares against what you wear, drinks and stowed bodies (click to drink or dump), loot box counts with OPEN BOXES, and carry weight against your lift.
- Not built from the mockups, on purpose: per-skill "abilities by rank" (no data; Grok marked them PROPOSED), sponsor stamps (no field), the 3D paperdoll, and E/Q/F key hints (every action is a click).

Seen in a `-game` test in the Den (`Saved/TestShots/steel_menu2`); nothing was clicked. Editor DLL `UnrealEditor-DungeonCrawlerDenver.dll`, 10,268,160 bytes, 6:50 PM. Real link, no numbered hot-reload DLL. It also carries Grok's 7:38 AM work. Not cooked. Itch is still `2026-11-27.2347`.

**Later the same evening (Claude): abilities by rank, and the front face climbs again.**
- **Abilities by rank** (`Skills/DCCSkillMilestones`). A rank still adds to the roll; a milestone is something the skill starts doing. Climbing: rank 3 Cling rest (hanging still 3 s costs half), 5 Soft landing (falls free to 8 m), 7 Second grip (once a minute, empty arms hang on with 20% back), 10 Controlled descent (climbing down is free and 1.5x faster), 15 Mountain legs (gusts push half, cost half, never tear you off). Athletics and Heavy Armor Training list their existing per-rank effect. The SKILLS card shows them (YOURS / NEXT / LOCKED), and a rank that unlocks one shows a notice. Not playtested at ranks 5+.
- **The front face would not take a grab.** `ADCCClimbPoint::FindOrCreateForSurfaceHit` looks up the face for its top and gave up at 120 m; the widened mountain's lower block is one unbroken 130 m face, so every grab there was "nothing to climb". It searches 300 m now. `DCC.ClimbTest 0` climbed 80 m of the east face (it was 1 m). Grab refusals now log `[DCC Climb] grab refused` / `generic climb refused` with the reason.
- **Still broken:** the test, and Zoe, get stuck under the odd-shaped rock meshes on the face. Not fixed yet.
- `DCC.ClimbTest` had the old mountain size baked in (it started inside the rock). Updated to 38 m / 130 m / 260 m.
- SKILLS lists the class spells from `DCCSpellBook` too (Feedback Loop is the Call Sign's level 7 spell and the Floor Walker's level 13). Item cards show one green or red number instead of UPGRADE / DOWNGRADE text. `DCC.SkillCard <SkillId>` opens SKILLS on a skill.

Editor DLL `UnrealEditor-DungeonCrawlerDenver.dll`, 10,281,472 bytes, 8:11 PM. Real link, no numbered hot-reload DLL. Not cooked.

**The odd rocks (Claude, 2026-11-28 night).** The rocks Zoe could not climb are the overhangs: a hidden 45-degree wedge (by design, "traverse around it") dressed with decorative rock that does not match it, so it read as broken. Climbing up into rock with no flat top now **scrambles** (`ADCCCharacterBase::BeginOverhangScramble`): the server finds the first free hold on the wall above (up to 9 m), swings out (up to 9 m, with a short dip if the nose hangs low) and back onto the wall, still climbing. It costs climbing stamina like a ledge crawl. Logs `[DCC Climb] scramble around ...` or why not. `DCC.ClimbTest 0` now reaches the summit of the east face (260 m in 296 s, 7 scrambles, 0 drops); before tonight it got 1 m, then 80 m. The test counted the body inside visible rock on 2.5% of frames, so a scramble likely passes through decorative rock that has no collision. Faces 1-3 not run. Not tried in a party. Editor DLL rebuilt, real link.

**All six tabs in one window, skills sorted, emotes (Claude, 2026-11-28 night).**
- The Steel shell now frames every tab. ACHIEVEMENTS is a Slate page (list with progress bars, a detail card, rewards waiting with OPEN and CLAIM ALL). SETTINGS and SOCIAL keep their Canvas code but draw into a see-through hole under the Slate nav (`UDCCCharacterSheetWidget::GetCanvasHole`), in two columns, with the look's colours on their buttons. The quick buttons (LOOT BOXES, PARTY, CHAT, POSE BENCH, SEND ALLIES HOME, OPEN MIC WEEK, OLD LOBBY / SAFE ROOM) sit under the tabs again: the first Steel pages had dropped them. Slate buttons run the HUD's own click commands (`OnHudCommand` -> `NotifyHitBoxClick`), so no handler was rewritten. `ADCCHUD::GetQuickActions` is the one list for both.
- SOCIAL has a CHATTER (show/hide) dropdown; the chatter keeps arriving while it is open.
- Skills: `Skills/DCCSkillStatus` tags each skill Works / Partly / Not yet; the SKILLS page shows it and filters TO FILL IN. Of 89 skills: 53 work, 2 partly (First Aid, Piloting), 34 do nothing yet (25 Buff/Debuff/Utility/Summon skills hand off to a Blueprint event nothing implements; 9 checks nothing rolls). Full list and a suggested order: `Docs/skills-audit.md`. `DCC.DumpSkills` writes the live list to `Saved/DCCSkills.csv`.
- Chat emotes: `DCCChatter::FindEmoteIcon` loads `Content/DCC/UI/Emotes/<NAME>.png` from disk (staged in DefaultGame.ini), else a reaction bubble. The ticker beside LIVE now draws them as pictures. Zoe is having Grok draw them from `Docs/emote-list-for-grok.md` (15 used now, 5 optional).
- Seen in `-game` shots in the Den (`Saved/TestShots/six_tabs`, `tabs_check`); nothing clicked. Editor DLL real link, no numbered DLL. Not cooked.

**The Mountain: the Big Red Button and the eruption (Claude, 2026-11-28 night).** First cut of NARROW_THE_BASE's Floor 1, in `ADCCArcadeClimb` (Mountain mode only):
- **The button** sits on the summit (a red cylinder and a BIG RED BUTTON sign). Walk onto it to press it: +200 points, +150 XP, and Hiss announces who did it. If nobody has by 18:00, a rival crew presses it (that replaces the old meltdown timer; the rivals still run for the doors).
- **The lava** (`LavaZ`, from the replicated `ButtonPressedAt`, so every machine agrees): 30 s after the press it starts down from the summit at about 0.6 m/s, past the top door near T+2:00 and the bottom door near T+6:00. Drawn as two `MI_lava` boxes round the narrow and wide blocks, 70 cm proud of the rock, from the front up to the summit.
- **Caught** outside on the mountain above the front: you let go, land at Fort Tiner with a quarter of your health, and Hiss says so (at most once every 5 s).
- **The doors** shelter you until they flood: Upper Workings at T+6:00, High Camp at T+9:00, Lucky Tuesday Adit at T+12:00 (top first, as the doc says). The first time you reach one after the press: +120 / +150 / +200 points. The status line counts down to that door flooding.
- **The round** ends at T+12:30: Hiss sums up, it pays out, and everyone goes back to the Safe Room 25 s later. Not tested to the end.
- `DCC.Mountain press | skip <s> | gate <0-2> [delay]` drives it in a test (`DCC_TEST_URL="?Mountain=1"`). Tested: the press, the status lines, a door sheltering and paying, and a flooded door letting the lava catch you (`Saved/TestShots/mountain_erupt2`, `mountain_caught`). Not seen: the lava from far away, a guest in a party, the round's end.
- **Not built yet:** the corridors behind the doors (the doors are still pads on the face), the Mayor goat, the one-trip elevator, red sky and shake, the bosses, safe rooms closing.

**The Mountain round two, skill handlers, feedback (Claude, 2026-11-28 night, before and after the usage reset).**
- **Lava** burns instead of sending you to camp: 30% of max health on contact, 8%/s in it, 3%/s for 4 s after (flames on every machine). Twice as fast as the first cut: doors flood at 3:00 / 4:30 / 6:00, round ends 6:30. **Red eruption sky**: over 10 s the sun dims to red and the haze turns smoky. Not playtested for damage.
- **Shaft, elevator and Junction**: the Mountain is hollow in the middle (Fourteener keeps the solid peak). The car is the floor of the shaft's mouth on the summit; it leaves 30 s after the button, takes 45 s, and a hatch closes the mouth 3 s after. The Junction (16 m room) counts as inside, +150. Tested: a ride down to the Junction. The button moved toward the fort.
- **Skill handlers** (`UDCCSkillComponent::ApplyArchetypeEffect`): Buff, Debuff, Utility and Summon skills now act. Buff: you and friends within 6 m, + to attack rolls and less damage taken. Debuff: hostiles, - to their attack rolls, monsters slowed (players are not slowed, to avoid rubber-banding). Utility Movement: a dash (Vault hops, Dive Roll low). Utility Environment: a shove that knocks hostiles back. Summon: a tubes friend fights beside you for 30 s (two from rank 5). Status tags updated. Not playtested.
- **The belt is the same in every game**: Climbing first where the game climbs, then the three newest usable skills of any kind. It used to be Climbing alone on the mountain and nothing in the Den or Dead Air. Seen in shots.
- **Feedback everywhere** (`Characters/DCCFeedback`): every health change plays a thud and a burst (bigger hits louder, a small shake if it's you) or a chime and a green sparkle; every cast plays a whoosh; every explosion now has a bang. **Explosives** (the fireworks) used to do nothing without an enemy in reach; with no target they are now lobbed onto the ground ahead and go off. Not playtested by hand.
- **Allies climb with you**: on the wall your summoned allies hold the face beside you, a little above, and halve your climbing cost like a rope. **Ally gear**: INVENTORY shows "Your allies" within 8 m; GIVE then click bag gear; click worn gear to take it back. Neither tested yet.
- **Dumped stowed bodies** come back as the body with its loot (chests as crates). **Rival crews** start at the foot. **Props**: the camp's pulley is 70 cm (was 2.6 m), the bar's plate 24 cm across.
- **E finds NPCs**: when the crosshair misses, E takes the nearest speaker in front of you within reach. Old Gus at the Fort Tiner campfire now opens Talk / Leave (tested).
- `DCC.Mountain summit` and `DCC.Mountain npc <0-3>` for tests. Intro video draft: `Docs/intro-video-hiss-summit.md`.
- Editor DLL real link, no numbered DLL. Not cooked. Itch unchanged.
- **In your hands** (2026-11-28 late): picking something up carries it (the model holds it); it is not equipped, which is why the fireworks showed in hand but not on INVENTORY. INVENTORY now has an "In your hands (carried, not equipped)" tile with EQUIP (gear only: stow, then equip into its slot), STOW IN BAG and DROP (`Server_EquipCarried`, `Server_DropCarried`). Built, not tested by hand.
- Intro video draft rewritten to Zoe's premise ("Welcome to the Crawl": aliens are real and watching, Earth has always had visitors, the Mountain was booked long ago, Hiss can't wait to see inside). Not to be built until Hiss is posable.

**Hiss Cranson is rigged (Claude, 2026-11-28 night; the plan was HISS_RIG_REPORT.md).**
- The lizard is hunched and digitigrade, so no stock biped fits. Joints were placed by eye on orthographic renders with a 10 cm grid (`Tools/hiss_views.py`, `--joints` to check a fit) and saved as `SourceArt/Characters/Hiss/rig/hiss_joints.json`.
- `Tools/rig_hiss.py` builds an armature there (Meshy bone names) and binds the mesh. Blender's heat weighting fails on the sculpt itself (many separate shells), so weights are solved on a watertight voxel copy and transferred back (all 15,392 vertices weighted). Then `unify_rig.py` (onto the 24-bone crawler skeleton) and `rebind_mesh_to_shared_frames.py` (onto CJ's bone axes, the twisted-hips fix of 2026-11-13; without it every clip flipped his hips, which Zoe saw). Imported with `import_unified.py` as `/Game/DCC/Characters/Hiss/Rigged/SK_HissCranson_Rebound`.
- Fixed in `unify_rig.py`: camel-case `LeftArm` / `RightLeg` did not match the arm and leg patterns, so knees and upper arms folded into their parents on any Meshy-named rig.
- His full-PBR material (`SM_HissLizard/Materials/Hiss_Lizard`) now parents on `M_GLTF_DCC` (skeletal usage on); before, it drew the default grey on a skeletal mesh.
- In game: the Den's `ADCCTalkShowHost` and the PRIMETIME studio use the rigged lizard. At rest he holds his own sculpted hunch (no shared clip is a plain stand; `GS_Idle` holds a greatsword up); he nods (`HW_AgreeGesture`) when he talks. Seen in the Den, idle and walking (`DCC.FaceHiss [delay] [clip]`, `Saved/TestShots/hiss_walk2`). The studio is built, not seen.
- **Not done:** a Control Rig for posing in Sequencer, a jaw or lip-sync, clips of his own (a real idle, seated, gestures), the Snick Tape cinematic (still the static prop), and walking him around. **The lizard pack's license is still unknown** (CREDITS.txt does not name it).

**Hiss, round two (2026-11-29): the inside-out arms.**
- Two causes. (1) `rebind_mesh_to_shared_frames.py` re-aimed bones parent-first while children were still *connected*, so a parent's turn dragged the child's joint (his elbows ended 1.1 m out to the side, one knee at CJ's angle). Meshy files have unconnected bones, so the crawlers never showed it. Fixed: every joint is recorded and every bone disconnected before any bone turns. (2) The shared clips assume CJ's arms-out rest pose; Hiss rested with arms hanging, so "lower the arm" rotated it through his body.
- New `Tools/repose_to_shared_rest.py` (the retarget pose): turns each limb segment to CJ's rest direction, bakes the mesh into it as the new rest, puts the bones back on CJ's axes, and writes clips built on the ORIGINAL pose: `A_Hiss_Hunch` (his sculpted hunch, the idle) and `A_Hiss_Talk` (the hunch with a head nod and a hand gesture, looped while he speaks). Clip import: a commandlet `AssetImportTask` with `FBXIT_ANIMATION` onto the shared skeleton; the clip lands as `<name>_Anim` beside a junk mesh that is deleted.
- In game: `/Game/DCC/Characters/Hiss/Rigged/SK_HissCranson_Ready` with `A_Hiss_Hunch_Anim` / `A_Hiss_Talk_Anim` on the Den host and in the PRIMETIME studio. Seen in the Den: idle and talking in his hunch, and walking with arms that swing instead of folding through him. Talk clips on `ADCCDialogueNPC` now loop for the whole line.
- **Credit:** the lizard is "Lizard Character" by V-Enterprises on Sketchfab, CC Attribution 4.0. Added to `CREDITS.txt` and the in-game credits (`Content/DCC/Credits/credits.json`).
- Still not done: a Control Rig for Sequencer, a jaw, walking him around, the Snick Tape short.

### 2026-11-29 (night): Hiss becomes an announcer only
Zoe's direction: Hiss Cranson and PRIMETIME are being adapted so that Hiss only announces. He reports the action, makes it sound like good news, and gets rich. His mood no longer changes anything between levels: the Blessings, Twists, Producer's Pet and Marked go. Help for crawlers comes from sponsors, occasionally. Idea to build: when the Fourteener eruption starts, pause the game, bring the crawler who pressed the button into Hiss's studio (the Broadcast Studio set) for a short interview, then put everyone straight back into the action. Also written: `Docs/primetime-brand-brief.md` (logo and intro video brief).
- **Hiss has a Control Rig** for posing in Sequencer: `/Game/DCC/Characters/Hiss/Rigged/CR_HissCranson`, built by `Tools/make_control_rig.py` (commandlet, editor closed) and checked by `Tools/test_control_rig.py`.
  - `world_ctrl` moves the whole character. Each of the 24 bones has an FK circle.
  - `Hips_ctrl` and the IK boxes (`LeftFoot_ik`, `RightFoot_ik`, `LeftHand_ik`, `RightHand_ik`) are world-aligned, so up is up. Each has a pole diamond (knee or elbow).
  - Sliders `left_leg_ik` / `right_leg_ik` default to 1, so the feet stay planted. `left_arm_ik` / `right_arm_ik` default to 0, so the arms are posed FK.
  - The backwards solve lets "Bake to Control Rig" put a clip onto the controls.
  - Tested headless: no drift at rest; the foot lifts straight up; lowering the hips crouches him with the feet planted; a pose survives the backwards-solve round trip exactly.
  - Not yet seen in the editor viewport (shape sizes and orientations).
  - A Control Rig track can't be added from a commandlet (it needs Slate and crashed), so no ready-made sequence: add Hiss to a Level Sequence, then Track > Control Rig > CR_HissCranson.

**The mine inside the Mountain (Claude, 2026-11-29; Zoe: "start on the interior mine spaces next. They should all feed into the central shaft").** `Arcade/DCCMountainMine.cpp`, Mountain mode only.
- **Layout.** Behind each gate an adit runs in from the face. It joins a square spiral round the central shaft: each flat side is a **level** with a stope (a wider, 6.5 m room) in its middle, and a ramp drops to the next level on the following side. The last level turns in to a **cage stop**: a landing on the shaft with a railing, a cage, a lamp and a board.
  - Lucky Tuesday Adit (25%): 4 levels, a 24 m spiral, 6 m drops.
  - High Camp (50%): 3 levels, a 13 m spiral, 4.5 m drops.
  - Upper Workings (75%): 2 levels.
  - The express elevator rides down past all three stops.
- **The cage.** Stand in it for 2 s and it takes you to the Junction (the CAGE LANDING along its south wall; it says so on the HUD). Once a corridor floods, its cage won't move.
- **Shelter and flooding.** Anywhere inside a corridor counts as that gate (points once, as at the pad). When the gate floods (3:00 / 4:30 / 6:00 after the button), lava fills that corridor from its floor to its roof over 10 s, and it burns like the outside lava.
- **The exterior lava is a shell now:** four walls 50 cm into the rock and 70 cm out, plus the summit and High Camp's shelf. The old solid boxes filled the mine and the shaft.
- **Building.** Each corridor's slice of mountain is rebuilt as rock blocks (no bigger than 6 m, painted cliff rock) round the carved boxes; the rest of the mountain is hollowed round the shaft as before. That is 1,663 rock blocks in all.
  - Floors are 3 m ground tiles (`MI_ground`), and the ramps are cut into 3 m pieces.
  - Timber frames at each mouth and stope, lamps on every level and ramp.
  - The gate boards moved above the mouths. Clad tiles, ledges and overhangs keep clear of the mouths.
- **Dev.** `DCC.Mountain mine <gate*10+spot> [delay]`: spot 0 the mouth, 1-4 a level, 8 in the cage, 9 the cage stop. The `gate` and `mine` teleports no longer count as falls (the gate one used to kill you from 125 m).
- **Tested** in `-game` (`Saved/TestShots/mine_tour`, `mine_tour2`, `mine_flood`):
  - Seen: the adit, the levels, the floors, the Upper Workings mouth from its pad, and a cage ride to the Junction.
  - Lava fills the Upper Workings at its flood time and downs you.
  - Not walked end to end by hand, and not seen with a second player.
  - The 1,663 blocks have not been checked for frame rate on a slower PC.
- **Not built yet:** foes and loot on the levels, the interior bosses (Hollis at the end of Upper Workings), the staircase from the Junction to the Center, cage stops on every level (only the last level has one), and the gate panel (ENTER vote). The plan is in NARROW_THE_BASE.md.

**Who is in the mine (Claude, 2026-11-29; Zoe: low entry is the surer escape but costs time in hard fights; 75% is little competition; other crawlers may demand the cage or a toll).** `TickMineFoes` and friends at the bottom of `Arcade/DCCMountainMine.cpp`.
- **Monsters by gate**, out when someone first nears that gate, pitched at the party's level:
  - Lucky Tuesday: 13 (hounds, stalkers, two brutes), party level +2, 1.4x health, 15 points a kill.
  - High Camp: 6, party level, 10 points.
  - Upper Workings: 2 stragglers, party level -1, 0.7x health, 6 points.
  - Brutes count double. Foes walk the corridor's `Spine` (no navmesh in the rock); their own AI only swings. Lava destroys whoever is left (no points).
- **The cage (reworked the same day).** Zoe's ask: one cage, idle until someone reaches the top; down with the doors shut, up with them open; the floors attack you; lava if you're late; Hiss calls it like a game show. Implemented as `CageNow`, `TickCage`, `ClientTickCage` and `CageHiss` at the bottom of `Arcade/DCCMountainMine.cpp`.
  - **One car in the central shaft**, on a fixed loop that every machine works out from the replicated `CageStartedAt`.
  - **Start:** the car is parked at the summit until a crawler stands in it for 2 s (+100 points), or until the rival crew presses the button at 18:00 and takes it.
  - **The loop** (about 2 minutes):
    - the drop to the Junction, bars shut (30 s);
    - the Junction (10 s);
    - up with the bars open, docking 7 s each at Lucky Tuesday, High Camp and the Upper Workings;
    - the summit (12 s);
    - the drop again.
  - **Stop gates:** a gate of bars on the shaft at each stop, open while the cage is docked there or passing it on the way up.
  - **While a gate is open:** that floor's monsters target the riders, and players in the cage and on the landing may fight (`PlayersMayFight`).
  - **Flooded stops:** the gate opens for 2 s and the lava gets in (the usual lava burn).
  - **Six to a cage:** whoever got in at a stop past six is put back on the landing as it leaves. Monsters never ride.
    - **Down or dead does not count** (Zoe, 2026-11-29: the squeeze is intended, so no changes to seats or lava timing). Only crawlers on their feet take a seat (`DCCCage::Seated`: alive, not down, not dead). A downed crawler or crew member lying in the cage rides along but never pushes anyone out, and cannot start the parked cage. The departure log says how many were not counted. Dev: `DCC.Mountain down` knocks you down. Tested (`cage_down`): 3 crew aboard, 1 downed not counted.
    - **Squeeze math** (cage lap 119 s, 6 seats a lap; Upper Workings floods at 2:38 and gets one dock, High Camp 4:18 and two, Lucky Tuesday 8:19 and four): left as is on purpose. Players on a landing can already hit riders through an open gate, so a full cage is a reason to fight for a seat. Rival crews only fight when provoked.
  - **Height:** riding up earns no height points.
  - **Hiss:** 33 voiced `MC_*` lines in `talkshow_lines.json` (`Tools/gen_talkshow_lines.py`), covering the start, drop, Junction, going up, doors, lava, full cage, summit, crews and talk results.
- **Rival crews** (Zoe: crews would not charge a toll; they demand the cage, and you make a check to persuade them):
  - **Where they come from:** the rival crawlers below, never spawned from nothing. Whoever reaches a stop waits there. The first becomes the CREW BOSS, and the rest join.
  - **Boarding:** they walk to the middle of the cage when it docks, and get off at the Junction.
  - **Talk:** E at the stop opens the **PERSUADE** panel (`ADCCHUD::DrawMineTalk`, `UDCCWalletComponent::Server_MineTalk`). Buttons in order: Bribe, Charm, Intimidate. Charm and Intimidate show your bonus. A win keeps them out of the cage for that one visit.
    - **Bribe:** 30 / 45 / 60 round points. Always works.
    - **Charm:** a Charisma check against DC 11 / 13 / 15. They get in after you, and are the first put back if the cage is over six.
    - **Intimidate:** a Strength check against the same DC, +1 per teammate within 9 m. A failure starts the fight.
    - Each crawler gets one Charm and one Intimidate per crew.
  - **Fight:** hit one. Each crawler beaten pays 25 points, and the last one down hands over any bribes.
  - **They attack when the cage is full and the lava is in their tunnel** (Zoe, 2026-11-29): while the cage is docked at their stop with its gate open, all six seats are taken (crawlers on their feet, players or rivals), and lava has entered their corridor, the whole crew turns on the riders, whatever deal they had made (even a crew you charmed or paid). Their shout is the NO_FIGHT plea ("We don't want to fight you! But you can't leave us down here in the lava!"). Dev: \`DCC.Mountain crew <size*10 + gate>\` (size 1-5, 0 random). Tested (\`cage_attack\`): a crew of 5 filled the cage at High Camp; at Upper Workings with the lava in, the crew of 3 turned on it and pleaded. Not seen: the hits landing, or a fight to the end.
- **The rival crawlers are real competitors** (rework the same day; Zoe: behaviour first, skins after; if the players kill every rival early, nobody replaces them; a gate may get a crowd or nobody; rivals take fall damage). `TickMountainRivals` in `DCCArcadeGames.cpp`; the hand-off is `AdmitRivalToMine`, `AdmitRivalToSummit` and `TickSummitRivals` in `DCCMountainMine.cpp`.
  - **The field:** nineteen rivals, spawned once at the foot of the four faces. Goals: 5 for Lucky Tuesday, 5 High Camp, 5 Upper Workings, 4 the summit.
  - **Climbing:** they climb their face and work round the corners to the gates' face (a position round the mountain, eased over High Camp's shelf).
  - **Slips:** each has its own slip chance per minute (1% to 7%). A slip, or a player's hit, is a real fall (gravity, collision, `Landed` fall damage). A long fall kills. A survivor climbs back on where it landed.
  - **Through a gate:** they walk the corridor's spine to the cage stop and join its crew. A walker with no progress for 3 s steps on along the route; High Camp's first stope pins them otherwise.
  - **At the summit:** the first rival up presses the button straight away (Zoe: a rival getting there first is fine, as long as it is beatable), then takes the cage. If nobody has pressed it by 18:00, the mountain goes on its own.
  - **Pace:** every rival rests 15 s after about 45 s on the rock. The summit climbers were slowed to 64-80 cm/s, so the fastest (Holt) arrives at about 6.7 min (timed at 8x speed).
    - A player climbs at 25 + 4 x Strength + 5 x Climbing rank cm/s: rank 6, Str 4 is about 71 cm/s, about 6 min of pure climbing, 7-8 with stamina rests.
    - Gate crowds arrive at about 1.5-2 min (Lucky Tuesday), 4 min (High Camp) and 5-7 min (Upper Workings).
  - **After the button:** whoever is still on the rock heads for the highest gate below them that is not flooding, at 1.8x pace. The lava burns them on the rock.
  - **On the way:** the old jobs still apply (ropes help, shovers shove, climbers punch crawlers they run into).
  - **Tested** at 8x speed (`slomo 8`, `rivals_race`..`rivals_race4`):
    - All three gates formed crews, and the crews boarded six to a cage and got off at the Junction.
    - Vesper slipped at 161 m, fell 23 m and died.
    - One rider of five still fell down the shaft at Lucky Tuesday.
    - Not seen: players fighting rivals, or a second player.
  - **Skins** are still the party's five crawler bodies. That is next.
- **The mine floods from its mouths inward** (2026-11-29; Zoe: once the lava reaches a gate's height it should slowly fill the mountain from the gate entrances, so you have to keep moving deeper). `MineLavaS`, `MineLavaAt`, `GateLavaArrives` and `GateFloodSeconds` in `DCCMountainMine.cpp`.
  - **Start:** when the outside front comes down to a gate's mouth (Upper Workings about 1:23 after the button, High Camp 2:18, Lucky Tuesday 3:13), lava starts along that corridor's walking route at 60 cm/s. A walking crawler outpaces it easily; standing still gets you caught.
  - **The stop floods** when the lava reaches it: Upper Workings about 2:40, High Camp 4:20, Lucky Tuesday 8:15. The cage's flooded-stop lava, the rivals' choice of gate and the gate-pad countdown all use those times.
  - **The round** ends 30 s after the last stop floods (was T+6:30).
  - **Damage:** being on the route behind the front is the usual lava burn. Shelter in a corridor lasts until the lava reaches you, and a gate's pad shelters until it reaches the mouth.
  - **What you see:** a 50 cm floor of lava along the route up to the front, plus each stope and cage stop once the front passes its middle.
  - **What you hear:** crawlers inside are told "LAVA AT THE MOUTH" with the time left to the stop. The gate pad counts down to the lava, then to the stop.
  - **Tested** (`lava_creep`): the lava entered Upper Workings, the floor of it advanced down the tunnel, and it burned a crawler standing on level 1.
  - **Not seen:** High Camp and Lucky Tuesday flooding, or players outrunning it to the cage.
- **Green damage numbers, and the rivals talk** (2026-11-29; Zoe: Marcel could not tell his damage apart, so player-dealt numbers are green from the start; and NPCs should scream to be let in).
  - **Numbers:** everything a player (or a player's summoned ally, dimmer) deals is lime green (\`ADCCFloatingText::ApplyStyle\`). Your own are still a size bigger, a worn damage skin still overrides the colour, and enemy damage on crawlers stays red. Heals were green, so they are teal with a plus (\`+12\`) now. \`dcc.DamageColourByPlayer 1\` brings back the per-player colours (CJ orange, Scott blue, Marcel green, Vaughn purple, Kyle yellow, Zoe pink). Marcel's own colour was a mint green close to the old heal colour, which is probably part of his complaint.
  - **Damage skins exist:** seven Numbers-slot cosmetics in the prize-counter shop (Inferno, Frostbite, Toxic Waste, Gold Standard, Neon Mile, Dead Air, Past Due; 250-500 tickets), after the Aura items.
  - **Rival speech:** 76 lines in \`SourceArt/Voice/NPC/rival_lines.json\`, by tag (LET_US_IN, SLIP, LAVA_BURN, GOT_IN, REACH_TOP, CREW_WAIT, STOP_LAVA, NO_FIGHT, LEFT_BEHIND, BEG_RIDE, YIELD_CHARM / _SCARED / _PAID, ANGRY). Edit the file, no rebuild. \`ADCCArcadeClimb::RivalSay\` shows a line as the speaker's subtitle to crawlers within 45 m. Triggers:
    - rivals on the rock after the button beg to be let in, slip, or burn;
    - they speak when they get through a gate or reach the summit;
    - a crew speaks when it forms, while the lava closes on its stop (\`STOP_LAVA\`), while the cage is open to it (\`BEG_RIDE\`), and when it is left on the landing (\`LEFT_BEHIND\`);
    - on a fight, they plead (\`NO_FIGHT\`) if the lava is within 45 m of their stop, and snarl otherwise;
    - on a talk win, they give in, then Hiss comments 3.5 s later.
  - **Rival crawlers cannot be downed:** \`IsCrawler\` is \`bIsAlly\`, so they skip straight to dead at 0 HP.
  - **Tested** (\`rivals_speech\`): lines spoke on the rock, at the gates, and at the stops (the log shows each). **Not seen on screen:** the green numbers (the equipped weapon is ranged and my test clicks did not land a shot), the plea lines on a screenshot, or a fight with lava close.
- **The boss battle HUD** (2026-11-29; Zoe: a professional-looking boss battle system, built from what the other menus already use). One reusable panel for every boss. `UI/DCCHUD_Boss.cpp`; the input is `Arcade/DCCBossPanel.h`.
  - **How a boss uses it:** override `ADCCArcadeArena::GetBossPanel` and fill a `FDCCBossPanel`: name, kicker, title, level, its body, chips, a cast, adds, meters, phase notches, a result. No drawing code. The default turns an arena's `BossName` and `BossHealth` into a plain panel, so Tower Defense's wall already uses it. The old low-middle bar in `DrawArcadeStatus` is gone.
  - **Built from existing pieces, not drawn new:**
    - `DCCLook` fonts and palette, so it follows SETTINGS > STYLE like every other panel;
    - the HUD paint layer's panel treatment (a dark box with an edge becomes the look's rounded window);
    - `DrawSegmentedBar`, the game's block health bar, off the boss's stats;
    - `FDCCUiScaleScope` (moved from `DCCHUD.cpp` into `DCCHUD.h` so any panel can use it), so it grows with the screen and MENU SIZE;
    - the old LEVEL BOSS card, now one shared intro card (`DrawBossIntroCard`).
  - **What it shows:**
    - **Intro:** a name card for about 4.8 s, then the panel slides in.
    - **Header:** kicker, level, name and title; weakness chips on the right, filtered by the viewer's intel tier, with "WEAKNESSES UNKNOWN" until they have it.
    - **Health:** the segmented bar with phase notches, a hit flash, and a trailing strip that eases off after a hit. Exact hit points with intel, a percentage without.
    - **Cast:** a labelled cast bar and a BREAK meter.
    - **Adds and meters:** mini bars for the adds, which pulse while they channel, and meters on the right (the lava).
    - **Result:** a large line in place of the bar.
  - **Layout (revised the same day; Zoe: it took up about three quarters of the screen, so it should float above the boss like a bigger health bar and show only when you are looking at him):**
    - **The panel** is a compact 340 px card anchored above the boss's head while he is on screen and within 90 m. It shows the name and level, the segmented bar with its trail and hit flash, the weakness chips with the hit points, and the cast and BREAK row. It hides when you look away, and it clamps below your own bar and the strip when his head is off the top of the screen.
    - **The strip:** a slim one-line pill in the arena status strip's slot (which steps aside while a boss panel is up) carries the fight's numbers: the hum with its timer, the adds, and the lava. The win or loss line goes there too.
    - **A boss with no body** (Tower Defense's wall) gets the same compact panel docked under the arena strip instead.
    - **Notices** stay clear of the strip.
    - **The descent** now turns the player to face the Resinator.
  - **The Resinator** is the first full user (`ADCCArcadeClimb::GetBossPanel`). The break meter reads a new replicated `CenterBossStartHp`. The old Center HUD text is gone, but the screen shimmer stays.
  - **Tested** (`boss_hud`, `boss_hud3`, `boss_siege2`): the intro, then the panel through a channel, a break and the briefing; and Tower Defense's wall.
  - **Not seen:** the win and loss lines on the new panel, the other three looks (only the default STEEL), and a big-screen size.
- **THE CENTER: the Red Rock Resinator** (2026-11-29, Zoe: platinum mine; a red rock golem with smaller golems; a hum with a screen shimmer that speeds the lava; lava fills the channels then floods the boss area; tanky and rooted; an informative fight with weaknesses, an old miner with dynamite, and Perception intel). First slice, built and run in `-game`. Code: `Arcade/DCCMountainCenter.cpp`, `Characters/DCCEnemyCharacter_Resinator.h/.cpp`, `UI/DCCHUD_Center.cpp`.
  - **Getting there:** a plate in the Junction (east side, with a sign). Stand on it for 1.5 s and you go down. The Center is a 70 m cavern 60 m below the Junction, built under the ground slab, and the golems spawn only when somebody first goes down.
  - **The bodies:** the Resinator (3,200 HP, 2.4x) and four Redrock Golems (700 HP). They are built from engine shapes at BeginPlay (no golem model), rooted (speed 0), and swing only at what is in reach. The boss has a hard hat and a back of platinum.
  - **Damage types** (new `UDCCStatsComponent::InnateResistances`):
    - Vulnerable (x2): Bludgeoning, Fire.
    - Resistant (x0.5): Piercing, Cold.
    - Immune: Poison, Necrotic, Psychic.
    - Verified: 100 Fire did 200, 100 Physical did 100, 100 Piercing did 50.
  - **The channel**, every ~20 s: a 2.5 s warning, then 7 s of hum.
    - Red pillars mark each channeler's ring (boss 14 m, golem 9 m) and its glow climbs.
    - During the hum, everyone in a ring takes damage a second (boss 6% of max HP, golem 4%, rings stack).
    - The screen shakes and shimmers (camera shake, colour fringing, a vignette, and drifting bands on the HUD).
    - The lava runs at 1 + 2 x power times its pace. Power: boss 0.4 plus 0.15 for each golem still going, so killing golems first weakens the hum.
    - **Break it:** a channeler that loses 30% of a golem's health (6% of the boss's) since the warning stops. Every channel broken ends the hum early.
  - **The lava** runs on its own clock (replicated clock and rate). It fills four channels along the walls over 45 s of lava time, then floods from every edge toward the island under the boss (about 300 s at base pace, shorter with channels). It burns like the other lava.
  - **The old miner:** a skeleton in the south-west corner. E on his note gives a three-line briefing (subtitles), and his crate is a pack of three dynamite sticks, a thrown Fire blast (`ADCCLootContainer_OldMinersPack`).
  - **Intel** (`UI/DCCHUD_Center.cpp`, under an enemy's health bar):
    - Perception rank 1+: exact hit points.
    - Rank 3+: what they are weak to.
    - Rank 6+: resistances and immunities.
    - The miner's note counts as rank 3 for the golems.
    - **Perception is not on any crawler's sheet to train yet,** so for now the note is how players get the weaknesses.
  - **A win** gives +500 points and 400 XP to each crawler on their feet, and the golems crumble. **A wipe** (nobody standing for 8 s) ends the fight. The round is held open until the fight resolves plus 14 s.
  - **Hiss:** 13 voiced lines (`MC_CENTER_*`), including the descent, each channel, a break, a win and a wipe. The boss bar shows the state: quiet, hum coming, humming.
  - **Dev:** \`DCC.Mountain center <spot 0-3>\`, \`channel\`, \`bosshit <type*1000+amount>\`, \`brief\`, \`lavaskip <s>\`. Pass the delay after the value, e.g. \`brief 0 8\`.
  - **Tested:** the descent, the intel text, the briefing, the ring and the shimmer, hum damage, breaking the boss's channel with Fire, the lava flood, killing the boss and the rewards.
  - **Not tested:**
    - the hum's sound (it is code-made and could not be heard here);
    - the stairs plate with a real walk onto it;
    - opening the miner's crate;
    - the round ending after the fight;
    - a second player;
    - performance;
    - the balance: the hit points, the hum's damage and the timings are first guesses.
  - The plan's Silver Baron is not used: the Resinator is the Center's boss, per Zoe.
- **Ideas, not built** (2026-11-29, Zoe: rivals just die for now; plan for several floors and 5-6x the scale; a stylish, crazy floor boss; a red-light-green-light crossing guard):
  - **Scaling:** the rivals are real actors today (19 of them), and \`TickCage\` walks every character every frame. For 5-6x: make a rival a cheap record (it nearly is, \`FMountainRival\`) with a real body only near a player or in a fight; roll its slips and rests from a seed so the field is closed-form from the replicated clock (like \`CageNow\`), with no per-agent network traffic; schedule events instead of ticking; carry a floor's survivors to the next as records; keep one floor hot at a time; share one skeleton and instanced or impostor meshes for far crawlers; add a dev command that spawns 100-200 agents to measure before adding floors.
  - **Floor boss:** the plan has the Silver Baron at the Center (the Lucky Tuesday is a silver mine in the plan). Idea: a "heritage experience" docent tour, with each placard an attack. Mechanic: a lava channel the team interrupts with thrown or cast hits. Its payload floods the arena island, and each completed channel also drops the outside lava front, which kills rivals still above.
  - **Crossing guard** (Junction mini-boss in front of the staircase, with the staircase clock as the pressure): move or act only on green. A hidden traffic-light companion is a real target; when hit it bolts backward and the walk gets longer. A move on red is a serious hit, and a second one downs you. A bribe or charm buys a pass, through the Persuade panel. Rivals that move on red die.
- **Emotes are in** (2026-11-29): Zoe's 20 drawn emotes are in `Content/DCC/UI/Emotes/`, which viewer chat already reads. The PRIMETIME logo options are in `SourceArt/Primetime/Logo/`. The intro video was not in the zip. GHOST_CAM, SUMMIT_FLAG, MAYOR_GOAT, LAVA_RUN and HISS_MIC are not used in any chatter line yet.
- **Dev:** `DCC.Mountain` takes:
  - `crew <gate>`, `use` (E), `talk <0-2>`;
  - `clear <gate>` (removes that corridor's monsters);
  - `cage` (start it), `cageskip <s>`, `points <n>`;
  - `mine <gate*10+spot>`: spot 7 is in the cage, 8 is at the stop's gate.
- **Tested** in `-game`:
  - `mine_foes`: the Lucky Tuesday foes downed an idle level-7 crawler in about 15 s.
  - `mine_talk`, `mine_ride2`: the talk panel opened. Persuade rolls: one success (17 against 15) and two failures.
  - `cage_bribe`:
    - a 60-point bribe kept Upper Workings' crew off the cage;
    - I rode from the Upper Workings to the summit, down to the Junction and back up to Lucky Tuesday;
    - the crew boarded on the next lap.
  - `cage_lava`: standing in the cage at the summit started it; the flooded Upper Workings stop let the lava in; the drop counted as shelter at the Junction.
  - **Not seen:**
    - the six-seat limit putting someone back (it needs seven bodies);
    - Intimidate;
    - a monster or player hitting a rider through an open gate;
    - real mouse clicks on the panel;
    - a second player.
  - Monster hits knock you back (`HitStaggerStrength`). That is what pushed me off the old cage's 1.5 m spot. It was not a separate shove.

### 2026-11-29 - Beating the Resinator: applause, LEVEL BOSS, the stairs down
- **Win sequence** (`DCCMountainCenter.cpp`, `CenterResolve`): three `ADCCFireworks` shows (new replicated `Banner` string overrides the "REACHED THE SUMMIT!" text), a code-made applause (`ApplausePcm`) for local players in the Center, an audience surge (`DCCAudience` BossDown + RoomClear), +500 points and 400 XP, Hiss `MC_CENTER_STAIRS`.
- **Victory card:** `UI/DCCHUD_Boss.cpp` draws "LEVEL BOSS DEFEATED" for 6.5 s from `FDCCBossPanel::WonTitle`.
- **Achievement:** new stat `BossesDefeated` (`DCCAchievementTypes.h`) and row `LevelBoss` in `DT_DCCAchievements` (500 XP, 40 favor, Silver box). **The content asset is the source of truth: `Docs/DT_DCCAchievements.csv` has no LootBoxReward column and does not match it.**
- **The stairs:** the floor opens at the shaft, two hatch doors slide aside, glow and "STAIRS DOWN - FLOOR 2" signs appear. `CenterTickStairs`: a crawler whose feet are below -150 in the shaft goes through (+250 points, teleported to the Floor 2 landing room at local (0,0,-3300), Hiss `MC_CENTER_THROUGH` for the first). Nobody is limited, there are no seats. The round ends 6 s after everyone alive is through, or 75 s after the win. Floor 2 does not exist yet; the landing is an empty room.
- **Dev:** `DCC.Mountain center 4` (arena floor) and `center 5` (stair bottom). `bosshit 1999` x3 kills him.
- **Tested** (`win_seq`, `win_stairs`): both achievements unlock, the victory card and signs show, Hiss's line plays, and a crawler took the stairs and the floor-end timer started.
- **Not checked:** hearing the applause and hum, walking onto the stairs by hand with the hatch fully open, the new firework banner text on screen, a second player, balance.

### 2026-11-29 - Procedural rival looks, class kit boxes, trainable Perception
- **Rival looks are numbers** (`Characters/DCCRivalLook.h/.cpp`): one replicated int (`ADCCEnemyCharacter::RivalLookCode`, a seed + a class 0-6) rebuilds the same person on every machine: one of 5 shared-skeleton bodies, height and girth (mesh scale), a colour wash (overlay multiply), hat, vest, and a class-suited weapon and off-hand. Gear goes through the equipment component, so it also counts in their stats (a tank rival is a little tankier). New variety = a line in the tables there, no imports. `NameFor(seed)` makes names for rivals nobody hand-wrote, `ClassForRole` picks a class from the rival's job. The 19 mountain rivals use it (seed = index*7919+17). **For hundreds:** only the code replicates, but each rival still builds a skeletal mesh and 2-4 prop components; build looks only near players before going past ~50 on screen.
- **Class kit boxes:** `EDCCLootBoxTier` gained Brawler, Tank, Caster, Healer, Ranger, Warden, Generalist (Walker Kit), one per basic class in `DCCBasicClasses` order. Rows in `DT_DCCLootBoxTables` (script: `Tools/add_class_boxes.py`, commandlet). `DCCStarterKits::BoxFor(crawler)` picks the box for their chosen class (Walker Kit if none). **Beating the Resinator drops each seated crawler their own class box.** Dev: `DCC.Mountain box <tier 1-13, 0 = own class>`, `openbox <tier>` (rolls the table anywhere, logs the result; the real opening still needs a Safe Room).
- **Perception is trainable:** `UDCCSkillComponent::NoticePlace(id, label)`. Each new place, ever (saved as `SeenPlaces`), is a step of practice. 3 different places teach the skill; a Rank then takes 3 + 2 x Rank new places. Places: each arcade game once (`ADCCArcadeArena::PlaceFor`), and on the Mountain every tenth of the climb, the summit, each mine level (3 corridors) and the Center, about 22 in all. Perception 1 shows hit points, 3 weaknesses, 6 resistances. Not yet hooked: Tale Floor rooms. Dev: `DCC.Mountain perc <n>`, `parade <n>`.
- **Tested** (`-game`): the parade (varied bodies, colours, shields, trays, hats); Perception 1 to 2 after 5 new places; all seven kit boxes roll their themed gear and boons; the Resinator win drops a kit box. **Test runs wrote Zoe's real profile:** her Perception now has about 11 `dev_place_*` entries and she has spare Silver and Tank boxes.

### 2026-11-29 (later) - boxes trimmed, the first forged rival body
- **Loot boxes give 1-3 items.** `Tools/trim_loot_boxes.py` scaled every gear chance in `DT_DCCLootBoxTables` to about 1 gear piece per box (coin is always there); `TryOpenLootBox` caps a roll at 3 items, dropping gear before coin. Ran the script once; rerunning is safe.
- **Forged rival bodies (MakeHuman, on the crawler skeleton).** Pipeline, one body so far (`R400`):
  1. `blender --background --python Tools/npc_forge.py -- --roles casual --count 1 --seed 400 --export SourceArt/Rivals/fbx`
  2. `Tools/unify_rig.py <fbx> SourceArt/Rivals/unified/SK_Rival_400.fbx --height 1.75` (fixed: the source's own armature was also "Armature", so the new one became an extra root bone and Unreal rejected it; it also now finds the Forge's textures by name)
  3. `python Tools/rival_textures_prep.py` (1024 px copies), then, editor closed and absolute script paths: `Tools/import_unified.py --src ... --dest /Game/DCC/Characters/Rivals/R400` (delete the folder first when re-importing), then `Tools/finish_rival_bodies.py` (textures plus M_NPCPart instances; the FBX route keeps no texture links).
  4. Add the mesh path to `ForgedPaths` in `DCCRivalLook.cpp`. Gear sockets are copied from CJ's mesh at runtime (the Python API cannot add them); fine fit is the Pose Bench's job.
  Forged bodies skip the colour wash (it turned skin green). `dcc.RivalForceBody <n>` forces a body (0-4 party, 5+ forged) for looking.
- **Verified:** textured, animated by the crawler clips, hat and shield hang on it. **Not verified:** gear grip positions on this body, climbing and falling clips, scale against the party at 1.75 m, more than one body (only 1 in 6 rivals get it until more exist).
- **Hips fix (2026-11-29).** The forged body tore at the waist and hips in the crawler walk: a human spine blends over five bones, ours has three, and the shirt and trousers carried their own weights that disagreed with the body's. `Tools/unify_rig.py` now (1) blurs the body's Hips, Spine02, Spine01 and upper-leg weights over the mesh (`smooth_weights`, 20 passes, pure Python since the Blender operator wants weight paint mode) and (2) copies the body's weights onto the clothes (`weights_from_body`; hair, eyes, teeth and shoes keep theirs). `--preview <png>` writes `<png>_rest/_0/_1/_2.png` walk frames; look at them before importing any new body. Preview shows a small crease at the hip with loose trousers, which is acceptable.
- **Crossed legs (2026-11-29).** Cause found by comparing rest poses (Blender, crawler vs forged rig): the crawler's thighs splay outward ~12 degrees, shins bend, arms hang 27 degrees out; a person's are straight. Unreal plays our clips as absolute local rotations, so every limb joint was off by that difference and the legs crossed. `unify_rig.py --crawler-rest` keeps the crawler's rest orientation on EVERY bone (the body keeps its own joint positions), so the limbs move by the same rotations a crawler's do. Use it for humanoids. Also added: `CLOTH_PUFF` (garments 1.2 cm outward) and `BODY_SINK` (skin 1.5 cm inward where covered). A small tear at the hip crease on loose trousers is still visible in some walk frames. Tried and rejected: normal-projected weight transfer (spikes) and blurring the clothes' weights after copying (bigger holes).
- **Hips and legs, the real fix (2026-11-29, per Zoe: "compare to how Hiss was fixed").** My `--crawler-rest` tweak was half of the 2026-11-13 / 11-29 crawler fix. The whole recipe is: `unify_rig.py` (joints) then `repose_to_shared_rest.py <SK_BuffMinion.fbx> <unified.fbx> <out.fbx> <clip.fbx>`, which turns every limb segment to CJ's rest direction, BAKES the mesh into that pose and puts the bones on CJ's axes, so the mesh's rest equals the crawler's and the shared clips move it the same way. After it, the forged body's legs stride naturally and the hip tear is gone in game. **The forged-body recipe is now:** `npc_forge.py` -> `unify_rig.py` (no `--crawler-rest`) -> `repose_to_shared_rest.py` (to `SourceArt/Rivals/unified/SK_Rival_<seed>.fbx`) -> `rival_textures_prep.py` -> `import_unified.py` -> `finish_rival_bodies.py` -> add to `ForgedPaths`. Body in the repose pose stands arms out like every crawler; that is correct.
- **Forged body: NOT at crawler quality yet (2026-11-29, Zoe: "still not confident it's fixed"; she was right).** A clean offline check now exists: `Tools/rival_body_chain.sh <seed>` runs unify -> repose -> `Tools/preview_body_clips.py`, which plays the game's real clips (idle `OA_Alert`, `DW_Walking`, `DW_Running`, `ClimbLoop`) on the finished body from side, back and front (`SourceArt/Rivals/check/sheet_side.png`, `sheet_back.png`; `hide:<part>` / `hide:=<exact part>` isolates meshes). It shows: the legs no longer cross and the side view is mostly clean, BUT the seat and hips crumple and twist in the back view in every clip. Findings: the trousers alone are intact; the bare thigh poked through the cloth fold (fixed by deleting body skin under the trousers, `BODY_HIDE_DISTANCE`); the pelvis still collapses because the MakeHuman weights do not survive the crawler clips' large hip and spine motion. Tried and rejected: harder weight blurring, puffing cloth, sinking skin, blurring cloth weights, normal-projected transfer, and copying CJ's weights onto the body (much worse). Open question: use single-skin humanoids (Mixamo-style) instead of clothed MakeHuman bodies, or hand-weight the pelvis. Do not forge the batch until this is settled.
- **Single-skin humanoids for rivals (2026-11-29, Zoe chose "Mixamo style").** Mixamo needs an Adobe login, so Zoe downloads characters into `SourceArt/Rivals/mixamo/` (FBX for Unity or "FBX Binary", T-pose, **With Skin**); then they go through `unify_rig.py` (it already maps `mixamorig:` names) -> `repose_to_shared_rest.py` -> `preview_body_clips.py` -> import. A test with a free low-poly businessman GLB from Downloads (Mixamo-like rig, one-piece suit) failed the first run: the unified body came out 1.42 m and the torso folded backwards in every clip (the model's rig units are tiny, "bones spanned 0.19 units", so its spine and forward direction need per-model handling). Not worth fixing for one model; check each new body with the preview first. Fab packs in Content have no ready single-skin NPC crowd (Polytope armours are separate-part kits, Paragon and Echo are hero characters).
- **SOLVED (2026-11-29, on Opus): the forged body's hips.** Root cause: `SourceArt/BuffMinion/SK_BuffMinion.fbx`, the reference skeleton in `unify_rig.py` (CRAWLER_FBX) and the one I passed to `repose_to_shared_rest.py`, is **not on CJ's bone axes**: its Hips, upper legs and Spine02 are turned ~150 degrees from CJ's (found by previewing Zoe's rebound body, which plays every clip cleanly, and comparing the two rigs bone by bone). The AnimsFixed clips are baked on CJ's axes, so the body inherited the 2026-11-13 twisted-hips bug. Fix: reference = `SourceArt/CJ_HockeyWings/fbx/SK_HockeyWings.fbx` in both `unify_rig.py` and `rival_body_chain.sh`. With it, idle, walk, run and climb are clean from side and back, and in game the forged rivals stand like the party. The earlier workarounds (80 smoothing passes, cloth puff, body sink, deleting skin under trousers) are not needed and are off (`SMOOTH_PASSES = 20`, the rest 0); the code stays, unused. **Rule: any body or clip work references CJ's rig, never BuffMinion's.** Possibly affected and not checked: anything already built with `unify_rig.py` before today without `rebind_mesh_to_shared_frames.py` (the Demon Bull, the Mushroom Demon); Hiss went through the rebind and is fine.
- **The NPC crawler crowd (2026-11-29).** 21 forged people (seeds 400-420, `npc_forge.py --roles casual,worker,office --count 21 --seed 400`), each at a natural height from sex and the MakeHuman height slider. Every one ran through `Tools/rival_body_chain.sh` (now: any role, height from npcs.json, preview sheet in `SourceArt/Rivals/check/<seed>/sheet.png`). **19 are in the game**; 410 and 416 are left out because both wear `male_worksuit01` and their forearms fold flat and backwards in the walk and climb (the overalls garment, probably; not looked into). Import any list with `Tools/import_rival_bodies.sh <seeds>` (editor closed). Rivals now draw only from the forged pool (`ForgedPaths` in `DCCRivalLook.cpp`); the party's five bodies are only the fallback if one fails to load. Seen in game in a parade; not yet seen climbing the rock, and gear grips on these bodies are unchecked.
- **Crawlers Met, dossiers, talk and trade, armed rivals (2026-11-30).** All built, one Development Editor build (reflection changes: the build had to be a clean one, no numbered DLLs appeared), and driven in a `-game` run. **Test runs wrote Zoe's profile** (about 10 `MetBook` entries from the rock plus a test "Ives", and the usual Perception places); leave them or `DCC.ProfileFix`.
  - **Dossiers** (`Characters/DCCCrawlerDossier`): a person is a function of a seed. Name (hand-given on the rock), age 19-61, a Colorado hometown, 1-3 jobs with years, a hobby, family, one-liner, how they arrived, and **the System's note**, all deterministic from the rival look code, so a hundred crawlers cost nothing. Add content by adding a line to the arrays at the top of `DCCCrawlerDossier.cpp`. The System's note is crude on purpose (damn, ass, shit), never at a person's grief (tone bible rule 4); `SYSTEM LANGUAGE: CRUDE/CLEAN` is a button on the Crawlers page and swaps the words on that machine only.
  - **The party's pages** (CJ, Scott, Marcel, Kyle, Vaughn) are in `Content/DCC/Data/CrawlerDossiers.json`, editable with the game closed, no build. **These are drafts I wrote from the model themes only (hockey, dice, office paper plane, arms out); nothing in them is real fact about anyone. Zoe should rewrite them.**
  - **CRAWLERS tab** (Tab menu, between SOCIAL and ACHIEVEMENTS; `UI/DCCHUD_Crawlers.inl`, included at the end of `DCCHUD.cpp` because it shares that file's colours): the party on top, then everyone you have **met** (seen with a clear line within 40 m, once a second, in `ADCCArcadeArena::Tick`). The bust is a live photo booth (`UI/DCCPortraitStage`, same pattern as the loot studio), rebuilt from the look code, so only a number is saved. What a page shows grows with what you did: seen = face, name, where; talked = age, hometown, current job, the System's note; asked about their past = the whole file; looked at their gear = what they carry. Saved as `MetBook` (one string each) on the skill component, owner-replicated.
  - **Talk menu**: "Ask something..." opens a question list (about this place, **about them: who were you before this?**, look at their gear, **Trade**, back). Asking about their past opens their page. Rivals can now be talked to although the combat rule calls them hostile: `CanParley()` on the character, overridden by rivals; hostility still decides who hits whom.
  - **Trade screen**: their goods left (BUY, price), yours right (SELL, what they pay), all buttons. **Closeness** (120 uu = full, `InteractionRange` = none) sets prices (1.1x to 1.5x to buy, 0.65x to 0.35x to sell) and sight (hands from afar, clothes from nearer, their pack only at arm's length); the server re-checks range, price and ownership (`Server_Trade`, rate-limited). The relationship web will add one opinion term to those two price functions.
  - **Armed rivals shoot**: Call Signs and Mile Runners (classes 2 and 4) take a shot every 6-11 s at a crawler they can see within 22 m, 60% hit for 3-7. Seen in the log; the tracer line is a debug line and I did not catch it in a screenshot.
  - **Not verified:** the tracer, a real hostile rival E-press with the mid-combat two-step, trade with a rival that has a pack, buying a worn item back off a rival, a second player's Crawlers page, the portrait's pose (arms out, the frozen alert clip).
  - **Relationship web**: brainstorm and plan in `Docs/relationship-web.md` (nothing built).
  - Dev: `DCC.Mountain meet <seed>` (a crawler 2 m ahead with the conversation open), `DCC.Mountain tprival <n>` (stand in front of rival n; falls, so use 1, 11 or 16), `DCC.MenuTab 12` (the Crawlers page).
- **Relationship web, phase 1 + hostile-by-reason (2026-11-30).** Built and exercised in a `-game` run (a clean Development build, no numbered DLLs). Plan: `Docs/relationship-web.md`.
  - **Rivals are no longer hostile by default.** `ADCCEnemyCharacter::bRivalHostile` (replicated) decides; `IsHostileTo` asks it for rivals from both sides (a rival is friends with every other rival). **Two of the 19 start hostile** (Peck, #0, a shover, and Holt, #3, armed). Anyone else turns hostile at **Warmth <= -30** with you, and **in the meltdown anyone with you in their way (within 3 m) shoves or swings**. Hostile rivals will not talk (`CanParley` is false); shoving, punching and shooting now need hostility, ropes are refused to anyone at Warmth <= -10.
  - **Warmth and the reason** live in your `MetBook` entry for each crawler (so they are per player, saved, and owner-replicated), shown on the Crawlers page under THINKS OF YOU with "Because you ..." and as a coloured tag in the list. Stances: Hostile <= -30, Wary <= -10, Neutral, Friendly >= 15, Devoted >= 45.
  - **Deeds** (`Characters/DCCRivalDeeds`, reported once, nothing per frame): fair trade +2, talked round +10, failed persuasion -2, leaned on them -6, failed intimidation -14, robbery and caught-robbing from -10 and -12 plus value/6. Witnesses are rivals within 18 m with a clear line (75% each); the owner always notices a failed theft and one in three clean ones; **one hop**: the crawlers either side of a witness in the line hear it at half, once.
  - **Theft** is new: a STEAL button beside BUY on their goods (50/50, harder for a held item; the same sight rule as buying). **A witnessed theft under 60 gold gets a calm word ("Hey. I saw that. Put it back next time.", as a toast); 60 gold or more is shouted in capitals and announced by the System** (Zoe's call). Neither makes anyone walk over yet: it is a message plus Warmth.
  - **Prices** take an opinion term (up to a quarter either way).
  - **Not built / not verified:** the confront is a line, not a crawler stepping up; the Crawlers page's THINKS OF YOU was compiled but I did not capture it; a hostile rival turning on you after a theft was not seen end to end (the log shows Warmth reaching -23 per witness, so two thefts do it); no decay yet; deeds from other players do not bleed to the party; hostility is per rival, not per player.
  - Dev: `DCC.Mountain steal` (lift the nearest rival's main-hand item as the STEAL button would).
- **Fading opinions, confronters, and the survivors ledger (2026-11-30).** Built; clean Development build, no numbered DLLs; confront seen in a `-game` run, the rest only compiled.
  - **Small things fade.** A deed under 15 Warmth goes into a `Minor` part that halves every 3 minutes of play (`DCCDossier::WarmthNow`); 15 or more is `Core` and stays. Trades, persuading, leaning on someone and a failed bluff are small; a robbery is not. A rival who turned hostile only from small things calms down once their opinion is back above -15 (Peck and Holt, authored hostile, never do).
  - **A witnessed theft brings someone over** (`ADCCEnemyCharacter::BeginConfront/TickConfront`): under 60 gold the nearest witness walks up (1.8 m/s) for 7 s; 60 or more brings the three nearest running (4.2 m/s) for 9 s, then they go back to the climb (they snap back to their route, there is no walk back). Seen: three runners after a 100-gold failed lift.
  - **Survivors ledger.** Before this, **nothing recorded which rivals lived or died**. Now `UDCCPopulationSubsystem` keeps `RivalSurvivors` and `RivalDead` by look code (game-instance lifetime, so it outlives the floor), written by `DCCRivalDeeds::RecordFate`: a rival's death (`ADCCEnemyCharacter::HandleDied`, "Died on the Mountain.", no cause yet) and `EndOfFloor`, called from `ADCCArcadeArena::ReturnToLobbyIn`, which marks everyone still alive as survived. Each player's `MetBook` entry also gets the fate, shown as FATE on the Crawlers page and a red "dead" tag in the list. **Nothing reads the survivor list yet**: Floor 2 does not exist, and the ledger is not cleared at the start of a run (`ClearRivalLedger` exists, nobody calls it).
  - **Fixed along the way:** mine crews that "turn on the riders" (`AngerMineCrew`) now set `bRivalHostile`, because rivals stopped being hostile by default and they would have stood there.
  - **Known gap:** a friendly rival cannot be hit by auto-attack (it targets hostiles only), so "hitting a crew member starts the fight" can only happen from a skill, a throw or a shot. Provoking a friendly rival on purpose needs a button.

- **Everyone is a valid target; the Safe Room is damage-free; single-target spells (2026-11-30).** Built, clean Development build, no numbered DLLs. Seen in a `-game` run: Writ of Seizure took an ally from 32 to 12 HP; in the Den a dev-spawned enemy could not be targeted (`CanHarm` false) and no health bar appeared on the player; **not seen:** melee on a friend, a heal or buff on an ally, a second player, the new spells through the class tree UI (it now has 11 nodes per class, `FNode Nodes[11]`, and the sheet layout was not checked).
  - `ADCCCharacterBase::CanHarm(Other)`: anyone but yourself, unless damage is off. **Hostility now only decides who auto-targets and who fights back**; an aimed attack or harmful spell may go at anyone: the crosshair ranged shot, the skill target finder (Damage, Debuff, Environment), and **melee with nobody hostile in reach goes at whoever you are aiming at** (an unbefriended friend you click is still a fist bump first). Harmful cones and areas hit everyone except the caster, so **area spells now hurt your own party**; Heal and Buff areas still keep to your side. Helpful single-target spells aim at a friend, or fall back to yourself.
  - **Safe Room / front door**: `ADCCArcadeArena::IsHarmless()` (true on `ADCCArcadeLobby` and `ADCCArcadeFrontDoor`) and `DCCNoDamage::Active(World)` checked in the one funnel, `UDCCStatsComponent::ApplyDamage`. Heals and gold theft still work there. If the Concourse or the pose bench should be damage-free too, override `IsHarmless` on their arena.
  - **Five single-target spells** (`DCCSpellBook`, no table edit): **Writ of Seizure** (Repo Driver, level 8, damage, 5 m), **Called Shot** (Mile Runner, 8, damage, 18 m), **Bad Review** (Call Sign, 8, debuff), **Mend** (Line Coach and Floor Walker, 8, heal one), **Reserved Seating** (Ridge Hand and Gate Warden, 8, buff one). Spell effects reuse the Free Spells set.
  - Killing an ally or another player gives no XP (the kill award still needs hostility). Allies and rivals do not retaliate yet: that is the relationship web's next step.
  - **Floor 2 = the Rift**: `Docs/floor-02-rift.md`. Credits added to `CREDITS.txt` and `credits.json`; `CLAUDE.md` records the exception to the "no recreations" rule.
  - Dev: `DCC.Cast <skill> [delay] any` casts at the nearest anyone and logs HP before and after (`[DCC Target]`).
- **The mine, furnished: clutter, chests, a Safe Room (2026-11-30).** `Arcade/DCCMountainMineDressing.cpp`. Built; clean Development build, no numbered DLLs; seen in a `-game` run (clutter, a door, going in and coming back out; the log reports 7 chests placed).
  - **Clutter** (local, every machine, seeded per gate): crates, barrels, timber, rubble, ore carts, lantern crates, and rails down the long runs, along the walls of every flat level so the 4 m walk stays clear. About 2 to 9 pieces per side. Not checked: the ramps (skipped on purpose), frame time with the extra actors, and whether anything blocks the foes' walking line.
  - **Chests** (server, `SpawnMineLoot`): one of the six curated containers in the back of each flat level's stope (Lucky Tuesday 3, High Camp 2, Upper Workings 1) and one in the Safe Room. Each piece of gear is a 60% chance, gold is certain. **Not seen opened.**
  - **The Safe Room**: a 4 x 6 m sealed chamber in the rock inside Lucky Tuesday's spiral (carved in `MakeCorridor`, `SafeRoomBox()` must match). **Three doors in**, one on a level of each gate (Lucky Tuesday level 2, High Camp level 1, Upper Workings level 1), E at the door. **The door on its east wall takes you back out to the spot just outside the door you came through** (`SafeReturn`, per crawler). Nobody inside can be hurt (`IsHarmlessAt`, so spells and lava are blocked), and it heals about 4% of health and mana every half second. **It locks when the mountain goes**: doors refuse, and anyone inside is put back out ("the System is back from its break"). It is a refuge only before the button, by design.
  - Dev: `DCC.Mountain safedoor <0-2 entrances, 3 the way out>`.
  - **Not done:** a door on every level; a Safe Room vendor or bed; the System's note on the doors in the mine's dialogue tables; a way back to the Den (the quick button still does that for everyone).
- **Belt numbers you choose, and the friendly-fire check (2026-11-30).** Built; clean Development build; both seen in a `-game` run.
  - **Belt pins**: the Skills page's detail card has a "Belt key" row (AUTO, 1 to 9) for any trained, non-passive skill. A pin is `"SkillId|Slot"` in `UDCCSkillComponent::BeltPins` (saved, owner-replicated, set with `Server_SetBeltPin`); picking a number someone else holds unpins them. `GetBelt` places pinned skills at their number (or the end, if the belt is shorter) and builds an entry for a pinned skill the default belt left out, so **any** trained skill can go on the belt now, not just the three newest. Pins fill from the belt's own order for everything else (hook, tools, food). Seen: Mend on 1, Called Shot on 3. Not seen: the buttons themselves being clicked in the Slate page, a clash swap, the save round trip. Dev: `DCC.Pin <skill> <slot>`.
  - **Friendly-fire check** (`AskBeforeHurting`, `DrawFriendlyFirePrompt`): before a harmful spell (Damage or Debuff, areas included, found with `GatherTargets`), an aimed ranged shot, or a melee swing that would land on someone on your side, a centre-screen panel says **ALLIES IN RANGE, this will hurt: <names>. Cast anyway?** with YES, HURT THEM / NO, CANCEL and a box, **"Don't ask again for 3 minutes"**, which starts a real-time mute when ticked and confirmed. Esc cancels; clicks in the world are swallowed while it is up. Local to the player who acted; the server still decides damage. Seen: the panel, the cast held until YES, the cast landing. **Not covered:** explosives and thrown props (they splash without a spell), Utility-Environment shoves, and a quick second cast during the 3 minutes was not timed.
  - **Floor 2's enemy team** is decided: always people from Floor 1, grudges first (`Docs/floor-02-rift.md`). The League minion models are `Content/Characters/League Minion.glb`, `League Minion Blue.glb` and `Minion eyes.glb`; raw glTF, not imported.
- **The Safe Room is the Den; Continue the Crawl; workbenches; the food station; hunger that follows you (2026-11-30).** Built; clean Development build, no numbered DLLs; seen in `-game` runs: a mine door saving the crawl and taking the party to the Den, the Den's CONTINUE THE CRAWL pad bringing the party back to the saved spot (player placed on the mine level, clock at 14 s), a blueprint bench built with salvage and its recipe list opening, a blueprint outline, the food station. (My earlier in-mine Safe Room chamber is **gone**: the doors now lead to the Den.)
  - **Mine doors** (one on a level of each gate, `UseSafeDoor`): first E asks, second E within 6 s sends the **whole party** to the Den and writes `Continue.sav` (`Session/DCCContinue`: game, round clock, each player's spot relative to the arena, rivals who had died). Locked once the mountain goes. The Tab menu's SAFE ROOM button saves the crawl the same way.
  - **CONTINUE THE CRAWL**: a teal pad beside the gold door in the Den (`ContinueDoorCenter`), same countdown as the other pads. `DCCArcade::Travel("Continue")` reopens the saved game with `?Resume=1`; the arena (`IsResuming`, `TickResume`) puts each player back at their saved spot, the round clock carries on (`StartedAt`), and rivals who died stay dead. A fresh crawl through the gold door clears the save, and so does the end of a round.
  - **What a resume is not**: the floor is rebuilt, so rivals who lived are back at the foot of the rock (not where they were), lava and the cage restart, and you only get back in during the first 40 s of the new level. It is a place and a clock, not a snapshot.
  - **Workbenches** (`Arcade/DCCCrafting`, `Arcade/DCCDenBenches.cpp`): three along the Den's north wall, **gray blueprint outlines** until a player pays salvage (Mechanics 6, Alchemy 6, Kitchen 4), then a solid bench; built state is the replicated `BenchMask`, saved in `Den.sav` on the host. E on a built bench opens its recipe list (MAKE buttons, salvage cost, `Server_Craft`, rate-limited). Recipes: Shop Nail, Pipe Bomb, Dynamite (gear), Shift Coffee and House Tonic (drinks), Burrito, Granola Bar, Apple. **Salvage** comes from tower defense and now **+1 per mine kill**. Not seen: a craft actually landing in the bag, the Alchemy and Kitchen benches built.
  - **Food Station** (east end of the same wall): E fills your hunger and packs two rations (you carry up to four). `Wallet->SavedHunger` and `SavedFoods` are saved with the crawler; the Mountain's climb kit takes them in when it starts and mirrors them back every tick, so **hunger and rations follow you through the Safe Room and into the next level**. The kit's existing drain (about six minutes fed to starving, twice as fast on the wall, caps stamina) already runs over the whole Mountain including the mine. Not done: other floors (Floor 2 must read the same two fields) and food in the mine's chests.
  - **My test runs** built the Mechanics bench and moved Zoe's salvage (+10, -6, then I put back -4); I deleted `Den.sav` and `Continue.sav` afterwards, so the Den starts with all three as blueprints.
- **The League minions are in the game (2026-11-30).** Zoe: the minions are Floor 2's main grunts; the eyes model is not needed. `Content/Characters/League Minion.glb` and `League Minion Blue.glb` were 275k vertices each. Chain: `Tools/decimate_glb.py` (14k triangles, UVs and texture kept) -> `Tools/rig_to_shared_skeleton.py` on CJ's rig at 1.75 m -> `Tools/rigid_skin.py` -> `Tools/import_unified.py` into `/Game/DCC/Characters/League/RedMinion` and `BlueMinion`. **Automatic weights made no weights at all, and weights copied from CJ tore the staff and head apart (the model is a chibi with no human joints), so the whole body is skinned to the Hips bone: it moves as one piece and the crawler clips bob and sway it.** Classes `ADCCEnemy_RiftMinion` (red) and `ADCCEnemy_RiftMinionBlue`: level 1, d4, 1.15 m (mesh at 0.66 scale on a 175 cm rig). Seen: three blue ones spawned in the Mountain with their texture and 14 HP. **Not seen:** them walking or fighting, red ones on screen, the death effect. Dev: `DCC.SpawnEnemy DCCEnemy_RiftMinion 3`.
- **Rift lane: waves of minions, a clash in the middle, targetable towers (2026-11-30).** `Arcade/DCCRiftLane.h/.cpp`; clean Development build, no numbered DLLs; run in `-game` with `DCC.Rift`. Detail and the targeting rules are in `Docs/floor-02-rift.md` section 3b.
  - **Teams**: `ADCCCharacterBase::TeamId` (replicated, -1 none, 0 red, 1 blue); `IsHostileTo` uses it when both sides have one. `NoteDamageDealtTo` reports team-on-team hits to the lane.
  - **Lane manager** (`ADCCRiftLane`, server): a floor (`ADCCRiftFloor`, replicated), two towers a side (`ADCCRiftTower`, an enemy-character subclass with a static column and a glowing crystal, 600 HP, range 11 m), and every 18 s four red and four blue minions (`ADCCEnemy_RiftMinion`/`Blue`) from opposite ends, spaced 1.1 s apart. The manager moves and attacks them itself (they idle on `bSiegeMarch`, as tower defense's marchers do).
  - **Seen**: the waves meet near the middle and trade blows (damage numbers, a tower beam, deaths), counts logged every 4 s as `[DCC Rift] red N (x..) blue N`, a player standing beside the clash left alone. **Not seen**: a player-on-player hit provoking minions and towers (needs two players, one per team), a tower being destroyed (a wave pushed to the outer tower but I did not wait for it to fall), a minion pushing all the way to the base. **Balance is noise, not design**: one run had red losing badly (12 deaths to 6), a rerun with the same stats had red winning (18 alive to 8), so there is no side bias I could find. Players are all put on red, and there is no Nexus, no gold, no jungle.
  - Dev: `DCC.Rift [wave seconds] [delay] [mid]`.
- **Mountain rivals start on the ground, climb on the real rock, and look like they are climbing (2026-11-30).** Zoe: rivals "don't seem to start on the ground... show up inside the mountain, or at random heights", and neither they nor summoned allies used a climbing animation.
  - Rivals spawn standing a few metres out from their own bit of rock (traced to the ground), walk to it in turn (staggered about 1.3 s apart), and take it at the bottom. Regrips after a fall start from where they stand (min 0.6 m, was 3 m).
  - Placement on the wall now traces in to the real rock (`RockPoint` / `RivalOnRock` in `DCCArcadeGames.cpp`) instead of 1.8 m off the face's flat outline, which put bodies inside ledges and overhangs. Steps ease toward the spot. Summoned allies use the same trace.
  - `ADCCCharacterBase::bPoseClimbing` (replicated) plays the climbing loop for bodies that code moves up a wall without a climb point. Set while a rival grips or an ally is on the wall, cleared when they let go, reach the mine or the summit.
- **Stamina stopped blipping (2026-11-30).** Zoe: it "constantly nips... continually blips, and it also constantly shows up as being used". On the Mountain, recovery filled past the hunger cap every frame and the hunger step cut it back four times a second. `UDCCStatsComponent::StaminaCeiling` now stops recovery at the cap, and the HUD bar treats "full up to the cap" as full (it stays up by itself only when properly hungry).
- **Menu pages keep their scroll when you click (2026-11-30).** Zoe: clicking an achievement "brings you back up to the top of the screen every time". Any click on the Slate sheet rebuilds the page, and new scroll boxes start at the top. `UDCCCharacterSheetWidget::Refresh` now reads every scroll box offset before a rebuild of the same page and puts them back after; a fresh open still starts at the top.
- **Mountain feedback batch (2026-11-30, Zoe's playthrough).**
  - **One of each rival.** 19 rivals drew from 19 forged bodies at random, so some bodies turned up three or four times. `DCCRivalLook::Make` now deals the body from the seed (`Seed % 19`; the Mountain's seeds are 7919 apart, which shares no factor with 19), so nobody on the Mountain is wearing the same body. The random draw is kept so heights, hats and gear stay as they were.
  - **Rivals wait for the cage when crawlers are in it.** A crew holding its stop no longer walks into a docked cage that already has a player aboard, unless it agreed to share (`DCCMountainMine.cpp`, the `bMayBoard` rule). The lava-and-full fight is unchanged.
  - **Ropes are climbable.** Each rope rival's rope gets a thin `ADCCClimbPoint` (`bRope`, replicated) from its foot to just under the holder, moved with them (`ADCCArcadeClimb::TickRopePoints`). Beside one: `[E] Climb the rope`. On it: W climbs, S slides, E lets go. No Climbing skill needed, no mouse held. If the holder falls, so do you.
  - **Shoves need you at arm's length** (1.5 m across, 1.2 m up or down), and the shover plays a shove (`Multicast_PlayShove`; a stand-in thrust, `A_DCC_Stab`, until a real push clip is imported). Climb away during the 0.7 s wind-up and it misses.
  - **Riders step off at the Junction** instead of vanishing: rivals who ride the cage down walk out onto the landing in rows and stand there, harmless, until nobody has been near them for 90 s (`StepOffAtJunction` / `TickJunctionWalkers`).
  - **Summit deck.** A 40 cm raised collar round the shaft mouth (12 m square). The summit lava skin is now a ring round it, below its top, so the cage no longer rides up through lava, and standing on the deck is safe from the lava.
  - **Dev:** `DCC.SlateClick <x> <y> [delay]` clicks the game window through Slate (fractions of the window), for pressing menu buttons in a test run. The sheet's Unequip button logs `[DCC Equip] sheet: Unequip clicked`.
  - Also fixed: `DCCRivalLook` used the editor-only `USkeletalMesh::AddSocket`, which would have failed a packaged (friend) build.
- **Emote wheel: hold B, flick, let go (2026-11-30, Zoe: "hold b and drag a direction on the wheel").** The B list is now a radial wheel: reactions on the inner ring, Selfie / Face cam and the moves on the outer ring (flick further). Mouse movement while B is held moves a gold dot from the middle and does not turn the camera; letting go plays the slice it points at, or nothing from the middle. `ADCCHUD::EmoteWheelPick` / `DrawEmoteMenu`; the old wheel-and-E still works on an open wheel.
- **Mountain crowd, mines and climbing (2026-11-30, second pass).**
  - **Groups on every side.** Rivals start in groups of 4-5, one per face, by where they are going: Lucky Tuesday's group on the gates' face, High Camp's on its right, the Upper Workings' on its left (they work round the corner as they climb), the summit's on the back. Each aims at its own lane on a gate's mouth (`GateLat`, up to 1.4 m off its middle) instead of all at the exact middle.
  - **No sharing a spot.** A rival with another within 1.6 m just above them waits and edges sideways round them.
  - **Fixed:** the climb step clamped every rival to at least 3 m up, undoing the start on the ground. Now 0.6 m.
  - **Mine monsters fight rivals.** Rivals and monsters are always enemies (`ADCCEnemyCharacter::IsHostileTo`), monsters target the nearest rival in their tunnel as well as crawlers, and a rival with a monster within 3.2 m stops and fights.
  - **Climbing no longer clips into ledges.** The face you climb was a flat plane fixed where you grabbed it; ledges and slabs higher up stood inside it. While climbing, the rock is read at head, chest and waist and the plane's depth follows whichever stands out most (facing unchanged).
  - **Mine entrances are on the front face only** (all three gates). Not changed; the side groups traverse to it.
- **Inventory buttons: could not reproduce (2026-11-30).** Zoe saw equip/unequip do nothing in the Den. In test runs on this build (Den and Mountain, instant clicks and hover-then-click through Slate) bag tiles equip, Unequip unequips, and the page updates every time. Diagnostics left in: `[DCC Equip] sheet: ... clicked` on every bag/Unequip click, and `[DCC Sheet] N rebuilds ...; changed at ...` when the sheet rebuilds itself. Next time it happens, read `Saved/Logs/PlayDev.log` for those lines. Dev: `DCC.SlateClick <x> <y> [delay] [hover s]`, `DCC.Aim <0|1> [delay]`, `DCC.Fire [delay]`.
- **Ranged aiming (2026-11-30, Zoe: "staring down a scope or at least an unlockable sight... aiming also add to perception").** `ADCCCharacterBase::TickAim`, `GetSightTier`; HUD `DrawRangedCrosshair`.
  - Sights: iron sights (anyone), a red dot at Perception 3, a scope on any rifle (or any long gun at Perception 6). The scope puts the camera at your eye (your own body hidden from you), zooms about 4.5x, and blacks out round a round lens with fine crosshairs and range dots.
  - Steadiness: the aim sways (on the real aim) and settles over about a second and a half of standing still (faster with Perception); moving or firing unsettles it. A ring closes and turns gold when steady. Shift while scoped holds your breath (4 s, then breathe). Sprint is off while aiming. A steady shot adds half your Perception rank (at least 1) to hit.
  - Feedback: recoil kick, a tracer from the gun, a hit marker X (red on a kill) from the server's result (`Client_ShotFeedback`).
  - Perception practice: every 3 s aimed at a target (`Server_AimPractice`) and every aimed shot. Seen in a test: the Boilerplate Rifle scoped and hit for 35; Perception ranked up.
- **Floor One intro: Hiss, the mountain, the crowd (2026-11-30).** `Arcade/DCCMountainIntro.cpp`. A fresh Mountain run opens with five shots: a slow orbit of the whole peak, round the summit and its button, Hiss at his PRIMETIME desk (a closed set built far off the map, his rigged body on his talk loop, DUNGEON CRAWLER DENVER over him), down from the sky over Fort Tiner to base camp, and in behind your crawler with a FLOOR ONE / THE MOUNTAIN card. Letterbox bars and Hiss's subtitles; the rest of the HUD is hidden. Players cannot move or look; the server holds the round (rivals spawn and stand) and starts the round clock when it ends; then everyone gets the FLOOR ONE System window (the level-up look).
  - **Each shot lasts as long as its recording**: rows `MC_Intro_01..05` (tag MC_INTRO) in `talkshow_lines.json`, voices `SourceArt/Voice/NPC/Hiss/VO_MC_Intro_0N.wav` (Kokoro takes for now; Voice Drop takes replace them). A new take re-times the intro the next time the game starts, no rebuild (`DCCVoice::LineSeconds` reads the WAV header). Edit the words in `Tools/gen_talkshow_lines.py`.
  - Not on a resumed run. `?NoIntro` on the URL skips it (tests).
- **Achievement cards look like the System window now (2026-11-30, Zoe: "polish to look more like the floor one and level up announcements").** `ADCCHUD::DrawAchievementPopups` (`UI/DCCHUD_Achievements.cpp`): the level-up window's look in a smaller, non-blocking card near the top: glow, scanlines, gold frame and corner brackets, `[ ACHIEVEMENT UNLOCKED ]`, the title large (it lands a touch big and settles), a gold rule, the reward, and "N MORE" while others wait. It unrolls, a light sweeps across it, holds about 4.6 s, and lifts away. No E needed. Fame level-ups use the same card. `DCC.Achieve [delay]` shows two. (The old Glass/Neon/Broadcast colour switch no longer applies to it.)
- **Talk menu: a rival's name no longer runs over the options (2026-11-30).** A rival's tag is several lines ("Wren / LINE COACH / lowers a rope") and the talk menu drew it as one, so the extra lines spilled down over Talk and Ask. Now the name sits on its own line and the role dim under it (`ADCCHUD::DrawInteractionMenu`); the "Press E again to talk to..." prompt uses the name alone.
- **Intro, second pass (2026-11-30).**
  - Hiss is in his real studio: the Broadcast Studio set (`Studio`, "PRIMETIME's studio" in Docs/kits.md, now on the cook list) streamed in far off the map. He stands in front of the lounge couch, the show's name over him; the set's two screens (`SM_BS_Screen_*`, the Unreal Engine logo) are removed. The plain block room is only a fallback if the set will not load. The studio's lights raise `r.Shadow.Virtual.OnePassProjection.MaxLightsPerPixel` to 32 (it printed a warning over the picture).
  - Six shots now: a new line 6, "Crawlers, I hope you're ready!...", back at Hiss close up, between the crowd and the send-off.
  - Line 2 rewritten (Zoe: outside the rock isn't content, the crawlers are molten and dead): "Inside the rock, you live. Outside the rock, you're molten, you're dead, and you're the best content we've had all season." Re-voiced; the shot re-timed itself to the new take (14.9 s).
  - His voice plays centred (`DCCVoice::Play2D`), not placed at the camera (it came out of one speaker).
  - The orbit stays inside the ring of range shells (130 m out, not 240 m): the far mountains are one-sided and looked hollow from behind.
- **Climbing: cave mouths and ropes (2026-11-30).** Climbing into a cave or mine mouth read the opening as an outside corner and wrapped you onto the tunnel's side wall, facing it (stuck in the wall). Now an opening (rock further in, or rock close on both sides) lets you go at the mouth. The rock-depth following only follows rock facing you, a few cm a frame. Ropes are now a facing, not a box: they hang 1.3 m out from the rock, you hang on the rope's line in front of it whatever side you came from, the wall traces skip them, and the `[E]` prompt shows only beside the rope (not anywhere on its face). Not yet tried in a test run.
- **Talk menu name fix** is built (it had failed to compile earlier: the shell turned `\n` into real line breaks, then a local `Role` hid AActor::Role).
- **The menu stopped refreshing itself (found 2026-11-30 from Zoe's log).** The Tab sheet did its per-frame work in `NativeTick`, and a C++ UUserWidget is not promised a tick: in her game it stopped after the menu was rebuilt, so gear changes never redrew (she clicked Unequip on a slot that was already empty), and CRAWLERS / SOCIAL / SETTINGS (drawn into a hole measured each frame) vanished. Now `UDCCCharacterSheetWidget::Pump` is called by the HUD every frame the sheet is up (and still by NativeTick, at most once a frame). Likely also the Den "buttons do nothing" glitch and the full-bag one.
- **Polished panels and the cursor (2026-11-30, Zoe: "occasionally they resort to this gray, less polished version... it expects mouse control and doesn't grant it").** `ADCCHUD::DrawPolishedPanel` (the System window's glow, glass, scanlines, gold frame and corner brackets) replaces the old gray two-rectangle frame on 12 Canvas panels (talk, trade, vendor, loot, Oathgate, emote list, inspect, achievement detail and others); `DrawPolishedButton` for buttons in it. The trade screen is restyled: `[ TRADE ]` header, gold columns, BUY/SELL and STEAL as buttons. The cursor: `WantsCursorNow()` is asked every frame and the input mode re-applied when it changes, so a panel that opens from a server reply (trade) gets the mouse. A new clickable panel adds its "is open" to `WantsCursorNow` and draws its frame with `DrawPolishedPanel`.
- **Raptors (2026-11-30):** a red pip bar over each (one pip per hit left; `ADCCMountainBird::Health`, replicated), and they keep flying during Hiss's intro (their first attack waits until after it).
- **Rivals on the rock, second pass (2026-11-30):** the sidestep and the pull toward their goal cancelled exactly, so a rival with someone above and its goal past them hung there for good and the rest queued behind (the "stuck at the top of the rope" crowd). A held-up rival now steps aside twice as hard and lets the goal wait, and after 4 s climbs past anyway. Each rival has its own pace (0.7-1.5x) and its own rests (8-20 s every 30-60 s). Rivals start with 60-180 gold.
- **The Center: late crawlers and rivals (2026-11-30).** A wipe (nobody fighting for 8 s) used to end the Center for good; now it resets (foes cleared, lava drained) and the next one down starts a fresh fight (`CenterReset`). Rivals who ride the cage down walk to the stair plate and go down to fight the golems (`RivalTakesStairs`); rivals in the fight count as somebody still fighting. Hiss calls it: `MC_BOSS_START` ("B-B-B-B-BOSS BATTLE!") when a fight begins, `MC_BOSS_HALF` at half, `MC_BOSS_LOW` at a fifth (7 new voiced lines). The boss panel follows the top of his body (not his much shorter capsule), is narrower, and docks at the top when his head is too high on screen instead of sliding down over his face.
- **Friend build 2026-11-30.1445 pushed to itch** (`zoebubble/dungeon-crawler-denver:windows`, build #2554133; 383 MB patch). Has everything above. Zip also at `D:\Builds\DungeonCrawlerDenver-2026-11-30.1445.zip`.
- **The Center's new bodies and a moving fight (2026-11-30, written; compile-checked, not yet seen in game).** Zoe's two Meshy models: the **Amethyst Crystalline Colossus** is the boss, the **Crimson Colossus** the golems (`SourceArt/Golems/`, cut to 80k and 30k triangles with `Tools/decimate_glb.py`, imported with full materials to `/Game/DCC/Characters/Golems/`). `Tools/preview_model.py` renders a downloaded glb textured and framed, with its size and counts. The golems are a static body moved in code (`ADCCEnemyCharacter_RedGolem`): breathing, a lumbering sway when they walk, a shudder and lean while channelling, a lunge on a strike, sinking on death. They wander a few metres from their posts every 8-16 s when not humming. The boss **burrows** every 34-48 s: sinks, travels under, and bursts up near a crawler or rival with a white flash (HUD) and a purple shockwave (14 damage and a knock-back within 11 m). Channelling golems pulse purple shockwaves out to their hum's edge.
  - Rivals in the fight now get out of warming or humming rings and off the lava, then go back in.
  - The hatch after the win: the island's disc lay over it, so nothing seemed to open; it is hidden as the hatch opens.
  - Summit rivals: they walked onto the cage's roof and stood there for good; beside the shaft with the cage up top, they now step into it.
  - Attacks every machine can see: a hit throws sparks (magic hit, or metal sparks for a gun) where it lands; a gun flashes at the hand and bangs (a gunshot made in code). Bodies off the shared skeleton (the mushroom, the demon) lunge in code when they strike.
  - The CRAWLERS page portrait: seen from a little below and a little further back, and darker (exposure +8.6, was +10).
  - Hiss's studio shots are lower, looking up into his downturned face.
  - `Docs/meshy-wishlist.md` (also in Drive as "DCD - Meshy wishlist"): prompts for the four base camp people still on mannequins (Dusty, Ma Ore, Old Gus, Banjo Bea), the raptor, the miner's skeleton, cavern props, and Floor 2's shopkeeper, jungle monsters, brush and Nexus.
- **Geodes, and the townsfolk from the Forge (2026-11-30, built; the Center seen in a test run).**
  - The boss erupts **amethyst geodes** (`ADCCAmethystGeode`, in `DCCEnemyCharacter_Resinator.cpp`) under crawlers and rivals every so often: the floor cracks and glows for 2.6 s, then they burst up (18 damage and a throw within 4.5 m, a screen shake for whoever is near). Each geode then hums dark: 6% stamina and 1 damage every half second within 6.5 m, and +0.12 to the boss's channel power. 160 HP, weak to blunt; they crack apart after 45 s. Hiss has four geode calls (`MC_BossGeode_*`). They are placed on the floor by a trace (the first version fell 59 m and broke: the character base reset them to walking at BeginPlay, so they now have movement switched off).
  - Test run (`center2`): the Amethyst boss and the Crimson golems show with their models, and a geode came up purple under the crawler.
  - **Townsfolk from our own body system**, not Meshy: `Tools/npc_forge.py --cast SourceArt/Townsfolk/cast.json` makes named people (Dusty, Ma Ore, Old Gus, Banjo Bea, and a buff elf-eared arena merchant), imported to `/Game/DCC/Characters/Townsfolk/`. Fort Tiner's speakers take a body as a `/Game/` path in `fort_tiner_lines.json` and get the crawler gear sockets and clips. Not yet looked at in game.
  - Waiting on Zoe: Bhor and the Emperor need rigging in Meshy (biped), since the automatic rig failed. Next after that: Bhor in the Den, bodies for the bartender and casino staff (Forge), the scorpion as the first low-level minion.
- **Shadow summons are wraiths (2026-11-30, built; seen in test runs).** `DCCCreatureLook::Wraith` (from `ADCCSummonedAlly::ApplySummonLook`, 0.4 s after spawn, once the crawler's own body is on): every material slot swapped for a near-black lit material (an overlay only multiplies and let the jersey show), a violet rim overlay, dark violet wisps (`NS_Chimney_Smoke`, the one smoke that takes a colour: `User.Smoke Color`), a low violet glow at the feet, and two glowing eyes. Zoe loves the silhouette.
  - **The eyes are on the pose bench:** each body gets a `wraithEyesSocket` on its Head bone (`DCCBench::EnsureWraithEyesSocket`, default 12 cm in front of the head and 11 cm up; X = the body's right). On the bench pick Socket `wraithEyesSocket`: the eyes appear on the bench body while it is selected; nudge and Save as for any socket. The socket's scale scales the eyes and their spacing.
  - Dev: `DCC.SummonShow <Friend> <0|1|2> [delay]` stands that summon and a plain one in front of you; `DCC.BenchEyes [body] [delay]` puts the open bench on the eyes socket.
  - **Next: Shadow Kyle**, a different look from a file Zoe is adding; he plays music at a low volume when he casts.
- **The Resinator is a beast now (2026-11-30 night, built; seen in test runs `beast1`..`beast6`).**
  - **Rigged like Hiss:** `Tools/prep_model.py` (one mesh, 1.6 m, facing -Y) -> `Tools/hiss_views.py` (joints placed by eye: `SourceArt/Golems/Amethyst/rig/amethyst_joints.json`) -> `Tools/rig_hiss.py` -> **`Tools/weight_by_bones.py`** (new: weights by nearest bone segment; Blender's heat solver gives up on sculpts made of many shells and its envelope fallback tears them into spikes) -> `unify_rig.py` -> `import_unified.py`. `Tools/pose_check.py` renders bent poses to check weights. Bodies: `/Game/DCC/Characters/Golems/AmethystRigged/SK_Amethyst`, `/MoltenRigged/SK_Molten`.
  - **Posed in code** (`UPoseableMeshComponent`, `PoseBeast` in `DCCEnemyCharacter_Resinator.cpp`) on its own sculpted stance: breathing, a heavy knuckle-walk while it stalks its prey, a **roar** (rears up, arms wide, a roar synthesized in code, screen shake, purple wave) when it first sees you, at 75% and 25% (molten) health and after a burrow; **slow sweeps** with a long readable wind-up (26 damage, thrown across). It **turns only by stepping** (Zoe: no lazy-Susan glide): a foot lifts, it swings 24 degrees, stomps, settles. It never takes the ordinary swing.
  - **It faces you now.** The Meshy glTF models face +Y in Unreal; the code turned them +90 (it should be -90), so the boss and the golems had their backs to you.
  - **The transformation:** at half health it burrows to the middle of the cavern for 12 s (the floor there glows red-hot, cracks, rumbles; the System tells the party every standing golem will heal it, so that is the window to break them), then comes up as the **Molten Resinator** (Zoe's Molten Lava Colossus, 9 m, fire aura), healed 7% per golem that lived, with a **wide low swipe that can be jumped**. Molten, it lobs **slow lava rocks** (`ADCCLavaRock`: every machine flies it from the same launch; a glowing ring marks where it lands; 18 fire damage).
  - Emissive pushed through the glTF master's `EmissiveStrength`, pulsed, much brighter when it roars or channels.
  - **Dark, smoky cavern, darker mine.** Arena blocks never cast shadows, so the sun shone straight through the Center's roof and the mine's rock: `CastShadowsSince` turns shadows on for them (fps held at 44-48). `GloomPinned` pins exposure in a box (a post-process component under a query-only box: with no collision it reads as "outside" everywhere). Live tuning: `DCC.CenterExposure` (default -2.5) and `DCC.MineExposure` (default -2.0), EV100, lower is brighter. Dark local fog in the cavern (`Haze`).
  - A player's swing animation plays 1.4x faster (damage timing unchanged).
  - **Townsfolk textures:** the Forge bodies drew white. `Tools/rival_textures_prep.py` and `Tools/finish_rival_bodies.py` take `DCC_NPC_SET=town` now and gave all five their textures. Not done: the cast's dye colours (Bea's yellow shirt is plain).
  - Dev: `DCC.BossAct <0 roar|1/2 sweep|3 transform|4 throw|5 low swipe> [delay]`, `DCC.Later <seconds> <command>` (any console command later, for tests).
  - Not done: Zoe's nine armour pieces (`Downloads/drive-download-20261201T012210Z-1-001.zip`) as epic gear.
- **Armour, the Hot Mic, the intro skip, a calmer boss (2026-11-30 late, built).**
  - **Zoe's armour, epic (Legendary) tier:** Antler Crown of the Season, Mimic Helm, Traffic Cone Greathelm (Head), Sponsor Billboard Breastplate (Body), cut to 25k triangles, sized to wear (`Tools/prep_model.py --height`, `--center` for chest pieces), imported with full PBR to `/Game/DCC/Equipment/Epic/<Name>`, written in `Tools/gen_loot_content.py` and listed in the Legendary loot box. **Rows not saved yet**: a running game held the table files. Run `Tools/merge_table_rows.py` (commandlet, editor and game closed) for DT_DCCEquipment (the four ids) and DT_DCCLootBoxTables (Legendary). Grips need a pass on the pose bench.
  - **Planned, not built: a legs slot** for the Recliner Throne Greaves, the Mall Cop Exo Legs and the Bardic Codpiece (Zoe: "skip the legs for now but plan them for the future"). Rigid pieces on new thigh/shin/hip sockets per body, like the head and hand ones; a pair of greaves is two meshes, one per leg. The **Inflatable T-Rex** is a whole-body suit: rig it like the boss (`rig_hiss.py` + `weight_by_bones.py`) and wear it as a body swap. Source files: `SourceArt/Armor/`.
  - **The Hot Mic shows now:** going live puts Hiss's mic (`SM_mic`) in the right hand with a red ON-AIR glow for the live window; it is held up for the shout when the amplified spell fires.
  - **Hiss's opening can be skipped:** hold SPACE for a second (a bar fills in the top letterbox) to vote; it ends once every crawler in the round has voted (at once alone). `UDCCWalletComponent::Server_SkipIntro`, `ADCCArcadeClimb::VoteSkipIntro`.
  - **The main menu no longer lists the minigames' records** under the crawler buttons.
  - **The Resinator is calmer at rest:** a dim slow vein pulse and a soft light; the full blaze and the purple spark aura only while it channels or roars.
  - Jump straight to the boss fight from a Mountain run: `DCC.Mountain center 0` (0-3 picks the spot).
  - **Armour rows saved** (the game was closed): DT_DCCEquipment has 110 rows, the Legendary box lists the four pieces. `Tools/merge_table_rows.py` is the commandlet for merging a few rows with the editor closed.
- **Boss-kill views, and a real slide (2026-11-30, built).**
  - **Views:** a boss kill spiked the count (554 -> 4,008 in a test) but hype started cooling at once and the count chased it down (1,052 seven seconds later). A boss kill now maxes hype and holds it 45 s (`ADCCGameState::HypeHoldUntil`), so the room fills to its peak and stays through the victory.
  - **Slide** (Zoe: "I have never experienced successfully sliding"): it had no skill gate; it shoved the body forward and crouched it, and the crouch cap (180) braked the shove away in a few frames with no pose. Now sprint + Ctrl gives 0.85 s of low friction and a lifted cap (easing back to a crouch), at least 1,150 cm/s, a held low pose (a frame of `A_DCC_DW_AirSquat`, `DCC.SlidePose` picks the frame) and a sneaker slide sound, seen by everyone (`SlideAt` replicated).
- **A clean cut at the Resinator's feet (2026-12-01, Zoe: "a few of the animations stretch quite a bit and show his feet still being attached to his base").** The sculpt is one connected surface, so rubble between a hand and a foot was weighted half to each, and a raised arm dragged a sheet of rock off the floor. `Tools/weight_by_bones.py --cut 0.32` (now the default): below a third of the height every face belongs to one limb (each arm, each leg, or the body), the mesh is split along the borders between limbs (186 edges on the amethyst form, 238 on the molten), and those vertices take weights only from their own limb. Both forms re-weighted, re-unified and re-imported (`/Game/DCC/Characters/Golems/AmethystRigged`, `/MoltenRigged`). Checked with `Tools/pose_check.py ... --low` (new: a camera near the floor): a raised arm leaves only a small chip behind. Not yet seen up close in game (the cavern's smoke hides the feet from the test camera).
- **Spires and tunnelling, toned down (2026-12-01, Zoe: the spires were "far too strong and still a bit too immersive").** Geodes are gated by the boss's health: none above 75%, one at a time from 75% to 50%, two below half; at most three standing; every 30-40 s; 10 blast damage (was 18), 3% stamina a tick (was 6%), a gentler shake; 4 s of cracking floor before they erupt (was 2.6). Burrows every 60-80 s (first at 50-62 s; was 34-48) and 4 s under (was 2.4), and every burrow now warns where it will surface: purple light growing out of the floor, rumbles, dust and a ring pulsing out to the edge of its shockwave. Test (`geode2`): one geode at 69%, the transformation at 38%, and after four golems healed it to ~66%, one again. The lava form comes at half health (Zoe had not got it below half in the dev build yet).
- **Flowing lava, a hittable body, two golems, boss music (2026-12-01, built).**
  - **Flowing lava** on the molten form: its Meshy model had no emissive map, so `Tools/make_molten_material.py` builds `M_DCC_MoltenFlow` from its own colour/normal/roughness maps plus a lava mask made from the colour map (`SourceArt/Golems/Molten/tex/T_Molten_LavaMask.png`, 28% of the surface) with two soft noises panning through it. **`import_unified.py` clears its destination folder**: after re-importing SK_Molten, run `make_molten_material.py` again.
  - **Every part of him is targetable:** a body-sized box (`HitBox`, from each form's mesh bounds, blocks only Visibility traces) for the crosshair and aimed shots, and melee reach measured to the nearest point of it (`ADCCCharacterBase::DistanceToBody`, virtual; the capsule for everyone else). Off while he is under the floor.
  - **The front fists lift whole:** `weight_by_bones.py --arm-bias 1.4` (default) gives a face at the cut to an arm when the arm is nearly as close as the nearest other bone. Still a stretched crystal wedge where the back right arm meets the body (Zoe: fine for now).
  - **Two red rock golems** in the Center (one each side), not four.
  - **Boss music** (`/Game/Songs/Boss`, `Tools/import_music.py`): Matthew Pablo's Blackmoor Colossus loop (no vocals) for the amethyst phase, nene's Boss Battle #8 Metal opening then loop for the molten phase, a fade when he falls (`TickBossMusic`, local, within 90 m). Kyle Merckx's Eternity Lives! is imported, not placed yet. Credited in CREDITS.txt and credits.json.
  - The VSM queue-overflow note is hidden (`r.Shadow.Virtual.AllowScreenOverflowMessages=0`); the cause is the many shadow-casting blocks from the cavern/mine fix. Worth trimming the mine's shadow casters to the rock near tunnels if frame rate suffers.
  - **The arm pillars are their own rock now** (Zoe circled a stretched strip on the inside of the front-right arm, against the leg): the cut was only the bottom third, so above it arm and leg still blended. `weight_by_bones.py` now cuts at 0.55 of the height by default (437/465 edges split); a lifted arm comes away clean with small chips. Both forms re-rigged and re-imported; the molten material rebuilt.
- **Friend build 2026-12-01.0111 pushed to itch** (`zoebubble/dungeon-crawler-denver:windows`, build #2558993, confirmed live; 325 MB patch). Has everything above up to the arm-pillar cut. Zip at `D:\Builds\DungeonCrawlerDenver-2026-12-01.0111.zip`.
- **After the push (not in it):** the Tenderiser Mallet and Cast-Iron Skillet deal Bludgeoning, the Emergency Flare Gun Fire (they read as Physical). Recorded as `EXISTING_DAMAGE` in `Tools/gen_loot_content.py` (written into `DT_DCCEquipment_Patch.json`) and merged into DT_DCCEquipment with `Tools/merge_table_rows.py`; read back. Blunt weapons now: 11; fire: 12 (with the explosives).
- **Spells reach the Resinator; the chest holds (2026-12-01, after the push).** Spells measured to his centre (metres inside him), their aim swept only the Pawn channel (his narrow capsule, not the body-sized `HitBox`, which answers Visibility), and the sweep ran the spell's range from the camera, a few metres behind the crawler. Now `CanActivate`, cone and area gathering use `DistanceToBody`; the spell aim sweep (and the crosshair) add the camera's distance to the crawler and fall back to a Visibility sweep. Test (`spell3`, dev spot 4, 7 m in front): "lands Fire Fingers for 11". The chest split when the arms rose: the 0.55 cut also separated arms from the body. `weight_by_bones.py` now has two levels: under `--low 0.32` every limb is cut from every other; up to `--cut 0.55` only limb from limb (arm from leg), never from the body, which blends. Both forms re-rigged and re-imported, the molten material rebuilt. Not in itch build 2026-12-01.0111.
- **BOYTHROB, the boy band event (2026-12-02, looked at and planned; nothing built in the game).** Zoe made matching skins for all six (`Downloads/<Name> Boythrob.glb`, copied to `SourceArt/Boythrob/raw`; pink velour tracksuits with yellow sneakers) and a song, "Five One - If the Mountain" (`SourceArt/Boythrob/FiveOne_IfTheMountain.m4a`, 214.9 s, about 112 bpm; quiet intro to 0:11, builds to 1:00, loud 1:00-1:40, a drop near 2:00, full out 2:30-3:00, a slow outro from 3:00, ends at 3:35).
  - **They are plain static T-pose meshes** (no skeleton, 0.7-1.8 million faces, 1.9 m, three 2-4K textures each), the same people at the same proportions as our crawlers, so they are a good fit as skins on the shared skeleton (`Tools/rig_to_shared_skeleton.py` for unrigged meshes, after `decimate_glb.py` to ~40k triangles). Cosmetic skins later use the same path.
  - First still: `Tools/boythrob_lineup.py` renders all six on a lit stage (`SourceArt/Boythrob/lineup_tpose.png`); the models are cut to 40k in `SourceArt/Boythrob/lite`.
  - **The stage is "Venue Stage for Great Events"** (Fab; found in `D:\Unreal Why Am I deciding where this goes\VaultCache\FabLibrary\venue_stage_for_great_events-34d55235`, one 37 MB glb copied to `SourceArt/Boythrob/venue/venue.glb`): a 74 x 60 m auditorium, raised stage (y 0..9, x -15..15, z 0.8; audience at -y) with a giant LED screen, truss lights and hundreds of seats. `Tools/boythrob_lineup.py ... --venue <glb>` puts the six on it (`SourceArt/Boythrob/lineup_venue.png`). The "IndustrialStageSet" project in the same folder (a runway) was the other candidate.
  - **Rigging, fitted not guessed:** `Tools/fit_tpose_joints.py` measures a T-pose mesh for the 27 joints `rig_hiss.py` reads (`Tools/boythrob_view.sh <Name>` checks the fit), then `rig_hiss.py`, `unify_rig.py --height 1.8`, `repose_to_shared_rest.py` (CJ reference), `preview_body_clips.py`. Scott is done and moves cleanly in the shared clips (`SourceArt/Boythrob/unified/SK_Boythrob_Scott.fbx`); CJ, Zoe, Marcel, Kyle and Vaughn are cut to 40k (`lite/`) but not fitted yet. Section times and singers: `SourceArt/Boythrob/lyrics.json`.
- **BOYTHROB is a show in the game (2026-12-03, built and seen).** `ADCCBoythrobGameMode` + `ADCCBoythrobShow` (`Arcade/DCCBoythrob.h/.cpp`): the six Boythrob skins perform "Five One - If the Mountain" on the Venue Stage, watched not played. **Launch: `Five One show.lnk` in the project root** (`Tools/boythrob_show.bat [start seconds]`, 1080p window; `?t=` on the URL starts partway).
  - **All six rigged** onto the shared skeleton with `fit_tpose_joints.py` -> `rig_hiss.py` -> `unify_rig.py` -> `repose_to_shared_rest.py`; Zoe's hair defeated Blender's heat weights (0 vertices), so hers come from `weight_by_bones.py --cut 0 --power 4 --keep 3`. All six checked in the idle, walk and climb clips. Imported to `/Game/DCC/Characters/Boythrob/<Name>/SK_Boythrob_<Name>`.
  - **The venue** was baked into one mesh in Blender (its 30 pieces carried stretched node transforms) and imported with full PBR: `/Game/DCC/Sets/Venue/VenueBaked`. It has no collision, so the stage measurement falls back to the layout read in Blender (stage top 0.8 m, house toward +Y), which is right.
  - **The song** is `/Game/Songs/Boythrob/MUS_FiveOne_IfTheMountain`. The timeline (`Sections()`, `Cues()`) follows Zoe's section times and singer list: a singer walks to the front into their own coloured follow spot (CallGesture solo, AgreeGesture for two or three) while the rest keep time (HW AgreeGesture); group lines are everyone dancing one clip per section (CardioDance, BoomDance, AllNightDance...). Cameras: wide from the house, low hero, side track, a rising crane, and two close shots on singers; cuts on each line. A magic poof when the costumes appear; magic bursts on chorus lines; four colour washes sweep on the beat (112 bpm).
  - Stills from the game: `SourceArt/Boythrob/stills/` (full band, Scott's solo, Chorus 1, a close shot). `HighResShot` through `DCC.Later` did not write a file; capture at the window size for now.
  - Next: Hiss's interview and the finger snap before it (Zoe's framing), lip/jaw movement for singers, more choreography variety (own clips if Zoe adds dance animations), the skins as unlockable cosmetics later.
- **Hiss's BOYTHROB event in the Safe Room (2026-12-03, built and seen in test runs).** Beating the Resinator now records `Mountain/FloorOneCleared` in each crawler's profile. Once 3 of the 6 (`DCCSession::Roster()`) have it and nobody has seen Five One (`Arcade/FiveOneShown`), a gold "!" bobs over Hiss (`ADCCTalkShowHost::TickFiveOne`, server-checked every 3 s, replicated). Walking up does nothing; **Talk** (the E menu, now `ADCCDialogueNPC::PlayerTalk`) asks the host through `UDCCWalletComponent::Server_StartFiveOne`. Every machine then plays it from the replicated start: three voiced lines (congratulations; sponsors like a little pizzazz, "usually, I ask nicely"; "This time? I'm not asking."), then a snap (synth click), a dust and sparkle cloud on each crawler in the room, their body swapped to their Boythrob skin with all gear hidden, the "Cast" clip (looking at their hands), then the "Alert" clip (looking around), and 6.5 s later `DCCArcade::Travel(World, "FiveOne")` takes the party to the show. The show sends everyone back to the Safe Room when the song ends, or once everyone has held SPACE (`Server_SkipShow`, a prompt in the corner of the show's camera). After it, the first Talk to Hiss each visit is "Can I keep the suit?" and a refusal (`TS_Suit_01..03`) with the asker's Fame against FAME 25.
  - New voiced lines `TS_FiveOne_01..04`, `TS_Suit_01..03` (Kokoro, `Tools/gen_talkshow_lines.py`). `MC_BossStart_02` now says "Two golems" (re-voiced; the json keeps old wording unless edited there too).
  - Dev: `?FiveOneReady=1` on the lobby URL forces the "!"; `DCC.TalkHiss [delay]` presses Talk; **`DCC.FiveOneReset`** forgets it happened (test runs play as Zoe and write her real profile; reset after testing). `?stay` on the show URL keeps it from leaving at the end.
  - Not yet: lip movement; the crawlers turning to face each other (they play a look-around clip in place); wearable skins.
- **The Five One stage screen (2026-12-03, built and seen).** `ADCCBoythrobShow::BuildScreen/TickScreen`: the venue's two screen slots go near black and pulse on the beat (112 bpm); in front of the main screen, glowing FIVE ONE text and 24 equaliser bars that bounce in the band's colours. **A real logo:** import Zoe's PNG as `/Game/DCC/Sets/Venue/Logo/T_FiveOneLogo` with an emissive material `M_FiveOneLogo` (texture parameter `Logo`); the show uses it in place of the text automatically. Also fixed: the stage is now placed from the measured Blender layout (front edge on the venue origin, 0.8 m up, house toward +Y); tracing for it had started finding the seats instead.
  - **Zoe's backdrops (same day):** her three pink bokeh images (`SourceArt/Boythrob/screen/Backdrop_1..3.jpg`) fill the screen behind the text and bars, a new one each song section with a 2 s crossfade, drifting slowly, dimmer while one crawler sings and brighter on group lines. Imported by `Tools/make_backdrop_material.py` (commandlet) as `/Game/DCC/Sets/Venue/Backdrops/T_Backdrop_<n>` + `M_FiveOneBackdrop`. **More backdrops:** add `Backdrop_4.jpg` etc. to that folder and re-run the script; the show picks up to 9.
  - **The crowd (same day, Zoe: "I'd also really like if there was a crowd in there"):** `ADCCBoythrobShow::BuildCrowd/TickCrowd` packs ~240 of the forged townsfolk bodies (`Rivals/R400..R420`, on the crawler skeleton) into the pit and up the seats, each traced onto the floor or a seat step, facing the stage. Each picks its own clip, speed and phase every section: gestures and bouncing on verses, dancing on group lines. They skip shadows and ray tracing and only animate when on screen (the first try, 591 fans, stalled the show at load). There is an aisle up the middle for the cameras, and the wide and hero shots now sit in it, over the crowd's heads. The bars use a pink palette to match the backdrops (`ScreenColours`), and FIVE ONE glows through `M_FiveOneText` (unlit; a font page's shape is in R, not alpha).
  - BOYTHROB in lights across the top of the screen (Zoe: "the band name should be lit up too"), with FIVE ONE smaller beneath. It flashes on the beat, flickers through the screen colours on group lines, and has its own pink point light. Glow is per-text through MIDs (1.6 / 1.3); the material's default of 4 burned the pink out to white. Zoe on the crowd: sitting and clapping would be fine if dancing is too heavy. We have no clap or sit clip, and the dancing runs fine.
- **Friday list, quick fixes (2026-12-03, built; mostly seen in test runs).**
  - **Lobby music:** calm only. Meet the Whoops and Repo Rally are off the Den playlist, and Swept Away stays the Fourteener's. That leaves Platinum Dust Mine until chill tracks arrive: import them as `/Game/Songs/Lobby/MUS_Lobby_1..8` (`Tools/import_music.py --dest /Game/Songs/Lobby`) and they join on their own. Not heard.
  - **Boss music between forms:** while the Resinator is under the floor transforming (`bTransformingLocal`, set by `TickTransformVisuals`), the amethyst theme fades over 9 s, leaving the rumbles; the Metal opening hits as it surfaces molten. Not heard.
  - **Cage seats:** `CAGE SEATS n / 6` with six pips at the top of the screen whenever you are in the cage or at the shaft beside it (`ADCCArcadeClimb::NearCage`, `CageSeatsTaken`: crawlers on their feet in it), green to amber to red, FULL at six. Not seen yet.
  - **The old miner** (skeleton, note, pack, light) sits in the Junction now, against its west wall, outside the boss cavern (`CenterMinerNote()` moved; `NearMinerNote` replaces the in-cavern check). Not seen yet.
  - **PvP off:** an admin button, `PvP: on/OFF` (host only, `Server_AdminSetNoPvp`, `ADCCGameState::bNoPvp`, kept across travel by `GNoPvpSticky`). While off, no player can hurt another (CanHarm and IsHostileTo both refuse; cheater open season and the Ring included). Not tried.
  - **Range ring and failure messages:** a dashed ring on the ground at an armed skill's effective range (or a ranged weapon's while aiming), dropped onto the ground point by point (`DrawRangeRing` in `DCCHUD.cpp`). Seen. "No valid target within range for X (n m). Aim at an enemy inside the ring." Out of range: "can't reach that ... Get inside the ring." A failed roll now tells the caster on screen: "X failed: rolled a + b = c, needed d. The mana's spent."
  - **Pose bench:** number boxes show a fill bar (+/-200 steps; typing goes past), `<` `>` either side and a tooltip. Dragging no longer blurs: gear is re-hung at most four times a second (it rebuilt every frame, fresh meshes each time), and the bench camera has no motion blur. Bars seen; drag not tried by hand.
  - **The hum:** the pillar rings are gone. They were placed once where a golem first glowed, so they stayed behind when it moved, and a dead golem's ring stayed up. Now each channeler gets a one-sided cylinder of faint rising red ripples (`M_HumWall`, `Tools/make_hum_wall_material.py`), moved onto it every frame and faded with its charge. It is visible from outside and not from inside, and rings of golems that are gone are destroyed. Glow is set in code (0.22) because the cavern's pinned exposure makes anything brighter blaze. Gotchas from building it: Power's inputs are `Base`/`Exp`, and a ComponentMask needs every channel set explicitly.

- **New mine creatures and real rock sounds (2026-12-03, Zoe: "can you find a wider variety of appropriate models?" and "feel free to download whatever free packs").**
  - **Her own creatures (Spider, Scorpion, Turtle, Moss Wolf under `Content/DCC/Characters/Creatures` and `Content/DCC/Creatures`) are not used:** they are static Meshy meshes with no rig, so they cannot walk or attack. They need rigging (Meshy's auto-rig, or Blender) before they can be foes.
  - **Seven new foes** (`Characters/DCCEnemyCharacter_Cave.h/.cpp`), from six CC0 animated Quaternius models on Poly Pizza: Cave Spider, Brood Mother (the spider at 2.6x), Shaft Bat (flies at head height), Tunnel Rat, Rubble Imp (a little flying rock golem), Dead Miner (a skeleton with a sword), Slag Crab. Each has its own skeleton and idle, walk, attack and hit clips, plus a tint or a glow so it reads in the dark. `DCCMineFoes::ClassFor` now draws each slot from several bodies: Hound = slag dog, spider, rat or bat; Stalker = mushroom demon, dead miner, rubble imp or slag crab; Brute = demon bull or brood mother. No animated CC0 scorpion was found.
  - **Batch 2, the haunted desert mine (Zoe: "Ghosts, zombies, whatever might fit"):** Claim Jumper (a zombie), Bloated Prospector (a big zombie, Brute), Cave-In Crawler (half a zombie, dragging itself), Mine Ghost (see-through, cold blue), Lantern Skull (a flying skull with a lamp glow), Rattler (a desert snake) and Saguaro Bandit (a walking cactus with a weapon). Quaternius again, via Poly Pizza; the three zombies are CC-BY 3.0 (credited), the rest CC0. Hound adds rattler and lantern skull; Stalker adds claim jumper, crawler, ghost and saguaro bandit; Brute adds the bloated prospector. Node-animated models (a scorpion, a vulture, a black widow, a centipede) were skipped: Unreal needs a skinned rig.
  - **T-pose fix (same day):** Quaternius clips often key only some bones (the zombie idle keys 11 of 50); glTF says the rest hold their node pose, but the exporter filled them with the bind pose, a T-pose. The normaliser now imports with the node pose as rest and keys every missing channel at rest, drops duplicate clips (`Armature|Idle` and `Idle`), and actually scales location keys (Blender 5's layered actions hid them from the old loop, so walks had no bob). All 13 were re-imported.
  - **Importing them:** these glTFs carry a scale of 100 on the armature, so they came in hundreds of metres across. `Tools/normalize_glb_creature.py` (Blender, headless) applies that scale and a target size into the rig, scales the clips' location keys to match, drops stray meshes and tidies clip names; then `Tools/import_glb_pbr.py`. Sources in `SourceArt/Creatures/Quaternius/` (`*_Normalized.glb` is what was imported). The bodies face +Y, so the mesh turns -90.
  - **Rock sounds:** 16 CC0 clips from OpenGameArt in `/Game/DCC/Audio/Cave` (WAVs in `SourceArt/Audio/Cave`, imported by `Tools/import_cave_sounds.py`), played with `DCCSynth::PlayCave`. The Resinator rumbles and cracks when it burrows, comes up with a cave-in, its thrown rocks grind on release and crash on landing, the transformation rumbles shed stones, and the golems, the Resinator and geodes crumble when they die. The mine adds a low dungeon bed under the wind; its stone trickles and far groans are now recorded sounds. Not heard by ear yet.
  - Also: `DCCSynth::Falloff` now reuses one attenuation per size (it made a new rooted object on every sound). Dev: `DCC.LineUp <Class;Class;...> [delay]` stands enemies in a row facing you; `DCC.CaveTurn "pitch yaw roll"` re-turns the cave bodies without a rebuild.
- **Friday list, section 2: the mine and combat (2026-12-03, built; galleries and darker tunnels seen in test runs, the rest not yet played).**
  - **Dumped bodies:** a stowed rival dumped in the Safe Room keeps its look (`FDCCStowedRemains::LookCode`), is spawned deferred with no AI, and lies down already dead (HP 0 before `FinishDying`). It no longer turns into an ally crawler or gets up swinging.
  - **Explosives are single use and hit harder:** three dice instead of two. Each throw spends the one in your hand (`UDCCEquipmentComponent::UseUpSlot`), and the next one from the bag goes straight into it; the notice says how many are left. The shop card says so.
  - **Cillinan sells potions:** Health Potion (+30 HP) and Mana Potion (+30 mana), 15 tickets each, on the PRIZE COUNTER tab. They go in the pack and drink from the belt. New `FDCCConsumableEffect::InstantManaChange`. Rows written headless by `Tools/patch_tables_headless.py`.
  - **Mana is a resource now:** a crawler's spells have half the cooldown and 1.5x the power die (`DCCClassPerks::AdjustSkill`), and mana refills in 60 s, not 25 (`UDCCRuleset::GetManaRegenRate`). Casting freely now drains the pool. Tune both numbers if it is too harsh.
  - **Bag:** 24 slots (was 12). Same gear stacks into one tile with a count (torches, dynamite) and takes one slot. Drinks and stowed bodies are tiles in the same grid, not a separate list, and count as slots.
  - **Torches:** the belt shows a Torch slot whenever you carry one. Press it to light it into your off hand (it burns until you put it out) or put it back in the bag. Torches drop from mine chests and Bronze/Silver loot boxes (45%/35%), with more dynamite in both.
  - **Darker tunnels:** the mine's pinned exposure is -1.0 (was -2.0), vignette 0.7. `DCC.MineExposure` still tunes it live.
  - **Cave entrances branch:** each Lucky Tuesday level has two side drifts into dead-end galleries (6 in all), timbered, with a cold campfire that still glows, a bedroll, a pack, crates, barrels, tools, a cart, rockfall and stalactites. The upper gates have no rock to spare for branches. Dev: `DCC.Mountain mine 5` / `6` stands you in one.
  - **Cave litter and loot:** corridor clutter uses real Cave Camp and Old Mine models (crates, barrels, rocks, a mine cart, pickaxes, shovels, hard hats, stalactites). The lamp pedestal is now a lantern on a timber post. Chests are cave-only: Powder Boxes in the stopes and Campers' Packs in the galleries hold dynamite, torches and a little digging gear; deeper gates add pipe bombs, goblin bombs and demolition charges.
  - **Cave ambience:** inside the mine, SoulCave's cave wind and drips fade in and the outside wind fades out; now and then stones trickle somewhere close or the mountain groans far off (with a small shake). Real recorded rock sounds for the Resinator (crumbling, tunnelling, rock throws) still need a sound pack.- **Friday list, section 3: the boss cavern opens up (2026-12-03, built; hall, threshold start, rocks and the landing seen in test shots).**
  - **One big cavern, not a cage:** the stairs land in a long, gently sloping hall (6000 long, 3800 wide, rising 600) that runs straight into the boss cavern through an open mouth in its south wall. Lanterns, stalactites, rubble and a stone apron over the lava channel. Signs over the mouth: "THE CENTER" and "Cross the line to begin. There is no walking back out."
  - **The threshold starts the fight:** a glowing amber line (red while a fight runs) across the mouth. The first crawler to cross it starts the Resinator; everyone who crosses is a fighter. A fighter who steps back over is pushed back in ("The way back is sealed until the Resinator falls"). The hall is safe ground: the Resinator only surfaces near its home and the lava stops at the mouth.
  - **Rockier cavern:** big boulders along every wall, four rock pillars, heaved flat stones, stalactites; the purple haze was thinned so the cavern reads from the hall.
  - **The miner** (skeleton, note, pack) sits in the hall now, outside the fight, and his pack of mine critters spawns when you come down, not when the fight starts.
  - **The Floor 2 landing** is an arena tunnel: checked floor, a gold runway, columns with gold caps, light panels, banners, a great door, and a fanfare with applause the first time you arrive.
  - Dev: `DCC.Mountain center 0` stands you at the top of the hall; 1-5 are inside. Not tried by hand: the push-back, the fanfare by ear.
- **43 new achievements (2026-12-03, Zoe: "think out quite a few more achievements").** `AppendCrawlAchievements` in `DCCAchievementComponent.cpp`: kill milestones (Cancelled for Violence at 500), rivals, cave creatures, undead and golems; bosses (Rock Bottom, Boss Rush); loot boxes (Unboxing Video to Gacha Gremlin); explosives (Fire in the Hole, Permit Revoked); drinks; spells (Hedge Wizard to Arcane Overexposure); revives (Not On My Watch, Field Medic); falls (Gravity's Regular, and a secret Stuck the Landing for surviving 15 m); lava (The Floor Was Lava, secret Heat Resistant); the Resinator's channels (Signal Jammer, Feedback Loop) and reading the miner's note (Required Reading). Fourteen new counters appended to `EDCCAchievementStat` (after BossesDefeated, so old saves keep their numbers). Built; none seen firing yet.
- **Loot: wider and tighter (2026-12-03, Zoe: "we need both a wider variety of loot, and still a tightened list").** In `Tools/gen_loot_content.py`, written headless by the new `Tools/patch_loot_batch_headless.py` (editor closed; it writes the skills, every generated equipment row and all six tier boxes).
  - **19 new items** fill what the list lacked: staffs (new **Staff** attack skill, Intelligence) from the RPG Magic Staff Pack in Cold, Electric, Poison, Necrotic and Psychic, Bronze to Celestial (Trailhead Walking Staff up to the Golden Staff of Mandatory Fun); mine kit (Miner's Lamp Helmet, which lights the way, Union Pipe Wrench, Prospector's Lantern off-hand light); armour and trinkets that resist something (Canary Cage and Rattler Fang vs Poison, Foreman's Leather Apron vs Fire, Platinum Dust Respirator immune to Poison, Claim Jumper's Duster vs Necrotic, Resinator Heartstone).
  - **Tightened:** near-duplicates stay in the game but leave the box rolls (the chisel, boot knife and switchblade repeat the butter knife; the table leg repeats the bat; the pipe bomb repeats the goblin bomb; the skillet repeats the pan); Bronze loses fireworks and Molotovs (torches and dynamite stay); Silver stops re-rolling Bronze clutter.
  - **The Caster Kit** finally has a weapon: one staff, usually the plain one (`Tools/add_class_boxes.py`).
  - Not seen in game yet: the staffs' grips (expect to nudge them on the pose bench) and the lantern's size in hand.
- **Signs and the mountain's top (2026-12-03, Zoe: "IRL the signs would be placed occasionally, and strategically", and "weird clipping / overhanging edges near the top").**
  - **Every sign got better** (`ADCCArcadeArena::Sign`, so all ~180 at once): the board is sized from the rendered text, not a letter-count guess, so text no longer runs off it. Long lines wrap into even lines (no lonely last word). The board has a thin frame in a dim shade of the text colour, with a brighter top edge. Letters glow softly (`M_FiveOneText`, Glow 1.0) so they read the same in sun, shadow and the pinned-exposure caves.
  - **Fewer signs on the mountain:** removed THE MOUNTAIN / RACE TO THE CENTER and TO THE SUMMIT by the fort. The Fourteener sign and route board only appear in the old Fourteener game now. The summit's billboard is a small plaque on posts by the cairn, facing the cage, and the cage sign is one short line on its rail. High Camp's sign stays on the shelf lip.
  - **Overhangs fixed:** the stone tiles on the summit and on High Camp's shelf were fixed 350/400 tiles laid from one corner, so the last row ran 2-2.5 m past the +X and +Y edges. They are now sized to fit their rectangle exactly (`TileRect`). Seen flush from two sides.
- **Wall TVs play footage (2026-12-03, Zoe: "I had hoped they'd show gameplay or crawl footage but it seems it's still just text").** `ADCCWallTV` now plays every `.mp4` in `Content/Movies/TV/` one after another, silent, through a runtime `UMediaPlayer` and `UMediaTexture` on a plane with `M_TVScreen` (unlit, faint scanlines; `Tools/make_tv_screen_material.py`). Each TV starts on a different clip. The news ticker became a strip along the bottom of the picture. With no clips on disk it falls back to the old caption screen. New module dependency: `MediaAssets`. The clips are staged as loose files (`DirectoriesToAlwaysStageAsNonUFS` `Movies/TV`), because the media player cannot read from the pak.
  - The channel: our own trailers re-encoded small and silent (Dead Air, Fourteener, F.I.A.T., Gacha, Primetime), plus a Floor One crawl reel. Repo Rally is left out (it is being removed).
  - `DCC.Record <dir> <seconds>` saves every frame as a PNG (run with `-benchmark -fps=30`). Windows' own capture records a DirectX window as black.
  - Seen playing in the Safe Room and the casino.
- **Casino staff have real bodies (2026-12-03).** NPC Forge people in work clothes: dealers (roulette, blackjack, wheel) in suits, skee-ball and air hockey attendants in work wear, the bartender in casual clothes, on the Forge idle. The mannequin and box vest stays as the fallback.
- **Friday scripts (2026-12-03):** `Docs/friday-scripts-2026-12-03.md` holds the "something is stirring" trailer, the "Elsewhere..." cut with the Emperor, the Resinator boss intro with the screenshots to take, and the portrait prompts.
- **The crawl reel is made (2026-12-03).** `Tools/make_tv_reel.py` records a 55 s tour (town, mine, a Cave Spider fight, the cavern, the Resinator) with `DCC.Record` and encodes it to `Content/Movies/TV/CrawlReel_Floor1.mp4`. Seen on the casino TVs.
- **NPCs are targetable (2026-12-03, Zoe: "it being wrong to choose who's valid as a target ... all the NPCs are living creatures and have just had their memories shortened").** Built and seen in test runs at Fort Tiner.
  - `ADCCDialogueNPC` has replicated `Health` (30), `bDead`, `Pockets` (gear rows by job, `DefaultPockets`), `PocketGold`, `WaryOf` and `FaintlyRemembers`. Still not an `ADCCCharacterBase`: monsters and allies never pick them. Only a crawler who aims at one can hurt them.
  - Hits: an aimed swing or shot with nothing hostile in reach (`ADCCCharacterBase::TryHitNpc`, camera line, then a chest-level line when a post blocks the camera), a damage spell aimed at one or catching them in its cone or area (`UDCCSkillComponent`), and explosions (`Detonate`). Seen: a real aimed swing landing on Sheriff Dusty. Spells and explosions are not tried yet.
  - Nothing bleeds in a Safe Room (`DCCNoDamage`), NPCs included: they say so and remember you tried. Hiss is `bSystemProtected` and laughs it off.
  - Hurt: they shout, and every NPC within 25 m reacts once and adds you to `WaryOf`. A wary NPC won't serve you (Shop, Play, Bet, Lift, Quests) and drops their friendly script for a cold line now and then.
  - Killed: ragdoll if the body has a physics asset (otherwise it tips over), their pockets drop as a "<Name>'s pockets" crate, achievements `MemoryHole` / `NoWitnesses` (`NpcsKilled`), an audience Kill moment, and a notice: they'll be back next load, they won't remember. The host keeps who killed whom for the session; the next time that person loads, they give their killer a "have we met?" line once.
  - The E menu gained **Look at what they carry** and **Pick their pocket** (d20 + DEX vs 12, 17 if they are wary; caught = shout + witnesses; the item goes into your bag; `PocketsPicked`, achievements `LightFingers` / `CareerCriminal`).
  - Dev: `DCC.HitNpc <times> [damage, 0 = a real aimed swing] [delay]` walks you up to the nearest NPC.
- **Floor One superlatives (2026-12-03).** First a Hiss awards card; Zoe then asked for achievements instead ("Survived the first floor and soaked the most damage, etc"). The card is gone. `Progression/DCCFloorTally` counts every achievement stat per player per run (fed by `UDCCAchievementComponent::Record`, reset when a fresh Mountain run starts). 9 s after the Resinator falls, `DCCFloorTally::GrantFloorOne` gives each of 14 superlatives (Human Punching Bag, The Wrecking Ball, Most Likely To Respawn, Person of Interest, ...) to the surviving crawler with the highest count over its minimum, through the normal achievement toast (`UDCCAchievementComponent::Grant`). The rows come from `DCCFloorTally::AppendDefs` (Stat MAX, so no counter unlocks them). Seen with `DCC.FloorAwards fake`; not yet after a real boss kill.
- **The miners' canteen (2026-12-03, Zoe: "a neutral spot on the level? ... some crawlers are there drinking bc they know they won't make it up or don't believe it's real").** Lucky Tuesday's level 1 stope plus a back room carved behind it (`MineCorridors`). `ADCCArcadeClimb::IsHarmlessAt` makes it a no-damage zone until the lava reaches it; mine monsters will not chase anyone inside, and the level's pack waits in the adit instead. Dressing (bar, bottle shelves, two tables, lamps, MINERS' CANTEEN / NO FIGHTING - NO CREDIT - NO WAY UP) is section 3 of `BuildMineDressing`. Four regulars (`DCCCanteen::Drinkers`: Rhonda, Deshawn, Old Mags, Tobiah) are friendly rival crawlers, so they can be talked to and traded with; they turn to face you and say a `CANTEEN` line (`SourceArt/Voice/NPC/rival_lines.json`, no rebuild to edit). When the lava comes they say a `CANTEEN_LAVA` line and die there, recorded as their fate. Seen in a test run; the lava ending is not seen yet. The HockeyWings ally class drew its body ~half a metre up when standing still at the bar, so the canteen does not use it.
- **A party for NPC crawlers, and save resets in the DM panel (2026-12-03, Zoe: "make sure 'ask them to follow you' actually does something ... let those players who are supposed to be with you be in your party").**
  - **Joining:** Persuade a rival crawler until they are friendly, then the talk menu offers "Ask them to join your party" (greyed with the reason otherwise: someone else's party, your party is full, or not friendly enough yet). `ADCCEnemyCharacter::JoinParty` makes them an ally with a replicated `PartyLeader`, and the arena lets go of them (`ADCCArcadeArena::ReleaseFollower`; the Mountain drops them from its crews, mine foes, canteen and summit lists). At most 3 recruits (`MaxRecruits`), not counting F.I.A.T. summons.
  - **Orders:** the talk menu (Follow me / Wait here / Leave the party) or Tab > CRAWLERS, whose new "WITH YOU NOW" block lists the players here and each party member with HP, state, and Follow / Wait / Leave party buttons. Both go through `ADCCCharacterBase::PartyOrder` (server RPC).
  - **Keeping up:** any follower left more than three follow distances behind and not moving for 3 s while the leader stands on solid ground reappears just behind the leader (`TickFollowLeader`). Verified in the mine: one recruit caught up from 16.5 m behind rock; the other walked the navmesh from 15 m to 6 m.
  - **Not yet:** recruits do not carry across a level load and do not climb with you (`TickClimbingAllies` handles summons only).
  - **Resets:** the DM panel has a new host-only **Saves** tab. "Reset ALL progress" wipes every crawler save and profile on disk and the saved crawl, then returns everyone to the Den. "Reset <name>" wipes one crawler's dungeon save and arcade profile but keeps their password. Each needs two clicks. Code: `DCCSave::ResetAll`/`ResetCrawler`, `DCCProfile::ResetForKey`/`KeysOnDisk`.
  - Dev: `DCC.Follower join|follow|wait|leave|face|where [delay]`. (`DCC.Party` was already the online party menu.)
- **The suggestion box, Zophie, and pets (2026-12-03, Zoe: "a section in the safe room where players can vote once per account for the next feature ... Reward them"; "a hidden boss room ... Zophie. She'll be a large spider kitty that grants a pet that's a smaller version of her"; "offer pets as one of the options ... and then plan a few others").**
  - **Suggestion box** (`Arcade/DCCFeatureVote.h/.cpp`): a violet pad on the Safe Room's west side (`ADCCArcadeLobby::FeatureBoothCenter`, Safe Room only) with a ballot box and a board showing what is leading. Stepping on it opens the vote screen (`ADCCHUD::DrawFeatureVote`). One vote per account, kept in the profile (`FeatureVote/Choice`) and checked on the host (`UDCCWalletComponent::Server_FeatureVote`, rate-limited). Voting pays a Silver loot box and 50 tickets. The tally counts every profile on the host's disk.
  - **Same day, Zoe: "The lobby votes should be one time and permanent ... a sign that you interact with and can cast your vote on / see other people's"; "Can you have her room have be a soft green mossy floor?".** Votes are now permanent: `DCCProfile::ResetForKey` keeps `FeatureVote.Choice`, so no DM panel reset clears it. The pad is gone; press E at the board (`ADCCArcadeLobby::NearFeatureSign`, `CanUse`/`Use` in `DCCDenBenches.cpp`, opened via `Client_OpenBench(FeatureVoteScreen)`). Each option on the vote screen lists who voted for it (`FeatureVoters`, from `DCCFeatureVote::Tally`). Zophie's lair floor is soft green moss: tinted tiles from a fixed seed plus moss mounds under her, colours only (the Forest Village moss material came out brown). Tested in game: E opens the screen showing "Voted: Zoe"; the lair is green.
  - **Same day, Zoe: "characters need to have a little bounce in their step and standing ... a bit complacent for an upbeat music video"; "Zophies main attack should be a bite. Maybe a bite and a latch on where she carries the player with her for a moment".** The Boythrob show grooves: `DCCBoythrob::Groove` bounces every band member and every on-screen fan on the song's 112 BPM beat (down on the beat, a squash as they land, a two-beat side sway), scaled by `SectionEnergy` (chorus full, verse a nod; singers a bit less; the pit jumps on group lines). Walks are quicker (1.3x) and strut on the beat; backing vocals no longer slow to 0.85x. A 9 s chorus clip was rendered for Zoe; the full video has NOT been re-rendered yet. Zophie: her swing is a bite, and a bite that lands (every 9 s at most) latches: she carries the crawler in her jaws at a run for 2.2 s (`ADCCEnemyCharacter_Zophie::Tick`, her normal AI skipped), then flings them; 120 damage to her while she holds someone makes her let go. Also fixed: she never moved in her lair (the AI's navmesh chase stalled for her size), so she now walks straight at a target she cannot reach when standing still. Tested in game: four bites, carries and flings in 35 s.
  - **Same day, Zoe: "I don't really like Zophie being a fight. What if we just make the players feed her fish instead? ... throw the fish at her during the fight 'to do damage' but actually just reduce her health and make her more friendly".** The bite and latch are gone; Zophie is not a fight. Three fish barrels stand by the lair door: E puts a fish in your hands (`ADCCPickup_Fish`, made of shapes), the belt's Throw lobs it. A fish that hits her (`ADCCPickup::HandleThrownHit`, a new hook) or lands near her face is eaten (`ADCCZophieLair::Feed`). Her bar is her real hit points, but the lair writes it from the fish eaten (10, plus 4 per extra player) and she is invulnerable, so weapons and spells do nothing. Friendliness follows: shy (paces her den, backs away), curious (sits and watches), friendly (comes over). Her litter drops at a third and two thirds, peaceful and also hungry. Full: "HIDDEN BOSS BEFRIENDED" (`FDCCBossPanel::WonKicker`), and the same pet, tickets and Gold box as before. `ADCCCharacterBase::IsPeaceful` keeps anyone (Lil' Zophie included) from targeting her. Dev: `DCC.Zophie feed <n>`, `DCC.Throw`. Tested in game: a thrown fish fed her (2600 to 2340), the rest via the dev command, the befriended card and payout.
  - **Same day, Zoe (Zophie is a tribute to her cat, who died today): "It's okay if she does damage to them lol she would always bite my hand and sometimes scratch".** Still not a fight, but every 11-17 s she stalks whoever is within 11 m and pounces: one time in three a scratch (2-6), otherwise a bite (4-10) that carries them off for 1.8 s and tosses them (`ADCCEnemyCharacter_Zophie::Pounce`/`TickCarry`/`Toss`). Tested: five bite-carry-tosses in a minute.
  - **Floor 2 decisions (Zoe):** the Emperor is the first reappearing enemy and presides over the Rift matches with a thumbs up or down for whoever beats their opponent; losing a match is a loss for the team, losing the whole round is game over and back to the lobby. Written into `Docs/floor-02-rift.md` §3a. The Ring tournament now drops the **Undisputed Title Belt** (Legendary trinket, +1 Str, +3 Cha, **+3 Athletics**; in no loot box) at the champion's feet, besides the 750 tickets and title.
  - **Gear can raise a skill now:** `FDCCEquipmentDef::BonusSkillId`/`BonusSkillRanks`, counted by `UDCCSkillComponent::GetSkillRank` (advancement still rolls against the earned Rank). Row in `Tools/gen_loot_content.py`; push it alone with `Tools/import_title_belt.py`. No belt mesh yet (the pickup is the default shape, nothing shows when worn).
  - **Floor 2 round shape (Zoe):** four simultaneous best-of-three lane matches (Top 1v1, Mid 1v1, Bot+Support 2v2, Jungle 1v1), each a point for the team, then a ten-player final on the full map. `Docs/floor-02-rift.md` §3a. The 1v1 lane duel is the first thing to build.
  - The full Five One video was re-rendered with the bounce.
  - **Boythrob choreography (Zoe: the line "should be a stand in we go back to rather than the only real choreography"; singers should be lit in place, not walk to the front; "CJ never seems to get a spotlight").** `ADCCBoythrobShow::Choreo`: chorus group lines run an eight-count pattern (line, cross, line, flip wave, line, slide wave, circle, line), pre-choruses alternate line and slide. Singers stay home and their spot comes up while the others dim. CJ has no lines in `lyrics.json`, so he gets four dance features (`FCue::Featured`: 0:05, 1:52, 2:50, the tag) with his light, the camera, and a backflip and knee slide. Re-rendered and replaced on Drive.
  - **The ballot** (`DCCFeatureVote::Options()`, add new ones at the end only): PETS; MOUNTS (a llama with opinions, a shopping cart, a patient elk); YOUR OWN ROOM (off the Safe Room, trophies on the walls); FISHING (a lake under the mine, fish that fight back, a fish boss); DUELS (a ring in the Safe Room, the crowd bets tickets); SPONSOR GIFTS (gifts mid-run, each with a condition); PHOTO MODE (pose the party, post to the show's feed for Fame).
  - **Zophie's lair** (`Arcade/DCCZophie.h/.cpp`, `ADCCZophieGameMode`): a hidden level of its own, not on any vote pad. For now the way in is the DM panel's Spawn tab ("Zophie's lair (takes everyone)", host only) or `DCC.Arcade Zophie`; Floor 2's secret door should call `DCCArcade::Travel(World, "Zophie")`. A webbed cellar with cocoons, giant yarn balls, scratching posts and her food bowl. Zophie (`ADCCEnemyCharacter_Zophie`) is the cave spider at 4x, lavender, wearing a cat's head, ears, glowing eyes, whiskers and a tail built from shapes on the spider's Head/Abdomen bones (`DCCKitty::Dress`). 2600 HP, level 12. Every 11 s a HAIRBALL winds up for 2.2 s on the boss bar and hits everyone within 9 m. At 66% and 33% a litter of three spiderkittens drops. Win: everyone present gets her kitten as a pet, a Gold loot box and 200 tickets, then back to the Safe Room after 30 s.
  - **Pets** (`Arcade/DCCPets.h/.cpp`): owned pets are profile stats (`Pets/<Id>`). Each arena tick (server, every 2 s) a crawler who owns Lil' Zophie gets her beside them in any game except the front door, the bench and the Five One show. She is a small ally on the follow code and comes back 30 s after going down. Not yet: a way to put a pet away, and more pets.
- **The Five One music video, and a crash in the show fixed (2026-12-03).** Rendered with the new `DCC.CaptureFrames <dir> <frames>` (run the game with `-benchmark -fps=30 -nosound`; every frame becomes a PNG, then it quits) and muxed with the song by ffmpeg: full quality at `D:\Builds\FiveOne\Boythrob_FiveOne_IfTheMountain.mp4`, the small copy in Drive's Trailers folder. Window capture (ffmpeg gdigrab) cannot read this renderer (error 8), so use the frame capture for any future video. **The bug:** `ADCCBoythrobShow` kept its screen materials and backdrop textures in `TObjectPtr`s without `UPROPERTY()`, so the garbage collector freed them and the show crashed about 79 s in (the second song section). Now `UPROPERTY()`; a full 230 s run completes.
  - Dev: `DCC.Warp <x> <y> <z> [yaw] [delay]` (arena-relative teleport) and `DCC.Zophie hurt <fraction> [delay]`.
- **Floor 2's lane duel (2026-12-04, built and seen in test runs).** `Arcade/DCCRiftDuel` on the DM panel's Spawn tab: one lane, best of three, against a second player or a bot drafted from Floor 1's survivors. Everyone plays the round at level 1 and levels fast; lane points rent epic-tier loaners at the kiosk by your base; the real level, scores and gear come back after, and the save is held all round (`bSaveHeld`), so nothing from the round is ever saved. Details in `Docs/floor-02-rift.md` 3c. Test runs: Zoe went from level 11 to 1, rented the Loss Prevention Riot Shotgun, a 2-1 duel forced with `DCC.RiftDuel win`, then back to level 11. A real game against the bot (farming, trading, the bot's tower rule) has not been played by hand. Also: `Stats->Level` now replicates (clients' HUDs read level 1 before). The test runs paid 150 tickets into Zoe's profile.
- **The Emperor's cut, the pet carrier, Shadow Kyle's own body (2026-12-04, built and seen in test runs).** `Content/Movies/Cutscenes/Elsewhere.mp4` plays full screen when the Boythrob show ends (or when everyone votes to skip the song), then everyone returns to the Safe Room; hold Space to skip it (`ADCCBoythrobShow::StartElsewhere`, staged loose via `DefaultGame.ini`, needs `AudioMixer`). Sound not checked by ear. Pet carrier: Tab > INVENTORY > Key items (under the crawler card); carried pets stay home (`DCCPets::IsCarried`, profile `PetCarried/<Id>`, `UDCCWalletComponent::Server_SetPetCarried`). A Shadow Kyle summon now wears `SK_ShadowKyle` (Zoe's Meshy denim-jacket model, rigged onto the shared skeleton) instead of a darkened Kyle. Not built: his low music when he casts. Test runs moved Zoe's profile XP 440 -> 715; Lil' Zophie was left out of the carrier.
- **Chat that reads the room, a long list of Zoe's fixes, and Hiss's suit quest (2026-12-04, evening).**
  - **Viewer chat:** `Arcade/DCCAudienceLines` holds big line pools for each moment, each mood (idle, approaching a boss, fighting it, a cast, nearly dead, won, lost, clutch, Zophie's soft room) and each game. `DCCAudience::Tick` reads the room and speeds the chat up from a trickle to a flood near and during a boss, with whole-chat waves.
    - Rule: an arena whose boss bar is the players' own (Siege's wall) must override `BossBarIsEnemy()`.
    - When chat floods, player messages are kept and the oldest chatter is dropped instead.
  - **NPC pockets:** a panel like a crawler's, with STEAL on each row.
  - **Casino wheel:** now a prize wheel. Free once every 10 minutes; it pays tickets or a loot box.
  - **Cage:** seats are one server rule (`TakesCageSeat`, so NPC riders count too), shown on a banner and as an in-world n/6 above the cage. Recruits are no longer thrown off.
  - **Mine NPCs:** canteen and crew lines say why they are down there.
  - **Hiss lines:** they queue and never overlap. During the Center fight only his boss lines play, and the hum is explained once per fight.
  - **Center:** the signs hang on a rock lintel over the hall mouth. The boss panel fades back after a few seconds, and the notice moved up off the crawler's face. The Resinator no longer heals: the molten heal is gone, and a wipe keeps its lost health (`CenterBossKept`). The old miner is now the Meshy skeleton (`/Game/DCC/Props/MinerSkeleton`), with dynamite out of his bag. His note is read with E, and a HUD prompt replaces the signs on posts. `MinerSkeletonYaw` sets which way he faces.
  - **Flare gun:** no longer lights the player.
  - **Aim mark:** the centre mark and "hold right mouse to aim" show only while aiming, and never over a menu.
  - **F.I.A.T.:**
    - The summon panel sizes itself to its text.
    - Every friend is now equally likely.
    - Variants are the rarity: Shadow 6% (Epic) and Shiny 3% (Legendary), both wearing middling gear (`DCCSummons::MediumGear`).
    - The ten-pull guarantees one variant.
  - **Looks:** a new cosmetic slot (`DCCCosmetics::Look`) swaps the whole body (`UDCCWalletComponent::ApplyLook`). The first look is your own Boythrob outfit, which is never sold. Hiss's "can I keep the suit?" now gives the quest **KEEP THE SUIT: reach Fame 25**, and `GrantSuitIfEarned` hands it over. To add a look, add a catalogue row with Price -1 and a case in `LookMesh`.
  - **Bodies:** dumped bodies land at your feet, not 180 units ahead (they fell off mountain ledges).
  - **Party frame:** other players and your own followers, each with a name, a thin HP bar and DOWN/OUT. It sits on the left edge and hides behind menus.
  - **Suggestion box:** gained "MAKE IT A ROGUELIKE" (8 options; the rows fit the screen).
  - **Testing:** `DCC.Hurt <n> [delay]` damages the local crawler.
  - **The death menu:** standing a downed crawler up went through `Heal`, which refuses at 0 HP. So three good death saves (and every friend revive) left the crawler "alive" at 0 HP: GAME OVER stayed on screen and menus treated them as dead. All three paths now use `UDCCStatsComponent::RaiseFromDown`. **Never use `Heal` to stand someone up.**
  - **Rival crawlers:**
    - Rivals have a class (`DCCBasicClasses::IndexOf` reads it from the look code) and learn its skills.
    - Rivals start at the party's level with a crawler's HP cushion (`ADCCArcadeClimb::ToughenRival`, `UDCCStatsComponent::bCrawlerToughness`).
    - In the Center, rivals run out of lava and away from a Resinator swing with a real move order (`ADCCEnemyCharacter::FleeToward`, `ADCCEnemyCharacter_RedGolem::IsWindingUp`).
  - **Spells reach 35% further:** applies to anything that costs mana (`DCCSkillReach::Base`). Throws and strikes are unchanged.
  - **Teleports are not falls:** `ADCCCharacterBase::TeleportTo` restarts the fall-damage peak, so a teleport down a shaft no longer deals fall damage.
  - **The miner skeleton:** turned to face the room (`MinerSkeletonYaw` -90).
- **Friend build 2026-12-04.1919 pushed to itch** (build #2598937; 132 MB patch). Has everything above.
  - **Achievements are for players only:** allies, rivals, summons and recruits no longer track achievements. Each one's first death was announcing Setback to everyone, and the Mountain has 19 rivals.
  - **Crash reports (`Session/DCCCrashReport`):** after a crash, the next launch shows a SEND CRASH REPORT panel on the main menu. It posts the log tail, the minidump, the build and the crawler to the Discord webhook in `DefaultGame.ini` `[DCC.CrashReport]`. Detection and the panel are tested; the first real send has not happened yet. Dev: `DCC.CrashSend`.
  - **Head gear:** the gear table lost its Mesh links for the five head placeholders in its Dec 3 save. `UDCCEquipmentComponent::FillPlaceholderMesh` now falls back to `Placeholders/SM_<ItemId>`. The bifocals sit on the side of Zoe's head and still need a bench grip.
  - **F.I.A.T. podiums** face the room. The **vote board** gets a cursor and closes with Escape.
  - **Packaging** ignores `-game` test windows (`package_game.ps1`).
- **Friend build 2026-12-04.2219 pushed to itch** (#2600206). Open: Scott's and Kyle's crashes on the pose bench and while loading (waiting on crash reports), Scott's nameplate showing his PC name, and his T-pose.
- **Friend build 2026-12-04.2352 pushed to itch** (#2600696, 129 MB patch):
  - **The loading / pose-bench / Shadow-summon crash:** sockets made at runtime on a cooked skeletal mesh must be `AddToRoot()`ed (`DCCBenchData`, `DCCRivalLook`), or a packaged game hits a GC fatal ("Disregard for GC object ... referencing SkeletalMeshSocket"). Friends who "dropped" tonight went silent exactly at level changes, which matches.
  - **Crash report send:** the webhook URL in `DefaultGame.ini` is quoted now. Unquoted, the ini reads `//` as a comment and the URL became `https:` (HTTP 0). `DCCCrashReport::Send` also falls back to the built-in URL.
  - **QUIT GAME and MAIN MENU** buttons in the Tab menu's action row (click twice to confirm).
  - **Athletics** is granted to everyone at Rank 1 on load and possess, so it shows under skills.
  - **Climbing and the grapple stopped rubber-banding:** while climbing, crawling a ledge or jet-flying (and for 1 s after), the host trusts the guest's position; a host-side move (`SnapTo`, climb dismount/stand syncs) calls `NoteHostMoved` so the guest takes it.
  - **Sideways climbers:** a climb that ended mid-crawl (stamina, a hit, an opening) left `bCrawling` set and the body tilted for good. `TickClimbTilt` clears the crawl once off the wall.
  - **Hiss's intro:** skip with ENTER (SPACE is jump); the host alone, or half the party, skips for everyone. `DCC.SkipIntro` for the host. Late loaders still join mid-intro.
- **2026-12-05, after the friend session: the first two-copy test** (`Tools/two_copy_test.py`, a headless host plus a guest on this PC). It found three bugs that only a guest sees:
  - **Every arena clock was each machine's own** (`ADCCArcadeArena::ServerTime` read the local world clock). A guest's cage ran 17 s ahead of the host's, so on CJ's screen it had left before he boarded. That's the "fell through the elevator". Intros and the eruption drifted the same way. It now reads the host's clock.
  - **The cage drops faster than a body falls**, and the host hitches as each mine level spawns its foes. A guest floated off, was corrected, and fell. The host now trusts anyone in the shaft while it moves, and each machine holds its own riders on the floor. Verified: the guest rides the whole drop within a few units of the floor.
  - **Summoned friends T-posed on guests:** monsters and allies had their tick switched off on guests, which also stopped their clips. The tick now stays on (the AI still runs only on the host). The same thing probably made guests' monsters slide in their idle pose.
  - Also unbuilt since 2352, all now in: the casino's floor pieces held by weak pointers (a guest crash leaving the Den); the Resinator only "defeated" by a real kill; the wheel's cooldown re-checked on every spin; dumped bodies arriving collapsed; the intro skip by the host alone or half the party, with a visible countdown; the version check moved to `PreLogin`, where it actually runs; the F.I.A.T. sign out of the ceiling; and the prize counter merged into equipment (another session).
  - Not fixed: a guest drops if their machine freezes for 60 s on a level change (a crash does the same thing). Zoe's real host builds the Mountain in about 1.6 s.
- **2026-12-05: one item system, and tickets are gone (NOT BUILT yet, friends were playing).** Zoe: "consolidate the prize counter and plain equipment ... make all of those items equipment pieces instead. Players will need a backpack, and pauldron spot, and a numbers skin spot", then "remove tickets. switch every ticket item to gold values instead."
  - **New equipment slots** (`EDCCEquipmentSlot`, appended after Trinket): Back, Pauldron, Numbers (damage-number skins), Aura, Outfit (the Boythrob look). The Character tab shows them as a third, smaller column. Every slot-name list in the HUD was extended (three of them would have read past their end).
  - **Prize Counter items are equipment.** The catalogue stays in `Arcade/DCCCosmetics` (its looks are basic shapes, which a DataTable row cannot hold); `UDCCEquipmentComponent::FindItem` falls back to `DCCCosmetics::ToEquipmentDef` for any id the table lacks. Buying puts the piece in the bag and on the body; WEAR / TAKE OFF at the counter equip and unequip like any gear. A hat and a helmet now share the Head slot on their own. The profile only keeps the receipt.
  - **The gameplay hooks did not change:** they still call `UDCCWalletComponent::WornIn(DCCCosmetics::Back)` etc., which now reads the equipment slot (a hand-dressed `Worn` list still wins, for NPCs, the bench and the dev skin preview). Gear bench grips keep their `Cosmetic.<Id>` keys.
  - **Saves:** `EnsureCounterPieces` runs once the crawler save is loaded (never while the lane duel holds it): every bought piece missing from this crawler's bag and body goes in the bag, and what the profile said was worn goes back on. Pieces sell for 0 gold, because the receipt would hand a sold one back.
  - **Tickets are gold.** `DCCProfile::GetTickets/AddTickets/SpendTickets` keep their names but move the live crawler's `Stats->Gold`; every game's payout and every price is now gold, one for one. The old ticket balance pours into gold on load (the player is told). The wallet's `Tickets` field mirrors gold every 2 s for the HUD. Every player-facing "tickets" string says gold (the counter's second balance box was removed). Recorded voice lines that say "tickets" were not re-recorded.
  - Owed: a Development Editor build with the editor closed (the enum change is reflection), then a play check: buy a hat, see it on the Character tab, take it off, check the Trail Backpack still eases a climb.
- **2026-12-05: trading between players, RuneScape style (built, two-copy tested).** Look at another player and press E, then choose *Trade with them*. They get a popup with TRADE / NO THANKS and a 30-second countdown. The window shows YOUR OFFER and THEIR OFFER side by side, your pack with an OFFER button per item, gold buttons (+10/+100/+1000/-100/ALL/NONE, never typed), ACCEPT and CANCEL TRADE. Only pack items trade: worn gear comes off first.
  - **Server-authoritative** (`Items/DCCPlayerTradeComponent`, a default subobject on every character, found with `UDCCPlayerTradeComponent::Of`). Any change by either side clears both accepts and bumps a deal revision. ACCEPT sends the revision the screen showed, so a swap made a moment before the click is refused ("the deal changed"). At completion everything is checked again: both alive, standing, near, controlled and loaded, neither on Rift loaner gear (`bSaveHeld`), every offered row still in the pack, the gold still there, both bags with room. Then both packs are replaced in one assignment, the gold moves, and both crawlers save through `DCCSave::Save`. A failed check clears the accepts and says why, and the window stays open.
  - **It cancels itself** when either player walks away (1.75x talk range), goes down, dies, loses their controller, or their pawn ends play (leaving, level change, crawler switch). Rate limits: `DCCIntegrity::Allow` on invites and on every change. A negative gold offer earns a strike.
  - **Closed a hole:** the NPC shop screen (`Server_Trade`) let one player buy another player's gear off their back without asking. It now refuses player targets, and the question list only offers the shop Trade to NPCs.
  - Panel: `UI/DCCHUD_PlayerTrade.cpp`. Dev test steps: `DCC.PTrade <invite|yes|no|offer N/Row|remove N|gold N|accept|cancel|give Row|giveothers Row|fund N>`.
  - **Tested** with `Tools/two_copy_test.py` (Zoe hosting, CJ as the guest): Zoe accepted, CJ changed his gold and both accepts cleared (the red "CJ now offers 5 gold. Both accepts cleared." on the guest's screen), both accepted again, and the swap went through (crossbow + 10 gold for nail gun + 5 gold), saved on both. The two test runs wrote both real profiles: net Zoe +65 gold, one Confetti Crossbow and two Nail Guns; CJ +95 gold and one Confetti Crossbow. Not yet seen: the invite popup on screen (the shots missed it), and the E-menu path clicked by a person.
- **2026-12-05 (afternoon)**: Players can play each other: **duels** (only the two can hurt each other, anywhere, floor of 1 HP, health restored) and **Look Away** (point/look, 3 s picks, slap), both from E on another player (`Characters/DCCChallengeComponent`, `UI/DCCHUD_Challenge.cpp`; `DCC.Challenge` to test). The Rift loaner kiosk is an inventory-style grid. **Guest climb speed fixed** (Kyle climbed at a third of the speed; see multiplayer-pitfalls §6). Main menu **PATCH NOTES** button with a red unread dot, read from `Content/DCC/Data/PatchNotes.json` (add an entry per push). **Fort Tiner torch rack** by the Trading Post (E takes one, two each, `ADCCArcadeClimb::TakeTorch`; `DCC.Mountain torch` stands you there). **Lucky Tuesday's levels are branching hallways now**: `AddBranches` grows a seeded maze of 4 m drifts on a 6 m grid from each level into every bit of rock that is free at that height (35 drifts, 7 camp galleries at the deepest dead ends). The upper two gates' 22 m block has no free rock beside the spiral, so they are unchanged; widening them is a design call. Damage skins verified working, solo and host-to-guest (`[DCC Skin]` verbose log). Not committed.
- **2026-12-05 (evening): the graphics overhaul starts at Fort Tiner and the mine, a knocked-teammate marker, the see-through mountain.**
  - **Pack meshes instead of code shapes, same gameplay geometry.** `ADCCArcadeArena::Flame(System, At, Scale)` is the new local Niagara helper (like `Light`, never on a dedicated server). Fort Tiner (`BuildFort`): log palisade (Forest `SM_beam_circular`, painted `MI_tree_bark`, heights waver), inside rails, log gate posts and a beam crossbeam, a real campfire with ElderboomVillage `NS_Fire_Medium_Smoke`, Elderboom's well with its roof, lantern posts, a real flag, the torch rack as a barrel of sticks with small flames. The rack moved just inside the gate (`TorchRackSpot`). Every `Prop` falls back to the old shape if its mesh is missing. Lucky Tuesday: `TimberSet` (posts plus a cap from the mine kit) for the mouth, every level, the gallery drifts and the Safe Room door; rails are the kit's wooden track pieces; the gallery fire is real fire.
  - **The "little campfire while climbing"** (Zoe asked) is a Fourteener ledge camp: two climbers within 4 m of each other on a ledge more than 4 m up, for 3 s, pitch one (+25 points, a checkpoint, double stamina regen within 4.5 m, at most 6). It was an orange glowing cone; it now draws a tent, a campfire, a flame and a flag. `DCC.Mountain camp` pitches one and stands you there.
  - **See-through mountain** (Zoe's screenshot at 10,072 ft): the climbing camera had its wall check switched off (2026-11-13, when every climb point was a solid 5 m box), so its 7.5 m arm sat inside the rock, and rock is invisible from inside. `TickClimbCamera` keeps `bDoCollisionTest` on now. Measured by `DCC.ClimbTest`'s `camRock` count (it was 1491 of 33693 frames). After the fix: `camRock` 345 of 18808 (the rest is the camera brushing past ledges). **The grey blocks** were the backdrop range's filler boxes (`FillRange`), plain grey cubes sitting inside the Viking-village `SM_mountain` shells, which are one-sided: from the climbing side you looked through the shell's back and saw the boxes. `FillRange` is gone; each range mesh is placed twice (yaw and yaw+180), so it is solid from both sides. Found with two new dev commands: `DCC.Unpainted [radius m] [delay]` lists static meshes still on BasicShapeMaterial/WorldGrid/default with size and colour, and `DCC.ScreenProbe [cols] [rows] [delay]` ray-casts a grid across the screen and logs which actor, mesh and material each point hits (`[DCC Probe]`). Rock tiling: `ADCCArcadeArena::PaintTiled(Actor, Material, PatchCm)` scales a material's `Tile` scalar to the block's size on a MID, so a 40 m wall does not wear one stretched 2x2 rock texture; the hollow walls, the cladding, the Fourteener's two core blocks and `DCCClimbStrands`' segments and shelves use it.
  - **Knocked-teammate marker** (Zoe: "CJ had trouble finding me after I was knocked"): `UI/DCCHUD_Knocked.cpp`. Every downed crawler on your side gets a pulsing red cross over the body, through walls at any distance, with name, metres and death-save pips, and "E: HELP THEM UP" inside interaction range. Off screen or behind you, it is an arrow on the screen's edge. Revive itself was already in: E on a downed teammate, *Help them up*, a 4 s channel, up at 35% health; NPC allies use the same channel. Two-copy test (Zoe hosting, CJ the guest): the marker draws on the guest's screen, and CJ revived Zoe. The first run, CJ's E missed: the cursor sweep hit a rock. `FindInteractionTargetUnderCursor` now falls back to the nearest downed, non-hostile character in `InteractionRange` when the sweep finds nobody. The marker anchors over the mesh's bounds, not the capsule (a downed body lies a metre or two away from it).
  - **Climb points are gone (Zoe: "I think those should probably be removed").** They were a per-round score, turned 1:1 into tickets (gold) at the end of the round. `ADCCArcadeClimb::AddPoints` now pays gold at once through `DCCProfile::AddTickets` and mirrors the balance to `Wallet->Tickets`; the HUD's gold toast folds small gains into one card. The PTS readout and the end-of-round `AwardTickets` are gone; `Points` is kept only for the best-round record. The mine bribe costs gold. Note: MaOre's recorded line `FT_MaOre_04` still says "points".
  - **Feed names:** about twenty feed lines name people with `GetActorNameOrLabel`, which in a game build is the code name ("BP_ThirdPersonCharacter_C_1 gets Zoe back on their feet"). `ADCCGameState::AddLogEntry` and `LogRoll` now swap any crawler's code name for the first line of their `DisplayName` (`WithCrawlerNames`), so new lines cannot bring it back.
  - **Testing notes:** the Den refuses damage (`DCCNoDamage`), so a knock test goes `DCC.GoTo Climb` first. `two_copy_test.py` takes `TC_TAG` for fresh log names when a stuck copy holds the old ones. `Tools/overhaul_shots.sh` takes `URL="?Mountain=1?NoIntro=1"` for Floor 1's mountain.
  - **Hats on forged bodies** (Zoe's screenshot: Old Gus's miner's helmet a hand's width over his hair). The 19 rival bodies and the Fort Tiner townsfolk have no sockets of their own; `DCCRivalLook::EnsureSockets` copies CJ's. The head socket kept CJ's offset from the head bone, and a forged body's head bone sits at a different height inside its head. `FitToCrown` now keeps CJ's offset from the CROWN instead (the top of the mesh's imported bounds, straight above the head bone) and CJ's facing (`[DCC Sockets]` in the log). Hats fitted on CJ then fit every forged body. **There is no pose bench for NPCs:** the bench's body list is the crawler roster (`Onboarding->CrawlerMeshes`). Its data is keyed by mesh path already, so adding forged bodies to the list is the way to nudge one by hand.
  - **The Safe Room's song is Chizz's "Freaks"** (`/Game/DCC/Audio/Freaks`, also the rover radio's), alone (Zoe: "my friends are tired of the other song"). The old playlist was really one song: Platinum Dust Mine, plus eight `MUS_Lobby_1..8` slots that were never imported.
  - **Red dots and the achievements button** (Zoe: "when you click open it just doesn't react"). The ACHIEVEMENTS page's button ran `ClaimAndOpenAllLootBoxes`, the old in-world reveal that lines boxes up in front of you, behind the full-screen menu. It now claims every pending reward and calls `OnOpenLootBoxes` (closes the menu, opens the loot box screen). Per-reward buttons say Claim. Red dots (`RedDot`, `UnclaimedRewards`, `SealedBoxes` in `DCCCharacterSheetWidget.cpp`) on the ACHIEVEMENTS tab while a reward waits and on the LOOT BOXES quick button while a box is sealed; the XP strip's `[Tab]` hint lists rewards and boxes with the same dot.
  - **New models and a polish list.** Zoe's nine new Meshy exports (CJ Take 1/2, Scott, Kyle, Zoe, Marcel, Vaughn, Voldemortgage, Supercan) are unrigged with full PBR, but 0.8-3 million triangles each. The plan for them, and the leftover systems Zoe wants gone (the Safe Room's old lobby doorway, a hole players fall out of), are in `Docs/polish-backlog.md` for a fresh session.
  - **Building with a stuck test copy:** a hung `-game` guest held the editor DLL and made UBT think Live Coding was on. `-NoHotReloadFromIDE` skips that check; a mapped DLL can be renamed (`.stale`) and relinked. Delete `Binaries/Win64/*.stale` and `*.stuck-old` after a reboot.
- **2026-12-05 (night): Voldemortgage's new body and paper halo, and the Supercan.** Zoe: "could we make his ring of floating papers around his head rotate slowly or work as a channel for his casting", and "The super can I would really like to be a celestial tier equipment that lets you fly, and gives you resistance to quite a bit of damage types".
  - **Slimming Meshy models:** `Tools/slim_glb.py` (Blender, headless) joins a `.glb`, decimates it to a triangle count, scales it to a height, puts the origin under its feet and writes a `.glb` that `Tools/import_glb_pbr.py` imports with every map. The Supercan went from 2.0 M triangles to 40k (48 cm tall).
  - **Voldemortgage** (`SourceArt/Voldemortgage2026`): `Tools/split_voldemortgage.py` separates the 755 loose parts, picks the 61 halo sheets (most of a part's vertices within 8 cm of the ring's plane and outside the skull), fits the ring's plane, and exports the body (150k triangles, from 2.9 M) and the halo turned level and centred on itself (12k), plus `halo.json` (where the halo sits and how it tilts, in actor space). Imported to `/Game/DCC/Characters/Voldemortgage/V2026`. In `ADCCEnemyCharacter_Voldemortgage` the body is a static mesh under `BodyRig` (he floats and never walks, so it needs no skeleton; the old skeletal mesh stays on the character, hidden). `HaloPivot` holds the model's tilt and the halo spins about it: 20°/s at rest; when a cast starts (`ADCCCharacterBase::OnCastFx`, called from `Multicast_PlayCast` on every machine) it whirls at 600°/s, lifts, widens and glows his eye-blue, with a Free_Spells burst inside it; through the Balloon Payment it winds up with the charge. On death he tips forward onto his face and the halo shrinks away. Rigging him for real (walks, attacks) is still open: the body is hundreds of loose pieces in an arms-down pose, so automatic weights onto the crawler skeleton would need a remesh or a Meshy auto-rig first.
  - **The Supercan** (`/Game/DCC/Equipment/Supercan`): a Celestial **Back** piece (`Tools/gen_loot_content.py`, 12% in a Celestial box), +2 CON +2 CHA, Resistant to Fire, Cold, Electric, Poison, Necrotic and Psychic (not Physical, Bludgeoning or Piercing). New row fields: `FDCCEquipmentDef::AlsoResists` (more types at the same `ResistanceLevel`) and `bGrantsFlight`. **Flight** is a belt slot (`EDCCBelt::Fly`, no new key): on, the crawler flies (`MOVE_Flying`, 9 m/s, Space rises, Ctrl sinks); off, or when it can no longer fly (the can comes off, downed, a wall grabbed, a car), it floats down at low gravity with no fall damage. `bGearFlying` replicates and every machine sets the movement mode from it; the host takes a guest's position while they fly or float, like the jetpack. `ADCCArcadeArena::AllowsFlight` is false in `ADCCArcadeClimb` (Fourteener, Lucky Tuesday, the Floor 1 mountain): flying up a mountain is not climbing it.
- **2026-12-05 (late): the polish backlog, first pass (`Docs/polish-backlog.md`).** Zoe: "do your best to polish and improve this project", plus three flicker reports and "the fort tiner shop could just be an npc sitting behind a bar".
  - **Leftovers.** The Safe Room's south wall is solid (the doorway to the old lobby let players fall out; `BuildOtherRoomDoor` now builds only in the old Den, as a frame against the wall). SEND ALLIES HOME shows only with allies out. The loot box station and the Tab menu's claim row open the loot box screen. Spoken-line text that said tickets or points says gold (`SourceArt/Voice/NPC/*.json`, `DCCFortTinerLines.inl`); **takes to re-record in the Voice Studio: `VO_CL_Greet_03`, `VO_CL_Pitch_05`, `VO_CL_Quip_06`** (recordings kept).
  - **Ma Ore's bar.** `ADCCArcadeClimb::TradingPostBar()` places a saloon bar in front of the Trading Post; Ma Ore stands behind it and E -> Shop opens the counter on the TRADING POST tab. The gold pad and its trigger are gone (`bWasOnTradingPad` in `DCCArcadeGames.h` is now unused: remove it in the next header batch).
  - **The torch.** In the hand it is a stretched timber with a small Niagara flame (`UDCCEquipmentComponent`, `SlotExtras`). Its table row is patched (19:11, after the other session's table rewrite): `Tools/patch_torch_row.py` (export to JSON, change one row, fill back, save only if every other row is unchanged) set the name "Torch", a new description, and `SM_Wall_Torch1` as the mesh it lies on the floor as. The first run's save failed because a stuck `-game` copy held `DT_DCCEquipment.uasset` open (`LogSavePackage: Failed to move ... to temp directory`; the script now checks the save's answer). On the pose bench the first nudge shows the raw timber full size until the bench scale brings it down; Zoe sized it to 0.24 and likes it, so that stays. `Docs/DT_DCCEquipment.csv` already has the new row. Hand lights are soft now (`SetSourceRadius(14)`, `SetSpecularScale(0.15)`): a hand light beside a glossy wall drew a hard white spot in the wall that moved with the hand, which is the best match for Zoe's "light embedded in the wall that flickers".
  - **Flicker (two things built in one place).** `DCC.ZFight [radius m] [delay]` lists pairs of boxes whose same-facing sides share a plane, and signs buried in another mesh's box. Most `Z-` hits at floor height are hidden undersides; read the big `X`/`Y`/`Z+` ones. Found and fixed: Casino Cascade's side walls, ceiling, floor and carpet each ran a metre or more into the Safe Room's (`ADCCCasinoCascade::Dress`; different materials in one plane, floor to ceiling in the east corners); the trail from the rock ran on to Fort Tiner's campfire at the same height as the yard's soil tiles (it stops at the yard now); cabin names hung inside the roofs (each has a signpost at a front corner, measured from the model with `FortTinerArt::CabinReach`); mine rubble was sized by height only and filled the drift (`DCCMountainMineDressing.cpp` fits it on every side). Also found by it: the Prize Counter's and Chop Shop's back walls, pegboard and wrenches were inside the south wall and never seen, and three casino rugs lay under the carpet.
  - **Gate Run's gate** drew the engine's grey test grid inside the ring: `SM_portal_FX` ships with no material (the pack's Blueprint sets it). `DrawPortal` paints it with `MI_portal`. The Safe Room's two doors use the same ring now instead of plain blocks (`Door` lambda in `ADCCArcadeLobby::BuildLocal`).
  - **The friend build was missing art.** The cooker cannot see an asset the code loads from a `"/Game/..."` string. `Tools/check_cook_paths.py` lists every such path that no `DirectoriesToAlwaysCook` folder covers; **68 of 82 flagged folders had nothing in the last package** (spell effects, the mine's rocks, Gate Run's theme kits, the new bar), so friends saw fallback shapes. `--fix` added 65 leaf folders to `Config/DefaultGame.ini`. Not added, Zoe's call: the set maps DCCSets streams (a map brings its whole pack): Tower defense's Power Plant (about 890 MB) and the Snick tape's Elderboom. Also fixed a mistyped prop path in Repo Rally's yard. `M_FiveOneLogo`/`T_FiveOneLogo` (the Boythrob show) are named in code but were never imported.
  - **New bodies: the chain, and CJ.** For an unrigged T-pose Meshy `.glb`: `decimate_glb.py` -> `Tools/newbody_view.sh <Name> <height> [--centre span] [--crotch 0.45]` (fits joints, renders a check picture) -> `Tools/newbody_chain.sh <Name> <height>` (rig, `HEAD_Z=` head weights for caps and hair, arm weights, unify onto CJ's rig, repose, clip preview sheet) -> `Tools/newbody_import.sh <Name>` (three commandlets: mesh on the shared skeleton, PBR materials, tidy). CJ Take 2 is `/Game/DCC/Characters/New/CJ/SK_CJ_New`; `SK_HockeyWings` is untouched and `CrawlerMeshes` still points at it until Zoe says yes. **Two lessons:** (1) the game plays `Shared/AnimsFixed/...`; `Shared/Anims/...` are the un-fixed clips that twist hips and spine (the first before/after picture used them and looked like the BuffMinion bug). (2) Keep hip joints near the middle (about 4.5 cm out, knees about 11 cm), as CJ's own rig has them; hip joints at the middle of each leg make the idle a wide squat even though every bone rotation matches. Compare in game with `DCC.BodyCompare [delay] [old] [new] [view] [turn]` on the Mountain (the pose bench's camera fights it). Gear sockets on a new body come from `DCCRivalLook::EnsureGearSockets`, now called in `ApplyCrawlerLook`.
  - **Damage skins (Zoe asked what they do):** every HP change spawns a number over whoever was hit, on every machine; when a player dealt it, the number is redrawn in that player's worn Numbers skin for everyone (`NoteDamageDealtTo` -> `Multicast_DamageNumber` -> `ApplyStyle`). All player damage paths call it (attacks, weapons and explosions, skills, thrown things, Siege). Damage a crawler takes is red whoever wears what.
  - **Test runs** played as Zoe on the Mountain, in the mine and in the Safe Room: the mine tour fought monsters, so her crawler gained about 76 XP and a little gold.
  - **Knocked-teammate marker** (backlog section 4): its lift over the body is 12 cm close up and 45 cm from 15 m (`UI/DCCHUD_Knocked.cpp`); it was a fixed 45 cm and floated high over a body at the camera's feet. Built, not yet seen in a knock test.
  - **Still open:** Zoe's verdict on the new CJ, then Scott, Kyle, Zoe, Marcel and Vaughn through the same chain; the Power Plant map in the cook; the graphics pass on the summit and the Safe Room's food station, suggestion box and tubes; backlog section 4.

### 2026-12-05 (night, later): Voldemortgage checked in game, and the Supercan in the tables

- **His body faced sideways.** The glTF import keeps Blender's X and flips its Y, so the model faces the mesh's +Y. `BodyYaw` is
  now -90 (`DCCEnemyCharacter_Voldemortgage.cpp`). Checked from the front, side and back in the Den.
- **Older bug, fixed:** every hit's stagger is a `LaunchCharacter`, which switches a character to falling. He has zero gravity
  (his float), so he never landed and drifted off into the sky (5 m up after a few of Lil' Zophie's bites). `KeepHover` puts
  him back into flying at once and eases him back to the height he first ticked at. This would have broken the Diving Pool fight.
- The halo has a faint rest glow (600 cd) so the papers read in a dark room; casting adds up to 8000.
- **New dev command, `DCC.LookAt <Class> [distance] [angle] [height] [delay]`:** a still camera on the first actor of a class,
  wherever it spawned (0 = its front, 90 = its right, 180 = its back). `DCC.LookAt off` returns to the player.
- **The Supercan is in the tables** (headless patch, 2026-12-05 19:06): `DT_DCCEquipment` 131 rows, Celestial box 14 entries.
  In game: equipping shows the six resistances and "Lets you fly (belt slot)"; Fly is the next free belt slot (6 on Zoe's
  belt) and toggles on and off. Not yet checked: rising with Space, the glide down from height, and how the can sits on the
  back (`spine_03Socket`; nudge it on the pose bench if it is off).
- A test copy of the game that has crashed can keep the DataTables open after its window is gone (pid 19032 held them for
  hours with one thread left). Any running `-game` copy holds them too. Run table patches with no game copy open, and check
  that the `.uasset` dates changed.


### 2026-12-05 (night, latest): the party's new bodies

- **Five crawlers wear the new Meshy bodies** (Zoe compared CJ and Vaughn and asked for the rest): `CrawlerMeshes` in
  `DCCOnboardingComponent.cpp` points at `/Game/DCC/Characters/New/<Name>/SK_<Name>_New`. **Zoe keeps `SK_Zoe_Rebound`:**
  after seeing the before/after she called hers a downgrade. Its hair came out as flat chunks over her face; her source
  model is far heavier than the men's (170 MB) and the 80k-triangle reduction is the likely cause. `SK_Zoe_New` is still
  imported (with the dress and ankle fixes below) if she wants another try at a higher triangle budget. Rivals and the crowd keep the old
  bodies (`DCCRivalLook`, `DCCCrowdCrawler`), so no stranger wears a party member's face. The old lines are in the comment there.
- Heights as imported: 1.8 m for the men, 1.7 m for Zoe. The body is not rescaled in code, so a different height means
  re-running the chain with another `<height>`. New Vaughn is about 15 cm taller than the old one.
- **Two rigging fixes, both in the chain now:**
  - `Tools/skirt_weights.py` (`SKIRT="<hem z> <waist z>"`): a dress hangs from the hips and thighs, never the shins. Automatic
    and envelope weights gave Zoe's skirt a share of both shins, and every step pulled long flat sheets between her legs.
    Zoe's run: `REWEIGHT=1 LEGS_Z=0.30 SKIRT="0.30 0.95" HEAD_Z=1.52 bash Tools/newbody_chain.sh Zoe 1.7`.
  - `Tools/split_legs.py`: a vert with no weight on its own leg now goes to the nearest bone of that leg, not the thigh. Scott's
    heels were pinned to his thigh and stretched across the floor. Scott's run: `LEGS_Z=0.78 HEAD_Z=1.60 ... Scott 1.8`.
  - Kyle and Marcel needed nothing extra (`HEAD_Z=1.60`).
  - A quick check for stretching before importing: pose the legs in Blender and count edges that grow more than 5x (the
    preview sheet shows it too, but the count says which bones are at fault).
- Zoe's wraith-eyes socket nudge was copied to her new body's key in `DCCBench.json`. Re-place it on the pose bench if it is off.
- The torch's table row is patched (see the polish entry above).
- **Local 3D generator test list:** `Docs/generator-test-list.md`. The 13 equipment rows with no mesh at all (hats,
  bifocals, headset, crown, halo, miner's helmet, canary cage, fang necklace, respirator, heartstone, title belt, and two
  clothing rows), the Boombox (still a kitchen appliance) and the Fourteener raptors (code shapes), each with a size and a
  prompt. The same doc has Grok prompts for drawn damage-skin digits (5x2 grid, flat magenta background, five themes).

### 2026-12-05 (late night): picture damage numbers, and every pack map toured

- **Picture damage skins.** Zoe made five digit sheets in Grok (Ore Vein, Final Notice, Sponsor Gold, Mile High, Neon Mile).
  `Tools/cut_damage_digits.py <Theme> --rim R,G,B [--erode N]` cuts a 5x2 sheet on any flat background, takes the
  background back out of the edge pixels, and bakes a soft glowing rim on so dark digits read on dark caves.
  `Tools/import_damage_digits.py <Theme>` (commandlet) imports them as UI textures under `/Game/DCC/UI/DamageDigits/`.
  A skin is one line in `UI/DCCDamageSkins.cpp` with `Digits` and an `EEntrance`. The HUD draws them
  (`ADCCFloatingText::DrawSprites`, called first in `DrawHUDContents`), so text skins and the plain number are untouched.
- **Entrances** (Zoe asked for "some slight effect when they show up"): lava pulse and embers, a tilted stamp that shakes and
  throws dust, a gold sparkle, a neon flicker-on and buzz, a frost flash with snow. Drawn from four white pictures the game
  tints (`T_DamageBurst/Glow/Ring/Sparkle`).
- **Crits** now travel: `NoteDamageDealtTo(..., bCrit)` -> `Multicast_DamageNumber(Amount, Dealer, bCrit)`, set from the
  attack roll's natural 20 (skills and thrown hits pass no crit yet). A crit is 1.45x, on a turning burst in the skin's colour;
  a text crit gets a bright glow and a "!".
- The five are new prize-counter skins (450-500 tickets). The old text skins (Gold Standard, Frostbite, Neon Mile, Past Due)
  are still sold; two now share the name Neon Mile. Ask Zoe whether the old ones should become the picture versions.
- Dev: `dcc.DamageSkinPreview <SkinId>` draws everyone's numbers in a skin without touching a profile;
  `DCC.DamageTest [rounds] [delay] [SkinId]` puts three numbers (middle one a crit) ahead of you; `DCC.Slomo <scale> [delay]`
  slows the game clock so screenshots catch the entrances. Picture: `Docs/shots/damage_skins_before_after.png`.
- **All 50 remaining pack sample maps toured** and written up in `Docs/kits.md` ("Every other pack map"), with a video,
  `Saved/TestShots/map_tour_2026-12-05.mp4`. Best picks per game are at the top of that section. Not done: aliases in
  `DCCSets.cpp`, and the cook entry for any map a game starts loading.

### 2026-12-06: damage numbers above the head; ranges re-checked
- Picture damage numbers rest on their bottom edge at the old spot (30 cm over the head) instead of being centred on it, lifted further for a crit's burst (`ADCCFloatingText::DrawSprites`, `Lift`). Zoe: they must not cover faces. Seen on a Claim Jumper and a Bloated Prospector (`hit_heads`). Text numbers unchanged.
- New dev commands: `DCC.HitTest [rounds] [delay] [SkinId]` (numbers over everyone within 20 m, no damage; pair with `DCC.LineUp`) and `DCC.Turn <yaw> [pitch] [delay]` (point the view for screenshots; it does not turn the view at a ledge camp).
- Fourteener background ranges re-checked from Fort Tiner and High Camp (`fort_ranges`, `camp_probe`): no grey filler, ranges hit as `SM_mountain`/`MI_landscape_far` from the climbing side. Still odd from High Camp: the near ranges look like floating islands, their undersides and one side ending in straight edges against a pale haze.
- Picture numbers hide like the text did (`DrawSprites`, `SeenAlpha`, `HitActor`): a Visibility trace from the camera to the number's spot, skipping pawns, hides it behind walls; your own body's screen box over the number fades it to 0.22. Zoe's screenshot: a Dead Miner's number drew over her back. Seen in `hit_heads2`.
- **Floating ranges fixed.** The meadow is 220 x 170 m and the ranges stand 200-300 m out on nothing, so from High Camp their cut bases floated in haze. `BuildMountain` now lays a valley floor (four blocks round the meadow, top at -50, out to 4 km; at 750 m its edge drew a hard green horizon) and sinks each range 15 m. The ring leaves the meadow's footprint alone, so nothing under the peak (cavern at -60 m, the mine) is crossed. Seen from the High Camp ledge (`ranges_ledge`, `ranges_wide`). `DCC.Turn` does not turn the view at a ledge camp or after the summit; use `DCC.Tp x y z yaw`. Teleporting onto the summit ends the round and pays (+100 gold to Zoe's profile once, 2026-12-06).

### 2026-12-06: F2 tidy, Fort Tiner skip, hold for rejoin; the gate tested with real keys
- **Real-keys tests.** `Tools/gate_skip_test.py <1|2> <out> [host|guest|both]` plays the Safe Room's gold door and Hiss's intro with real Windows key presses (W to walk, ENTER held to skip, W again to prove control), one setup console command (`DCC.TpAll`, new: the host stands every player at an arena-relative point). It measures how much each window's picture changes while its player holds W, against the untouched window. `Tools/hold_test.py` kills the guest's copy, holds, relaunches it, resumes and walks. Both take focus: game windows pop to the front.
- **Found by it: the gold door ignored the ring.** The gate stands 540 past the pad's middle and only +/-400 counted, so walking INTO the glowing ring (what a player does) did nothing. `TickDungeonDoor` now counts -400..+760 along the door (same for CONTINUE THE CRAWL).
- Results: 1 player (host skips) and 2 players (guest CJ skips; his vote alone ends it at 2 players) both reached the Mountain, skipped, got FLOOR ONE and walked afterwards (walker 18-31 vs untouched 3). A second copy on this PC spends 20+ s on "Preparing Shaders" first, so its skip came late; a real PC with a warm cache should not.
- **F2 tidied** (`UI/DCCSessionMenuWidget`): status, WHO'S HERE, HOST/INVITE/JOIN, HOST TOOLS, YOU ARE / password, message, ways out. "Start the run" (old `ADCCTaleFloor::EnterEveryone`) is gone; **Fort Tiner (skip the intro)** (two clicks) is `DCCArcade::Travel("FortTiner")` = Mountain + `?NoIntro` (no FLOOR ONE window on that path).
- **Hold for a rejoin** (`Session/DCCHold`): the engine pause with an unpause check only `DCCHold::Resume` satisfies. `ADCCGameMode::Logout` records who dropped; F2 lists not back / back; the HUD draws GAME HELD (host: who it waits on). F2 is bound with `bExecuteWhenPaused`. World timers stop while held, so a rejoiner's delayed setup runs at Resume. Dev: `DCC.Hold`, `DCC.Resume` (use `DCC.Later n DCC.Resume`: `After` timers do not run while paused). Tested: frozen (0.01 change over 3 s), F2 opens while held, CJ rejoined during the hold and walked after Resume.
- Test runs played as Zoe and CJ (their real profiles); the Mountain runs started fresh crawls, so a saved CONTINUE crawl was cleared.
- **Guide card fixed** (`DrawNewPlayerGuide`, Zoe's screenshot): the NEW n/3 card was a fixed 340 px with unscaled text, so "Press Tab, then click LOOT BOXES..." ran off it. Now sized to its text, wrapped at a third of the screen, scaled with the screen height (`guide_card`, as CJ).
- A second hold run (`hold_rejoin2`) proved nothing: the relaunched guest hung in engine startup (Zen DDC utility "aborting") and never reached the network. The first run (`hold_rejoin`) is the evidence. Not seen yet: a rejoiner's own screen while held.

### 2026-12-06: build announcements on the friends' Discord
- `Tools/announce_discord.py <stamp>` posts "build X is on itch" plus every patch note newer than `Tools/discord_last_note.txt` (one embed per note, oldest first, packed under Discord's 6000-character limit, as "The System"). `publish_itch.ps1` runs it after a good push (`-NoAnnounce` skips it); a failed post never fails the push. `--dry-run` prints the posts.
- The webhook URL is `Tools/discord_webhook.txt`, gitignored (anyone with it can post). Seeded `discord_last_note.txt` at `2026-12-05a`, the last note already in the live build 2026-12-05.0346.
- Role ping (Zoe: "like @crawlers, so people can subscribe"): put the role's ID in `Tools/discord_role.txt`; only the first post pings it, and `allowed_mentions` allows only that role. Webhooks cannot make roles or hand them out, so the server makes the role and members pick it up (Onboarding / a roles bot).
- **Friend build 2026-12-06.1522 pushed to itch** (#2620113; 1.6 GB patch, mostly the party's new bodies). Has everything above up to the F2 tidy, the hold and the door ring. Announced on Discord (2 posts, @crawlers).

### 2026-12-06: the Playground, and the Chop Shop closed
- **The Playground** (`/Game/DCC/Playground/Lvl_Playground`, Zoe: "a place where I can view a lot of our assets out and build something from them"). A plain level, not World Partition, so `DCCSets` could load a room built there into a game.
  - Build Pad at the origin (40 m grid, Player Start). Gallery to the east (`Tools/build_playground.py`): all 2,367 catalogued meshes from `SourceArt/Kits`, each labelled with its name, sorted by role, one Outliner folder per pack (`Gallery/<Pack>`); packs side by side in a grid about 830 x 520 m; the 8 landscape pieces wider than 60 m in their own row at the far end. Rebuilding replaces only the `Gallery` folder.
  - Places to the west (`Tools/bake_place.py`): `grab(name, radius_m, centre)` while playing copies every mesh, light, effect and sign within the radius to `Saved/Playground/<name>.json` (dynamic colours as parent + values, passing monsters and allies left out); `place(name)` builds them in `Places/<name>` on a grid floor, colours as saved instances in `/Game/DCC/Playground/Baked/<name>`. Each label ends with its game-world spot ("@ x y z"). Fort Tiner is baked (722 things, centred on its four townsfolk).
  - First bake lost every thin slab (the fort's soil tiles): scales were rounded to 0.1. Keep scales at 5 decimals.
  - The first open of the gallery makes the editor build distance fields for every mesh (a few minutes, once; cached after).
- **`Tools/py_bridge.py` / `Tools/py_run.py`**: full editor Python from outside (see CLAUDE.md). `-ExecutePythonScript` quits the editor when its script ends; use `-ExecCmds=... py D:/Tools/dcd_py_bridge.py`.
- **Chop Shop closed** (Zoe: no Repo Rally for a while): `DCCChopShop::bShopOpen = false` hides the Safe Room's garage bay and cyan pad, and the counter's CHOP SHOP tab. Profiles keep scrap and truck levels. The grapple upgrade is on the Trading Post tab, unaffected. Needs a Development Editor build (editor closed).
- **Crashes, for the record:** the pose-bench / level-change crashes were the runtime-socket GC fatal (Zoe's own itch logs, Dec 5 04:21 and 04:49, both on build 12-04.2219, both on `SK_Vaughn_Rebound`'s sockets), fixed in 12-04.2352. No crash on this PC since. Friends' reports go to the crash webhook's channel, which Claude cannot read.

### 2026-12-06: the Training Grounds
Zoe: players are "thrown into combat / climbing / everything when there are such high stakes"; a training ground with a level-5 cap, a
"caution, level 5 suggested" warning on the World Dungeon door, and "there's gotta be a high score board".
- `Arcade/DCCTraining.h/.cpp`, `ADCCTrainingGrounds`: a closed hall (58 x 55 m, 18 m ceiling) south of the Safe Room, through a doorway cut
  in the south wall where the Chop Shop stood (`DoorX`). Spawned by the Safe Room's `ServerBegin` (not the old voting Den); it builds its
  own hall on every machine with the lobby's building blocks (a friend of `ADCCArcadeArena`, like the casino).
- Four stations, each with a live line on its sign: OBSTACLE RUN (U lane, hurdles, zigzag, lava floor with stepping stones, vault walls;
  START/FINISH mats, a checkpoint at the far end), CLIMBING WALL (14 m to a bell; the green mat selects Climbing locally), DUMMY LINE
  (Stress Test's `ADCCAuditConstruct` x3; damage in 20 s via `OnAnyDamageLanded`), SPARRING PIT (3 waves of `ADCCTrainingIntern`, no
  loot; the runner has `HitPointFloor = 1` and the bout ends at 1 HP; one bout at a time; anyone else in the pit marks it assisted, off the board).
- Damage is on only in the dummy line and the pit (`ADCCArcadeLobby::IsHarmlessAt`); the health bar shows inside the hall (`ShowsHealth`).
- Records in the profile: `Training.FastestRun/FastestClimb/BestDummy/FastestPit` (the Fastest/Best prefixes merge right across PCs),
  `Training.Done*` checkmarks. The HIGH SCORES board (north wall) is the top 3 over every profile on the host, plus who finished all four.
- XP: 300 for a station's first finish, 40 after, and the interns' kill XP, all through `GiveTrainingXp`, which stops at level 5.
  All four done: 100 gold once.
- The World Dungeon door's sign says level 5 is suggested; standing on it adds a status line naming who is under 5 and untrained. Never blocks.
- Mine monsters still scale to the party's level, so "level 5 suggested" is advice about gear, skills and practice more than raw numbers.
  If the warning should bite, a floor on foe level (say 3) would do it.
- Tested as `?Crawler=TestBot` (saves deleted after): every station finishes, records and refreshes the board; the pit spawns and fights.
  The climb mat's Climbing is taken back when you leave the climbing corner (`bGaveClimbing`).
- **Cap moved to 8 the same day (Zoe).** The party's real saves (the itch install's `Saved/SaveGames`, not the project's,
  which only the editor and test runs use) were Zoe 10, CJ 7, Kyle/Marcel/Scott/Vaughn 6, so a cap of 5 paid nobody and the
  door never warned. LevelCap is 8 and the door says "level 8 suggested". XP is now a share of the crawler's current level
  (first finish 1/2, repeats 1/20) instead of a flat 300/40, which was nothing at level 6. A new crawler still starts at
  level 5 (the player Blueprint's Level; no C++ sets it).

### 2026-12-07: skins, the QUESTS tab, twinkles, belt drag, the Supercan, the molten roar
Zoe's long request after the fix list (skins out of the shop, a skin viewer, skin effects, fame sources, the Supercan as a
boss, a flapping cape, a heal delay, belt drag, the boss's cut). Built and tested in `-game` runs (editor closed throughout).
- **Skins** (`DCCCosmetics::Skins()`): Boythrob (Fame 25), Ken Scott (Fame 10, +2 CHA), Pirate Scott (beat the Resinator),
  Lava Scott (lava after the boss, or the hidden boss once #8 exists; immune to lava/fire), Supercan Vaughn (Fly on the belt,
  six resistances, -6 CHA). Bodies: `/Game/DCC/Characters/New/{ScottKen,ScottLava,ScottPirate,VaughnSupercan}` via the
  newbody chain. New chain tools: `far_weights.py` (`FAR=`, drops weights from bones far from a vert: Ken's loose spikes) and
  `cut_midline.py` (`MIDLINE=`, cuts faces bridging the legs below a height: the Pirate's boots).
- **SKINS page** (Tab menu, `UI/DCCHUD_Skins.inl`, sheet page 13): owned skins in the photo booth (`ADCCPortraitStage::ShowMesh`,
  full body, turning), WEAR / TAKE OFF, hints for the rest. The red dot (tab and row) is a client-local seen list
  (`DCCCosmetics::SkinSeen/MarkSkinSeen`, GameUserSettings section `DCC.SkinsSeen`).
- **QUESTS page** (`UI/DCCHUD_Quests.inl`, page 14): the arena's status lines, Hiss's Fame bar, bounties with CLAIM
  (`Server_ClaimBounty`; rewards are gold), skins to earn, the Supercan challenge. Red dot = unclaimed bounties.
- **Twinkles** (`UI/DCCHUD_Twinkles.inl`): herbs (`ADCCArcadeClimb::GetUnpickedHerbs`), gear on the ground, unlooted supply
  chests, loot containers with loot, bodies with loot; within 30 m and in front of the camera; gathered twice a second.
- **Belt drag** (Inventory page, `SDCCBeltCell`/`FDCCBeltDrag` in `DCCCharacterSheetWidget.cpp`): pins are `Key|Slot` in
  `UDCCSkillComponent::BeltPins`; key from `ADCCCharacterBase::BeltPinKey` (a skill id, or `#Kind[:Item]`); slot -1 = off the
  belt, 0 = unpin. `Server_SetBeltKey`. The nine slots wrap onto two rows when the panel is narrow.
- **The Supercan** (`Arcade/DCCSupercanFight`): profile `Supercan.Earned` shows the can; E opens the fight; players floored at
  1 HP; win at his 1 HP: Vaughn gets the skin, everyone sees `Movies/Cutscenes/SupercanWin.mp4` (`Client_PlayMovie`), 150 gold.
- **Cape:** `Tools/make_cape_material.py` (commandlet) makes `M_GLTF_DCC_Cape` (World Position Offset from PreSkinnedPosition,
  masked to the hem behind the body) and re-parents the Supercan's material instance. Re-run after re-importing him.
- **Heal delay** 5 s since last hurt (`UDCCRuleset::GetRegenDelaySeconds`). **Fame** from boombox music and sprays nearby,
  emotes on a cooldown, a boss emote resets it (`DCCAudience`).
- **The molten roar tore his chest** (filmed in slow motion from several angles with bloom off: his face sits low in the
  chest, so the spine bend and the thrown-back head stretched it open; Blender `pose_check.py` on `SK_Molten.fbx` showed the
  same). Molten now rears and twists from the **Hips** with the UpLegs turned back (feet stay down), the spine and head barely
  bend; the overhead throw takes 1/5 at the shoulder and goes to ~120 deg, not 150. The amethyst form is unchanged.
- Dev: `DCC.GrantSkin <Id> [wear] [delay]`, `DCC.Supercan earn|start|win [delay]`, `DCC.Film [off] [delay]` (unkillable crawler,
  trailer HUD). For boss filming: `r.BloomQuality 0`, `DCC.Slomo`, `DCC.LookAt DCCEnemyCharacter_Resinator <dist> <angle> <height>`.
- Not done: the loot wishlist awaits approval. (#8 and #26 were done later the same day; see below.)
- **The Training Grounds video** (`Arcade/DCCTrainingTrailer`, `DCC.TrainingTrailer [capture <dir> | <start s>]` in the Safe
  Room): Hiss walks from his desk into the hall and narrates the range (Neon Mile and Ore Vein numbers), the wall race, three
  Scotts in the pit, and CJ in Boythrob on the obstacle run with the boombox. Stand-ins only, nothing saved. Render with
  `python Tools/make_trailer.py --training` (voice from `Tools/make_training_trailer_vo.py`, beat from the Boythrob song,
  ends on the title card and the Supercan warning). A dealer that is not a player can wear a damage skin through
  `ADCCFloatingText::ForcedSkins`; trailer mode now draws picture-skin numbers too.
- **#8, the hidden boss** (Zoe: "hidden in any part of the far mountains ... hidden but findable if they explored", and "the
  original version of the resinator that you had made, before he had his new models. He was like a handsome golem"):
  `Arcade/DCCMountainGrotto.cpp`. A rocky outcrop with a cave mouth at the foot of the west range (local -17000, 1800),
  straight behind the peak from Fort Tiner, so it is never in view from the town or the trail. Inside: a short tunnel and
  "THE PILOT" set (dark set resin with a glowing seam, studio benches, two set lights, white key lights). The Resinator as
  first cast, `ADCCEnemyCharacter_PilotResinator`: `ADCCEnemyCharacter_RedGolem` with `bClassicBody` (the 2026-11-29 shapes
  body at 2.4x with the hard hat and platinum, never the Meshy or rigged models, his old amethyst-phase theme within 30 m),
  fighting as a golem (wanders a little, heavy swing, thrown rock) plus his old hum, run by `TickGrottoHum`: warning, then a
  ring that hurts 3% a half second, cracked by taking 12% of his health during it. He wakes the first time a crawler is 7 m
  into the tunnel (Hiss announces it); 1500 + 450 per player hit points; the boss panel shows only to those inside
  (`InGrotto`). Beat him: 500 gold and a Gold loot box for everyone standing within 60 m, and Scott's Lava skin. Once per
  run. Dev: `DCC.Mountain grottokill`. The Center's golem lists skip him (`bClassicBody`). Tested: wakes, panel, hum bar,
  payout, pictures. (A first cut used Lord Voldemortgage; Zoe meant this one.)
- **#26:** the two STAIRS DOWN boards over the hatch in the middle of the Resinator's cavern are gone.

### 2026-12-07: the 32-item fix list (Zoe, the night of the 6th), logged after the fact
Built, tested and pushed in build 2026-12-07.1053 but not logged at the time; this is the record. Patch notes: `2026-12-07d`.
- **Menus:** Esc menu (`UI/DCCPauseMenuWidget`, "BREAK ROOM": Resume, Character Sheet, Settings, Patch Notes, Leave, Close Game; only
  when nothing else is open). Friendly-fire prompt: X, Esc and "don't ask again" fixed. Achievements: waiting rewards clickable, show
  their pay, claim summary. Fort Tiner's counter: TROPHIES + TRADING POST tabs, gold only, trophy blanks with hints; Cillinan's SELL
  tab (equipped gear can't be sold); trade GIVE button (`DCCPlayerTradeComponent` "give").
- **Combat:** damage waits for the clip's strike (timing table in `DCCAttackStyle`, `LandAttack`); power attack (hold, charge meter,
  `Server_PowerAttack`); shield block (`bIsBlocking`, hold RMB with a shield, 0.45 speed, no swings). Sprint is a toggle. Camera rises
  over the head when squeezed by a wall.
- **Mountain:** loading card before the intro (ready handshake); Hiss's nods damped, camera glances (shared helper, intro + Safe Room);
  the studio set hidden outside the intro (it was the "floating object"); far ranges' sky streaks; lava sides wear the glowing texture;
  quest banner below the eruption alert; `DCC.MineExposure` 0.4 (caves dark again); mine pickaxe leans on the wall; cage-stop queue
  (one circle per rival, persuade or 250 gold for the front of the line, sign on the gate, numbered cage spots); Fort Tiner torch rack
  (one sign, small flame), dirt paths, NPC overhead text = name only.
- **Watchtowers:** #3 asked for them "just outside of the camp"; the first pass pulled them inside. Fixed 2026-12-07 (afternoon):
  outside the side walls by the front corners, clear of the footpaths.
- **Meadow and #7** (`Arcade/DCCMountainMeadow.cpp`): KiteDemo grass/flowers, a river, Wild Sage herbs, wildlife, Wren the herb
  gatherer; after the eruption the lava floods the town. **Secret, keep out of patch notes:** Old Gus's evacuation quest (ask him why
  not leave, then persuade Dusty, Ma Ore and Bea; paid only to crawlers standing at the end; achievement `GetOutOfDodge`).
- **Safe Room:** portal jump-in (run into the ring; secret achievement "Cannonball!"); Unboxing Stage (`DCCUnboxingStage`, south-west,
  achievement `LiveUnboxing`); boombox plays your own MP3 (`Arcade/DCCBoombox`, 6 MB, chunked like sprays, CHANGE SONG at the counter,
  the generated Boombox model). Training Grounds round two: longer run, SHUTTLE RUN, LONG JUMP, ringable bell, pit meter EASY-NIGHTMARE.
- **Loot:** boons out of boxes, potions and torches in. New items wait on `Docs/loot-wishlist-2026-12-07.md`.
- **Spoilers (Zoe, 2026-12-07):** the Supercan and the hidden boss are surprises. The Discord post for build 2026-12-07.1053 gave them
  away, so the patch notes were trimmed and the SKINS hints for Lava Scott and Supercan Vaughn made vague (`DCCCosmetics::Skins`).
  Keep secrets out of patch notes and push with `-NoAnnounce` when a build only carries them.

### 2026-12-07 (evening): the load crash hotfix, and Zoe's next round of fixes
- **Pushed as build 2026-12-07.1454 (patch notes `2026-12-07e`, announced):** the packaged game crashed ~2 s after the main menu.
  `UDCCWalletComponent`'s counter-piece timer called `ClearTimer` on itself inside its own lambda, which destroyed the lambda's
  captures mid-call. Copy `this` to a local before clearing (the same gotcha CLAUDE.md lists under DCCSets). Also in that build:
  the slide no longer stacks speed when Ctrl is tapped mid-slide (`CanStartSlide`, a server check, a 1500 cap).
- **`Tools/publish_itch.ps1` posts to Discord only once `butler status` shows the new stamp live** (polls 30 s, up to 45 min).
- **Not built yet when logged (the dev game was open):**
  - Switching crawlers on the main menu loads the new crawler's save, so they stop wearing the last one's gear (`DCCSession::SwitchCrawler`,
    `DCCSave::HasSave`; no save = no load, so the old gear is never written into the new crawler's save).
  - The CRAWLERS tab draws the party's new bodies (`CrawlerMeshes`), not the old ones.
  - The Safe Room's blank sign by the casino was the Supercan pedestal's board: `ADCCSupercanFight::Build` now hides everything it
    built (`LocalMark`), not just the text. The cage stop's sign on the Mountain is gone.
  - Casino ceiling lamps and the chase lights cast no shadows. The friendly-fire X works (its hit box shared a name with NO, and AHUD
    drops a duplicate name).
  - Health bars need a line of sight; hit and character sounds fade with distance (`DCCSynth::Falloff(400, 2800)`).
  - A threaded loading screen (`UI/DCCLoadingScreen`, MoviePlayer) covers an arena's one-frame build (the Mountain's was ~19 s of black).
    Needs a packaged test: it does nothing in the editor.
  - The Mountain round no longer ends while a crawler waits near the center stairs plate (`bJunctionHolds`, up to 90 s).
  - The torch's inventory icon re-rendered from the wall torch. Supercan skin: Physical resistance only (plus Bludgeoning and Piercing).
    The slide's scuff stops when the slide ends and is quieter. Dev panel, Hidden: three Supercan buttons (earn, start, boss to 1 HP).
  - **"Drop here" on every bag item** (Tab inventory page and the canvas list): `ADCCCharacterBase::DCCDropItem(Index, ItemId)` ->
    `Server_DropInventoryItem`, which re-finds the item by id if the list moved, and sets it down in front of the feet.
- **The boombox is a worn trinket now** (Zoe: "I'd like if it was just a wearable item like before. In the trinket slot"). Buying it
  puts the `Boombox` trinket in the bag (owners from before get one by themselves, `DCCBoombox::TickWorn` -> `ServerUse`); worn, an
  invisible `ADCCBoombox` speaker rides on the back and loops the song, and the belt slot switches the music off and on. **Why
  nobody ever heard a song:** this engine's WmfMedia plug-in has no `mp3` in its list, so the media player refused every song
  ("none of the enabled media player plug-ins support it"). The song is now decoded by Windows Media Foundation itself
  (`DCCBoombox::DecodeSong`, `mfplat`/`mfreadwrite`) and played as a looping procedural wave. The worn model is the Boythrob
  boombox, drawn about 40 cm across on `spine_03Socket` (`UDCCEquipmentComponent`, like the torch); the bench's old Boombox grip
  (made for the kitchen prop) was removed so the bench can be used on the new one. `DCC.MakeItemIcons` draws `Boombox.png` from
  the same model.
- **The cage line, crawlers included** (Zoe: numbers "as they cross the threshold 1-6", and NPCs must cross it too). A painted line
  across each stop's landing, `CageQueueDepth` (945 cm) out from the cage, behind every circle and every rival's standing spot.
  Over it you take the next number (`ADCCCharacterBase::LinePlace`, replicated, drawn as "3. Scott" on the nameplate); stepping
  back out, boarding or dying gives it up. The crew takes the circles of their own numbers and does not board while a crawler ahead
  of them has not (`CrawlerAheadInQueue`); talking to them when you are already ahead just says so. Your OWN nameplate is hidden
  (it would sit in front of the camera), so Zoe never saw her number: now `RefreshNameplate` shows the local player's plate while
  they hold a place, as just the number, gold and twice the size. `[DCC Mine] ... leaves the ... line (...)` logs why a crawler
  lost their place. Tested: player 1, crew 2-3, nobody dropped.
- **The party wore their OLD bodies in the game** (Zoe, of Scott on the main menu: "There's no way this is the new model right?").
  `BP_ThirdPersonCharacter` had saved its own `CrawlerMeshes` from before the new bodies, and a Blueprint's saved value beats the
  C++ default; only CJ's entry was untouched, and summoned allies set their own meshes, which is why they looked right. Rewriting
  the table in `PostInitProperties` did NOT work (a Blueprint component's values are copied in after it); `AddPartyLooks` now runs
  in `BeginPlay` and right before `ApplyCrawlerLook` picks a body. Verified on the main menu: Scott and Vaughn wear `SK_*_New`.
  **Lesson:** to make code beat a Blueprint's saved component value, write it at use time, not in a constructor or PostInitProperties.
- **Boombox verified:** the song decodes (Media Foundation) and plays; a new boombox starts within ~5 s of being worn.
- **Late round before the push:** Sheriff Dusty stood half a metre from the torch barrel, and E within 2.3 m of it takes a torch
  (`NearTorchRack` wins over talking), so nobody could talk to him; he now stands at fort +(-1020, 900), by the wagon (Zoe checked he can be reached). The boombox
  pauses whenever this PC's crawler sees a boss panel (`DCCBoombox::BossFightOn`), and within 9 m of a playing one the Mountain,
  Den and casino music drop to zero (`DCCBoombox::MusicScale`; a new music player should multiply by it too). The DM panel (F1)
  scrolls with the wheel (`AdminScroll`, buttons and text outside its window are skipped), and the engine's F1-F5 view-mode keys
  are removed in `DefaultInput.ini`: F1 also switched the screen to wireframe.
- **The Supercan's win video plays on every win, for everyone** (Zoe: "I never saw the video after defeating him"); it used to
  play only when Vaughn earned the cape. The DM panel's third Supercan button now ends the fight as a win (`DevWin`): setting
  his HP to 1 raced his regeneration and sometimes never counted.
- **Build 2026-12-07.1732 shipped a Saved folder and wrote it over everyone's own.** `D:\Builds\DCD\Windows` still held the
  Saved/ that a run of the packaged game (HotfixCheck, that afternoon) wrote there: all six `Profile_*.sav` (test, revision 0),
  `DCC_CJ.sav` and `GameUserSettings.ini`. `--ignore 'DungeonCrawlerDenver/Saved'` matched nothing, the itch app installed them
  over Zoe's real files, and it will do the same on every friend's PC. Classes (profile `Dungeon.StarterKit`), skins, cosmetics,
  records and password hashes went; character saves (`DCC_*`) were fine, except CJ's on the host. Fixes: `publish_itch.ps1`
  moves every Saved folder out of the bundle and refuses to push with one (or any .sav) left; `MergeFromClient` takes a guest's
  `ProfileBase_<name>.sav` (their copy of the last merged profile) when their current copy has a lower revision, so joining the
  host once restores them. Zoe's own profile had no second copy. Her itch saves as they stood are in
  `D:\Builds\ZoeItchSavesBackup_20261207_1900`. **Never run the packaged game from the bundle folder.**
- **Bench:** saving a nudge drops the same key from `DCCBenchParty.json` (which loads on top of this PC's file); a party grip made
  for the old kitchen boombox (scale 1) kept undoing Zoe's 0.22 on every reload.
- **Waiting on Zoe:** whether to re-import Scott and Vaughn at ~200k triangles (probably moot: the bodies were never the new ones).

### 2026-12-07 (night): three more friend builds, the false Resinator wins, belt and mana
- **Build 2026-12-07.1856 (`2026-12-07h`, announced):** gear on the new bodies hung at the feet in the PACKAGED game only.
  `DCCRivalLook` adds sockets at runtime; outside the editor `AddSocket` does not exist, and adding to the socket list is not
  enough, because a packaged game looks sockets up in a map built when the mesh loaded. `RebuildSocketMap()` after adding them
  fixed it (`DCCRivalLook.cpp`). **Lesson:** "works in PIE, broken in the build" on mesh data means an editor-only path.
- **Build 2026-12-07.2139 (announced):** "The Red Rock Resinator is defeated" went off the moment it spawned, twice.
  `FallPeakZ` starts at 0 and the tick keeps max(FallPeakZ, Z) while falling, so anything spawned falling below Z = 0 (the
  Junction cavern is about -55 m) took a "fall" from sea level and died. `ADCCCharacterBase::BeginPlay` now calls
  `ForgetFall(2.0)`. That bogus win also wrote `Supercan.Earned = 1` into Zoe's and Vaughn's profiles; rather than edit saves,
  the stat is now `Supercan.Won` (DevCommands, MountainCenter, SupercanFight). Mine: the lantern posts no longer block (an
  18 cm pole you could get stuck in) and the first stretch inside each entrance has only lanterns and loose rock
  (Vaughn was "stopped dead": client-side collision, not a server correction, which would yank you back).
- **Build 2026-12-07.2229 (`2026-12-07i`, pushed silently with `-NoAnnounce`):**
  - Mana is a thin bar under the health bar ("HP x / y  MP a / b"), shown while either is not full; the arena's separate
    mana meter is gone.
  - Belt: click a slot (or a skill's BELT button, or an item) and then press 1-9 to put it there (`PickForBelt`, 15 s).
    With the cursor showing, slots on the hotbar drag: onto another slot swaps, up off the bar removes. The HUD hit box eats
    the press, so the release is read from `FSlateApplication::GetPressedMouseButtons()`.
  - Auto-drink (`ADCCCharacterBase::TickAutoPotions`, server): health under 35% after a hit in the last 6 s, or mana under
    25% after spending, drinks the smallest harmless stowed consumable; 20 s per kind; `Skills->bAutoPotions` (saved,
    toggle under the belt on the INVENTORY page). Log tag `[DCC AutoPotion]`.
  - Level up is a `Toast` System window: a gold card above the belt with a short flare, gone after 8 s, never takes E or
    clicks (`DCCHUD::DrawLevelToast`). Vaughn asked for it.
  - **The meadow had no grass, flowers, ferns, rocks or herbs on itch.** `BuildMeadow` loads KiteDemo foliage by path and
    none of those folders were in `DirectoriesToAlwaysCook`. Added (9 folders). The riverbank tile's folder (384 MB of
    textures) was left out; the bank falls back to flat tan. **Run `python Tools/check_cook_paths.py` before every friend
    build**; it still lists set maps (Power Plant, Studio, Clinic, Saloon, Old Mine, the Sci-Fi interiors) with no
    `MapsToCook` line, to check next.
  - None of this batch has been played yet.
- **Lesson:** never edit a header while a package build compiles; a .cpp edit lands only if made before that target's
  compiler reads it (check the obj timestamps under `Intermediate/Build/Win64/x64/UnrealGame/Development/`).

### 2026-12-08: guest lag, allies with classes, getting ready, the hums, Gus's quest on the page
Built (Development Editor, editor closed, no numbered DLLs) and tested in `-game` runs as TestBot; not committed, not packaged.
- **Revive fix + ASSISTING bar** (`DCCCharacterBase`, `DCCHUD_Knocked`): measures from the body, not where it fell.
- **Allies take their friend's class** (`ADCCSummonedAlly::TakeOnFriendsClass`, replicated `ClassIndex`): the friend's
  `Dungeon.StarterKit` on the host's profiles; kit gear, skills and lessons; the class under the name.
- **Guest lag:** steady play is 1-7 KB/s per guest in every game; the rubber-banding is arrival bursts and host freezes.
  Every host freeze last night happened with the Tab menu open (mouse free). Now always logged: `[DCC Hitch]` (frames over
  1 s, with the window state) and a `[DCC Net]` summary per guest every 30 s (`DCC.NetWatch` for more). Supply chests 1 Hz.
- **Getting ready** (`Session/DCCKeepLoaded`): every asset sync-loaded mid-play is kept for the level and written to
  `Saved/Preload/<map>_<arena>.txt` (at level end and every minute); the next arrival loads that list in the background.
  A corner line (bottom right) shows shaders / textures / assets still preparing, hidden once caught up or after 45 s.
  `r.ShaderPipelineCache.SaveUserCache=1` (Shipping's default) so each machine precompiles last night's PSOs at start;
  **not checkable in the editor**, look for `Saved/DungeonCrawlerDenver_PCD3D_SM6.upipelinecache` after a packaged run.
  A bundled cache would need `NeedsShaderStableKeys` in the cook and a recorded run expanded; not done.
- **The hums:** the Center's was intact (sound, red rings, fringe, damage); its tone was mostly at 46 Hz, below laptop
  speakers, so the octaves above now carry it. The hidden boss's hum had only damage and the bar: it now has the sound,
  the screen shimmer and a brighter ripple ring (`HumShimmerFor`). Dev: `DCC.Mountain grotto` stands you at his door.
- **Gus's quest shows once asked:** a QUESTS page section (who is leaving, who is left, the lava's victims) and an
  objectives line. It pays at the floor's end (after the stairs, or the eruption running out) to everyone standing.
- **The summit's Fire Axe is real** (`SummitFireAxe`, its own row, `Tools/patch_summit_axe.py`): Fire damage, and
  `FDCCEquipmentDef::IgniteSeconds` (4) sets what it hits burning (`ADCCCharacterBase::SetOnFire`, replicated `bBurning`,
  3 a half-second, refreshes rather than stacks, flames on the body). The blade carries a small flame and an orange light.
  Given at the summit itself, the first time each profile reaches it. `FireAxe` (Gate Warden starter, rivals) is unchanged.
  Tested with `DCC.Burn`: 72 damage over 6 s on the fire-weak Redrock Golem, then out. Every class-box item has a model;
  five head items use the `SM_<ItemId>` placeholders and the six explosives share `SM_Grenade`.
- **The Mountain never paid the summit prize:** the Fourteener's summit check is `!bMountain`, so the Mountain advertised the
  axe (the "Climb" banner) and gave nothing. Now a Mountain crawler at the top who was not seen in the cage first
  (`RodeCageUp`) gets `Summits`, the axe and the XP. Every first-clear prize now opens a gold Reward window ("PRIZE",
  what it does, "Tab, then click it to equip"); it does not stop movement and closes on E. Dev: `DCC.Mountain summit 700`
  stands you on the summit rock off the car. Tested: window shown, axe in the bag.
- **Friendly-fire box X:** it did close. The HUD's hit box sees the press first, then `OnPrimaryPressed` got the same
  press and cast the armed skill again, reopening the box (YES did the same: a second ask). The press within 0.25 s of an
  answer is now swallowed (`FFAnsweredAt`). Not clicked in a test run; reasoned from the input order.
- **Spell effects (Zoe: "spells that hook enemies and drag them, or blast them away, spells that act as a giant shield or provide
  overheal").** `Skills/DCCSpellEffects` is a table of extras per spell id: Pull (a steady drag along a low arc to N cm in front of
  the caster; a launch landed short on heavy-footed monsters), Knock (the same drag, outward, Knock x0.6 cm), Root, Ignite,
  Chain, Mark (`UDCCStatsComponent::Expose`, +33% taken), Taunt (`ADCCEnemyCharacter::Taunt`), Dash, Shield (caster, party,
  target), Overheal. Shields are generic temporary hit points on the stats component (`ShieldPoints`, soaked first in
  `ApplyDamage`, timed out by `TickStatus`). Line Coaches overheal half of every heal. New spell: Snow Fort (Ridge Hand, level 7,
  replacing Second Wind there). Bosses and anything taller than a 160 cm half-height capsule are never dragged or thrown.
  Tested on the Mountain/Fourteener with `DCC.LineUp <Class;Class> [delay] [hp]` (new hp option) and `DCC.Cast`: hook 650 -> 170,
  blast 170 -> 752, chain hit 3 more, fire and marks stuck, Slipstream carried 5.8 m, shields 30/40, Timeout overheal 54.
  Not tested: taunt and root (LineUp's dummies stand still anyway), the shield bar and auras on a guest's screen.
  Same day, Zoe's notes: Hostile Takeover and Final Notice went back to plain hits ("too many skills for now"). Photo Finish is
  now the Mile Runner's finisher: marks, hits a foe left at or under 35% a second time, and a kill refunds its cooldown
  (`FEffect::FinishBelow`, `bRefundOnKill`); tested, three kills in a row on 16 hp dummies. Total Repossession has no target cap.
  Open: Zoe worries stacked hooks and room-wide freezes leave enemies no chance; see the balance proposal in that day's chat.

### 2026-12-09: saves travel, the DM is Zoe's, the cheat check
Zoe: "It's very important that progress carry over", the DM panel "to zoe only", her account locked by her current password,
and "a permanent cheater mark and set back to level 1" for impossible progress, with "a safeguard screenshot of their account".
- **Saves travel** (`Session/DCCSaveSystem`, `Arcade/DCCWalletComponent`). A guest's PC sends its `DCC_<key>` copy on join
  (`Server_SyncCrawler`, zlib); the host holds the first load (`GAwaiting`, 25 s timeout) and keeps the copy that is further
  along (`GuestWins`: reset epoch, then play time, or level then XP for pre-2026-12-09 saves; a tie keeps the host's). The loser
  is kept as `DCCPrev_`/`DCCGuest_<key>`. The host sends its copy home every 15 s (`Client_ReceiveCrawler`, `AdoptFromHost`).
  Play time counts only in real games (not the front door or the bench). The key the guest sends is the crawler it joined as
  (`DCCSession::GetJoinedCrawler`), not the menu's preferred one.
- **The DM is Zoe** (`Session/DCCDm`). Her password is checked against a slow hash baked into the exe (the password itself is in
  no file); proof comes from the main menu or her saved hash. The DM panel, the bench body swap, `DCC.*` commands and the engine's
  cheat commands (EnableCheats, ke, ce, setname, god, ...) all need it; `dcc.Dm.Strict 1` makes an editor build act like the
  friend build. A guest playing Zoe without her password is kicked; her hash never travels in profiles or join URLs any more.
  `ChangeName` refuses client renames; `PreLogin` refuses a second copy of a crawler already in the game (same IP is let back).
  **Changing her password needs a new build** (`ZoeCheck` in `DCCDm.cpp`).
- **Cheat check** (`Session/DCCCheatCheck`): impossible values (level, gold over 100000, scores past what the level earns, ranks
  over 15) or too fast (XP, net gold, ranks per hour, against 10-minute snapshots in the save's `FDCCCrawlerMeta`). A trip backs
  the crawler up into the save and `Saved/CheatBackups/<key>_<stamp>.sav/.txt`, resets it to level 1, adds a permanent mark
  (CHEATER plate), and bumps the epoch so the reset wins everywhere. Zoe's DM panel, Saves tab, lists marks with REINSTATE
  (`DCCSave::Reinstate`). Exempt: Zoe, reinstated crawlers, editor builds (logged only).
- Tested with two game copies on one PC (`-saveddirsuffix=Guest`): a guest brings progress, plays elsewhere and comes back ahead,
  joins with an old copy and gets the host's; a pumped guest is marked, reset to 1 and the reset reaches its PC; reinstate restores
  level 17; a Zoe without the password is turned away with her host save untouched; the console refuses DM and cheat commands; and
  copies of Kyle's, Vaughn's and Scott's real saves load and save under the strict rules with no mark.
- Not tested: a join across two real PCs over EOS (the same code path as the IP join), a cheat on the gold or rank limits.
