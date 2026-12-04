# Floor 2: the commute (design, 2026-12-04)

Zoe's pitch, 2026-12-04: Floor 3 is League (the Rift, `Docs/floor-02-rift.md`, despite the file name). Floor 2 is probably
the commuter floor: a big long stretch of gridlocked highway, crawlers running **across the tops of the cars**, racing the
sunset to the end of the jam. Some cars blow up, some start a fight to waste your time, and a boss chases the field so people
run recklessly or get swiped down onto the road. Nothing here is built.

Corporate event name (tone bible rule: undersell it): **"Floor 2: A Celebration of Local Commuting."**

Place: an original eight-lane interstate out of Denver (the tone bible's I-Twenty-Five), legally distinct, westbound, the
sun going down over the mountains at the far end. A tribute to nobody; original.

## 1. The race

* **The goal:** reach the end of the jam (the off-ramp and the stairs) **before the sun sets.** The sun is the clock you can
  see: it sinks behind the Front Range the whole floor, and the light goes orange, then red.
* **At sunset the jam starts moving.** Everyone still on the roofs or on the road is in eight lanes of traffic that has
  waited all day and is not stopping. That is the cut: the floor's 10 to 40 percent.
* **On the roofs is the fast way.** Car to car, truck to truck, a jump across each gap (Athletics and Vault are the skills
  that get better). **The road underneath is slow**: lane-splitting between bumpers, with drivers who are awake and angry.
* The highway is long and straight on purpose: you can always see the finish, and how far behind you everyone else is.

## 2. What is on the roofs

| Thing | What it does | Who handles it best |
|---|---|---|
| **Flashing hazard car** | Blows up a few seconds after someone lands on it. Fuse sparks and a beep are the tell | Explosives Handling: a check lets you **defuse it**, or kick it off **early** while you're clear, so it goes off on whoever is behind you |
| **Fighting car** | The driver and passengers climb out and fight whoever is on their roof. Not deadly; the point is the minutes you lose | Fight, outrun them, or talk them down (below) |
| **Angry driver** | Leans on the horn, yells, and tries to pull you down by the ankle. Calls the cops (more angry drivers) if ignored | **Charisma check (Persuade)**: talk them down. A good roll and they cheer you on, or offer a shortcut ("get in, I'm in the HOV lane") |
| **Soft-top / sunroof** | You fall through, into the car. Bad, and funny | Perception spots it |
| **Semi trailer** | A long, safe, high run. You climb onto it and off it | Climbing |
| **Moving-van door** | Opens: a fight, a loot box, or a family who lives in there now | Anyone |
| **Ice-cream truck** | A safe stop that sells food for the stamina bar. The song is the tell | Anyone with money |

Rivals are on the roofs too (the survivors ledger): shoving someone off a hazard car or into an angry driver's arms is a
move, and the relationship web remembers who did it.

## 3. The boss: something that sweeps the lanes

Something comes down the highway behind the field and pushes everyone to run faster than is safe. Hit by it, or caught
under it, and you are **swiped off the roofs onto the road** (not killed: slowed, and on the ground with the angry drivers).

Two ideas to put to Zoe:

* **The Zipper Merge**: a road-works machine the size of a building, orange and white, laying a wall of cones and
  barriers behind it. Every lane it closes is gone for the rest of the floor, so the field is squeezed toward one lane.
  "Lane closures ahead. The System thanks you for your patience."
* **The Plow**: a snowplow from the mountain pass with a blade four lanes wide, out of season and furious, pushing a wave
  of cars ahead of it like snow.

Either one is a chase, not a fight you can win on the road, like the Mountain's lava. It might be beatable at the end
(the off-ramp is its weak point), for the party that wants to try.

**Decided (Zoe, 2026-12-04): both.** Each run rolls which ones come, so nobody knows what is behind them:

| Roll | What comes |
|---|---|
| ~40% | The Zipper Merge only |
| ~40% | The Plow only |
| ~20% | **Both, in waves**: the Zipper Merge first (it closes lanes, the field bunches up), then the Plow arrives in the narrowed lanes for the last stretch before the sun goes down |

They work well together: the Merge takes the room away and the Plow punishes being crowded. Hiss announces which ones are
coming only when the first one appears ("Folks, I'm being told this is a *two*-vehicle situation."). The roll is made on
the server at the start of the floor and replicated, like everything else that decides a run.

## 4. What we already have

* The Repo Rally city: traffic cars (`ADCCRover`, `TrafficShell`), trucks, drivers who get angry when their car is
  touched (the owners in Repo Rally), the vaporwave and city packs.
* Skill checks: `UDCCStatsComponent::ResolveCheck` (Charisma), `ExplosivesHandling` on the explosives (`HandlingSkillId`).
* Climbing and vaulting, the stamina bar, the Mountain's lava as a chase that thins the field, Hiss as the announcer.
* The rival ledger and the relationship web for who is on the roofs with you.

## 5. Build order (each step playable on its own)

1. A straight highway of parked cars you can run across, and the sunset clock. Measure the frame time with a few hundred cars
   (only the cars near players need to be real actors, per the scale notes).
2. Hazard cars and Explosives Handling.
3. Angry drivers and the Charisma check; fighting cars.
4. The boss chase.
5. The cut at sunset, rivals on the roofs, Hiss's lines.

## 6. Questions for Zoe

* Is Floor 2 the commute for sure, or still "either"? (Her message named the commute and stopped before the other option.)
* Which boss: the Zipper Merge, the Plow, or something else?
* Race and class are chosen on reaching the Third Floor (the books). With League on Floor 3, is the choosing the first thing
  that happens there, before the lanes (so everyone enters the Rift as their new race and class)?
