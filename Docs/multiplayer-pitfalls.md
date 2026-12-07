# Multiplayer pitfalls (from the 2026-12-04/05 friend session)

Every bug below worked fine for the host and broke for guests, or only broke during a level change. Check new code against this list.

## 1. "Set once at spawn" never reaches guests
A value set on the server in the same frame an actor spawns, with no change afterwards, gives a guest's OnRep nothing to react to.
- Dumped bodies spawned at 0 HP stood up on guests (`bDumpedBody` now replicates and collapses on arrival).
- Summoned friends T-posed on guests. Every monster/ally had its actor tick switched off on guests ("only the server thinks"), which also switched off the clip picker, so a body put on after spawn never got a clip back. The tick now stays on; `ADCCEnemyCharacter::Tick` still returns before the AI on guests. Found with `DCC.AnimReport` in a two-copy run.
- **Rule:** anything that changes how an actor looks or behaves gets a replicated flag with an OnRep that applies it, and the server applies it too.

## 2. Pointers to things that can disappear
- The casino kept raw `AActor*` to its floor pieces; guests crashed in `AnimateFloor` as the party left the Den (now `TDCCFloorPiece`, weak).
- Runtime sockets on cooked meshes had to be `AddToRoot()`ed (GC "disregard" fatal).
- **Rule:** never hold `AActor*`/`UObject*` in a plain member. Use `UPROPERTY()` or `TWeakObjectPtr`. Timers capture weak pointers.

## 3. "Missing" read as "done"
- The Center paid out the floor when it could not find the Resinator ("no boss left" = win). Now only a boss at 0 HP counts.
- **Rule:** a win, a payout or an achievement needs positive proof (this thing died, this player did it), never the absence of something.

## 4. Gates checked only at the door
- The wheel's 10-minute cooldown was checked when you sat down; staying seated spun again every 40 s.
- The build-version and password checks lived in `InitNewPlayer`, where the connection is not attached yet, so they never ran and mixed builds joined freely. The version check is now in `ADCCGameMode::PreLogin`; the password is logged only (not enforced) until Zoe decides.
- **Rule:** re-check a limit every time the reward is given, not only on entry.

## 5. Votes and waits that count everyone
- The intro skip waited for every player, including crashed ones, who stay "connected" for up to 60 s until the timeout. Now the host or half the party skips.
- **Rule:** anything that waits on "everyone" needs a host override, a visible countdown, and a timeout. Count only players whose pawn exists and has loaded.

## 6. Two machines moving one body
- Climbing and the grapple rubber-banded: the host corrected a guest's sideways climb back to the ground. While climbing/crawling/flying the host now trusts the guest (`LooseUntil`); a host-side move calls `NoteHostMoved` first.
- The mine cage is built and moved on every machine, so the host cannot see a guest standing on it. It also drops faster than a body falls, and the host hitches as each mine level spawns its foes. Guests floated off, were corrected, and fell through. Now: the host trusts anyone in the shaft column while it moves (`TrustGuestPosition`), and each machine holds its own riders on the floor (`ClientTickCage`).
- Guests climbed at a third of the rule speed (2026-12-05, Kyle). Between frames the movement replay undid two of every three per-frame climb steps (about -68 cm/s of drift, with velocity, acceleration and input all zero). The guest now keeps its own climb height when the drift is small and downward and the last step was the previous frame (`TickClimbMovementCosmetic`, cvar `DCC.ClimbGuestHold`; `DCC.ClimbSpeed place|hold|watch` measures it).
- **Rule:** a movement the owning client drives must not also be simulated differently on the host. Pick one owner.
- **Rule:** a platform each machine moves by itself needs its riders trusted and held, never judged by the host's copy.

## 7. Each machine computes its own timeline
- The intro's shot times came from each machine's local files; late loaders joined mid-intro.
- **`ADCCArcadeArena::ServerTime()` was each machine's own world clock**, not the host's. Every arena timeline (intro, cage, eruption) ran up to ~17 s apart on guests; the cage had left on a guest's screen before they boarded. It now reads `GameState->GetServerWorldTimeSeconds()`. Never compare a replicated timestamp with `GetWorld()->GetTimeSeconds()`.
- **Rule:** the host decides when things start and replicates the start time; clients only render from it.

## 8. Dev commands are DM buttons
- `DCC.Equip` (and anything else that calls a host-only RPC) run on a guest is refused and **costs that profile a cheat strike and a fine** (DCCIntegrity). In two-copy tests, give guests only commands that go through a player's own path.

## Testing
None of these showed up in solo play. Before a friend build, run one host plus one guest on this PC: a headless host (`-nullrhi`, the Den, `DCC.Host`) and a `-game` guest joining `127.0.0.1?Crawler=CJ` at `scalability 0`. Two full copies of the Mountain run out of video memory. Give both `-ini:Engine:[/Script/OnlineSubsystemUtils.IpNetDriver]:ConnectionTimeout=300` because editor-launched copies compile assets on first load and freeze for a minute. Script the host with `DCC.Later <s> <cmd>` (it survives level changes). `DCC.Mountain summitall` puts everyone on the cage, the `[DCC CageRide]` log line shows each machine's rider against its car, and `DCC.AnimReport` logs every character's clip state.
