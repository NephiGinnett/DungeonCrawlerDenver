# Chat emotes to draw (for Grok)

Dungeon Crawler Denver shows a fake live-stream chat. The viewers spam made-up emotes. Today each emote is shown as a stand-in speech bubble. Please draw one picture for each emote below.

## How to deliver them

- **One PNG per emote**, named exactly as in the **File** column (for example `BORANT_W.png`). Capitals and underscores matter.
- **256 × 256 pixels, transparent background.** The game shows them at about 18 to 24 pixels tall in chat, so they must still read when tiny.
- **Sticker style:** one bold subject, a thick dark outline, flat colours with one simple highlight, and little fine detail. Think chat emote, not illustration.
- **Keep them one set:** the same outline weight, the same lighting direction, and a similar amount of padding around the edge (about 8%).
- **No real people, brands, logos or real streaming-site emotes.** These are invented, in-world emotes. Letters are fine where the emote is a letter (W, F, GG).
- **Palette:** the menus are dark steel with brass gold (#C9A45C), warm white (#ECE7DC), win green (#7FDB8E) and loss red (#F26B63). Bright colours are fine; they just need to pop on a dark background.
- Drop the files in `Content/DCC/UI/Emotes/`. The game loads them from that folder, so no editor import is needed.

## The 15 emotes the chat already uses

| File | Chat token | What it means in chat | What to draw |
|---|---|---|---|
| `BORANT_W.png` | `:BORANT_W:` | A win, as the show's owners see it | A huge bold gold **W** stamped like a corporate wax seal, with a tiny cog-and-crown mark in the seal's rim |
| `COLLAPSE_SOB.png` | `:COLLAPSE_SOB:` | Crying because everything fell apart | A round cartoon face sobbing two waterfalls of tears, with little chunks of ceiling rubble bouncing off its head |
| `DEBT_STONKS.png` | `:DEBT_STONKS:` | "Line goes up" (and it's your debt) | A fat green arrow shooting up and to the right out of a pile of red "PAST DUE" envelopes |
| `RATIO.png` | `:RATIO:` | Called out, out-scored | Two bar-chart bars side by side, one towering and one tiny and sad, with a pointing hand jabbing at the tiny one |
| `FLOOR_KEKW.png` | `:FLOOR_KEKW:` | Laughing so hard the floor cracks | A skull in a yellow hard hat, cackling with its jaw wide open, a crack splitting the floor under it |
| `SPONSOR_HEART.png` | `:SPONSOR_HEART:` | Love, brought to you by a sponsor | A glossy red heart wearing a gold sponsor ribbon and a dangling price tag, with one coin sparkle |
| `SYNDICATE_POG.png` | `:SYNDICATE_POG:` | Total shock and hype | A wide-eyed face with its jaw on the floor, lit from above by a purple studio spotlight |
| `GG_CRAWLER.png` | `:GG_CRAWLER:` | Good game, crawler | Two scuffed fingerless gloves fist-bumping, with a spark burst and a small **GG** in the spark |
| `REPO_SMUG.png` | `:REPO_SMUG:` | Smug (the repo man got you) | A half-lidded smug face in a tow-truck driver's cap, twirling a tow hook on one finger |
| `AUDIT_STARE.png` | `:AUDIT_STARE:` | Judging you silently | One huge unblinking eye behind wire-rim glasses, peering over the top edge of a clipboard, in icy blues |
| `TIER_UP.png` | `:TIER_UP:` | Leveled up / a better loot box | A treasure chest bursting open with a big up-arrow and gold-and-purple light rays |
| `FORECLOSED_F.png` | `:FORECLOSED_F:` | Paying respects | A keyboard keycap with a bold **F**, a tiny house with a "FORECLOSED" sign beside it, and one lit candle |
| `CAR_GO_ZOOM.png` | `:CAR_GO_ZOOM:` | Speed, a car chase | A tiny tow truck at full speed with speed lines and a puff of flame from the exhaust |
| `RING_W.png` | `:RING_W:` | A fight won in the Ring | A gold championship belt with a big **W** on its plate |
| `CLEAN_PASS.png` | `:CLEAN_PASS:` | Passed inspection, flawless | A gloved thumbs-up with a big green checkmark stamp and one sparkle |

## Optional: 5 more, one per game mode

The chat doesn't use these yet. If you want them, I'll add chat lines that use them.

| File | Chat token | What it means | What to draw |
|---|---|---|---|
| `GHOST_CAM.png` | `:GHOST_CAM:` | Dead Air: caught one on camera | A little sheet ghost waving at a handheld camcorder with a red REC dot |
| `SUMMIT_FLAG.png` | `:SUMMIT_FLAG:` | Made it to the top of the mountain | A snowy peak with a small flag planted on top and a burst of confetti |
| `MAYOR_GOAT.png` | `:MAYOR_GOAT:` | The Mountain's goat mayor | A stern mountain goat wearing a red mayoral sash and a tiny top hat |
| `LAVA_RUN.png` | `:LAVA_RUN:` | Running from the eruption | A little crawler sprinting, with a wave of orange lava right behind them |
| `HISS_MIC.png` | `:HISS_MIC:` | The host is talking | A grinning lizard talk-show host in a gold jacket, holding an old-style microphone |

## Checking them

After the files are in the folder, open the Tab menu, go to **SOCIAL**, and click **CHATTER (show)**. The live chat ticker beside the **LIVE** badge uses them too. An emote that is missing a file still shows its stand-in bubble, so they can arrive a few at a time.
