# Skills audit: what each skill really does (2026-11-28)

Zoe asked which skills are "loosely tied into the game or might even do nothing", so they can be filled in. This is the list, made from the live game (`DCC.DumpSkills` writes `Saved/DCCSkills.csv`: the skill DataTable plus the class spell book, 89 skills) and a search of `Source/` for every skill id.

The same verdict is in code, `Skills/DCCSkillStatus.cpp`. The SKILLS page shows it on every tile and card (**Works**, **Partly**, **Not yet**), and its **To fill in** filter lists the last two. When a skill gets real code, change it in `DCCSkillStatus.cpp` and here in the same change.

## How the game uses a skill today

- **Damage and Heal** skills resolve in C++ (`UDCCSkillComponent`): cast from the belt, roll, deal damage or heal. All of these work.
- **Buff, Debuff, Utility and Summon** skills spend mana and roll, then call `BP_OnSkillEffect`, a Blueprint event **nothing implements**. So they do nothing yet.
- **Check** skills have no activation of their own. Some other code has to roll them (`GetSkillRank`, `ResolveSkillCheck`) and mark them used. Most are never rolled.
- **Weapon skills** are named by the weapon (`WeaponSkillId`): rank adds to the attack roll, untrained rolls twice and keeps the worse, and rank 5 adds +1 to the damage die.

## Not yet (to fill in) (34)

| Skill | Id | Kind | Stat | Comes from | Note |
|---|---|---|---|---|---|
| Coaching | `Coaching` | Buff | Charisma | table | Casts with no effect (Blueprint event not written). |
| Game Enthusiast | `GameEnthusiast` | Buff | Intelligence | table | Casts with no effect (Blueprint event not written). |
| Hype The Crowd | `HypeTheCrowd` | Buff | Charisma | table | Casts with no effect (Blueprint event not written). |
| Liquid Courage | `LiquidCourage` | Buff | Constitution | table | Casts with no effect (Blueprint event not written). |
| Mentorship | `Mentorship` | Buff | Charisma | table | Casts with no effect (Blueprint event not written). |
| Model | `Model` | Buff | Charisma | table | Casts with no effect (Blueprint event not written). |
| Number Cruncher | `NumberCruncher` | Buff | Intelligence | table | Casts with no effect (Blueprint event not written). |
| Parenting | `Parenting` | Buff | Charisma | table | Casts with no effect (Blueprint event not written). |
| TCG Expert | `TCGExpert` | Buff | Intelligence | table | Casts with no effect (Blueprint event not written). |
| Animal Handling | `AnimalHandling` | Check | Charisma | table | Nothing rolls it. |
| Diving | `Diving` | Check | Dexterity | table | Nothing rolls it. |
| Lore: Creepypasta | `LoreCreepypasta` | Check | Intelligence | table | Nothing rolls it. |
| Lore: Xenobiology | `LoreXenobiology` | Check | Intelligence | table | Nothing rolls it. |
| Mechanics | `Mechanics` | Check | Intelligence | table | Nothing rolls it. |
| Navigation | `Navigation` | Check | Intelligence | table | Nothing rolls it. |
| Perception | `Perception` | Check | Intelligence | table | Nothing rolls it. |
| Swimming | `Swimming` | Check | Dexterity | table | Nothing rolls it. |
| Weather-Reading | `WeatherReading` | Check | Intelligence | table | Nothing rolls it. |
| Critic | `Critic` | Debuff | Charisma | table | Casts with no effect (Blueprint event not written). |
| House Rules | `HouseRules` | Debuff | Intelligence | table | Oathgate/Voldemortgage carry it; as a debuff it has no effect yet. |
| Last Call | `LastCall` | Debuff | Charisma | table | Debt Eaters carry it; as a debuff it has no effect yet. |
| Parking Lot Special | `ParkingLotSpecial` | Debuff | Dexterity | table | Casts with no effect (Blueprint event not written). |
| Salesman | `Salesman` | Debuff | Charisma | table | Casts with no effect (Blueprint event not written). |
| Call The Regulars | `CallTheRegulars` | Summon | Charisma | table | Casts with no effect (Blueprint event not written). |
| Summon Interns | `SummonInterns` | Summon | Intelligence | table | Casts with no effect (Blueprint event not written). |
| Bar Back | `BarBack` | UtilityEnvironment | Strength | table | Casts with no effect (Blueprint event not written). |
| Crafting | `Crafting` | UtilityEnvironment | Intelligence | table | Casts with no effect (Blueprint event not written). |
| Handiwoman | `Handiwoman` | UtilityEnvironment | Intelligence | table | Casts with no effect (Blueprint event not written). |
| Ichthyologist | `Ichthyologist` | UtilityEnvironment | Intelligence | table | Casts with no effect (Blueprint event not written). |
| Kick It Over | `KickItOver` | UtilityEnvironment | Strength | table | Casts with no effect (Blueprint event not written). |
| Media Analyst | `MediaAnalyst` | UtilityEnvironment | Intelligence | table | Casts with no effect (Blueprint event not written). |
| Troubleshooting | `Troubleshooting` | UtilityEnvironment | Intelligence | table | Casts with no effect (Blueprint event not written). |
| Dive Roll | `DiveRoll` | UtilityMovement | Dexterity | table | Casts with no effect (Blueprint event not written). |
| Vault | `Vault` | UtilityMovement | Dexterity | table | Casts with no effect (Blueprint event not written). |

