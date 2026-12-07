# New loot for the boxes: a draft for Zoe's yes/no (2026-12-07)

Fix list #13 asked for "wider variety using generated models". Each row below would get its own model (an image →
Hunyuan3D `.glb`, the way `WarlockCodex/tools/glb/out/round1` was made), a DataTable row, and a slot in the box tables.
Nothing here is built yet. **Cross out what you don't want, and add anything you'd like.** The ones marked ★ are the
picks I would do first: they are useful in a run, not just funny.

Boons are already out of the boxes as of today; a box now also has about a 1 in 3 chance of a torch and better than a
1 in 2 chance of a health or mana potion.

## Weapons

| | Item | Slot | Stats (rough) | The joke |
|---|---|---|---|---|
| ★ | **Ski Pole, Single, Breckenridge Rental** | MainHand | 1d6 Piercing, +1 DEX, reach +1 m | The other one is still on the lift. |
| ★ | **Rockies Bat, Signed by Nobody** | MainHand | 1d8 Bludgeoning, +1 STR | The signature is the bat's own. It practised. |
| | **Ice Axe, Fourteener Approved** | MainHand | 1d8 Piercing, +1 to Climbing | For the summit, or for whoever got there first. |
| | **Light Rail Stop Sign, Pulled Up** | MainHand | 1d10 Bludgeoning, -1 DEX | The train was not stopping anyway. |
| ★ | **Bear Spray, Expired 2019** | MainHand | 1d6 Poison, reach 5 m, blast 2 m | Still works on bears. Better on everything else. |
| | **Green Chile Ladle** | MainHand | 1d6 Fire | Hatch, roasted. The ladle remembers. |

## Armour and trinkets

| | Item | Slot | Stats (rough) | The joke |
|---|---|---|---|---|
| ★ | **Broncos Helmet, Orange Crush Era** | Head | +2 Evade, +1 CON | Smells like 1977 and nacho cheese. |
| | **Patagonia Puffer, One Sleeve** | Body | +2 CON | Warm on one side. Smug on both. |
| ★ | **Altitude Sickness Pills** (consumable) | Pack | +stamina regen for a floor | Mile High. Mile higher. |
| | **Casino Comp Card, Black Hawk** | Trinket | +1 CHA, +5% gold | The house wants you back. The house is a dungeon now. |
| | **Avalanche Beacon, Beeping** | Trinket | Shows the nearest chest | It finds what is buried. It is always beeping. |
| ★ | **Red Rocks Wristband, VIP** | Trinket | +1 CHA, audience hype up | Backstage access to a backstage that is now on fire. |
| | **Hydro Flask, Dented, Stickered** | Trinket | +1 CON, heals 5 on a kill | Each sticker is a national park. One sticker is a threat. |
| | **Bolo Tie, Turquoise** | Trinket | +2 CHA, -1 STR | The tie does the talking. You do the bleeding. |

## Consumables (stack in the pack, drink or eat from the belt)

| | Item | Effect |
|---|---|---|
| ★ | **Oxygen Can, Tourist Grade** | Refill stamina at once |
| | **Rocky Mountain Oysters, Questionable** | +20 HP, -1 CHA for a minute |
| | **Coors Banquet, Warm** | +10 HP, aim wobbles for 20 s |
| ★ | **Trail Mix, All Raisins** | +10 HP over 10 s, food for the hunger bar |

If you say yes to a set, I'll write the image prompts, generate the models, import them with
`Tools/import_glb_pbr.py`, and add the rows through `Tools/gen_loot_content.py`.
