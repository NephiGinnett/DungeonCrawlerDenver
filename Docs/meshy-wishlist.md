# Meshy wishlist (2026-11-30)

Models worth generating now that the Meshy subscription is back, in priority order. Each has a prompt to paste into
Meshy's text-to-3D. Shared notes for all of them:

- **Download as `glb`, Resize off, Origin Bottom.** Drop them in Downloads and tell Claude what they are.
- **Characters: download the plain textured model, not the rigged one.** Meshy's rigged exports keep only colour and
  glow; the textured export keeps the full material (normal, roughness, metal). Claude rigs them onto the shared crawler
  skeleton afterwards (`Tools/unify_rig.py` / `rig_to_shared_skeleton.py`), so every crawler animation plays on them.
- **Characters: ask for an A-pose or T-pose, standing, arms clear of the body**, one person, no base or platform. That is
  what rigs cleanly.
- **Style to match the game:** "stylized realistic, game-ready, PBR textures". Keep props to one object each.

## Decided 2026-11-30: people come from the NPC Forge, not Meshy

Townsfolk and the arena shopkeeper are built with the NPC Forge (MakeHuman bodies with CC0 clothes on the shared crawler
skeleton: `Tools/npc_forge.py --cast SourceArt/Townsfolk/cast.json`), so every crawler animation plays on them. The four
base camp prompts below are kept only as a fallback. Meshy is for creatures, one-off characters, and **armour pieces**.

## Armour pieces to make with Meshy (rigid gear that snaps onto any body)

Our gear system hangs rigid pieces on four sockets every body has: right hand, left hand, head, and upper back/chest
(`hand_rSocket`, `hand_lSocket`, `headSocket`, `spine_03Socket`). Pieces that sit on one bone and do not have to bend
work best: helmets, pauldrons, a breastplate, a shield, a cape clasp. Generate each as **one object, no body inside,
centred, game-ready, PBR**. Origin Bottom is fine; the gear bench nudges the fit.

Helmets (head):
1. > Medieval steel nasal helmet, simple dome with a nose guard, slightly battered, single object, PBR, game-ready.
2. > Ornate gladiator helmet with a crest of red horsehair and a grilled visor, polished bronze, single object, PBR, game-ready.
3. > Fantasy elven circlet helmet, thin silver band with a leaf-shaped crest, single object, PBR, game-ready.
4. > Old-west lawman's ten-gallon hat in worn brown leather with a silver band, single object, PBR, game-ready.

Shoulders (upper back; one model that covers both shoulders reads best on a rigid socket):
5. > Pair of heavy steel pauldrons joined by a leather strap across the back, layered plates with rivets, single object, PBR, game-ready.
6. > Pair of gladiator leather and bronze shoulder guards on a harness, single object, PBR, game-ready.

Chest (upper back socket, sits over the torso; keep it shallow so arms do not clip):
7. > Steel breastplate cuirass with a central ridge and leather side straps, no arms, no body inside, single object, PBR, game-ready.
8. > Studded leather chest armour vest, no sleeves, no body inside, single object, PBR, game-ready.
9. > Lawman's leather vest with a tin star badge, no body inside, single object, PBR, game-ready.

Shields (left hand):
10. > Round wooden shield with a steel boss and iron rim, painted red and gold, single object, PBR, game-ready.
11. > Tall gladiator scutum shield, curved rectangle, bronze trim, single object, PBR, game-ready.

Belts and extras (back socket):
12. > Leather belt with pouches, a dagger sheath and a coin purse, single object, PBR, game-ready.
13. > Short cape with a gold clasp, hanging straight down from the shoulders, single object, PBR, game-ready.

For the arena merchant: 2, 6, 11 and 12 over his chainmail tunic. For Sheriff Dusty: 4 and 9.

## Floor 1: base camp (Fort Tiner) — fallback prompts (the Forge is building these people)

1. **Sheriff Dusty** (the lawman at the gate; ten-gallon hat)
   > Stylized realistic game character, weathered frontier sheriff in his fifties, dusty brown duster coat over a vest,
   > tin star badge, ten-gallon hat, holstered revolver, handlebar moustache, tired kind eyes, boots, standing in A-pose,
   > full body, PBR textures, game-ready.
2. **Ma Ore** (runs the camp's food and supplies; miner's helmet)
   > Stylized realistic game character, sturdy middle-aged woman camp cook and quartermaster, rolled sleeves, leather
   > apron with tools and a ladle, miner's helmet with lamp, work boots, warm stern face, standing in A-pose, full body, PBR
   > textures, game-ready.
3. **Old Gus** (old prospector; miner's helmet)
   > Stylized realistic game character, wiry old gold prospector in his seventies, long grey beard, patched overalls over a
   > flannel shirt, suspenders, battered miner's helmet with lamp, pickaxe on his back, standing in A-pose, full body, PBR
   > textures, game-ready.
4. **Banjo Bea** (the camp musician; ten-gallon hat)
   > Stylized realistic game character, young woman folk musician, cowboy hat, denim jacket covered in patches, long
   > braid, banjo slung on her back, bright scarf, boots, cheerful, standing in A-pose, full body, PBR textures, game-ready.

## Floor 1: the Mountain and the Center

5. **Mountain raptor** (the birds that dive at climbers; now built from shapes)
   > Stylized realistic large mountain raptor, hawk-eagle hybrid, wings spread wide in a glide, sharp hooked beak, talons
   > out, brown and gold plumage, single creature, PBR textures, game-ready.
6. **The old miner's skeleton** (sits against the Center's wall with his note and dynamite pack)
   > Stylized skeleton of an old miner sitting slumped against a wall, legs out, tattered miner's clothes and helmet,
   > canvas pack beside him with sticks of dynamite poking out, single object, PBR textures, game-ready.
7. **Amethyst crystal clusters** (dressing for the boss's cavern, to match the Amethyst Colossus)
   > Cluster of large glowing purple amethyst crystals growing out of black rock, single prop, emissive purple veins, PBR
   > textures, game-ready.
8. **Mine cart full of platinum ore**
   > Old rusty mine cart on rails full of pale silver platinum ore chunks, single prop, PBR textures, game-ready.

## Floor 2: the colosseum (Docs/floor-02-rift.md)

9. **The shopkeeper of the waiting room** (sells the floor's temporary gear)
   > Stylized realistic game character, flamboyant arena merchant, gold-trimmed robes, many rings, a coin purse belt, a
   > tray of weapons hanging from a harness, grinning, standing in A-pose, full body, PBR textures, game-ready.
10. **Jungle camp monsters, two kinds** (the jungler's first rounds)
    > Stylized fantasy jungle beast, moss-covered wolf with glowing green eyes and bark armour, single creature standing,
    > PBR textures, game-ready.
    > Stylized fantasy jungle brute, huge red-skinned gorilla-like creature with thorny brambles growing from its back,
    > single creature standing, PBR textures, game-ready.
11. **Tall brush clump** (the hiding grass at the lane edges)
    > Dense clump of tall wild grass and reeds, about two metres tall, stylized, single prop, PBR textures, game-ready.
12. **The Nexus crystal** (the finale's target)
    > Huge glowing blue crystal on an ornate stone pedestal with gold trim, floating rune rings around it, single prop,
    > emissive, PBR textures, game-ready.

Already in: the Amethyst Crystalline Colossus (the Center's boss) and the Crimson Colossus (its golems), 2026-11-30.
