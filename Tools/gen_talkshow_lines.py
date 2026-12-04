"""PRIMETIME: Hiss Cranson's talk show in the Den, and everything he says (2026-11-23).

Zoe: "How about making a talk show NPC with many voice lines and they can introduce the players and show them the fame
meter and everything like that."

THE LINES LIVE IN  SourceArt/Voice/NPC/talkshow_lines.json. The game reads it when the Den loads (ADCCTalkShowHost), so
an edited line is heard next visit with no rebuild. Each line has a "tag" that says where it can go in a segment.

    python Tools/gen_talkshow_lines.py            # write the JSON (keeps it if present, adds new rows)
    python Tools/gen_talkshow_lines.py --reset    # overwrite the JSON with the lines below
    python Tools/gen_talkshow_lines.py --voice    # voice every line with no recording yet (Kokoro, offline)
    python Tools/gen_talkshow_lines.py --voice --replace   # redo every take

Takes land where the Voice Studio puts recordings: SourceArt/Voice/NPC/Hiss/VO_<row>.wav. A friend's recording
replaces a machine take the same way it does for the radio (radio_mix.py import). Machine takes are listed in
SourceArt/Voice/Radio/ai_takes.json, same as the radio's.

A segment, when somebody walks up to the stage: an OPEN, then for each crawler in the room an INTRO (their own when
they have one, INTRO_ANY otherwise) and a reaction to their Fame (FAME_LOW / FAME_MID / FAME_HIGH, or CHEAT if they
have Integrity strikes), then two FAME explainers, a TIP, and a CLOSE. Between segments, an IDLE now and then.
The host is original to this game: smarmy, sponsored, delighted by everything, in the System's universe.
"""
from __future__ import annotations

import argparse
import json
import re
import subprocess
import tempfile
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
NPC_DIR = REPO / "SourceArt" / "Voice" / "NPC"
JSON_PATH = NPC_DIR / "talkshow_lines.json"
AI_LIST = REPO / "SourceArt" / "Voice" / "Radio" / "ai_takes.json"
KOKORO_DIR = Path(r"C:\Users\kmett\Downloads\TheFamiliar\voices")
FFMPEG = Path(r"D:\Tools\ffmpeg\ffmpeg.exe")

# Hiss Cranson is an AUDITION on Voice Drop (2026-11-23): everyone may send the sample line once; Zoe picks the voice
# in /admin and unlocks the rest for them. The chosen voice gets the Hot Mic.
SPEAKER = {"id": "Hiss", "name": "Hiss Cranson", "body": "office_311",
           "audition": {"row": "TS_Open_01", "prize": "The Hot Mic (Epic)", "item": "HotMic"}}
VOICE = ("am_puck:0.55+am_adam:0.45", 1.06)  # bright, a little too warm, never stops smiling

L = []
def add(tag, row, text):
    L.append({"speaker": "Hiss", "row": row, "tag": tag, "text": text})

# ---- OPEN ------------------------------------------------------------------------------------------------------------
add("OPEN", "TS_Open_01", "Good evening, Denver, and welcome to Primetime! I'm Hiss Cranson, and yes, the hiss is silent. Except when it isn't.")
add("OPEN", "TS_Open_02", "We are live! We are always live. There is no off switch. I asked.")
add("OPEN", "TS_Open_03", "Welcome back to Primetime, brought to you by Mile High Recovery Solutions. If you can read this, your car is already ours.")
add("OPEN", "TS_Open_04", "Hello, hello, hello! Tonight's audience is enormous, invisible, and extremely hungry for content.")
add("OPEN", "TS_Open_05", "Primetime is back, baby! The only show filmed in a safe room, which, legally, is not safe.")
add("OPEN", "TS_Open_06", "Welcome to the Safe Room, the coziest holding pen in the System. Let's meet tonight's crawlers!")
add("OPEN", "TS_Open_07", "Lights, camera, liability! It's Primetime!")
add("OPEN", "TS_Open_08", "Ladies, gentlemen, and whatever is watching from the third moon, welcome to Primetime.")

