# Friday scripts and Grok prompts (2026-12-03)

Friday list, section 5. Four pieces, in the order they would play on Friday:

1. The trailer, sent Friday morning: "Deep in the mountain, something is stirring. Humming."
2. The "Elsewhere..." cut, played right after the Five One music video: the Emperor watches, and gives the thumbs down.
3. The boss intro, played the first time a party crosses the line into the Center, with the screenshots to feed Grok.
4. Profile portraits for when someone is speaking.

House rules for every prompt below: original characters only, no book characters, no real logos. Hiss's voice follows
`Docs/dungeon-tone-bible.md`: a beloved late-night host who is a little too delighted. Grok clips are short (about 6 to 10
seconds each), so every script is cut into shots that each stand alone as one generation. Stitch them with ffmpeg
(`D:\Tools\ffmpeg`) or any editor.

---

## 1. Friday-morning trailer: "Something is stirring"

**Length:** about 45 seconds, 6 shots. **Music:** low drone that builds, then cuts to silence before the title. **Feel:** a
nature documentary that slowly realises it is a horror film.

| # | Shot (Grok prompt) | On screen / voice |
|---|---|---|
| 1 | *Slow aerial push toward a lone 14,000-foot Colorado peak at dusk, snow on the summit, a tiny red light blinking at the very top, wind, cinematic, 35mm film grain.* | Title card, small: **MOUNT FOURTEENER, COLORADO** |
| 2 | *Inside an abandoned 1890s gold mine, a lantern hanging from a timber prop sways on its own, dust trickles from the ceiling, the camera creeps forward down the tunnel, dim warm light, faint purple glow far ahead.* | HISS (V.O., hushed, delighted): "Deep in the mountain..." |
| 3 | *Extreme close-up of a cracked rock wall veined with glowing violet crystal; the veins pulse slowly like a heartbeat; tiny pebbles vibrate and hop on a ledge.* | HISS (V.O.): "...something is stirring." |
| 4 | *A wide underground cavern lit by rivers of lava, a huge shape under the stone floor moves, the floor bulges and cracks in a line toward the camera, red rocks rise and hover in the air, low humming.* | Sound: the hum swells. HISS (V.O.): "Humming." |
| 5 | *Five adventurers in mismatched modern clothes and scavenged armour stand at the mouth of a cavern, lit purple from inside, backs to camera, one holds a torch, one checks a shield, one cracks their knuckles.* | HISS (V.O., cheerful again): "Tonight, five lucky crawlers go and say hello." |
| 6 | *Smash cut to black. Then the cavern floor erupts; a giant red-rock creature made of crystal and stone bursts upward roaring, glowing violet seams, lava spraying, camera shakes.* | Black. Title: **DUNGEON CRAWLER DENVER** / **FRIDAY.** / small: *Floor One. The Center.* |

Optional end tag (2 s): Hiss at his gold desk, pointing at the camera. "Don't be late. The mountain won't wait."

**Reference shots for Grok (taken 2026-12-04, no HUD or nameplates), in `Saved/GrokRefs/mountain/`.** Attach them with
*"match the style of the attached game screenshots: stylised 3D game look, not photoreal"*:

| Trailer shot | Attach |
|---|---|
| 1 (the peak) | `1_mountain_face.png`, `2_summit.png` (the mountain is a stepped rock tower with ledges, a flag and a gong at the summit) |
| 2-3 (the mine, the glow) | `4_mine_hall_mouth.png` (lantern-lit hall, purple glow at the mouth) |
| 4, 6 (the floor bulges, it bursts up) | `5_resinator_surfacing.png`, `6_resinator_vs_crawler.png` |
| 5 (five crawlers at the mouth) | `4_mine_hall_mouth.png` plus the crawler shots from `Saved/GrokRefs/send/` |
| End tag (Hiss) | `3_hiss_desk.png` |

Game footage that cuts in well between shots 3 and 4: the new crawl reel on the Safe Room TVs
(`Content/Movies/TV/CrawlReel_Floor1.mp4`), or any 2-3 s of it.

---

## 2. "Elsewhere..." (after the Five One music video)

**Length:** about 25 seconds, 4 shots. A cut-away in the style of a role-playing game's secret ending: the show had a
second audience the whole time. Uses the **Emperor** model (`SourceArt/Emperor/Emperor_a.png` as Grok's reference image;
toga, laurel wreath, red and gold drape, glasses). He is an original character here, a patron of the show. He never says a
real name, and his lines never say who he "really" is.

