#include "Arcade/DCCAudienceLines.h"

#include "HAL/PlatformTime.h"

// Every line here is original, written in the show's voice (Docs/dungeon-tone-bible.md): a galaxy of bored, delighted,
// heartless and occasionally sweet viewers watching Denver get repossessed. No em dashes. Keep each line short enough to
// fit the corner chat (about 40 characters reads best; longer lines are cut with "..").

namespace
{
	using EM = DCCAudience::EMoment;
	using EMood = DCCAudienceLines::EMood;

	// ---- moments ----------------------------------------------------------------------------------------------------

	const TArray<const TCHAR*> Kill = {
		TEXT("{Name} DELETED that guy"), TEXT("clip it clip it clip it"), TEXT("{Name} said no thank you"),
		TEXT("that one owed money anyway"), TEXT("{Name} is in their villain era"), TEXT("oof. respectfully. oof"),
		TEXT("another one for the pile"), TEXT("{Name} with the paperwork"), TEXT("sent to collections"),
		TEXT("he had a family. a bad one"), TEXT("{Name} does NOT miss"), TEXT("tidy. very tidy"),
		TEXT(":GG_CRAWLER: :GG_CRAWLER:"), TEXT("{Name} is farming"), TEXT("that mob saw the stream and gave up"),
		TEXT("{Name} cooking rn"), TEXT("easy work for {Name}"), TEXT("statistically that was mean"),
		TEXT("the mob subscribed to the wrong channel"), TEXT("{Name} folded him like a lawn chair"),
		TEXT("next. NEXT"), TEXT("bro got foreclosed :FORECLOSED_F:"), TEXT("{Name} plays like rent is due"),
		TEXT("smooth hands {Name}"), TEXT("i blinked and it was over"),
	};
	const TArray<const TCHAR*> BossDown = {
		TEXT("THE GATEKEEPER IS DOWN"), TEXT("{Name} just paid off the whole loan"), TEXT("I screamed. my roommate screamed"),
		TEXT("put {Name} on the poster"), TEXT("SPONSORS ARE TYPING"), TEXT("{Name} GOT THE LAST HIT"),
		TEXT("HISTORY. THAT WAS HISTORY"), TEXT(":SYNDICATE_POG: :SYNDICATE_POG: :SYNDICATE_POG:"), TEXT("{Name} for mayor"),
		TEXT("I am shaking and crying"), TEXT("WE DID IT (i watched)"), TEXT("{Name} you absolute legend"),
	};
	const TArray<const TCHAR*> Downed = {
		TEXT("F for {Name}"), TEXT("{Name} is taking a little nap"), TEXT("get UP {Name}"), TEXT("someone revive {Name} I have money on this"),
		TEXT("the floor is undefeated"), TEXT(":FORECLOSED_F:"), TEXT("{Name} stop lying down"), TEXT("medic. MEDIC"),
		TEXT("{Name} has left the chat (physically)"), TEXT("that looked like it hurt. replay?"), TEXT("{Name} pls"),
		TEXT("RIP {Name} (temporarily i hope)"), TEXT("{Name} is horizontal now"), TEXT("who is closest to {Name}"),
		TEXT(":COLLAPSE_SOB: {Name} no"),
	};
	const TArray<const TCHAR*> Revive = {
		TEXT("TEAMWORK"), TEXT("{Name} came back and chose violence"), TEXT("that revive was a love letter"), TEXT("we are so back"),
		TEXT("{Name} is UP"), TEXT("the friendship is real"), TEXT(":SPONSOR_HEART: :SPONSOR_HEART:"), TEXT("{Name} saved the run"),
		TEXT("hold hands forever pls"), TEXT("second chances are free here apparently"), TEXT("{Name} the paramedic"),
	};
	const TArray<const TCHAR*> Trick = {
		TEXT("{Name} is styling on the tow truck"), TEXT("ok that flip was clean"), TEXT("the car is having the best day of its life"),
		TEXT("repo but make it ballet"), TEXT(":CAR_GO_ZOOM:"), TEXT("{Name} has insurance right"), TEXT("air time. AIR TIME"),
		TEXT("that wreck owes {Name} a thank you"), TEXT("physics wept"), TEXT("{Name} drives like they stole it"),
	};
	// 2026-12-07: dancing for the camera earns Fame; near a boss it is a taunt and the room loves it.
	const TArray<const TCHAR*> Emote = {
		TEXT("{Name} is doing a little dance"), TEXT("ok {Name} has moves"), TEXT(":DANCE: :DANCE:"), TEXT("clip that"),
		TEXT("{Name} knows where the camera is"), TEXT("the confidence of {Name}"), TEXT("that emote goes hard"),
	};
	const TArray<const TCHAR*> BossEmote = {
		TEXT("{Name} is EMOTING IN FRONT OF THE BOSS"), TEXT("the disrespect from {Name}"), TEXT("taunting?? in THIS economy"),
		TEXT("{Name} has zero fear and one brain cell"), TEXT("the boss saw that. the boss SAW that"), TEXT(":DISRESPECT: :DISRESPECT:"),
		TEXT("put {Name} on a poster"),
	};
	const TArray<const TCHAR*> Perfect = {
		TEXT("PERFECT?? {Name} you menace"), TEXT("frame perfect, someone check the tape"), TEXT("{Name} has done this before"),
		TEXT("the car did a FULL REPOSSESSION"), TEXT("ratings just doubled"), TEXT(":CLEAN_PASS: :CLEAN_PASS:"),
		TEXT("{Name} is a stunt double"), TEXT("put that in the highlight reel"), TEXT("CLEAN. SO CLEAN"),
	};
	const TArray<const TCHAR*> Jackpot = {
		TEXT("{Name} is printing money, investigate"), TEXT("the house is sweating"), TEXT("JACKPOT JACKPOT JACKPOT"),
		TEXT("{Name} please buy me something"), TEXT(":DEBT_STONKS: :DEBT_STONKS:"), TEXT("{Name} is rich now, unfollow"),
		TEXT("security, watch {Name}"), TEXT("the machine wanted {Name} to have it"), TEXT("{Name} pay my rent"),
	};
	const TArray<const TCHAR*> Achievement = {
		TEXT("achievement get, {Name}"), TEXT("{Name} unlocked a little treat"), TEXT("put it on the board"),
		TEXT(":TIER_UP:"), TEXT("{Name} collecting trophies like debts"), TEXT("the System is impressed. or pretending"),
		TEXT("ding ding, {Name}"), TEXT("{Name} is a completionist and it shows"),
	};
	const TArray<const TCHAR*> LevelUp = {
		TEXT("{Name} leveled up, the numbers go up"), TEXT("ding"), TEXT("{Name} is getting dangerous"), TEXT(":TIER_UP: {Name}"),
		TEXT("{Name} is stronger now. scary"), TEXT("big number for {Name}"), TEXT("grats {Name}"), TEXT("{Name} glow up"),
	};
	const TArray<const TCHAR*> RoomClear = {
		TEXT("room cleared, next"), TEXT("that was efficient. too efficient"), TEXT("{Name} cleaning house"),
		TEXT("empty room, full hearts"), TEXT("loot. go look for loot"), TEXT("nobody touch anything. ok touch everything"),
		TEXT("they made that look easy"), TEXT("good work team, onward"),
	};
	const TArray<const TCHAR*> Wipeout = {
		TEXT("well. that happened"), TEXT("{Name} learned something today"), TEXT("we will be rewatching that"),
		TEXT(":FLOOR_KEKW:"), TEXT("{Name} the floor has a lot to teach you"), TEXT("that was a choice"), TEXT("oops"),
		TEXT("the replay is going to be brutal"), TEXT("{Name} bounced"),
	};