# ---- INTRO, one set per crawler ------------------------------------------------------------------------------------
add("INTRO_CJ", "TS_Intro_CJ_01", "Give it up for CJ! Hockey jersey, real fire, zero regrets.")
add("INTRO_CJ", "TS_Intro_CJ_02", "It's CJ, everybody! The jersey is on fire and so, frankly, are the ratings.")
add("INTRO_CJ", "TS_Intro_CJ_03", "CJ is here! Sponsors love a man who dresses for the penalty box.")
add("INTRO_Scott", "TS_Intro_Scott_01", "Scott, everybody! Scott! Somebody get Scott a chair, he looks like he has a plan.")
add("INTRO_Scott", "TS_Intro_Scott_02", "Put your hands together for Scott, who I'm told has filed a complaint about this introduction already.")
add("INTRO_Scott", "TS_Intro_Scott_03", "Here's Scott! Calm, collected, and only a little bit airborne.")
add("INTRO_Marcel", "TS_Intro_Marcel_01", "Marcel is in the building! Marcel, the audience asked me to tell you they have notes.")
add("INTRO_Marcel", "TS_Intro_Marcel_02", "Give it up for Marcel! Every wall in this city is a canvas if you are brave enough.")
add("INTRO_Marcel", "TS_Intro_Marcel_03", "Marcel! Our resident artist, vandal, and part time tow truck enthusiast.")
add("INTRO_Vaughn", "TS_Intro_Vaughn_01", "And here's Vaughn! The Integrity Office would like a word. Several words. Many forms.")
add("INTRO_Vaughn", "TS_Intro_Vaughn_02", "Vaughn, everybody! The audience counted their tickets twice when he walked in.")
add("INTRO_Vaughn", "TS_Intro_Vaughn_03", "Vaughn is here! Our producers have asked me to keep my wallet in view at all times.")
add("INTRO_Kyle", "TS_Intro_Kyle_01", "Kyle! Kyle is here! The tube spat him out and he landed on his feet. Mostly.")
add("INTRO_Kyle", "TS_Intro_Kyle_02", "Give it up for Kyle, a man the gacha machine calls by his first name.")
add("INTRO_Kyle", "TS_Intro_Kyle_03", "Here comes Kyle, everybody. Lock up the snacks.")
add("INTRO_Zoe", "TS_Intro_Zoe_01", "And the one who built this whole place, Zoe! Please don't delete me, Zoe.")
add("INTRO_Zoe", "TS_Intro_Zoe_02", "Zoe is in the room! The System runs on her code and, I'm told, a great deal of coffee.")
add("INTRO_Zoe", "TS_Intro_Zoe_03", "Give it up for Zoe, our showrunner, our architect, and the reason I have a face.")
add("INTRO_ANY", "TS_Intro_Any_01", "And joining us, a crawler with a name I have been told not to mispronounce. Give it up!")
add("INTRO_ANY", "TS_Intro_Any_02", "A new face! The audience loves a new face. They love it more when it is a little scared.")
add("INTRO_ANY", "TS_Intro_Any_03", "Welcome, welcome! Find a seat, find a game, find out what Fame can do for you.")

# ---- FAME reactions --------------------------------------------------------------------------------------------------
add("FAME_LOW", "TS_FameLow_01", "Fame, still a little low. Don't worry. Nobody is famous until something explodes near them.")
add("FAME_LOW", "TS_FameLow_02", "The Fame meter says, and I quote, who? We can fix that. Go do something stupid on camera.")
add("FAME_LOW", "TS_FameLow_03", "Fresh off the bench! The first Fame level pays a loot box. Go earn it.")
add("FAME_MID", "TS_FameMid_01", "Look at that Fame! The audience knows your name. Some of them can even spell it.")
add("FAME_MID", "TS_FameMid_02", "A respectable Fame level. Respectable is just famous with good posture.")
add("FAME_MID", "TS_FameMid_03", "That Fame is climbing. Gold boxes are coming. I can smell the shrink wrap.")
add("FAME_HIGH", "TS_FameHigh_01", "That is a serious Fame level. Sponsors have started naming yachts after you.")
add("FAME_HIGH", "TS_FameHigh_02", "Look at this star! The audience is chanting. The audience is always chanting, but tonight it's for you.")
add("FAME_HIGH", "TS_FameHigh_03", "Legendary boxes territory. Please sign my forehead.")
add("CHEAT", "TS_Cheat_01", "Our records show a few strikes from the Integrity Office. The audience loves a villain. The house does not.")
add("CHEAT", "TS_Cheat_02", "Ooh, an Integrity strike! Folks, while that nameplate says cheater, you are all allowed to hit them. It's in the contract.")
add("CHEAT", "TS_Cheat_03", "A cheater on Primetime! Ratings up, trust down, and the fines are delicious.")

# ---- FAME explainers -------------------------------------------------------------------------------------------------
add("FAME", "TS_Fame_01", "Look down in the corner. That's the live feed. How many people are watching you right now, and how excited they are.")
add("FAME", "TS_Fame_02", "Under the viewer count is your Fame bar. Kills, tricks, revives, jackpots, they all fill it. Fill it up and a loot box shows up.")
add("FAME", "TS_Fame_03", "Every Fame level pays a loot box. Bronze first, then Silver, Gold, Platinum, Legendary. Every tenth level, Celestial.")
add("FAME", "TS_Fame_04", "When the hype bar turns pink, the room is on fire, and everything you do is worth double Fame. Strike while it's hot.")
add("FAME", "TS_Fame_05", "The chat in the corner is real. Well, it's real to them. Do something big and they will absolutely talk about it.")
add("FAME", "TS_Fame_06", "Saving a friend who's down is the best Fame in the house. The audience loves a rescue more than a kill. Weird crowd.")
add("FAME", "TS_Fame_07", "Your loot boxes wait in the Tab menu, under loot boxes. Open them on camera. Always on camera.")
add("FAME", "TS_Fame_08", "Fame follows you into every game. Gate runs, the rally, the casino. The audience doesn't care where, only how loud.")