## Partly (2)

| Skill | Id | Kind | Stat | Comes from | Note |
|---|---|---|---|---|---|
| First Aid | `FirstAid` | Check | Intelligence | table | Only the Ring's Auditor checks it. No heal of its own. |
| Piloting | `Piloting` | Check | Dexterity | table | Driving teaches and practises it; rank does not change the car. |

## Works (53)

| Skill | Id | Kind | Stat | Comes from | Note |
|---|---|---|---|---|---|
| Athletics | `Athletics` | Check | Constitution | table |  |
| Axe | `Axe` | Check | Strength | table |  |
| Club | `Club` | Check | Strength | table |  |
| Dagger | `Dagger` | Check | Dexterity | table |  |
| Explosives Handling | `ExplosivesHandling` | Check | Intelligence | table |  |
| Goblin Explosives | `GoblinExplosives` | Check | Intelligence | table |  |
| Heavy Armor Training | `HeavyArmorTraining` | Check | Constitution | table |  |
| Improvised Weapons | `ImprovisedWeapons` | Check | Strength | table |  |
| Incendiary Device Handling | `IncendiaryDeviceHandling` | Check | Intelligence | table |  |
| Longsword | `Longsword` | Check | Strength | table |  |
| Polearm | `Polearm` | Check | Strength | table |  |
| Throwing | `Throwing` | Check | Strength | table |  |
| Warhammer | `Warhammer` | Check | Strength | table |  |
| Avalanche Warning | `AvalancheWarning` | Damage | Constitution | class spell book | Cast from the belt. |
| Ball Lightning | `BallLightning` | Damage | Dexterity | class spell book | Cast from the belt. |
| Clean-Up on Aisle Five | `CleanUpAisleFive` | Damage | Strength | class spell book | Cast from the belt. |
| Closing Time | `ClosingTime` | Damage | Intelligence | table | Cast from the belt. |
| Coaster Shot | `CoasterShot` | Damage | Dexterity | table | Cast from the belt. |
| Feedback Loop | `FeedbackLoop` | Damage | Intelligence | class spell book | Cast from the belt. |
| Final Notice | `FinalNotice` | Damage | Strength | class spell book | Cast from the belt. |
| Fire Fingers | `FireFingers` | Damage | Intelligence | table | Cast from the belt. |
| Grand Reopening | `GrandReopening` | Damage | Charisma | class spell book | Cast from the belt. |
| Headbutt | `Headbutt` | Damage | Strength | table | Cast from the belt. |
| Hold the Line | `HoldTheLine` | Damage | Strength | class spell book | Cast from the belt. |
| Hostile Takeover | `HostileTakeover` | Damage | Strength | class spell book | Cast from the belt. |
| Hot Lap | `HotLap` | Damage | Dexterity | class spell book | Cast from the belt. |
| Interference | `Interference` | Damage | Intelligence | class spell book | Cast from the belt. |
| Lien Enforcement | `LienEnforcement` | Damage | Strength | class spell book | Cast from the belt. |
| Lockdown | `Lockdown` | Damage | Strength | class spell book | Cast from the belt. |
| Mark and Collect | `MarkAndCollect` | Damage | Strength | class spell book | Cast from the belt. |
| Martial Arts | `MartialArts` | Damage | Strength | table | Cast from the belt. |
| Penalty Flag | `PenaltyFlag` | Damage | Charisma | class spell book | Cast from the belt. |
| Photo Finish | `PhotoFinish` | Damage | Dexterity | class spell book | Cast from the belt. |
| Radio Silence | `RadioSilence` | Damage | Intelligence | class spell book | Cast from the belt. |
| Shoulder Charge | `ShoulderCharge` | Damage | Strength | table | Cast from the belt. |
| Slipstream | `Slipstream` | Damage | Dexterity | class spell book | Cast from the belt. |
| Soul Collector | `SoulCollector` | Damage | Intelligence | table | Cast from the belt. |
| Static Burst | `StaticBurst` | Damage | Intelligence | class spell book | Cast from the belt. |
| Station Identification | `StationIdentification` | Damage | Intelligence | class spell book | Cast from the belt. |
| Targeted Throw | `TargetedThrow` | Damage | Strength | table | Cast from the belt. |
| Total Repossession | `TotalRepossession` | Damage | Strength | class spell book | Cast from the belt. |
| Victory Lap | `VictoryLap` | Damage | Dexterity | class spell book | Cast from the belt. |
| Whiteout | `Whiteout` | Damage | Constitution | class spell book | Cast from the belt. |
| First Impressions | `FirstImpressions` | Debuff | Charisma | table |  |
| Customer Service | `CustomerService` | Heal | Charisma | class spell book | Cast from the belt. |
| Field Dressing | `FieldDressing` | Heal | Intelligence | table | Cast from the belt. |
| Halftime Speech | `HalftimeSpeech` | Heal | Charisma | class spell book | Cast from the belt. |
| Round On The House | `RoundOnTheHouse` | Heal | Charisma | table | Cast from the belt. |
| Second Wind | `SecondWind` | Heal | Constitution | class spell book | Cast from the belt. |
| Timeout | `Timeout` | Heal | Charisma | class spell book | Cast from the belt. |
| Two-Minute Drill | `TwoMinuteDrill` | Heal | Charisma | class spell book | Cast from the belt. |
| Climbing | `Climbing` | UtilityMovement | Strength | table |  |
| Quick Wit | `QuickWit` | UtilityMovement | Intelligence | table |  |

## Suggested order to fill in

1. **The Buff, Debuff, Utility and Summon kinds as a whole.** One C++ handler per kind (a timed stat buff, a timed debuff on the target, a short dash or vault, a summon that reuses the summoning tubes' allies) fixes 25 skills at once. Each row's `EffectTag` can pick the flavour.
2. **Checks the Mountain can use:** Perception (spot rockfall and hidden ledges early), Navigation (show the gates' routes), Weather-Reading (warn of gusts sooner), Swimming and Diving (lava tubes and the flooded mine levels).
3. **First Aid** as a real heal on a downed friend, and **Piloting** rank making the wrecker handle better.
4. **Lore** skills and **Animal Handling** for Dead Air and the Mayor goat, once those floors are built.