| # | Shot (Grok prompt, with the Emperor image as reference) | On screen / voice |
|---|---|---|
| 1 | *Black screen. White serif text fades in, centred.* | **Elsewhere...** (hold 2 s, fade) |
| 2 | *A dark private viewing box high above a vast alien arena, velvet curtains, a single golden throne-like chair facing a huge glowing screen that shows a pink-lit concert stage. The man in a Roman toga and laurel wreath sits in the chair, chin on his fist, unreadable, the screen light flickering on his glasses.* | Sound: the last chord of the Five One song, muffled, as if through glass. |
| 3 | *Close-up of the man in the toga. He watches. A long beat. He slowly extends his arm and turns his thumb down, the way an emperor did at the games. Calm, deliberate.* | No words. One low drum hit as the thumb turns. |
| 4 | *A servant's hand rings a small brass bell beside him. On the giant screen, the concert feed cuts to a map of a mountain, and a red mark appears deep inside it.* | THE EMPEROR (quiet, bored): "Again. Somewhere deeper." Cut to black. |

Notes for Grok: keep it dim and still; the drama is the thumb. If Grok can't do the bell and the map in one clip, end on
shot 3 and put the line over black.

---

## 3. Boss intro: the Red Rock Resinator

**When:** the first time a party crosses the glowing line into the Center (the game already plays `MC_BOSS_START` there;
this is the cutscene version). **Length:** about 35 seconds, 5 shots, skippable by holding Space like the Five One.

| # | Shot | Voice |
|---|---|---|
| 1 | The hall: crawlers walk down the slope toward the glowing mouth; lanterns, stalactites. | HISS (V.O.): "Folks, we are live from the bottom of the Lucky Tuesday, and I have goosebumps. I don't have goose. I have bumps." |
| 2 | The cavern: lava channels, the golems on their pillars, the purple haze. The camera floats in over the line. | HISS: "This is the Center. The miners called it the Platinum Room. They also called it 'where Earl went.'" |
| 3 | The floor bulges and splits; red rocks float up. | HISS: "The thing that lives here hums. Nobody knows why. Here's a tip: when the humming gets louder, so should your running." |
| 4 | The Resinator bursts up, roars, rocks orbit it. Title slam: **THE RED ROCK RESINATOR**, small: *Platinum Mine. Floor One Boss.* | Sound: roar, then the boss music's first downbeat. |
| 5 | Quick cuts of the golems lighting up their hum rings. | HISS: "Break the golems' hum, and it gets tired. Leave them be, and it gets... *enthusiastic*. Good luck! I mean it! Mostly!" |

### Helpful screenshots to feed Grok (take these in game)

All are one-liners for `Tools/run_test.py` on `DCCClimbGameMode` with `DCC_TEST_URL="?Mountain=1?NoIntro=1"`, or the same
commands in the dev console:

| For shot | Command | What it shows |
|---|---|---|
| 1 | `DCC.Mountain center 0` | the top of the hall, looking down at the mouth |
| 2 | `DCC.Mountain center 2` (or 3) | inside the cavern; add `DCC.CenterExposure` to brighten for a reference image |
| 3-4 | `DCC.Mountain center 3`, wait 10 s | the Resinator surfacing (it emerges once a fighter is inside) |
| 5 | `DCC.Mountain center 1` to `5` | the five spots inside the cavern; one of them faces a golem with its hum ring |
| character refs | the pose bench (POSE BENCH button) or the Crawlers tab | each crawler's body for "keep these people" prompts |

---

## 4. Profile portraits

**Goal:** a square portrait for each speaker, shown beside their line. Two styles were asked for: "our ideal of the
person", or "a cleaned-up version of their model". Do the cleaned-up version first; it matches the game.

**How:** take each crawler's picture on the pose bench (front, shoulders up, neutral light) and give it to Grok with:

> *Portrait of this character, head and shoulders, facing slightly left of camera, same face, hair, clothing and colours as
> the reference, cleaned-up stylised 3D game art, soft studio key light from the left, dark teal gradient background, sharp
> focus, friendly confident expression, square 1:1, no text.*

Per person, add one line about who they are so Grok keeps what matters:

| Speaker | Add to the prompt |
|---|---|
| CJ | *bearded man in a flaming hockey jersey, cheeky grin* |
| Scott | *keep the office look from the reference* |
| Kyle | *keep the open, arms-wide energy of the reference* |
| Marcel | *keep the dice and wings motif from the reference* |
| Vaughn | *keep the reference outfit exactly* |
| Zoe | *long wavy hair, keep the dress and shield from the reference* |
| Hiss Cranson | *a lizard talk-show host in a gold jacket, big showman smile, studio lights behind* |
| Cillinan, the bartender, casino staff | *as the reference; job uniform visible* |

Save them as `Content/DCC/UI/Portraits/<Name>.png` (CJ.png, Hiss.png, ...), 512x512. The HUD will pick them up by name
once the speaker panel is wired (not built yet; it is a small follow-up once the pictures exist).