# ---- TIPS ------------------------------------------------------------------------------------------------------------
add("TIP", "TS_Tip_01", "New to Repo Rally? There's a practice pad now. No clock, no pay, all the tow truck ballet you can stand.")
add("TIP", "TS_Tip_02", "In Repo Rally, lift the car overhead and hit space as the ring closes. Perfect timing climbs the trick ladder. The yard pays for style.")
add("TIP", "TS_Tip_03", "The Friend In A Tube machine does ten-pulls now. Ten friends, one guaranteed rare, keep your favorites, evaporate the rest. Sad, but efficient.")
add("TIP", "TS_Tip_04", "Want your damage numbers on fire? The prize counter sells damage skins. Inferno, Frostbite, Past Due. Very tasteful. Very loud.")
add("TIP", "TS_Tip_05", "Spend your stat points! Every point above four makes that stat hit five percent harder. The math department insisted I say that.")
add("TIP", "TS_Tip_06", "Your class perks are a commitment now. First pick is free. Changing your mind costs gold. Commitment is sexy.")
add("TIP", "TS_Tip_07", "The casino keeps a regulars card. Play enough and the house gives a little back. Never enough. A little.")
add("TIP", "TS_Tip_08", "Gate Run tip! Each gate has a theme, a hazard, and contracts in the corner. Finish a contract and the payout gets fancy.")
add("TIP", "TS_Tip_09", "If the floor glows, don't stand on it. That's not a tip, that's a life philosophy.")
add("TIP", "TS_Tip_10", "Bleeding out? Press space to roll your death saves now. The dice still decide. The dice always decide.")

# ---- CLOSE -----------------------------------------------------------------------------------------------------------
add("CLOSE", "TS_Close_01", "That's our show! Stand on a pad to vote for the next game. Majority wins. Democracy, but with tow trucks.")
add("CLOSE", "TS_Close_02", "Go out there and be watchable! I'll be right here. I'm always right here. I can't leave the desk.")
add("CLOSE", "TS_Close_03", "Thank you, Denver! Remember, the cameras love you, and the cameras never blink.")
add("CLOSE", "TS_Close_04", "This has been Primetime. Tell your friends. Tell your enemies. Tell the third moon.")
add("CLOSE", "TS_Close_05", "Back after these messages from Mile High Recovery Solutions. Please do not run from the messages.")

# ---- IDLE ------------------------------------------------------------------------------------------------------------
add("IDLE", "TS_Idle_01", "Stick around, folks. Next segment in a moment. My makeup person is reapplying my smile.")
add("IDLE", "TS_Idle_02", "If you're just joining us, the Fame board is behind me. Look how famous everyone is. Look how famous I am.")
add("IDLE", "TS_Idle_03", "Somebody tell the audience to stop throwing popcorn at the camera. Thank you.")
add("IDLE", "TS_Idle_04", "I have been asked by the network to remind you all that I am a beloved personality.")
add("IDLE", "TS_Idle_05", "Fun fact, this desk is load-bearing. Please do not lean on it during the apocalypse.")
add("IDLE", "TS_Idle_06", "Still here! Still smiling! Still under contract!")


# ---- PRIMETIME: DEAD AIR (2026-11-23, Docs/dead-air-primetime-plan.md) ------------------------------------------------
# Dead Air is an episode of the show now: levels down the Lucky Tuesday, the couch between them. Tags start with P_ so the
# Den's segments never pick them. Read by Arcade/DCCHauntPrimetime.cpp.
def p(tag, n, text):
    add(tag, f"PT_{tag[2:].title().replace('_', '')}_{n:02d}", text)

p("P_OPEN", 1, "Good evening and welcome to a very special Primetime, coming to you live from the Lucky Tuesday silver mine, where the shift of 1893 is still on the clock.")
p("P_OPEN", 2, "Tonight on Primetime: five brave crawlers, one haunted mine, and a studio audience that has paid good money to see at least one of them cry.")
p("P_OPEN", 3, "We're live! Our contestants are going down the mountain one level at a time, and coming back up here to tell me all about it. Some of them.")
p("P_OPEN", 4, "Welcome to Dead Air, the only show where the ratings and the casualty list are the same document.")

p("P_LEVEL_GAUNTLET", 1, "This round is The Gauntlet. Get down to the stope. All of you. The first one there gets a little something from me.")
p("P_LEVEL_GAUNTLET", 2, "The Gauntlet! There is a stope down there with your names on it. Not literally. Legal made me say not literally.")
p("P_LEVEL_GAUNTLET", 3, "It's a race to the bottom, folks, which is also our network's slogan. Everybody to the stope!")

p("P_LEVEL_LIGHTS", 1, "Lights Out! Three switches, somewhere down there in the dark. Your lamps are off. I had them turned off. You're welcome.")
p("P_LEVEL_LIGHTS", 2, "This round, we go dark. Find three switches by feel, by sound, or by screaming. Screaming tests very well.")
p("P_LEVEL_LIGHTS", 3, "Lights Out, everybody. Throw three switches before the clock runs out. And try not to think about what can see in the dark.")

