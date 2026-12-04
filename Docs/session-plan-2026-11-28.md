# Session plan, 2026-11-28 night

Progress as of 7:38 AM. She said keep building before any cook. She has not playtested this DLL. Itch is still `2026-11-27.2347`.

Latest editor DLL: `UnrealEditor-DungeonCrawlerDenver.dll`, 10,018,304 bytes, 2026-11-28 7:38 AM. Real link. No numbered hot-reload DLL. Play (dev) picks it up the next time the editor is opened. Friends on the itch zip do not have any of this.

The 1:37 AM DLL (10,006,016 bytes) had the night list except the mountain. The 7:38 AM link kept that and added the mountain crew. The 1:09 AM DLL (9,971,200 bytes) had ally idle, the in-memory pose-bench share, and the online climb pull. Those are still in the 7:38 AM DLL. The party file is on disk now, not memory only.

Do not commit. Do not invent friends' D&D character names. Do not build parked games (Repo Rally, Neon Mile). Do not cook until she says this pass is enough.

## Connection shots she left in `Error Messages/`

Two party-menu screenshots, 1:16 AM, while she was hosting.

- First: 3 crawlers (Zoe, Kyle 99 ms, Vaughn 117 ms). Marcel is not in the list. Orange text is a connection timeout, rewritten as firewall / Tailscale advice. That advice is wrong on the host. The party list was already up. UPnP still says the router did not answer. That line is the old backup, not the reason they joined.
- Second, 12 seconds later: Marcel is back at 76 ms. Orange text is the engine closing one EOS connection: `SendTo` failed with error 33 (`SE_ECONNREFUSED`). The remote address is an EOS user. `UniqueId` reads `NULL:Teek-...`, so that connection never had a proper player id. Bodies can still be standing when the connection is marked to close. That matches "Marcel dropped when Vaughn joined, but everyone was still in the lobby."
- EOS closes the game connection after the peer's relay link is already closed. One refused send drops that one player. It does not end the party.
- Floating `BP_ThirdPersonCharacter_...` is a pawn whose nameplate never got the crawler name. The party list already knows the name (it uses the player state). The 7:38 AM DLL falls back to that player-state name on the client. The host still does not write the display name once so it replicates. An unpossessed leftover pawn can still show the class name.
- Shiny Vaughn and Shadow Vaughn are summoned allies. The screenshots were the hologram material. The 7:38 AM DLL uses a gold rim and a pulse instead. Not seen in game yet.

## This list

| Item | What "done" means | State |
|---|---|---|
| Pose bench persists | Friends' nudges land in `Saved/DCCBenchParty.json`, load after the local save, and go back out in the share. Not written into the Content file. | In the 7:38 AM DLL. Not playtested. She had not tried the earlier share. |
| Shiny | Glitter and glow. No hologram text. | In the 7:38 AM DLL. Not playtested. |
| Dismiss allies | A menu button. They stay gone. `BringAlong` does not respawn them. | In the 7:38 AM DLL. Not playtested. The summon panel was not made taller, so the button can sit under the list. |
| Booth guns | Confetti Crossbow, Nail Gun, Flare Gun go into the bag as normal weapons. Tickets still pay. | In the 7:38 AM DLL. Not playtested. |
| Old lobby | Two clicks on a menu button. No 20 second wait. | In the 7:38 AM DLL. Not playtested. |
| Menu | Pose bench and chat on the top row, so large text cannot hide them. | In the 7:38 AM DLL. Not playtested. |
| Classes | The card names the lessons and spells. Offers that match skills you use, plus some that do not. Every class stays pickable. | In the 7:38 AM DLL. Not playtested. No new skill-use counter beyond the ranks already stored. |
| Aim, crouch, slide | Aim pulls the camera onto the weapon. Ctrl crouches. Ctrl while sprinting slides. No new key. Climbing still owns the wall. | In the 7:38 AM DLL. Not playtested. Rover Ctrl is still fly-down. |
| Play log | `Saved/Logs/DCCPlay.log` gets joins, travel, and drops, with the time. | In the 7:38 AM DLL. Not playtested. |
| Host banner | A dropped friend does not tell Zoe to fix her firewall or use Tailscale. | In the 7:38 AM DLL. Not playtested. The EOS close itself is not patched. |
| Nameplates | Empty display name falls back to the player-state name. | In the 7:38 AM DLL. Client fallback only. Not playtested. |
| Mountain | Bigger face (260 m, 38 m across the base). 19 crawlers on all four faces. Five lower ropes (Juniper, Wren, Nia, Pilar, Moss). Four shove (Peck, Sal, Rook, Huck). Class names on a few: Repo Driver, Line Coach, Mile Runner, Gate Warden, Ridge Hand, Call Sign, Floor Walker. A shot or a hit makes a crawler lose the wall. Birds take two hits and drop. | In the 7:38 AM DLL. Not playtested. Gates, the button, and the lava are still not built. |
| Workbench blueprints | An inky outline until the resources are spent. Alchemy and Mechanics are the benches she named. Salvage is undecided. Do not guess it. | Recorded, not built |
| Friends' D&D characters as bench NPCs | Plan only. Names are not in the notes. Do not invent them. | Waiting on names |
| Pose bench in the world | The menu button is the findable one. A placed bench in the Safe Room is not built yet. | Menu first |
| Itch | Cook and push only when Zoe says this pass is enough. | Not cooked. Friends are still on `2026-11-27.2347`. |

## Still open

Workbench blueprints, the friends' D&D bench NPCs, a pose bench you can walk up to, real mountain gates, and the itch cook. None of those are in the 7:38 AM DLL.

## Already in the 7:38 AM DLL, from the 1:09 AM link

Ally idle on guests. Pose-bench share, now also saved in `Saved/DCCBenchParty.json`. Online climb pull. She has not tried these.