	// ---- moods ------------------------------------------------------------------------------------------------------

	const TArray<const TCHAR*> Idle = {
		TEXT("anyone else just here for the vibes"), TEXT("lurking"), TEXT("first time watching, who is the tall one"),
		TEXT("this is my comfort crawl"), TEXT("{Name} has main character energy"), TEXT("hydrate crawlers"),
		TEXT("what floor is this"), TEXT("me watching instead of doing my taxes"), TEXT("{Name} what is the plan"),
		TEXT("the quiet before the debt"), TEXT("ok but {Name}'s walk is so confident"), TEXT("hi from the outer rim"),
		TEXT("I have this on in the background at work"), TEXT("{Name} check behind you. no reason"), TEXT("so peaceful. too peaceful"),
		TEXT("i miss when this was a small channel"), TEXT("{Name} senpai"), TEXT("brb getting snacks"),
		TEXT("is {Name} single (asking for my moon)"), TEXT("love this crew"), TEXT("they're just walking, and I'm hooked"),
		TEXT("who is everyone betting on"), TEXT("{Name} is underrated"), TEXT("calm stream tonight"),
		TEXT(":HISS_MIC: where is Hiss"), TEXT("what is that noise in the background"), TEXT("{Name} pick something up"),
		TEXT("they should open a door. any door"), TEXT("me pretending to understand the map"), TEXT("i would die in ten seconds here"),
	};
	const TArray<const TCHAR*> Approach = {
		TEXT("wait. do you hear that"), TEXT("it's close. it's SO close"), TEXT("oh they are walking right into it"),
		TEXT("{Name} turn back. no keep going"), TEXT("chat. chat. it's coming"), TEXT("boss music when"),
		TEXT("the floor just went quiet"), TEXT("everyone check your health"), TEXT("{Name} is not ready and neither am I"),
		TEXT("place your bets NOW"), TEXT("i can feel it through the screen"), TEXT("this is the part where it gets bad"),
		TEXT("{Name} please heal before the door"), TEXT("BOSS ROOM BOSS ROOM BOSS ROOM"), TEXT("heart rate: rising"),
		TEXT("they don't know. they DON'T KNOW"), TEXT("ok wake up everyone it's happening"), TEXT("my palms are sweating"),
		TEXT(":AUDIT_STARE: :AUDIT_STARE:"), TEXT("{Name} leading the way, brave or dumb"), TEXT("calling my friends, get in here"),
		TEXT("stream about to blow up"), TEXT("did anyone bring potions"), TEXT("this is it chat"), TEXT("the air feels different"),
		TEXT("{Boss} is waiting"), TEXT("{Boss} is RIGHT THERE"), TEXT("lock in crawlers"), TEXT("no more jokes. focus"),
		TEXT("I'm hiding behind my couch"),
	};
	const TArray<const TCHAR*> BossFight = {
		TEXT("LETS GOOOOO"), TEXT("{Boss} IS HERE"), TEXT("HIT IT HIT IT HIT IT"), TEXT("{Name} GET IN THERE"),
		TEXT("DODGE"), TEXT("MOVE {Name} MOVE"), TEXT("oh no oh no oh no"), TEXT("THIS IS CINEMA"), TEXT("{Name} is COOKING"),
		TEXT("FOCUS THE BOSS"), TEXT("WATCH ITS HANDS"), TEXT("i can't look"), TEXT("i'm looking"), TEXT("CHAT IS THIS REAL"),
		TEXT(":SYNDICATE_POG:"), TEXT(":LAVA_RUN: :LAVA_RUN:"), TEXT("{Name} 1v1 it coward"), TEXT("heal heal heal"),
		TEXT("{Boss} looks MAD"), TEXT("{Name} with the hit"), TEXT("SPREAD OUT"), TEXT("WHERE IS THE HEALER"),
		TEXT("this fight is insane"), TEXT("biggest stream of the season"), TEXT("{Boss} hits like a mortgage"),
		TEXT("{Name} is tanking it??"), TEXT("BEHIND YOU"), TEXT("THE ADDS. KILL THE ADDS"), TEXT("i am standing up in my house"),
		TEXT("{Name} DON'T STAND IN THAT"), TEXT("RUN RUN RUN"), TEXT("this is why i pay for premium"), TEXT("W team"),
		TEXT("GO GO GO GO"), TEXT("{Name} MVP so far"), TEXT("hype train hype train"), TEXT("CLIP EVERYTHING"),
		TEXT(":BORANT_W: :BORANT_W: :BORANT_W:"), TEXT("{Boss} is not having it"), TEXT("ok {Name} you're scaring me"),
		TEXT("they can do this"), TEXT("they cannot do this"), TEXT("{Name} BIG DAMAGE"), TEXT("STAY ALIVE"),
		TEXT("chat is moving so fast nobody will see i love my mom"), TEXT("the sponsors are WATCHING"),
	};
	const TArray<const TCHAR*> BossCast = {
		TEXT("IT'S CHARGING SOMETHING"), TEXT("BREAK IT BREAK IT BREAK IT"), TEXT("INTERRUPT"), TEXT("STOP THE CAST"),
		TEXT("oh that's a big one"), TEXT("EVERYONE HIT IT NOW"), TEXT("{Name} BREAK THE CHANNEL"), TEXT("NOT THE HUM"),
		TEXT("this is going to hurt"), TEXT("GET OUT GET OUT GET OUT"), TEXT("DPS CHECK DPS CHECK"), TEXT("burn it down"),
		TEXT("{Boss} is winding UP"), TEXT("do NOT let that finish"), TEXT("hide behind something"), TEXT(":AUDIT_STARE:"),
		TEXT("{Name} all in, now"), TEXT("TICK TOCK"), TEXT("ALL HANDS ON {Boss}"),
	};
	const TArray<const TCHAR*> BossLow = {
		TEXT("ONE MORE HIT"), TEXT("HE'S ALMOST DEAD"), TEXT("FINISH IT"), TEXT("DON'T CHOKE"), TEXT("{Name} TAKE THE KILL"),
		TEXT("NO WAY NO WAY NO WAY"), TEXT("I'M SCREAMING"), TEXT("COME ON COME ON COME ON"), TEXT("{Boss} IS DONE"),
		TEXT("LAST BAR LAST BAR"), TEXT("SO CLOSE"), TEXT("DO IT FOR THE CHAT"), TEXT("i can't breathe"),
		TEXT("{Name} if you die now i will never recover"), TEXT("HISTORY IN THE MAKING"), TEXT("SEND IT"),
		TEXT(":SYNDICATE_POG: :SYNDICATE_POG: :SYNDICATE_POG:"), TEXT("PLEASE PLEASE PLEASE"), TEXT("ALL IN ALL IN"),
		TEXT("WHO GETS LAST HIT"), TEXT("SOMEONE HIT IT"), TEXT("THIS IS IT THIS IS IT"), TEXT("my whole family is watching now"),
		TEXT("{Name} i believe in you"), TEXT("i've been waiting all season for this"), TEXT("KILL IT KILL IT KILL IT"),
		TEXT("its health bar is CRYING"), TEXT("{Boss} is begging"), TEXT("NOBODY BLINK"),
	};
	const TArray<const TCHAR*> BossWon = {
		TEXT("THEY DID IT"), TEXT("GGGGGGGG"), TEXT(":GG_CRAWLER: :GG_CRAWLER: :GG_CRAWLER:"), TEXT("WHAT A FIGHT"),
		TEXT("{Name} MVP"), TEXT("I'M CRYING"), TEXT("BEST STREAM EVER"), TEXT("{Boss} got FORECLOSED"),
		TEXT(":FORECLOSED_F: for {Boss}"), TEXT("THE CROWD GOES WILD"), TEXT("sponsors are throwing money rn"),
		TEXT("they're going to be famous"), TEXT("clip of the year"), TEXT("i'm telling my grandkids"), TEXT("W W W W W"),
		TEXT("loot pinata time"), TEXT("{Name} put that on your resume"), TEXT("THE FLOOR IS THEIRS"), TEXT("standing ovation"),
		TEXT("GG crawlers, GG"), TEXT("never doubted them (I doubted them)"), TEXT(":SUMMIT_FLAG: :SUMMIT_FLAG:"),
		TEXT("{Boss} owed them that one"), TEXT("hydrate and celebrate"),
	};
	const TArray<const TCHAR*> BossLost = {
		TEXT("no..."), TEXT("F"), TEXT(":FORECLOSED_F: :FORECLOSED_F: :FORECLOSED_F:"), TEXT("that was so close"),
		TEXT("{Boss} is undefeated"), TEXT("run it back"), TEXT("RUN IT BACK"), TEXT("they'll get it next time"),
		TEXT("i need a minute"), TEXT(":COLLAPSE_SOB:"), TEXT("brutal. just brutal"), TEXT("{Name} fought so hard"),
		TEXT("unsubscribing (I'm not)"), TEXT("the house always wins"), TEXT("tough crowd, tougher boss"), TEXT("we go again"),
		TEXT("respect for trying"), TEXT("that boss is cheating, I'm calling it"),
	};
	const TArray<const TCHAR*> Clutch = {
		TEXT("{Name} is on ONE HP"), TEXT("{Name} HEAL"), TEXT("{Name} RUN"), TEXT("don't die don't die don't die"),
		TEXT("{Name} is living on vibes"), TEXT("somebody help {Name}"), TEXT("{Name} back off, back OFF"),
		TEXT("the clutch potential is insane"), TEXT("{Name} is a cockroach and I mean it nicely"), TEXT("health bar is a sliver"),
		TEXT("{Name} plays best at low health, watch"), TEXT("one more hit and {Name} is a memory"),
	};
	const TArray<const TCHAR*> Cute = {
		TEXT("ZOPHIE"), TEXT("baby. she's a baby"), TEXT("look at her little face"), TEXT(":SPONSOR_HEART: :SPONSOR_HEART: :SPONSOR_HEART:"),
		TEXT("give her the fish {Name}"), TEXT("protect her at all costs"), TEXT("she is the boss of all of us"),
		TEXT("the loaf. the LOAF"), TEXT("{Name} pet her"), TEXT("i would let her bite me"), TEXT("tiny queen"),
		TEXT("she has a cat's whole heart"), TEXT("not crying, you're crying"), TEXT("best girl on the floor"),
		TEXT("she's stalking {Name} and I'm here for it"), TEXT("those beans"), TEXT("she owns this place"),
		TEXT("someone get her a bigger fish"), TEXT("the best part of the season"), TEXT("i love her so much"),
	};