p("P_LEVEL_HOLD", 1, "Hold Out! There's a ring in the stope below you. Stand in it. Stay in it. Things will come. That's the show.")
p("P_LEVEL_HOLD", 2, "This one's simple: hold the ring until the bar fills up. The bar fills slowly. The monsters do not.")
p("P_LEVEL_HOLD", 3, "Hold Out, ladies and gentlemen! Somebody has to be standing in that ring. Somebody always has to.")

p("P_LEVEL_FINALE", 1, "The finale! The deepest stope in the Lucky Tuesday, and the foreman who never clocked out. Hold the ring. Make it beautiful.")
p("P_LEVEL_FINALE", 2, "This is it, the grand finale. Down to the bottom of the mountain, into the ring, and please, for the sponsors, survive.")

p("P_CLEAR", 1, "And they did it! Bring them up, bring them up! Somebody get them a towel and a liability waiver.")
p("P_CLEAR", 2, "Cleared! The audience is on its feet. The audience is always on its feet. We removed the chairs.")
p("P_CLEAR", 3, "That's a clear, folks! Let's get our survivors up to the couch while they still have opinions.")
p("P_CLEAR", 4, "Beautiful work down there. Truly. I watched most of it.")

p("P_FAIL", 1, "And that's time! Not a clear, but who's counting? Everyone. Everyone is counting. Bring them up.")
p("P_FAIL", 2, "Oh, so close. I mean that in the warmest possible way. Let's get whoever is left up here.")
p("P_FAIL", 3, "Time! The mine wins that one. The mine is undefeated, but we love an underdog.")
p("P_FAIL", 4, "That's the clock, folks. Let's see who's still with us and, more importantly, who isn't.")

p("P_DOWN", 1, "Oh! Oh, that's going in the highlight reel.")
p("P_DOWN", 2, "And there goes one! Somebody check on them. Or don't. It's very compelling either way.")
p("P_DOWN", 3, "Down! We have a crawler down! Ratings are up, which is a coincidence I refuse to examine.")
p("P_DOWN", 4, "Ooh. That one hurt me, and I'm in a climate controlled studio.")
p("P_DOWN", 5, "Man down! Somebody pick them up, that's a free piece of advice from your host.")
p("P_DOWN", 6, "And the audience gasps. Did you hear that? Our sound guy added that, but it was sincere.")

p("P_COUCH", 1, "Welcome back to the couch! Sit, stand, hover, whatever your body will still do. Let's talk.")
p("P_COUCH", 2, "And here they are, our survivors! Come on over. The couch is clean. Mostly.")
p("P_COUCH", 3, "Let's hear from the people who made it. The people who didn't are welcome to listen from the audience.")

p("P_SENDOFF", 1, "Before we start, a moment for the crawler we lost down there. Brave. Short, but brave.")
p("P_SENDOFF", 2, "We said goodbye to someone down in the mine just now. They'll be watching from the audience, which is honestly the better seat.")
p("P_SENDOFF", 3, "A round of applause for our dearly departed. Not departed departed. Departed from the competition. HR asked me to clarify.")
p("P_SENDOFF", 4, "To our fallen contestant: you gave it everything you had, and it was, professionally speaking, not enough.")
p("P_SENDOFF", 5, "Let's hear it for the one who didn't make it. A legend. A cautionary tale. A very solid ratings bump.")
p("P_SENDOFF", 6, "We lost one, folks. Please, take your seat in the audience. Try the snacks. Do not try the punch.")
p("P_SENDOFF", 7, "In memoriam. Gone, but not forgotten, at least not until the next commercial break.")
p("P_SENDOFF", 8, "Our sincerest condolences to the crawler who went out down there. Sincere. Not too sincere. It's a variety show.")

p("P_Q_NEUTRAL", 1, "So. Tell me, in your own words, how did that feel?")
p("P_Q_NEUTRAL", 2, "Walk me through it. What was going through your head down there?")
p("P_Q_NEUTRAL", 3, "Our viewers want to know: are you having fun? Be honest. Be marketable.")
p("P_Q_NEUTRAL", 4, "Quick question for you, and there are no wrong answers. There are several wrong answers. Ready?")
p("P_Q_WARM", 1, "My favourite! Come here, sit down. Tell everyone how wonderful the show is.")
p("P_Q_WARM", 2, "Oh, I've been looking forward to this one. You're doing so well. Do you have anyone you'd like to thank? Me, perhaps?")
p("P_Q_WARM", 3, "The audience adores you, and between us, so do I. Anything you'd like to say to your fans?")
p("P_Q_COLD", 1, "Oh. It's you again. Go ahead. Say something. I'm sure it'll be lovely.")
p("P_Q_COLD", 2, "Welcome back. I've had my producers look into you. Anything you'd like to get ahead of?")
p("P_Q_COLD", 3, "Ah, our little troublemaker. The floor is yours. Briefly. Very briefly.")

