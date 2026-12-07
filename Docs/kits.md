# Kits and sets: the groundwork for building places (2026-11-25)

Zoe's call: Claude does the world-making. This file is the groundwork for it: what each place pack holds, how big
its pieces are, which finished sample maps can be dropped into a game whole, and how.

## Two ways to build a place

**1. Load a set** (`Arcade/DCCSets.h`). Most place packs ship a finished, dressed sample map. An ordinary (non World
Partition) map can be streamed into any game at runtime with one call:

```cpp
DCCSets::FOptions Opt;                       // strips the set's own sun, sky, fog, player starts and demo pawns
DCCSets::Load(GetWorld(), TEXT("OldMine"), At, Rot, TEXT("DeadAirMine"), Opt,
    [this](const FBox& Bounds) { /* place marks, spawns, triggers inside Bounds */ });
```

- Call it on **every machine** (BeginPlay or the arena's local build), with the **same instance name** everywhere.
- The set's actors are not replicated. Keep gameplay actors (marks, enemies, pickups) in our code, never in the set.
- The arena still owns the sky and the sun. Keep `bKeepLocalLights` on: the set's lamps are its look.
- **Before shipping a game that loads a set**, add that map to the cook (`+MapsToCook` in `DefaultGame.ini`'s
  packaging section). A launched build does not include sample maps on its own.

**2. Build from pieces** (`ADCCArcadeArena::Prop(path, at, yaw, fit)`), using the catalogue below when a set is
the wrong shape. Each pack has its own building grid; mix packs only where the grids agree.

**Preview tools** (dev, Claude's): `DCC.Set <alias|/Game/path> [sky] [delay]` loads a set 600 m above the player
and tours it with the camera (inside views facing four ways, then outside, then above). `DCC.SetView <0-6>` and
`DCC.SetWalk` move the camera or drop the player in for scale. For screenshots:

```
DCC_TEST_WAITFOR="[DCC Sets] tour start" python Tools/run_test.py DCCBenchGameMode "DisableAllScreenMessages, DCC.Set OldMine 3" 2.5 6 6 set_oldmine
```

Use the bench (`DCCBenchGameMode`), not the Den: the Den is heavy enough to put the game clock a minute behind.

**The raw catalogue:** `SourceArt/Kits/<Pack>.json` lists every static mesh (size in cm, triangles, Nanite, a guessed
role: floor, wall, pillar, door, prop, big) and every map, with whether it is World Partition. Regenerate with
`Tools/kit_catalogue.py` (a commandlet, editor closed). No mesh in any of these packs is over 200k triangles.

## The sets

Aliases are in `DCCSets.cpp`. "WP" maps cannot be loaded as sets (World Partition); use their pieces instead.

Toured in game on 2026-11-25 (`Saved/TestShots/set_<Alias>/sheet.png`). Sizes are the measured bounds.

| Alias | Map | What it really is | Size (m) | Use it for |
|---|---|---|---|---|
| `Studio` | `BroadcastStudio/Maps/Showcase` | **A finished three-floor round TV studio**: lounge sets, cameras, rigs | 13 x 32 x 20 | **PRIMETIME's studio.** Best set in the batch |
| `Metro` | `MetroMaintenanceStation/Maps/Metro1` | **A finished subway**: platform, tunnels, signals, tracks | 38 x 93 | Gate Run's "under Denver" theme; a tower defense road (tunnels are natural lanes) |
| `CommandCenter` | `StarterBundle/.../SciFi_COMM_EX1` | **A finished round sci-fi control room** | 22 x 28 | Gate Run's sci-fi boss room; a Primetime "away" set |
| `SciFiInterior1` | `StarterBundle/.../SciFi_INT_EX1` | Clean white sci-fi rooms and halls | 90 x 90 (padded) | Gate Run sci-fi rooms |
| `HallwayA` | `StarterBundle/.../SciFi_Example_A_Ext` | An H of white sci-fi corridors, two big doors | about 40 x 30 | Gate Run sci-fi corridors |
| `EngiRoom` | `ModSci_Engineer/Maps/Example_Dynamic` | Orange-lit engineering bay, machines, pipes | 116 x 116 (padded) | Tower defense crystal chamber; Gate Run machine room |
| `SciInterior` | `ModSciInteriors/Maps/Example_Dynamic` | Industrial engine room, fans, red lights | 29 x 24 | Gate Run machine room |
| `PowerPlant` | `AbandonedPowerPlant/Maps/PowerPlant` | **A huge dark factory hall** with tall windows | 57 x 25 x 12 | **Tower defense map**: one long hall, the wall at one end. Needs the arena's sun through the windows (keep `bKeepSun` or add light) |
| `Elderboom` | `ElderboomVillage/Maps/L_ElderboomVillage` | A whole fantasy village: cottages, graveyard, walls, trees | 152 x 152 | A Gate Run village theme; a Ring "outdoor" stage |
| `Inferno` | `Inferno_World_Free/Maps/Demonstration` | **A lava crater** ringed by rock with an island in the middle | about 400 across, landscape | **The Champions' Ring champion stage** (fight on the island); Gate Run's boss floor |
| `ForestVillage` | `Forest_village/Level/L_showcase_level` | Mountains and a forest clearing with huts (landscape) | about 840 across | Too big to drop in whole. Its huts and trees as pieces |
| `SpaceStation` | `SciFi_Space_Station/Level/L_SciFi_Space_Station` | The **outside** of a space station (hull modules) | 105 x 44 | A backdrop seen through windows; not walkable |
| `OldMine` | `Scene_OldMine/Maps/Industrial_OldMine` | **A prop showroom**, not a mine: one long hall with every mine prop in a row | 120 x 42 | Pieces only: timbers, rails, carts, lamps for Dead Air |
| `Saloon` | `Scene_Saloon/Maps/Historic_Saloon` | **The same kind of showroom**, saloon props | 117 x 42 | Pieces only. Its real rooms are WP maps (`PL_His_Sal_*`) |
| `Clinic` | `Clinic/Maps/Overview` | A prop showroom (holo screens, beds). Its `Clinic` map is a grey blockout | 93 x 69 | Pieces only |
| `Gothic`, `Banners` | their demo scenes | Prop showrooms | | Grok's fill |

**In use:** `PowerPlant` is the tower defense map (2026-11-25, `ADCCArcadeSiege::BuildLocal`). Its annex end is a solid
facade; the way in is a 2 m doorway in each long side of the annex, with closed doors removed on load
(at first by removing them; since the evening, they work).

**Doors work in every set** (`Arcade/DCCSetDoor`, `FOptions::bWorkingDoors`, on by default): found by mesh name and
size, they open when any character comes near and shut behind them. Narrow leaves swing, wide ones slide.

Things learned on the tour:
- **Some walls ignore the Visibility channel** (the Power Plant's end facade and its glass doors), so a sight trace
  walks through what a character cannot. The probes (`DCC.SetProbe`, `DCC.SetProbeWalls`) trace the Pawn channel.
  Still check a route by watching something walk it.
- **Interiors are lit by their own lamps** and look right with `bKeepSun`/`bKeepSky` off. Big windowed halls (the
  Power Plant) need light from outside.
- Some textures stream in over the first seconds (checkerboards on the village). Load a set behind a fade or
  before players arrive.
- The first load of a set compiles its shaders (minutes, once per machine). One first load of the Saloon crashed
  in the engine's own cache threads; the retry was fine.

## Every other pack map, toured 2026-12-05

Zoe: "I don't mind if we copy any layouts" (2026-12-05). All 50 remaining sample maps were loaded as sets on the bench
and filmed (`Saved/TestShots/tour_<Name>/`, and one video, `Saved/TestShots/map_tour_2026-12-05.mp4`). The names
below are not `DCCSets.cpp` aliases yet: load one with its path, `DCC.Set /Game/... sky 3`, and give it an alias when
a game starts using it. Sizes are the loaded bounds; a landscape map's bounds run to its whole terrain.

**Best picks:** `Diner`, `BeachHouse` and `UndergroundSciFi` for Dead Air; `Forge` for the mountain mine's lava levels;
`ResearchRoomA` for a Gate Run lab; `Jungle`, `HiddenShrine` and `Tropical` as Ring stages; `Villa` and `Tropical` as
Safe Rooms; `SynthWorld` and `Cyberpunk` for Neon Mile; `SoulSlum` and `ThaiMarket` for Repo Rally districts;
`EgyptTemple` and `Sewer` as DCD dungeon floors.

Caveats: most insides are dark without the map's own sun (the tour strips it), so give a set light or keep its sun.
Several maps still show the grey checker on some walls (missing materials: `CaveCamp`, `ModernHouse`, `Geothermal`,
`SoulCave`, `UndergroundSciFi`, `StarterMap1`). Over ~5000 actors (`DesertTemple`, `MapsDemo`, `SciFiCity`,
`SubwayTunnels`, `SynthCity`) test the frame rate first. `Geothermal` crashed the graphics driver once on its first
load; the retry was fine.

| Name | Map | What it really is | Size (m) | Use it for |
|---|---|---|---|---|
| `Brutalist` | `Abandonned_Brutalist/Level/L_abandonned_Brutalist` | overgrown concrete ruin: terraces, courtyards, an autumn tree | 186 x 292 x 50 | Gate Run "ruins" theme; a Ring outdoor stage on the top terrace |
| `AlienCave` | `Alien_Cave_biome/Level/L_alien_cave` | a chunk of purple-lit alien rock, dark inside | 89 x 84 x 56 | Zophie's lair; a Gate Run cave room |
| `Monolith` | `Alien_Portal/Level/L_monolith` | a dark rocky field with one glowing black monolith | 103 x 268 x 33 | Dead Air at night; too dark and empty to carry a game alone |
| `Ancient` | `Ancient_civilization/Level/L_Ancient_civilization_level` | a canyon with red ancient machine rings and walkways | 504 x 557 x 106 | Gate Run "lost civilisation" floor; a boss approach |
| `BeachHouse` | `Beach_house/L_level_showcase/L_showcase_level` | a wooden house on a tropical beach, palms, fire in the hearth, **6 working doors** | 75 x 70 x 25 | **Dead Air**: a haunted beach house; a Safe Room "vacation" |
| `CaveCamp` | `Cave_Camp/Levels/L_showcase` | turquoise cave pool under a hill; some walls draw the grey checker (missing material) | 172 x 172 x 39 | Pieces (already used in Room 01); the pool as a Fourteener rest stop |
| `CaveBiome` | `Cave_Camp/Levels/L_biome` | pine forest landscape with a trail and a lake (15 actors: landscape + foliage) | 296 x 347 x 54 | Fourteener's lower trail; a Repo Rally country road |
| `Cyberpunk` | `Cyberpunk_City/Level/L_Cyberpunk_city` | a canyon of tall lit towers, neon, **15 working doors**; dark at street level | 632 x 216 x 277 | **Neon Mile** / Repo Rally night city; a Gate Run city floor |
| `DamCity` | `Dam_city/Level/L_dam_city` | a giant dam with saucer-shaped buildings over a red canyon | 453 x 434 x 411 | A Fourteener-style climb up the dam face; Gate Run spectacle floor |
| `DamCityNight` | `Dam_city/Level/L_dam_city_night` | the same at night | same | The same, for a night run |
| `DesertTemple` | `Desert_Temple_Kit/Level/L_Desert_temple` | red rock canyon with a ruined stone temple gate (9190 actors: heavy) | 207 x 326 x 176 | Gate Run desert theme (heavy; test frame rate first) |
| `DesertCave` | `Desert_cave/Level/L_showcase_map` | open desert with mesas and two pyramids | 504 x 523 x 77 | A desert Repo Rally; backdrop. Inside views wash out white (fog) |
| `Diner` | `Diner/Level/L_Showcase_level` | **a neon 1950s diner** in a night parking lot ringed by pines, 2 doors | 504 x 504 x 11 | **Dead Air: the diner**; a Safe Room diner; a Repo Rally stop |
| `EgyptTemple` | `Egyptian_Temple_kit/Levels/L_Egyptian_temple` | a compact stone tomb: dark halls, stairs, purple-lit pools | 88 x 111 x 25 | **A DCD dungeon floor** (tomb crawl); Gate Run rooms |
| `EvilPlanet` | `Evil_planet/Level/L_Evil_planet` | a huge dark industrial wasteland with spires | 1500 x 1029 x 244 | Too big whole; the World Dungeon's deep floors, a boss approach backdrop |
| `HiddenShrine` | `Hidden_shrine/Level/L_hidden_shrine` | a shrine on a rock island under red blossom trees, lanterns; dark from inside | 172 x 250 x 60 | A Ring outdoor stage; Gate Run "shrine" theme |
| `HiddenTemple` | `Hidden_temple/Level/L_hidden_temple` | a sandstone temple carved into a rock stack over turquoise water; dark inside | 306 x 417 x 173 | Gate Run temple theme; a Fourteener-style climb up the rock |
| `IceStation` | `Ice_Station/Level/L_showcase_level` | a huge snowfield and ice shelf in white fog, 4 doors | 2442 x 547 x 104 | Too big whole; the Fourteener's summit snowfield as a backdrop. The pack's pieces are the interior kit we already use |
| `Jungle` | `Jungle_Ruins_Kit/Level/L_Jungle_showcase` | a jungle island with a ring of white temple ruins in the middle, water all round | 273 x 289 x 138 | **A Ring outdoor stage** (the temple ring); Gate Run jungle theme |
| `Kingdom` | `Kingdom_Capital/Levels/L_showcase_map` | a giant river valley landscape (the tour camera could not find an inside) | 652 x 721 x 303 | Too big whole; a backdrop |
| `Forge` | `Legendary_Forge/Maps/L_showcase_forge` | **dark brick dungeon halls with lava running in channels** | 309 x 183 x 135 | **The mountain mine's lower levels** (lava, Ore Vein); a DCD dungeon floor |
| `MapsDemo` | `Maps/Demonstration` | a lab and factory interior full of machines, 9 doors (10921 actors: very heavy) | 254 x 106 x 40 | Gate Run machine room, if the frame rate holds; else pieces |
| `MedievalRuins` | `Medieval_ruins/Levels/L_showcase_level` | forested hills with scattered ruins (landscape) | 493 x 360 x 87 | Gate Run outdoor floor; mostly landscape, few rooms |
| `Megastructure` | `Megastructure_Scifi_World/Level/L_Showcase_level` | a vast dark sci-fi girder structure hanging in space | 561 x 543 x 288 | Gate Run spectacle floor; "between floors" in the World Dungeon |
| `ModernHouse` | `Modern_House_V1/Maps/Demo` | a small dark house, 9 doors, walls still in grey checker (missing materials) | 24 x 25 x 4 | Dead Air small house, once its materials are fixed |
| `Villa` | `Modern_villa_kit/Level/L_modern_villa_showcase` | a modern villa with a pool and palms, 7 doors | 42 x 44 x 12 | **A Safe Room for rich crawlers**; a Primetime "away" set; Dead Air luxury haunt |
| `SubwayTunnels` | `ModularSubwayTunnels/maps/Metro` | a long curved subway tube with lights, 35 doors (7071 actors) | 137 x 290 x 53 | Gate Run "under Denver" (with `Metro`); Repo Rally tunnel |
| `Sewer` | `Modular_Sewer_Kit/Levels/L_sewer_showcase_map` | modular sewer tunnels, very dark (3714 actors) | 163 x 144 x 39 | **A DCD dungeon floor: the sewers**; Dead Air |
| `Planet385` | `Planet385CY/Levels/L_Showcase` | a craggy alien rock island with a dead tree | 196 x 157 x 116 | Gate Run alien theme; a Ring stage on another world |
| `WhiteDesert` | `SF_White_desert/Level/L_showcase_level` | a pale salt desert with rusted tanks and red-stained rock | 224 x 340 x 69 | Gate Run wasteland; a Repo Rally desert scrapyard |
| `Geothermal` | `SF_geothermal_city/Level/L_geothermal_city` | a rocky geothermal valley with a circular town, 25 doors; some ground still grey checker. It crashed the graphics driver once while loading | 556 x 1126 x 84 | Too big whole; Gate Run outdoor floor if it loads reliably |
| `ParagonSample` | `SampleMap/ParagonSample` | a sandy savanna with twisted trees and a ruined arch | 143 x 140 x 48 | A Ring outdoor stage; Gate Run outdoor room |
| `ResearchRoomA` | `SciFiWorld/Maps/SciFiCreaturesResearchRoomA` | **a finished, bright sci-fi lab**: creatures in glowing tanks, desks, a portal | 31 x 21 x 5 | **A Gate Run sci-fi room** or boss lab; Dead Air "the lab"; a Primetime away set |
| `SciFiCliff` | `SciFi_Cliff/Level/l_showcase_map_Scifi_cliff` | a dark sci-fi base dug into a cliff | 704 x 206 x 205 | Gate Run approach; backdrop. Very dark inside |
| `ValleyVillage` | `Sci_FI_Valley_Village/Level/L_showcase_level` | a red-rock canyon village of terraces, 14 doors | 839 x 795 x 124 | Too big whole; Gate Run canyon floor in pieces |
| `SciFiCity` | `Sci_Fi_city/Maps/L_showcase_map` | an enormous sci-fi city of copper towers and domes, 58 doors (10358 actors: very heavy) | 977 x 1552 x 277 | Too big whole; a skyline backdrop |
| `SoulCave` | `SoulCave/Maps/LV_Soul_Cave` | a big brown rock cave with a lit interior; some walls grey (missing materials) | 222 x 214 x 79 | The mountain's cave mouths (already used as pieces); a DCD cave floor |
| `SoulSlum` | `SoulCity/Maps/LV_Soul_Slum` | a hazy slum of shacks stacked up a hillside, lit windows | 1195 x 397 x 210 | **Repo Rally**: a shanty district; Gate Run city floor; backdrop |
| `StarterMap1` | `StarterBundle/CollectionMaps/Map1` | a sci-fi pod in checker (inside views blew out white) | 115 x 95 x 38 | Pieces only |
| `SciFiInterior2` | `StarterBundle/ModularSci_Int/Maps/SciFi_INT_EX2` | dark blue sci-fi corridors and rooms | 21 x 51 x 5 | Gate Run sci-fi corridors (pairs with `HallwayA`) |
| `SciFiInterior3` | `StarterBundle/ModularSci_Int/Maps/SciFi_INT_EX3` | the same corridors, lit blue | 21 x 51 x 5 | Gate Run sci-fi corridors, the lit version |
| `HallwayE` | `StarterBundle/ModularScifiHallways/Maps/SciFi_Example_E_Ext` | a cross of clean sci-fi halls, 5 doors | 31 x 35 x 5 | Gate Run sci-fi hub room |
| `SunTemple` | `Sun_Temple_Kit/Levels/L_Sun_temple_showcase` | a long pale stone temple hall with a sun disc, open to the sky | 322 x 89 x 79 | Gate Run temple boss room; the pieces we already use for the Throne |
| `SynthWorld` | `Synthwave_World/Level/L_Synthwave_world` | **a synthwave city**: purple towers, a neon grid floor, a stars-and-water plaza | 765 x 2055 x 431 | **Neon Mile**; Repo Rally's vaporwave city (already built from these packs) |
| `SynthCity` | `Synthwave_city/Level/L_showcase_synthwave_city` | a neon city of glowing towers under a giant red sunset, 8777 actors | 4447 x 3780 x 70 | Too big whole; Neon Mile skyline backdrop |
| `SynthCreator7` | `Synthwave_creator/Level/L_Synthwave_world_07` | a purple synthwave lake with palms and grid mountains | 1829 x 1800 x 57 | A Den window view; Neon Mile's horizon |
| `ThaiMarket` | `Thai_Market/Level/L_Thai_market` | a market town of stalls and lanes, 34 doors (fog washes the inside views) | 521 x 310 x 23 | **Repo Rally**: a market district; Dead Air night market |
| `Tropical` | `Tropcial_Island_Biome/Level/L_showcase_level` | a sunny palm island with a turquoise pool and sand | 117 x 205 x 17 | **A Safe Room getaway**; a Ring beach stage |
| `UndergroundSciFi` | `UndergroundSciFi/Maps/UndergroundSciFi_Demo` | an underground bunker: rooms, mesh walls, 23 doors; some walls grey checker | 78 x 45 x 15 | **Dead Air: the bunker**; a DCD dungeon floor |
| `Viking` | `Viking_village/Levels/L_viking_village` | a viking village of turf-roof longhouses by a lake in a pine forest, 27 doors | 504 x 623 x 43 | Gate Run village theme; a Ring outdoor stage; Dead Air in the woods |

## The piece kits and their grids

| Pack | Floor grid | Wall pieces (L x T x H cm) | Notes |
|---|---|---|---|
| `AbandonedPowerPlant` | 200, 300 | 300x20x400, 200x20x400, 600x20x400 | 1 m grid, 4 m walls. 7 doors. Cleanest modular kit here |
| `DerelictCorridor` | 510, 480 | 510x20x380 | 5 m grid. All its maps are WP: pieces only |
| `StarterBundle` (modular sci-fi) | 320x360 | 320x30x400 | 3.2 m grid. 289 meshes, 31 doors: the biggest sci-fi kit |
| `ModSci_Engineer` | 330, 360x480 | 360x40x480 | 3.6 m grid, 4.8 m walls |
| `ModSciInteriors` | 610x860 | 610x50x390 | Big room shells |
| `SciFi_Space_Station` | 300x480, 400x450, 200x400 | 50x400x250 | Mixed sizes: use its set rather than its pieces |
| `MetroMaintenanceStation` | 500 | 400x0x280, 1000x100x300 | Tunnels and platforms |
| `Clinic` | 420, 330 | 1040x20x400, 1540x20x450 | Whole-room floor plates (15 x 18 m) |
| `Scene_OldMine` | 250x150 | 1000x100x500 | Timbered tunnel sections |
| `Scene_Saloon` | 1000x200 | 400x10x240 | Western interior |
| `ElderboomVillage` | 200 | 200x20x200, 400x20x200 | Small timber houses |
| `Forest_village` | 350, 540x450 | 350x20x320 | Huts, 7 "big" pieces (cliffs, trees) |
| `Inferno_World_Free` | - | - | Rocks and 14 huge landscape pieces; set only |
| `BroadcastStudio` | 1010 (stage) | 200x30x400 | Studio walls, desks, screens |
| Factory (merged into `/Game/Meshes`) | 200, 400 | 20x500x500 | Shares `/Game/Meshes` with the Game Animation Sample |
| `StageProps` | 540x20 trusses | - | Truss and lighting rigs |
| `SuperGrid` | 200 | - | Prototype grid material and shapes, for blockouts |
| `StylizedVolClouds` | - | - | No meshes: six sky maps (AfterStorm, Cloudy, Foggy, LittleCloudy, S, Storm) to copy settings from |

Props packs (`Gothic_props_1`, `ModernStreetProps_01`, `Barrels_Boxes`, `Torn_Banner_Free`) are Grok's fill
(Part F of `Docs/grok-plan-2026-11-25-fab-packs.md`).
