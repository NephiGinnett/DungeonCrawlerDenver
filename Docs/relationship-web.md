# The Relationship Web — brainstorm (2026-11-30)

Zoe's ask: crawlers should react to you based on **who they are**, **what they have seen you do**, and **what people close
to them have seen you do** when they did not see it themselves. Mostly a back end that changes crawler behaviour. "I'm
not sure how far we can take it responsibly" is the right question, so this doc is as much about where to stop as what to build.

Nothing here is built yet. Built so far and relevant: the **Crawlers page** and `MetBook` (who you have met, what you
learned), `DCCDossier` (who they are, from a seed), `CanParley` and the trade screen (where an opinion would change a price),
`IsBefriended` (today's one-bit friendship), `UDCCFavorComponent`'s ledger (reason + note for every change), and `DCCAudience::Moment`.

## 1. How other games do it (and what to steal)

| Game | Mechanism | What it teaches us |
|---|---|---|
| **Shadow of Mordor / War** (Nemesis) | Each orc stores a few **memories of you** (who beat whom, a scar, a fear) and a rank. Dialogue is picked from the memory. | Keep a **tiny memory list per NPC**, not a history. A memory is a *hook for a line*, and the line is the reward. |
| **Skyrim** (crime) | A crime exists **only if witnessed** (line of sight and hearing). Bounty is per faction (hold), not global. | **Witness at event time**, once. Never simulate "who might know". Scope reputation per group. |
| **Fallout: New Vegas** | Reputation per faction, **fame and infamy as separate axes**. | Two axes beat one. Being feared and being liked are different. |
| **RimWorld / Dwarf Fortress** | Each pawn has a stack of **thoughts/opinions with an offset and an expiry**; opinion of X is the sum. | Opinion = **sum of dated modifiers that decay**. Cheap, explainable, easy to show a reason. |
| **Crusader Kings** | Same modifier stack, plus **traits** that change how a deed is judged, plus ties (family, friend, rival). | **Personality scales the reaction.** A petty crawler holds a grudge three times as long. |
| **Mount & Blade** | A relation number per lord; deeds against someone **bleed to their relatives and friends** at a fraction. | Second-hand opinion is **one hop, at a fraction**. Never a full graph walk. |
| **Oblivion** (Radiant gossip) | Rumours spread NPC to NPC. **Cut for cost and unreadable results.** | Gossip must be **batched and visible**, or players read it as random. |
| **Hitman / Thief** | Witness and body-discovery **states**, not numbers. | Behaviour keyed on a small **stance** enum, not on raw numbers. |
| **Kingdom Come** | Reputation per village, witnesses decide, rumour takes time. | **Place and time matter**: news travels with people, at a speed. |

The common thread: nobody keeps a full N x N graph. They keep a **sparse list of memories**, **sum a few dated
modifiers**, and read the result as a **stance** that picks behaviour. The ones that failed (Oblivion's gossip) simulated
more than the player could ever see.

## 2. What is special about this game

* **The audience is an omniscient witness.** The System sees everything and loves a spectacle. The *crawlers* only know
  what they saw or heard. That gap is good drama: "the whole floor watched, but Pim never did".
* **Runs are roguelike.** Rivals are numbers (seeds), regenerated each run. Most relationships should be **run-local and
  thrown away** (cheap, fresh). Only a handful of crawlers recur: the party, hub regulars, and anyone you *keep* on the
  Crawlers page. Those need persistent memory. That one fact removes most of the "responsible" worry.
* **Five players, one world.** One player's deeds must not silently ruin four other people's evening. Reputation is
  **per player** by default, with a **party bleed** (a crawler who saw "one of the Denver crew" shove someone holds it
  against the crew at about half strength).
* **Hiss only reports** (decided 2026-11-29). The web changes *crawlers'* behaviour. Hiss can *announce* it, never act on it.
* **Hundreds of crawlers, a few dozen alive near a player.** Design for the real actor budget (a few dozen) and the
  virtual one (hundreds, in a table).

## 3. The model: five small parts

```
EVENT  ->  WITNESS  ->  MEMORY / OPINION  ->  (propagate)  ->  STANCE  ->  BEHAVIOUR
```

### 3.1 Deeds (events)
A fixed schema, nothing free-form: `{ Doer, Kind, Target, Magnitude 1-5, Place, Time, Spectacle }`.
Kinds (start with ~12): Saved, Helped (rope lowered, loot shared), Traded fairly, Gifted, Fist-bumped, Shoved, Robbed,
Cheated (a bad sale), Killed, Abandoned (left them on the wall), Intimidated, Showed off (a big audience moment).
`Spectacle` comes from the audience system (`DCCAudience::Moment`): the bigger the show, the more people hear.
Deeds are **not stored**. They are turned into memories and opinion at the moment they happen.

### 3.2 Witnesses (once, at event time)
Cheap sphere query over real crawler actors (the few dozen), plus a line-of-sight trace for each (like Skyrim). The target
is always a witness. **Virtual crawlers** (not spawned) witness through their crew: if their crew is on that stretch of the
mountain, the crew's *leader* entry takes it. No per-frame "who could know".

### 3.3 Opinion and memory (per crawler, per player, sparse)
Only pairs that have actually interacted exist (a hash map; 200 crawlers x 5 players, almost all empty).
* **Three axes, one signed byte each:** **Warmth** (like), **Respect** (fear/admiration), **Trust** (will they deal straight).
  Fame and infamy fall out as Warmth vs Respect. A feared bully is high Respect, low Warmth.
* **A ring of up to 4 memories**, each `{ Kind, Magnitude, Day, bFirstHand }`. The newest strongest memory is the one a
  line gets built from ("You left Holt on the wall."). When a memory is pushed out it is **folded into the three bytes**
  and forgotten. That is the Nemesis trick: tiny storage, rich dialogue.
* **Decay:** a deed's weight halves every N days of play, N set by the deed (a shove, 1 day; a rescue, never) and by
  the crawler's personality. This is RimWorld's expiring thought.

### 3.4 Personality (who they are)
Five traits from the same seed as the dossier, 0-1: **Kind, Greedy, Brave, Petty, Loyal**. They are *multipliers on
reactions*, not behaviours: Petty stretches decay; Greedy cares twice as much about Robbed and Cheated and likes a bribe;
Brave is less impressed by Intimidate; Loyal passes more along ties. This is why two crawlers react differently to the
same deed, and why the dossier's "hobby, family, job" can *explain* it (a former bail-bonds assistant distrusts a thief more).

### 3.5 Ties (who is close to them) and propagation
Each crawler has 0-3 ties from a **deterministic** function of their seed (same crew bucket = ties):
`{ Other, Kind: Friend / Rival / Family / Crew, Strength }`. Nothing stored; recomputed.
* **First-hand:** witnesses get the memory at full strength.
* **Second-hand, one hop, immediate:** each witness's ties get the deed at `Strength x 0.5`, flagged `bFirstHand = false`.
  A friend of the person you robbed dislikes you without ever having seen it. Rivals of the victim like you a little.
* **Further hops, batched:** at **natural pauses only** (Safe Room, camp, floor change) each crawler tells their strongest
  memory to **one** tie, probability scaled by Loyal and by the deed's Spectacle. That is O(N x ties) *per pause*, not per
  frame. The next step is made visible (see 6).
* **The System can pour fuel.** A loud enough Spectacle is announced; every crawler within earshot of the broadcast gets
  it second-hand. Spectacle is the dial between "nobody knows" and "everybody knows".

## 4. Reading it: a stance, not a number
Behaviour never reads the three bytes. It reads `Stance(Crawler, Player)`, recomputed on change and cached:

```
Opinion = Warmth + (second-hand sum, capped) + tie bonus (a friend likes you: +) + crew rule + personality fit
Stance  = Hostile | Wary | Neutral | Friendly | Devoted | Fearful | Grudging
```
`Fearful` is high Respect, low Warmth (they help you out of fear). `Grudging` is Warmth low but Trust high (they will deal, coldly).

## 5. What the stance changes (where it shows up)
Keep the list short and every item *visible*:

| Where | Hostile / Wary | Friendly / Devoted | Fearful |
|---|---|---|---|
| **Talk menu** | Fewer questions open; "Ask about their past" refused | History and family open sooner; Recruit unlocked | Answers, but short |
| **Trade** | Worse prices (the `TradeBuyPrice` curve gets an opinion term), may refuse | Better prices, shows their pack from further away | Honest, quick |
| **The rock** | Shovers (Role 2) shove *you* first; rope-lowerers (Role 1) skip you | Rope goes to friends first; will hold a grip for you | Stay out of your way |
| **Following up** | A witness to a theft **confronts you**; a crew hunts you after a bounty | Warn you of a rival's route | Flee when you approach |
| **Recruiting** | Never | Joins the party (`IsBefriended` becomes `Stance >= Friendly`) | Joins, but may break under pressure |
| **The System** | "Pim has told four people about the rope. Three are annoyed." | "Holt is telling people you're alright. Ratings: concerning." | |

The first row is the **Crawlers page**: add "What they think of you", with the **reason** ("saw you shove Holt, day 2").
Legibility is the difference between a system that feels alive and one that feels random.

## 6. Efficiency and budget
* **Three levels of detail.** *Near* (a real actor, <= ~30): full stance, cached, recomputed on a deed. *Virtual*
  (a table row, no actor): opinion only, updated when a deed involves their crew. *Crowd* (crew buckets): one aggregate
  opinion per crew, no per-person data.
* **No per-frame work.** Everything runs on an event, or on a Safe Room / floor transition.
* **Memory:** ~3 bytes of opinion + 4 small memories per active pair. 200 x 5 sparse pairs is kilobytes.
* **Never walk the graph.** One hop on an event, one tie per pause. That is the whole propagation cost.

## 7. Persistence (the responsible part)
* **Run-local web** (default): the host's world holds it, discarded when the run ends. Fresh crews every gate, no grudges
  that outlive the fun, and it never needs to sync a save between five machines.
* **Persistent web** for a short list: the party, hub regulars, and any crawler you *keep* from the Crawlers page. Stored
  in the profile as one line each (the same shape as `MetBook`), keyed by the seed so the person rebuilds themself.
* **Public notoriety** (a few tag counters: Rescuer, Thief, Killer, Showman, Cheat) lives in the profile. New crawlers
  you have never met start with an opinion from these. That is the "reputation precedes you" feeling, with no stored web.
* **Per-player, not global.** Each player has their own opinions; the party bleed is 0.5x; the DM (Zoe) can nudge any
  opinion by hand. That last one is a button on the Crawlers page.

## 8. Risks, and where to stop
* **Illegible = random.** Always show a reason. If a behaviour cannot be explained in one line on the page, cut it.
* **Griefing.** One player ruining the party's standing. Party bleed capped; decay is real; the DM can reset.
* **Exploit loops** (gift-farming love). Diminishing returns per crawler per day; Greedy ones also lower the value of gifts.
* **Gossip nobody sees.** Further hops are shown ("Holt heard it from Pim") or not built.
* **Scope.** The honest stopping point is *Phase 3 below*. Past that is a social simulation, and this is an arcade.

## 9. Phased plan (each phase stands on its own)
1. **Deeds, witnesses, one opinion byte (Warmth).** Shove/rope/trade/kill become deeds; the rock's shovers and rope-lowerers
   read a stance; trade prices get an opinion term. Show "what they think" on the Crawlers page. *Smallest slice that
   makes the idea real, about one build cycle.*
2. **Three axes, memories, personality.** Dialogue lines from the newest memory; traits scale reactions.
3. **Ties and one-hop second-hand.** Friend of the victim dislikes you. Gossip at the Safe Room. **Stop here unless it is fun.**
4. Crews, bounties, hunters.
5. Persistent web for recurring crawlers, public notoriety tags, DM nudge.

## 10. Open questions for Zoe
* Is a witnessed theft something a crawler should **confront** you about, or only change quietly how they treat you?
* Should the System **always** narrate a big deed (everyone hears) or only sometimes?
* Do you want the **party's own crawlers** (Marcel, CJ, Kyle...) in the same web, reacting to each other's deeds in play?
  It is the same code, and it would make the table's own friend dynamics funny.
