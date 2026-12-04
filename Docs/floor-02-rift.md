# The Rift (design, 2026-11-30): now FLOOR 3

> **Moved to Floor 3 (Zoe, 2026-12-04).** The file keeps its old name so links still work. Floor 2 is the commute (`Docs/floor-02-commute.md`).

Zoe's call: Floor 2 is **Summoner's Rift** (League of Legends) as a floor. A for-fun game for her friends, so copyright is
not a concern; **credit it everywhere it is natural**. Credit is already in `CREDITS.txt` (INSPIRATIONS) and
`Content/DCC/Credits/credits.json`; the floor's own signage should say "A love letter to Summoner's Rift" somewhere you
see it (the stairs landing, the loading card, Hiss's opening line). `CLAUDE.md` records the exception to the old
"never recreate an existing game" rule. Floor 1 and the arcade stay original.

Nothing here is built. The stairs from Floor 1 land in an empty room at local (0, 0, -3300) (`CenterTickStairs`).

## 1. What the Rift is, in the pieces we need

* A symmetrical map: two bases in opposite corners, **three lanes** (top, mid, bottom) joining them, a river across the middle,
  and a **jungle** of camps in the four quadrants between the lanes.
* Each lane has **turrets** (three per side) and each base an **inhibitor** per lane and a **Nexus**. Win by destroying the enemy Nexus.
* **Minion waves** spawn every ~30 s per lane and march down it, fighting whatever they meet.
* **Objectives** in the river: a dragon-like pit and a baron-like pit that give a team-wide boost for killing them.
* **Gold and a shop**: last hits and kills pay, you recall to base and buy items.
* Five champions a side, a role each (top, jungle, mid, bottom carry, support).

## 2. How it maps onto what we already have

| Rift | Ours | Already exists |
|---|---|---|
| Five a side | Your five (real players or fill-ins) against five rivals | Rival look codes (`DCCRivalLook`), allies, `DCCSummons` |
| Champion roles | The seven basic classes: **Ridge Hand** top (tank), **Call Sign** mid (caster), **Mile Runner** bot (ranger), **Line Coach** support (healer), **Repo Driver** jungle (brawler), Gate Warden and Floor Walker as flex | `DCCBasicClasses`, the class kit boxes |
| Champion abilities | The class spell book, plus the new single-target spells | `DCCSpellBook`, Writ of Seizure, Called Shot, Bad Review, Mend, Reserved Seating |
| Minions | **The League minions are imported and are Floor 2's grunts** (red and blue): `ADCCEnemy_RiftMinion` and `ADCCEnemy_RiftMinionBlue`, 14k triangles, ~1.15 m, rigid-skinned so the crawler clips waddle them (`Tools/decimate_glb.py`, `Tools/rigid_skin.py`). `Minion eyes.glb` is not used. Still to do: march them along a lane (`bSiegeMarch`), their own attack feel, a health tier per wave | `bSiegeMarch` on `ADCCEnemyCharacter`, the tower-defense marcher |
| Turrets | Compliance Turrets (they shoot the nearest of the other team) | Tower defense (`DCCArcadeSiege`), the rival shooter in `TickMountainRivals` |
| Jungle camps | Wildlife and the mine's monsters (Auditor, Thornback, Shell Company...) | The wildlife roster, `DCCEnemyCharacter_*` |
| Friendly fire | Every player, ally and enemy is a valid target (not in the Safe Room) | Done 2026-11-30 (`CanHarm`) |
| Shop | A recall-to-base vending kiosk selling `DT_DCCEquipment` rows | `DCCHubVendors`, the trade screen |
| Announcer | Hiss: "First blood", "Double kill", "The enemy Nexus is exposed" | `DCCVoiceLines`, announcer-only rule |
| Credits | Signs, loading card, credits file | `DCCCredits` |

## 3. The bit that ties Floor 1 to Floor 2 (this is the good idea)

The **survivors ledger** (`UDCCPopulationSubsystem::RivalSurvivors`, written when Floor 1 ends) is the enemy team's draft.
**Decided (Zoe, 2026-11-30): the enemy team is always people from the first floor**, never a made-up team, and **anyone with a
negative relationship with the party is drafted first.** Order: survivors with the lowest Warmth toward any player, then
the rest of the survivors by rank. They are the **same people** (same look code, name, dossier).
The party meets them again, and the **relationship web** decides how that goes:

* Someone you robbed, shoved or killed a friend of **wants you dead** (and says why, on the loading card).
* Someone you traded fairly with or helped can be **asked to switch sides** (a Persuade check, gated on Warmth).
* A crawler you befriended on Floor 1 is a **fill-in teammate** if you are short of players.
* If fewer than five survived, the System tops the team up with fresh seeds. Nobody is ever missing from a match.

This makes the ledger do real work and makes Floor 1 matter: how you treated people decides who is on the other side.

## 3a. The Emperor, and how a round is won (Zoe, 2026-12-03)

* **The Emperor is the party's first reappearing enemy**, and Floor 2 is where they meet him. He presides over the Rift
  matches from a box above the arena (he already appears in the "Elsewhere..." cut after the Five One video,
  `Docs/friday-scripts-2026-12-03.md`, giving the thumbs down). His model is `SourceArt/Emperor/` and still needs a biped rig.
* **His cutscene (Zoe, 2026-12-04):** show him walking and conducting business. Plan: rig `SourceArt/Emperor/Emperor_Game.glb`
  (40k triangles, three texture maps, **no skeleton yet**) onto the shared crawler skeleton so he gets every crawler clip,
  then an in-engine cut built in code like Hiss's Mountain intro (`DCCMountainIntro`): he walks his box above the arena,
  waves off a servant, signs something, and takes his seat. The toga is the risk: automatic weights tend to glue a long robe
  between the legs, so check the walk on preview sheets before importing.
* **The thumb.** When a player beats their opponent, he gives them **thumbs up or thumbs down**. (Open: what the thumb does.
  Ideas to put to Zoe: up pays favor/fame or a sponsor gift; down sends in a hazard or a debuff for the next match.)
* **Losing a match is a loss for your team, not the end.** The match is scored to the team and play goes on.
* **Losing the whole round as a team is game over**: back to the lobby (the Safe Room).

### The round's shape (Zoe, 2026-12-03)

**Part one: the lane matches, all at once.** Four small matches run at the same time, each a **best of three**, each against
the drafted rival(s) for that lane:

| Match | Size | Ours |
|---|---|---|
| Top | 1 v 1 | Ridge Hand |
| Middle | 1 v 1 | Call Sign |
| Bot & Support | 2 v 2 | Mile Runner + Line Coach |
| Jungle | 1 v 1 | Repo Driver |

Each match won is **one point for the team** (so 0 to 4). A player who wins a game gets the Emperor's thumb. Players
who finish early watch the others (an obvious use for the camera-hopping spectator view and Chatter).

**Part two: the final.** All ten players on the full map at once, a real Rift game (towers, minions, a Nexus).

### Inside a lane match: lane levels and loaner gear (Zoe, 2026-12-04)

This is how League plays a lane, and it is the reason the lane exists: **to show off the epic tier without giving it away.**

* **Round levels (decided, Zoe 2026-12-04: "I want everyone to start at level 1 at the beginning of the round. And to go back
  to normal after the floor is done").** Everyone starts the round at level 1 on their class's base scores with no stat points
  spent, and levels fast (a share of a level per minion, half a level per tower). Level-ups give stat points to spend as usual.
  Your real level, scores and gear come back when the floor is done.
* **Lane points** are the lane's own money: a few for each minion you finish, more for the opponent and a tower. Spend them
  at a **lane kiosk** by your tower (the trade screen, stocked with Epic and Legendary rows from `DT_DCCEquipment`, priced
  so a good game buys two or three).
* **Loaner gear.** What you buy is equipped at once and marked as a loan. When the match ends it is taken back with a System
  line ("Rental period expired. Please return the Sword of Whatever to the nearest kiosk. You have no choice."), and your own
  gear goes back on.
* **The rule that matters for code:** loans and lane levels must never reach a save. Your real gear and level are set aside
  at the start and restored at the end, and the save system (`DCCSaveSystem`) refuses to save a crawler while they are in a
  lane. Leaving or crashing mid-match then loses nothing and keeps nothing.
* Winning the best of three still scores **one team point** toward the final, as above.

Open, to settle before building the final:
* What the team's match wins (0 to 4) buy in the final. Ideas: each point is a head start in the final (a turret already down on their side, a gold
  bonus, an extra fill-in minion wave); or the final only happens on a 2-2 tie and 3+ wins outright.
* Whether "losing the whole round" means losing the final, or losing the lanes **and** the final.
* With fewer than five real players, fill-ins (befriended Floor 1 crawlers) take the empty lanes.

Build order consequence: the **1 v 1 lane duel is the first playable thing**: one lane (`DCCRiftLane`, already built),
two players, minions, a tower each, first to take the other's tower or score the kill wins the game, best of three.
Four of those side by side make part one; the full map is only needed for the final.

## 3c. Built: the lane duel (2026-12-04)

`Arcade/DCCRiftDuel.*` (`ADCCRiftDuelGameMode`, game id `RiftDuel`; the DM panel's Spawn tab has "Floor 2: lane duel", or
`DCC.Arcade RiftDuel`). One lane, best of three. Red is the first player; blue is the second player, or a bot drafted from the
survivors ledger (newest survivor, else a fresh seed) wearing their rival look. A game is won by first blood, first tower, or
the most lane points after 5 minutes. Each base has a healing fountain and a **loaner kiosk**: stand by it and a panel opens
(no key) with 8 epic-tier rows from `DT_DCCEquipment` (Platinum 300, Legendary 550, Celestial 900), worn at once, kept for all
three games, taken back at the end. Lane points: 300 at the start, 100 more each game, 20 a last hit (8 for a minion that dies
next to you to a spell), 150 a tower. The bot rents too. The Emperor's thumb is a line in the log for now. Winner 150 tickets,
loser 50. Dev: `DCC.RiftDuel win <0|1> [delay]`, `DCC.RiftDuel buy <index> [delay]`.

**The round self:** `EnterRound` sets aside level, XP, stat points spent, scores and worn gear once the save has loaded
(`ADCCCharacterBase::bSaveLoaded`), and `bSaveHeld` makes `DCCSave::Save` refuse the crawler until `RestoreEveryone` puts the
real self back. Quitting or crashing mid-round keeps nothing, because the save was never written. When there is a real floor
sequence, call the restore when the floor ends rather than when the duel does.

Not built yet: four duels side by side, the team score, the final, spells for the bot, the Emperor in his box.

## 3b. Built so far: one lane (2026-11-30)

`Arcade/DCCRiftLane.*`, dev command `DCC.Rift [wave seconds] [delay] [mid]` (builds a lane 500 m above the player and stands
everyone at the red end, or beside the middle with `mid`). A floor, four towers (two a side), and a **wave of four minions per team
every 18 s** that walk from their ends, meet in the middle and fight. **Teams** are `ADCCCharacterBase::TeamId` (0 red, 1 blue): two
characters with teams are hostile exactly when the teams differ. **Targeting, for minions and towers alike:** the nearest enemy
minion; otherwise an enemy **player who hit one of our players in the last 6 s**; otherwise (minions only) an enemy tower in range;
otherwise carry on marching (a tower waits). A player who only hits minions is never chased. Towers are real characters (600 HP),
so players can target them with weapons and spells like anything else, and they shoot (range 11 m, d8). No Nexus, no inhibitors,
no gold, and players are all on red for now.

## 4. Scale and cost (do this first, it decides everything)

Ten champions, three lanes of minions, six turrets a side, camps and two big monsters is **more actors than anything we run now**.
Budget before building (the 5-6x notes in ROADMAP apply):
* Minions are cheap records marching along a spline, real bodies only near a player (like `FMountainRival`).
* A lane holds at most ~12 minions alive. Turrets are static actors with one trace a second.
* Jungle camps spawn on approach and are cheap when idle.
* A dev command that spawns the whole match with no players, to measure frame time, **before** art.

## 5. Map and look

* One flat-ish arena with lane splines and a river, built from kit pieces (`Docs/kits.md`, `DCCSets`). Not a copy of the layout
  by the pixel: three lanes, one river, quadrant jungles, corner bases. Reads as the Rift, plays as ours.
* The fiction: the stairs from the Mountain come out in **a regional office** of Mile High Recovery that has been turned into a
  televised "Quarterly Conference": the lanes are hallways and parking lots, the turrets are security cameras on poles,
  the Nexuses are two **Executive Suites**. Dragon and baron become **the Auditor** and **the Regional Manager**.
* Fog of war: a cheap version first (enemies beyond 25 m are hidden and not targetable), a real one only if it is fun.

## 6. Build order (each step stands alone and is testable)

1. **The cost test**: a map with lane splines and 120 dummy marchers, no art. Measure.
2. **One lane, one fight**: minion waves, three turrets a side, a Nexus, win and lose. Five fill-in bots on each side.
3. **Three lanes**, the river, the two big monsters, inhibitors.
4. **Gold, the shop, recall**, respawn timers, the enemy draft from the ledger.
5. **Jungle camps** and the relationship hooks (loading-card reasons, side-switching).
6. Hiss's lines, signage and credits, tuning.

## 7. Risks

* **Friendly fire in a team game** is wild with area spells; towers and minions need to still read as "the other team". Colour
  rings and a team-coloured nameplate are the first thing to build, before any combat.
* **Players hating a long match.** Cap it (the Mountain round is ~6 minutes of eruption; a Rift match should be 12 to 15) and let it end early.
* **Bots** are the hard part (movement, last-hitting). Start dumb (walk the lane, fight the nearest) and add only what is fun to lose against.
* **Scope.** A MOBA is a big thing. Steps 1 and 2 are the honest test of whether the whole floor is worth it.

## 8. Questions for Zoe

* ~~Should the enemy five always be draftees from Floor 1's survivors?~~ **Yes, always, grudges first** (decided).
* Match length: 12 to 15 minutes, or until a Nexus falls?
* Do dead players watch (and heckle through Chatter), or respawn on a timer like the original?