	// ---- waves: everyone types the same thing -------------------------------------------------------------------------

	const TArray<const TCHAR*> LowWaves = {
		TEXT("FINISH IT"), TEXT("ONE MORE HIT"), TEXT(":SYNDICATE_POG:"), TEXT("SEND IT"), TEXT("KILL IT KILL IT KILL IT"),
	};
	const TArray<const TCHAR*> WonWaves = {
		TEXT("GGGGGGGG"), TEXT(":GG_CRAWLER:"), TEXT("W"), TEXT("THEY DID IT"), TEXT(":BORANT_W:"),
	};
	const TArray<const TCHAR*> FightWaves = {
		TEXT("GO GO GO GO"), TEXT(":LAVA_RUN:"), TEXT("LETS GOOOOO"), TEXT("HIT IT HIT IT HIT IT"),
	};
	const TArray<const TCHAR*> LostWaves = { TEXT("F"), TEXT(":FORECLOSED_F:"), TEXT("RUN IT BACK") };
	const TArray<const TCHAR*> NoWaves;

	// ---- games ------------------------------------------------------------------------------------------------------

	const TArray<const TCHAR*> Climb = {
		TEXT("the mountain looks hungry today"), TEXT("{Name} don't look down"), TEXT("i looked down for {Name}. bad idea"),
		TEXT("is the lava supposed to do that"), TEXT(":LAVA_RUN:"), TEXT("summit or bust"), TEXT(":SUMMIT_FLAG: soon"),
		TEXT("{Name} climbing like rent is at the top"), TEXT("the rumbling is getting louder"), TEXT("that ledge looks fake"),
		TEXT("{Name} stamina check"), TEXT("hiss is going to love this"), TEXT("the mine is creepy and I love it"),
		TEXT("golems with no HR department"), TEXT("i can smell the sulfur from here"), TEXT("{Name} grip harder"),
	};
	const TArray<const TCHAR*> Kart = {
		TEXT("repo shift, baby"), TEXT("{Name} hook that car"), TEXT("wrong car. that's a fine"), TEXT(":REPO_SMUG:"),
		TEXT("the owner is RUNNING"), TEXT("{Name} has a tab, look at it"), TEXT("tow it like you mean it"),
		TEXT("neon city never sleeps"), TEXT(":CAR_GO_ZOOM: :CAR_GO_ZOOM:"), TEXT("the yard is that way {Name}"),
		TEXT("that car has been through a lot"), TEXT("gas money gas money gas money"), TEXT("rival crew incoming"),
	};
	const TArray<const TCHAR*> Neon = {
		TEXT("the neon is ugly and i love it"), TEXT("{Name} speed run this"), TEXT("this street is a rave"),
		TEXT("vaporwave vibes"), TEXT(":CAR_GO_ZOOM:"), TEXT("{Name} stay on the lights"), TEXT("this song slaps"),
	};
	const TArray<const TCHAR*> Ring = {
		TEXT("RING RING RING"), TEXT(":RING_W:"), TEXT("{Name} in the ring, everyone shut up"), TEXT("belt on the line"),
		TEXT("ref is blind"), TEXT("{Name} has the reach"), TEXT("ding ding ding"), TEXT("undercard was better tbh"),
		TEXT("{Name} jab jab jab"), TEXT("my money's on {Name}"), TEXT("chair shot when"),
	};
	const TArray<const TCHAR*> Siege = {
		TEXT("hold the wall"), TEXT("{Name} build a tower there"), TEXT("they're coming through the left"),
		TEXT("the wall is crying"), TEXT("tower defense but the towers have anxiety"), TEXT("{Name} upgrade upgrade"),
		TEXT("the power plant is so pretty and so doomed"), TEXT("wave incoming chat"),
	};
	const TArray<const TCHAR*> Gate = {
		TEXT("new gate, new problems"), TEXT("{Name} pick the left door"), TEXT("the right door. trust"), TEXT("this run is cursed"),
		TEXT("loot looks good this floor"), TEXT("{Name} take the risky room"), TEXT("roguelike brain activated"),
		TEXT("one more run, one more run"), TEXT("{Name} that relic is busted"),
	};
	const TArray<const TCHAR*> Haunt = {
		TEXT(":GHOST_CAM:"), TEXT("WHAT WAS THAT"), TEXT("something moved behind {Name}"), TEXT("lights. turn on the lights"),
		TEXT("i'm watching through my fingers"), TEXT("{Name} don't open that"), TEXT("{Name} opened it"),
		TEXT("dead air is right"), TEXT("the static is getting worse"), TEXT("ghost cam caught something"),
	};
	const TArray<const TCHAR*> Audit = {
		TEXT(":AUDIT_STARE:"), TEXT("the auditor sees everything"), TEXT("{Name} hide the receipts"), TEXT("tax evasion speedrun"),
		TEXT("{Name} that form is wrong"), TEXT("paperwork is the real boss"), TEXT("stamp it. STAMP IT"),
	};
	const TArray<const TCHAR*> Rift = {
		TEXT("lane is pushing"), TEXT("{Name} farm, don't fight"), TEXT("tower dive? tower dive"), TEXT("last hit the minions"),
		TEXT("{Name} back to base"), TEXT("that trade was bad"), TEXT("ward? anyone? ward?"), TEXT("gg go next (it's not over)"),
	};
	const TArray<const TCHAR*> Den = {
		TEXT("safe room hangout stream"), TEXT("{Name} vote for the mountain"), TEXT("the jukebox goes hard"),
		TEXT("pick a game pick a game"), TEXT("{Name} spin the wheel"), TEXT("the den is so cozy"), TEXT("cosmetics shopping arc"),
		TEXT("{Name} looks fresh today"), TEXT("loot box opening when"),
	};
	const TArray<const TCHAR*> None;