p("P_R_CHARM", 1, "Oh, stop. No, keep going. That's lovely. I'll remember that.")
p("P_R_CHARM", 2, "See, folks? This is what we call a team player. The network loves a team player.")
p("P_R_CHARM", 3, "You are an absolute delight, and I'm going to make sure the next level knows it.")
p("P_R_CHARM", 4, "Charming. Genuinely. I'm putting in a word with the lighting department.")
p("P_R_BANTER", 1, "Ha! Okay, okay. You're quick. I like quick. Quick tests well.")
p("P_R_BANTER", 2, "Oh, she's got jokes! Or he's got jokes. Someone has jokes. The audience loved it.")
p("P_R_BANTER", 3, "That's good television right there. Not good for you necessarily, but good television.")
p("P_R_BANTER", 4, "A little back and forth! The ratings just did a little dance.")
p("P_R_DEFY", 1, "Well. Well, well, well. Let's see how funny that is three hundred feet further down.")
p("P_R_DEFY", 2, "Ha. Ha ha. Producers? Make a note. A big note. Underline it.")
p("P_R_DEFY", 3, "The audience is going wild, and I am smiling, and I want you to remember this smile.")
p("P_R_DEFY", 4, "Bold. So bold. I've arranged a little something for your bravery. You'll find it downstairs.")
p("P_R_DEFY", 5, "Oh, they love you for that. I don't, but they do, and they pay for the lights.")

p("P_BLESS_PET", 1, "Now, for my favourite guest tonight: I've had a word with the mine. You'll find it a little gentler.")
p("P_BLESS_PET", 2, "One of you has been an absolute joy, so I'm taking the edge off for you down there. Producer's pet!")
p("P_TWIST_MARKED", 1, "And for our little critic, I've let a couple of slag dogs have a sniff of your jacket. No hard feelings.")
p("P_TWIST_MARKED", 2, "Someone tonight was rude to me on my own couch. The dogs downstairs have been told your name.")
p("P_BLESS_OVERTIME", 1, "You've been such a good crew that I'm giving you extra time on the next level. Overtime! On the house.")
p("P_BLESS_OVERTIME", 2, "The network's feeling generous. Twenty five extra seconds on the clock. Don't spend it all in one stope.")
p("P_BLESS_LIGHTS", 1, "Good news! The lighting department likes you. Your lamps are staying on for this one.")
p("P_BLESS_LIGHTS", 2, "Since you were all so lovely, the lights stay on next round. I know. I'm a softie.")
p("P_BLESS_TAKES", 1, "And because the audience demanded it, one of our fallen gets a second chance. Come on down, from the audience!")
p("P_BLESS_TAKES", 2, "Extra takes! One lucky crawler from the audience goes back in. Television is all about second chances.")
p("P_TWIST_GUEST", 1, "Our next level has a special guest waiting at the bottom. You've been so mean to me that I booked them myself.")
p("P_TWIST_GUEST", 2, "I've invited someone special to the next stope. They're very excited to meet you. Very excited.")
p("P_TWIST_SCHEDULE", 1, "Unfortunately, we're running long. I'm taking twenty seconds off your next level. Blame your attitudes.")
p("P_TWIST_SCHEDULE", 2, "Tight schedule, everybody! Less time on the next level. That's not personal. It's a little personal.")
p("P_TWIST_DARK", 1, "Budget cuts, I'm afraid. Your lamps start the next level switched off. Somebody was rude, and it was the budget.")
p("P_TWIST_DARK", 2, "The power bill came in. Lamps off, everybody. You can thank your own big mouths.")
p("P_VERDICT_NONE", 1, "No favours, no punishments. You've been perfectly fine. Perfectly, perfectly fine. Back down you go.")
p("P_VERDICT_NONE", 2, "I can't decide how I feel about you lot, so the mountain will decide for me. Next level!")

p("P_WIPE", 1, "And that is everyone. All of them. The whole crew. Folks, that is a first for this episode, and a fourth for the season.")
p("P_WIPE", 2, "Total wipe! Nobody left standing. Let's go to the audience, which is now, technically, the entire cast.")
p("P_SIGNOFF", 1, "That's our show! Thank you to our crawlers, our sponsors, and the Lucky Tuesday for its ongoing hospitality. Goodnight, Denver!")
p("P_SIGNOFF", 2, "And that's Primetime! The ratings are in, the mine is quiet, and I am fabulous. Goodnight!")
p("P_SIGNOFF", 3, "We're out of time, folks. Stay safe, stay watching, and remember: the hiss is silent. Except when it isn't. Goodnight!")

# ---- THE MOUNTAIN'S CAGE (2026-11-29) --------------------------------------------------------------------------------
# One cage in the central shaft. It waits at the summit until somebody gets there, drops to the Junction with its doors
# shut, then climbs with its doors open, stopping at every mine level. Hiss calls it like a sporting event. Tags start
# with MC_. Read by Arcade/DCCMountainMine.cpp (ADCCArcadeClimb::CageHiss). No names: the subtitle says who.
def mc(tag, n, text):
    add(tag, f"MC_{tag[3:].title().replace('_', '')}_{n:02d}", text)

