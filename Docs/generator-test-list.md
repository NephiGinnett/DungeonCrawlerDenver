# Things to try on the local 3D generator (2026-12-05)

Every item here is in the game already but has **no model at all** (it shows nothing worn and nothing on the floor) or
wears a borrowed one. Found by reading the live tables (`DT_DCCEquipment`: 13 rows with no mesh) and the code.
Sizes are real-world, so the importer can fit them. Rigid things only: one solid object, no moving parts, no clothing
that has to bend with the body.

## Round 1: the easy ones (one simple shape, good first tests)

| Item (row) | Slot | Size | Prompt |
|---|---|---|---|
| Hard Hat, Decorative (`DecorativeHardHat`) | Head | 30 cm | A yellow plastic construction hard hat with a peeling "DECORATIVE ONLY - NOT FOR SAFETY" sticker on the front. |
| Bifocals, Someone Else's Prescription (`SomeoneElsesBifocals`) | Head | 14 cm wide | Thin gold wire-frame bifocal reading glasses with a visible line across each lens, one arm slightly bent. |
| Canary Cage, Vacancy (`CanaryCageVacancy`) | Trinket | 25 cm tall | A small round brass birdcage with a hook on top, an empty swing perch inside, the door open, and a little paper tag reading "VACANCY". |
| Rattler Fang on a String (`RattlerFangNecklace`) | Trinket | 6 cm fang | A single curved white rattlesnake fang tied to a short leather cord with a knot. |
| Resinator Heartstone (`ResinatorHeartstone`) | Trinket | 10 cm | A rough purple crystal geode, split open, glowing violet from the inside. (Matches the Resinator boss's purple.) |
| Boombox (`Boombox`, now a kitchen appliance) | Main hand | 55 cm wide | A chunky 1980s silver boombox with two big round speakers, a cassette deck in the middle and a carry handle on top. |

## Round 2: more detail (still rigid)

| Item (row) | Slot | Size | Prompt |
|---|---|---|---|
| Miner's Lamp Helmet, Still Lit (`MinersLampHelmet`) | Head | 30 cm | An old dented leather-and-tin miner's helmet with a brass carbide lamp mounted on the front. |
| Noise-Cancelling Headset (`NoiseCancellingHeadset`) | Head | 20 cm | Black over-ear office headset with thick padded cups and a thin boom microphone on the left side. |
| Platinum Dust Respirator (`PlatinumDustRespirator`) | Head | 15 cm | A grey half-face industrial respirator with two round pink filter cartridges and elastic straps. |
| Crown of Middle Management (`CrownOfMiddleManagement`) | Head | 20 cm | A cheap gold-painted plastic crown with a corporate ID badge clipped to the front and paperclips hanging from the points. |
| Halo of Maximum Engagement (`HaloOfMaximumEngagement`) | Head | 30 cm ring | A thin glowing golden ring halo with small heart and thumbs-up icons spaced around it. |
| Undisputed Title Belt (`UndisputedTitleBelt`) | Trinket | 1 m long | A pro-wrestling championship belt: black leather strap, huge gold centre plate with a mountain and the word UNDISPUTED, smaller side plates. Lay it flat. |

## Not for the generator yet

- **Foreman's Leather Apron, Claim Jumper's Duster** (Body): clothing has to bend with the body. A generator gives a
  stiff shell. Fine as the thing that lies on the floor (`GroundMesh`), not as what is worn.
- **The Fourteener's raptors** (`ADCCMountainBird`) are cylinders and spheres today. A generated bird would be stiff
  (no wing flaps), but even a stiff hawk gliding and diving would beat the shapes. A good Round 3 test:
  *"A large golden eagle with wings spread wide in a glide, talons tucked, side view."* About 2 m wingspan.

## How each one comes in

Export each as `.glb` (or `.fbx`) and drop it in `SourceArt/Generated/<RowName>/`. Claude imports it into its own folder
(never a shared one: Meshy props in one folder once shared one material), fits it to the size above, sets the row's
`Mesh` (and `GroundMesh` for things worn), and checks the grip on the pose bench.

---

# Damage skin digits: prompts for Grok

A 3D generator is the wrong tool for these. Damage numbers are flat pictures facing the camera, and Grok draws 2D far
better. One image per skin, same layout every time, so the game cuts the digits apart automatically
(tested 2026-12-05 on Zoe's Ore Vein sheet: all ten came out clean).

**Done (2026-12-05):** Ore Vein, Sponsor Gold, Mile High, Neon Mile, Final Notice, each in `SourceArt/DamageSkins/<Theme>/`
and in the game as a picture skin. The prompts below are kept for the next theme.

**Adding a sheet:** `python Tools/cut_damage_digits.py <Theme> --rim R,G,B` (add `--erode 3` if a ring of the background
colour is left round the digits, as Final Notice had), then `Tools/import_damage_digits.py <Theme>` as a commandlet, then
one line in `UI/DCCDamageSkins.cpp` with `Digits = <Theme>`.

**Crits need no second sheet.** The game draws a crit from the same digits, bigger, brighter, and on a coloured burst
behind the number.

Copy one whole block below into Grok. Each one is complete.

## Sponsor Gold

```
A sprite sheet of the ten digits 0 1 2 3 4 5 6 7 8 9 for a video game damage counter, arranged in a 5 by 2 grid (top row 0 to 4, bottom row 5 to 9) on a square image. Every digit is the same height, centred in its own cell, with clear empty space between cells, nothing touching the edges, and no other text, letters or symbols anywhere. Bold, chunky, slightly italic display numerals with a thick dark outline and a thin bright glowing rim so they read over both dark caves and bright sky. Flat solid pure magenta background (#FF00FF) with no gradient, shadow, grain or texture on it. Output as a PNG. Style: polished gold foil numerals with a bright top highlight, a deep brown outline and a tiny sparkle on each digit.
```

## Mile High

```
A sprite sheet of the ten digits 0 1 2 3 4 5 6 7 8 9 for a video game damage counter, arranged in a 5 by 2 grid (top row 0 to 4, bottom row 5 to 9) on a square image. Every digit is the same height, centred in its own cell, with clear empty space between cells, nothing touching the edges, and no other text, letters or symbols anywhere. Bold, chunky, slightly italic display numerals with a thick dark outline and a thin bright glowing rim so they read over both dark caves and bright sky. Flat solid pure magenta background (#FF00FF) with no gradient, shadow, grain or texture on it. Output as a PNG. Style: icy blue granite numerals with snow caps on top of each digit and a white frost outline, like a Colorado mountain trail sign.
```

## Neon Mile

(Green background, not magenta: pink neon on magenta would be cut away with the background.)

```
A sprite sheet of the ten digits 0 1 2 3 4 5 6 7 8 9 for a video game damage counter, arranged in a 5 by 2 grid (top row 0 to 4, bottom row 5 to 9) on a square image. Every digit is the same height, centred in its own cell, with clear empty space between cells, nothing touching the edges, and no other text, letters or symbols anywhere. Bold, chunky, slightly italic display numerals with a thick dark outline and a thin bright glowing rim so they read over both dark caves and bright sky. Flat solid pure green background (#00FF00) with no gradient, shadow, grain or texture on it. Output as a PNG. Style: glowing hot pink and cyan neon tube numerals with a soft outer glow, synthwave style. No green anywhere in the digits or their glow.
```

## Final Notice

```
A sprite sheet of the ten digits 0 1 2 3 4 5 6 7 8 9 for a video game damage counter, arranged in a 5 by 2 grid (top row 0 to 4, bottom row 5 to 9) on a square image. Every digit is the same height, centred in its own cell, with clear empty space between cells, nothing touching the edges, and no other text, letters or symbols anywhere. Bold, chunky, slightly italic display numerals with a thick dark outline and a thin bright glowing rim so they read over both dark caves and bright sky. Flat solid pure magenta background (#FF00FF) with no gradient, shadow, grain or texture on it. Output as a PNG. Style: red rubber-stamp ink numerals, slightly smudged, like an overdue bill stamped PAST DUE, with a cream paper-coloured rim.
```

## Before sending a sheet over

- All ten digits are there, in order, and none is cut off.
- The background is one flat colour, with nothing else on it (no frame, no stray letter: a stray mark becomes part of a digit).
- Save it as a PNG if Grok offers the choice. A JPG works, but its edges are a little rougher.
- Drop it in `SourceArt/DamageSkins/<Theme>/`, or just paste it in chat.