	// ---- handles ----------------------------------------------------------------------------------------------------

	const TCHAR* Regulars[] = {
		TEXT("xXFloorFortyXx"), TEXT("DebtFreeDaydream"), TEXT("QuarterlyGremlin"), TEXT("ClipThatPls"), TEXT("RepoMenFanClub"),
		TEXT("SponsorWatch_9"), TEXT("ThirdShiftLurker"), TEXT("MileHighMod"), TEXT("BorantShillAcct7"), TEXT("NoNotesHonestly"),
		TEXT("LoanOfficerLarry"), TEXT("TwoCentsTooMany"), TEXT("CrawlerCam4K"), TEXT("ActuallyAnAlien"), TEXT("LavaLampLover"),
		TEXT("GoatOfColfax"), TEXT("SixteenthStreetSam"), TEXT("ForeclosureFan"), TEXT("TinyMoonKing"), TEXT("HissFanAccount"),
		TEXT("Escrow_Envy"), TEXT("CouchCrawler"), TEXT("Glorp_from_Kepler"), TEXT("UnpaidInternBob"), TEXT("ReplayRaccoon"),
		TEXT("Snackrifice"), TEXT("FrontRangeFred"), TEXT("BaldEagleBets"), TEXT("SadBeanieGuy"), TEXT("PlatinumPatsy"),
		TEXT("Xorblax_Prime"), TEXT("CheeseburgerGuy88"), TEXT("TheSummitScout"), TEXT("lowkey_lurker"), TEXT("SponsorMePls"),
		TEXT("MomJustJoined"), TEXT("RentIsDueRon"), TEXT("ChatGremlin42"), TEXT("ElevenFeetTall"), TEXT("WatcherOfFloors"),
	};
	const TCHAR* Starts[] = { TEXT("Crawl"), TEXT("Lava"), TEXT("Debt"), TEXT("Repo"), TEXT("Boss"), TEXT("Floor"), TEXT("Hype"),
		TEXT("Loot"), TEXT("Glorp"), TEXT("Mile"), TEXT("Clip"), TEXT("Sponsor"), TEXT("Goblin"), TEXT("Moon"), TEXT("Rocky") };
	const TCHAR* Ends[] = { TEXT("Enjoyer"), TEXT("Goblin"), TEXT("Watcher"), TEXT("Andy"), TEXT("Lord"), TEXT("Fan"), TEXT("Gremlin"),
		TEXT("Bandit"), TEXT("Haver"), TEXT("Simp"), TEXT("Baron"), TEXT("Kid"), TEXT("Ghost"), TEXT("Nerd") };
}