mc("MC_START", 1, "We have a summit! Somebody actually climbed the whole thing, and that means the cage is LIVE. Doors shut, first stop, the very bottom!")
mc("MC_START", 2, "Ladies and gentlemen, the cage is open for business! Our summit champion rides first class, all the way down, no stops, no refunds!")
mc("MC_START", 3, "And the bell rings at the top of the mountain! The cage is running, Denver! Everybody else, start praying it stops on your floor!")
mc("MC_RIVAL", 1, "Oh, that's embarrassing. A rival crew made the summit first. The cage is running, and none of you are in it.")
mc("MC_RIVAL", 2, "The rivals took the top! They're riding the cage down while our crawlers watch. Somebody's sponsor is furious.")
mc("MC_DROP", 1, "Doors are shut and we are FALLING! Two hundred and sixty metres of solid rock and one very old cable!")
mc("MC_DROP", 2, "Down she goes! Hold onto something. Not the bars. The bars are for decoration.")
mc("MC_DROP", 3, "The cage is dropping! If you hear a twang, that's normal. Mostly normal.")
mc("MC_JUNCTION", 1, "Touchdown at the Junction! Out you get, champions. And now, the part I love. Going up, doors open!")
mc("MC_JUNCTION", 2, "The cage has landed! Everybody off who wants off. Next stop, every floor of the mine, with the doors wide open!")
mc("MC_UP", 1, "And the cage is climbing! Doors open the whole way, folks. Wave at the monsters!")
mc("MC_UP", 2, "Going up! Remember, the bars are open on the way up. That's a feature. Legal says it's a feature.")
mc("MC_DOORS", 1, "Doors are open! Get in, get eaten, or get out of the way!")
mc("MC_DOORS", 2, "Ding ding! This floor has six seats and a lot of opinions!")
mc("MC_DOORS", 3, "The cage is on your floor! Six to a cage. I don't make the rules. I just enforce them with a smile.")

# The first floor's opening (2026-11-30, Zoe: "an intro from Hiss Cranson explaining what's happening with the mountain").
# Read in order by Arcade/DCCMountainIntro.cpp, one line per shot, and each shot lasts as long as its recording: record
# a new take and the intro re-times itself. 1 the orbit, 2 the summit, 3 Hiss at his desk, 4 the crowd at base camp,
# 5 the send-off before the FLOOR ONE card.
mc("MC_INTRO", 1, "Gooood evening, Denver! Feast your eyes on the Mountain. Two hundred and sixty metres of rock, three mines, one very old elevator, and a volcano our insurers have rated fine.")
mc("MC_INTRO", 2, "Up top there's a big red button. Somebody is going to press it. When they do, the mountain blows, the lava comes down, and the cage starts running. Inside the rock, you live. Outside the rock, you're molten, you're dead, and you're the best content we've had all season.")
mc("MC_INTRO", 3, "I'm Hiss Cranson, and this is DUNGEON CRAWLER DENVER! The show where your city gets repossessed and you get to keep whatever you can carry!")
mc("MC_INTRO", 4, "And here they are! Twenty crawlers at base camp. Very nervous, mostly hungry. Climb it, run the mines, fight, bribe, beg. Only the ones who get off this floor see the next one.")
mc("MC_INTRO", 5, "Floor One, Denver! The clock starts now!")
# 6 plays between 4 and 5, back at the desk (2026-11-30, Zoe: "a bit more 'Crawlers, I hope you're ready!'").
mc("MC_INTRO", 6, "Crawlers, I hope you're ready! Stretch those hamstrings, hug somebody you like, and sign the waiver you were never shown. The sponsors are watching. Denver is watching. And I am VERY watching!")