namespace DCCAudienceLines
{
	const TArray<const TCHAR*>& ForMoment(DCCAudience::EMoment Kind)
	{
		switch (Kind)
		{
		case EM::Kill: return Kill;
		case EM::BossDown: return BossDown;
		case EM::Downed: return Downed;
		case EM::Revive: return Revive;
		case EM::Trick: return Trick;
		case EM::PerfectTrick: return Perfect;
		case EM::Jackpot: return Jackpot;
		case EM::Achievement: return Achievement;
		case EM::LevelUp: return LevelUp;
		case EM::RoomClear: return RoomClear;
		case EM::Emote: return Emote;
		case EM::BossEmote: return BossEmote;
		default: return Wipeout;
		}
	}

	const TArray<const TCHAR*>& ForMood(EMood Mood)
	{
		switch (Mood)
		{
		case EMood::Approach: return Approach;
		case EMood::BossFight: return BossFight;
		case EMood::BossCast: return BossCast;
		case EMood::BossLow: return BossLow;
		case EMood::BossWon: return BossWon;
		case EMood::BossLost: return BossLost;
		case EMood::Clutch: return Clutch;
		case EMood::Cute: return Cute;
		default: return Idle;
		}
	}

	const TArray<const TCHAR*>& ForGame(FName GameId)
	{
		const FString Id = GameId.ToString();
		if (Id == TEXT("Climb")) { return Climb; }
		if (Id == TEXT("Kart")) { return Kart; }
		if (Id == TEXT("Neon")) { return Neon; }
		if (Id == TEXT("Ring")) { return Ring; }
		if (Id == TEXT("Siege")) { return Siege; }
		if (Id == TEXT("Gate")) { return Gate; }
		if (Id == TEXT("Haunt")) { return Haunt; }
		if (Id == TEXT("Audit")) { return Audit; }
		if (Id == TEXT("RiftDuel")) { return Rift; }
		if (Id == TEXT("Zophie")) { return Cute; }
		if (Id.IsEmpty() || GameId.IsNone()) { return Den; }
		return None;
	}

	const TArray<const TCHAR*>& Waves(EMood Mood)
	{
		switch (Mood)
		{
		case EMood::BossLow: return LowWaves;
		case EMood::BossWon: return WonWaves;
		case EMood::BossFight: return FightWaves;
		case EMood::BossLost: return LostWaves;
		default: return NoWaves;
		}
	}

	FString Handle(float Hype)
	{
		// A packed room is full of strangers: the hotter it is, the more often a handle is one nobody has seen before.
		if (FMath::FRand() < 0.15f + 0.6f * FMath::Clamp(Hype, 0.0f, 1.0f))
		{
			FString Name = FString(Starts[FMath::RandRange(0, UE_ARRAY_COUNT(Starts) - 1)]) + Ends[FMath::RandRange(0, UE_ARRAY_COUNT(Ends) - 1)];
			const int32 Style = FMath::RandRange(0, 3);
			if (Style == 0) { Name += FString::FromInt(FMath::RandRange(2, 999)); }
			else if (Style == 1) { Name = Name.ToLower() + TEXT("_"); }
			else if (Style == 2) { Name = TEXT("xX") + Name + TEXT("Xx"); }
			return Name;
		}
		return Regulars[FMath::RandRange(0, UE_ARRAY_COUNT(Regulars) - 1)];
	}

	FString Fill(const TCHAR* Line, const FString& Name, const FString& Boss)
	{
		FString Out = Line;
		Out.ReplaceInline(TEXT("{Name}"), *Name);
		Out.ReplaceInline(TEXT("{Boss}"), Boss.IsEmpty() ? TEXT("the boss") : *Boss);
		return Out;
	}

	const TCHAR* Pick(const TArray<const TCHAR*>& Pool)
	{
		if (Pool.IsEmpty())
		{
			return nullptr;
		}
		// The last 40 lines said, wherever they came from: chat repeats itself, but not every ten seconds.
		static TArray<const TCHAR*> Recent;
		const TCHAR* Line = Pool[FMath::RandRange(0, Pool.Num() - 1)];
		for (int32 Try = 0; Try < 6 && Recent.Contains(Line); ++Try)
		{
			Line = Pool[FMath::RandRange(0, Pool.Num() - 1)];
		}
		Recent.Add(Line);
		if (Recent.Num() > 40)
		{
			Recent.RemoveAt(0);
		}
		return Line;
	}
}