# The boss fight in the Center (2026-11-30, Zoe: "We need some B-B-B-B-Boss battle announcements from Hiss too").
# MC_BOSS_START when a fight begins, MC_BOSS_HALF at half health, MC_BOSS_LOW near the end. Read by DCCMountainCenter.cpp.
mc("MC_BOSS_START", 1, "B-B-B-B-BOSS BATTLE! Ladies and gentlemen, in the red rock corner, weighing in at roughly one mountain, the Red Rock Resinator!")
mc("MC_BOSS_START", 2, "It's a B-B-B-BOSS BATTLE, Denver! Two golems, one very large rock with feelings, and a floor that is about to become lava. Fight!")
mc("MC_BOSS_START", 3, "Oh, we have a BOSS BATTLE! Somebody tell the Resinator he's on television. Actually, don't. He hums when he's nervous.")
mc("MC_BOSS_HALF", 1, "Halfway! The Resinator is HALF the rock he used to be! Keep swinging, Denver!")
mc("MC_BOSS_HALF", 2, "He's cracking! Fifty percent! Our sponsors are on their feet, and two of them are on fire!")
mc("MC_BOSS_LOW", 1, "He's almost down! One more good hit and this rock is gravel! Somebody bring a broom!")
mc("MC_BOSS_LOW", 2, "The Resinator is crumbling! This is it! Finish him, and try not to fall in the lava doing it!")
# The boss splits the floor and geodes come up (MC_BOSS_GEODE, from the arena when the cracks start).
mc("MC_BOSS_GEODE", 1, "Oh, the floor is CRACKING! Geodes, Denver! Very sharp, very purple, and absolutely not for sale!")
mc("MC_BOSS_GEODE", 2, "Watch your feet! Something's coming up, and it is not a sponsor! Get off the cracks!")
mc("MC_DOORS", 4, "Doors open! And look who's waiting. Oh, this is going to be good television.")
mc("MC_LAVA", 1, "Oh no. Oh no no no. That floor is entirely lava, and the doors are opening anyway. Union rules!")
mc("MC_LAVA", 2, "Wrong floor, wrong floor! The doors open, the lava comes in, and our ratings go through the roof!")
mc("MC_LAVA", 3, "Somebody should have taken the stairs. There are no stairs. Somebody should have built stairs!")
mc("MC_FULL", 1, "Six to a cage! Somebody's getting out, and it isn't the one with the bigger elbows.")
mc("MC_FULL", 2, "Over capacity! Out you go. Better luck on the next lap, sweetheart.")
mc("MC_SUMMIT", 1, "Last call at the summit! The next ride down leaves in ten seconds, doors shut, no stops!")
mc("MC_SUMMIT", 2, "Back at the top! Anybody up here who wants the express, now is the moment!")
mc("MC_CREW", 1, "A rival crew is waiting at the cage stop, and they are not in a sharing mood!")
mc("MC_CREW", 2, "Uh oh. Somebody else wants that cage. Will our crawlers talk their way in, buy their way in, or punch their way in?")
mc("MC_TALK_WIN", 1, "Oh, smooth! The rivals step aside! I'd have stepped aside too. Probably. Possibly.")
mc("MC_TALK_WIN", 2, "Negotiations successful! The rival crew waits for the next lap. Diplomacy, Denver! It's back!")
mc("MC_TALK_LOSE", 1, "And that went badly! The rivals are not convinced. The rivals are, in fact, offended.")
mc("MC_TALK_LOSE", 2, "Ooh, no. That was not the right thing to say. Somebody's getting hit.")
mc("MC_BRIBE", 1, "Cash on the barrelhead! The rivals take the money and step aside. Capitalism, folks. It works!")
mc("MC_BRIBE", 2, "A bribe! In the cage! On my show! I am shocked and I am delighted.")
mc("MC_CREW_BOARD", 1, "The rivals are in the cage! Who's riding with them? Anybody? Anybody brave?")
mc("MC_CREW_BOARD", 2, "Rival crew boards the cage! That's fewer seats for our crawlers, and more drama for you at home!")

# ---- THE CENTER: THE RED ROCK RESINATOR (2026-11-29) ----------------------------------------------------------------
mc("MC_CENTER_DOWN", 1, "And down the stairs they go! The Center! A platinum mine, a lava cavern, and a rock that does not like you.")
mc("MC_CENTER_DOWN", 2, "Crawlers on the stairs! Below them, the Red Rock Resinator. He's four hundred million years old, and he's sensitive about it.")
mc("MC_CENTER_DOWN", 3, "We have a party in the Center, ladies and gentlemen! Mind the hum. Everybody who has not minded the hum has been very loud about it.")
mc("MC_CENTER_CHANNEL", 1, "Oh, here comes the hum! Get out of the red rings, crawlers, or get a very close look at the inside of a vibration!")
mc("MC_CENTER_CHANNEL", 2, "The Resinator is warming up! That's a channel, folks. The lava loves a channel. The lava is already on its way.")
mc("MC_CENTER_CHANNEL", 3, "He's humming! Is it a lullaby? It's not a lullaby. Back up, back up, back up!")
mc("MC_CENTER_BREAK", 1, "A channel breaks! Somebody hit something very hard! The audience is on its feet!")
mc("MC_CENTER_BREAK", 2, "And the hum stops! That is a lot of rock with a lot of regret.")
mc("MC_CENTER_BREAK", 3, "Cracked! The channel is cracked! I'd call that a team effort, and I never say that.")
mc("MC_CENTER_WIN", 1, "The Resinator is down! The cavern is quiet! The lava has stopped and I think I'm crying. Is that allowed?")
mc("MC_CENTER_WIN", 2, "That is the Center, folks! A whole mountain of rock, and our crawlers broke it. Somebody tell the System I'd like a raise.")
mc("MC_CENTER_WIPE", 1, "And that is everyone in the Center. The Resinator hums on. He's very good at it. He's had practice.")
mc("MC_CENTER_WIPE", 2, "No crawlers left standing. The lava finishes the job. That's the Center, ladies and gentlemen, and it never needs an encore.")
mc("MC_CENTER_STAIRS", 1, "And look at that! The floor opens, and there are stairs! Real stairs, for real crawlers, and every one of you gets to use them!")
mc("MC_CENTER_STAIRS", 2, "The hatch is open, folks! No seats, no tolls, no lottery. Everybody walk on down. I'm told it's a tradition.")
mc("MC_CENTER_STAIRS", 3, "Stairs down to the next floor! That's the first honest staircase this show has ever had, and I'd like it noted.")
mc("MC_CENTER_THROUGH", 1, "And the first crawler is through! The stairs are very, very good stairs.")
mc("MC_CENTER_THROUGH", 2, "Down they go! The next floor is not ready yet, and neither is the audience, but down they go.")


# ---- BOYTHROB (2026-12-03) ----------------------------------------------------------------------------------------------
# In the Safe Room, once three of the six have cleared Floor One: he congratulates them, explains the sponsors' habit, and
# snaps them into their Five One costumes and onto a stage. Then "can I keep the suit?". Read by Arcade/DCCTalkShowHost.cpp.
add("FIVEONE", "TS_FiveOne_01", "Well, well, well. Look who crawled out of the Mountain! Congratulations, crawlers. You made it past Floor One, and the ratings are absolutely glowing.")
add("FIVEONE", "TS_FiveOne_02", "Now, every so often a sponsor likes to see a little pizzazz before they take you on. A little song. A little dance. A little light emotional damage. Usually, I ask nicely.")
add("FIVEONE", "TS_FiveOne_03", "This time? I'm not asking.")
add("FIVEONE_SNAP", "TS_FiveOne_04", "Places, everyone! You're on in five... one!")
add("SUIT_ASK", "TS_Suit_00", "Can I keep the suit?")
add("SUIT", "TS_Suit_01", "Keep the suit? With those numbers? Sweetheart, that tracksuit has more fans than you do.")
add("SUIT", "TS_Suit_02", "The suit belongs to the network. You want merch, you need a Fame level I can say out loud without laughing.")
add("SUIT", "TS_Suit_03", "Ha! No. Come back when ten thousand people tune in to watch you tie your shoes.")


def write_json(reset: bool) -> dict:
    data = {"speakers": [SPEAKER], "lines": L}
    if JSON_PATH.exists() and not reset:
        old = json.loads(JSON_PATH.read_text(encoding="utf-8"))
        have = {l["row"] for l in old.get("lines", [])}
        old["lines"] += [l for l in L if l["row"] not in have]
        old["speakers"] = [SPEAKER]
        data = old
    JSON_PATH.parent.mkdir(parents=True, exist_ok=True)
    JSON_PATH.write_text(json.dumps(data, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    print(f"{JSON_PATH.relative_to(REPO)}: {len(data['lines'])} lines")
    return data


def spoken(text: str) -> str:
    t = re.sub(r"\[[^\]]*\]", "", text)
    return re.sub(r"\s+", " ", t).strip()


def voice(data: dict, replace: bool) -> None:
    import numpy as np
    import soundfile as sf
    from kokoro_onnx import Kokoro
    kokoro = Kokoro(str(KOKORO_DIR / "kokoro-v1.0.onnx"), str(KOKORO_DIR / "voices-v1.0.bin"))
    spec, speed = VOICE
    style, total = None, 0.0
    for part in spec.split("+"):
        name, _, w = part.partition(":")
        v = kokoro.get_voice_style(name) * float(w or 1)
        style, total = (v if style is None else style + v), total + float(w or 1)
    style = style / total
    ai = json.loads(AI_LIST.read_text(encoding="utf-8")) if AI_LIST.exists() else {}
    made = 0
    for line in data["lines"]:
        dest = NPC_DIR / line["speaker"] / f"VO_{line['row']}.wav"
        if dest.exists() and not replace:
            continue
        audio, rate = kokoro.create(spoken(line["text"]), voice=style, speed=speed, lang="en-us")
        with tempfile.TemporaryDirectory() as tmp:
            raw = Path(tmp) / "raw.wav"
            sf.write(str(raw), np.asarray(audio), rate, subtype="PCM_16")
            dest.parent.mkdir(parents=True, exist_ok=True)
            # A little presence and a touch of room, so he sounds like he is on a stage.
            chain = "equalizer=f=3000:t=q:w=1.5:g=3,aecho=0.8:0.5:40:0.12,loudnorm=I=-18:TP=-2:LRA=11"
            r = subprocess.run([str(FFMPEG), "-y", "-v", "error", "-i", str(raw), "-af", chain,
                                "-ac", "1", "-ar", "48000", "-c:a", "pcm_s16le", str(dest)], capture_output=True, text=True)
            if r.returncode:
                raise SystemExit(r.stderr)
        ai[line["row"]] = line["speaker"]
        made += 1
        print(f"  {line['row']}  {spoken(line['text'])[:70]}")
    AI_LIST.parent.mkdir(parents=True, exist_ok=True)
    AI_LIST.write_text(json.dumps(dict(sorted(ai.items())), indent=2) + "\n", encoding="utf-8")
    print(f"{made} line(s) voiced for Hiss ({spec}, speed {speed}).")


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("--reset", action="store_true")
    ap.add_argument("--voice", action="store_true")
    ap.add_argument("--replace", action="store_true")
    a = ap.parse_args()
    d = write_json(a.reset)
    if a.voice:
        voice(d, a.replace)
