#include "Characters/DCCCrawlerDossier.h"

#include "Dom/JsonObject.h"
#include "HAL/IConsoleManager.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace DCCDossier
{
	namespace
	{
		template <typename T, int32 N>
		const T& Pick(FRandomStream& Rand, const T (&List)[N])
		{
			return List[Rand.RandRange(0, N - 1)];
		}

		const TCHAR* ClassTitles[] = { TEXT("Repo Driver"), TEXT("Ridge Hand"), TEXT("Call Sign"), TEXT("Line Coach"),
			TEXT("Mile Runner"), TEXT("Gate Warden"), TEXT("Floor Walker") };

		const TCHAR* Towns[] = {
			TEXT("Aurora"), TEXT("Lakewood"), TEXT("Pueblo"), TEXT("Greeley"), TEXT("Arvada"), TEXT("Commerce City"), TEXT("Englewood"),
			TEXT("Thornton"), TEXT("Westminster"), TEXT("Littleton"), TEXT("Golden"), TEXT("Fort Collins"), TEXT("Grand Junction"),
			TEXT("Leadville"), TEXT("Monument"), TEXT("Trinidad"), TEXT("Boulder"), TEXT("Loveland"), TEXT("Federal Heights"),
			TEXT("a Safeway parking lot off Colfax"), TEXT("Castle Rock"), TEXT("Brighton"), TEXT("Durango"), TEXT("Sterling") };

		const TCHAR* Jobs[] = {
			TEXT("Night auditor at a Quality Inn"), TEXT("Snowplow driver (seasonal)"), TEXT("Dispensary budtender"),
			TEXT("Lift operator at Loveland"), TEXT("Substitute teacher"), TEXT("Claims adjuster"), TEXT("Process server"),
			TEXT("Rec-center lifeguard"), TEXT("Mattress showroom manager"), TEXT("Parking enforcement officer"),
			TEXT("Brewery tour guide"), TEXT("HVAC apprentice"), TEXT("Rideshare driver (4.6 stars)"), TEXT("Cemetery groundskeeper"),
			TEXT("Rodeo clown (regional)"), TEXT("Substation lineman"), TEXT("Dental receptionist"), TEXT("Zamboni driver"),
			TEXT("Wedding DJ"), TEXT("Pawn shop clerk"), TEXT("Roofer"), TEXT("Court stenographer"), TEXT("Food truck owner"),
			TEXT("Baggage handler at DIA"), TEXT("Meter reader"), TEXT("Tow dispatcher"), TEXT("School janitor"),
			TEXT("Bail bonds assistant"), TEXT("Real estate agent (never sold a house)"), TEXT("Mall Santa"),
			TEXT("Line cook"), TEXT("Insurance call center"), TEXT("Dog walker"), TEXT("Warehouse picker"),
			TEXT("Apartment leasing agent"), TEXT("Bike messenger"), TEXT("Tax preparer"), TEXT("Gas station night clerk") };

		const TCHAR* Hobbies[] = {
			TEXT("competitive cornhole"), TEXT("restoring jukeboxes"), TEXT("running a fantasy football league"),
			TEXT("climbing fourteeners in sandals"), TEXT("sourdough"), TEXT("birding"), TEXT("amateur taxidermy"), TEXT("pickleball"),
			TEXT("rock tumbling"), TEXT("true crime podcasts"), TEXT("crochet (aggressive)"), TEXT("disc golf"),
			TEXT("karaoke (one song only)"), TEXT("brewing mead in a closet"), TEXT("collecting hotel soaps"), TEXT("model trains"),
			TEXT("roller derby"), TEXT("ham radio"), TEXT("fishing the South Platte (nothing in it)"),
			TEXT("attending HOA meetings for fun"), TEXT("chess in the park"), TEXT("tabletop games, mostly arguing the rules"),
			TEXT("making hot sauce nobody asked for"), TEXT("cycling in the wrong gear"), TEXT("woodworking, mostly firewood") };

		const TCHAR* Families[] = {
			TEXT("A mother in Pueblo who calls every Sunday."),
			TEXT("Two exes, one therapist, one dog who got out."),
			TEXT("A twin brother who is, by general agreement, the good one."),
			TEXT("Raised by an aunt in Aurora. A cat named Gerald is waiting at home."),
			TEXT("A daughter, nine, who lives with her mom and sends drawings."),
			TEXT("Three older sisters, all of whom are right about everything."),
			TEXT("A father who still thinks this is a phase."),
			TEXT("A husband who sells windows, and a standing dinner on Thursdays."),
			TEXT("Nobody close. A very loyal group chat."),
			TEXT("A grandmother who taught them to play cards and never to bluff."),
			TEXT("A little brother who looks up to them, for reasons unknown."),
			TEXT("A wife, two kids, and a minivan with a real smell."),
			TEXT("Parents who run a diner off I-25."),
			TEXT("A sister who owes them forty dollars, which they'd like to be a ghost story."),
			TEXT("A roommate of eleven years and an unbelievable number of plants."),
			TEXT("An uncle in Grand Junction who has opinions about the weather.") };

		const TCHAR* Funnies[] = {
			TEXT("\"I've never lost an argument I didn't win later in the shower.\""),
			TEXT("\"I was this close to getting the district manager job.\""),
			TEXT("\"Everything is a pyramid scheme if you're brave enough.\""),
			TEXT("\"I don't trust stairs. They've always got a plan.\""),
			TEXT("\"My last words are going to be a Yelp review.\""),
			TEXT("\"Never trust a man who owns a suit and a boat.\""),
			TEXT("\"I'm not lost. I'm exploring with a lot of confidence.\""),
			TEXT("\"Technically it's a shortcut if nobody sees you take it.\""),
			TEXT("\"I read the terms and conditions. That's why I'm here.\""),
			TEXT("\"Free is a price, and it's always the highest.\""),
			TEXT("\"I once talked my way out of a fine and into a nicer fine.\""),
			TEXT("\"I'm great in a crisis. It's the Tuesdays that get me.\""),
			TEXT("\"Show me a bad plan and I'll show you a good story.\""),
			TEXT("\"If it was easy they'd have sent someone else.\""),
			TEXT("\"I don't need a hero's welcome. A parking spot would do.\""),
			TEXT("\"My therapist says I should say 'no' more. I said 'no.'\""),
			TEXT("\"There's no such thing as a free lunch, but there's a coupon.\""),
			TEXT("\"I'd rather be lucky than good, and I've been neither.\""),
			TEXT("\"Everybody's got a plan until the elevator opens.\""),
			TEXT("\"I have a spreadsheet for this. Don't ask what it says.\"") };

		const TCHAR* ArrivalsFixed[] = {
			TEXT("Was in the parking garage at Cherry Creek when the sky folded."),
			TEXT("Was waiting on a Broncos parking spot. Never got it."),
			TEXT("Fell asleep on the light rail and woke up in a better-lit hole."),
			TEXT("Was arguing with a vending machine at Union Station."),
			TEXT("Was on hold with customer service. Still on hold."),
			TEXT("Was walking a dog. The dog is somewhere else now, and fine, probably."),
			TEXT("Stepped off a curb on Colfax and kept on going down."),
			TEXT("Clicked a link at work. It was, regrettably, not that kind of link.") };

		// The System's notes. {N} name, {J} their last job, {H} hobby, {T} class, {K} hometown.
		// Crude on purpose: the voice is a producer with a quota, and producers swear. Never at a person's grief, only at the format.
		const TCHAR* Notes[] = {
			TEXT("{N}: {J}. Congratulations on the transferable skills. They transfer to nothing down here."),
			TEXT("{N} lists \"{H}\" as a hobby. The audience will pretend to care. I will pretend the audience cares."),
			TEXT("{N} of {K}. Confident as a damn raccoon at a dumpster, with the survival odds to match."),
			TEXT("Class: {T}. Skill: {T}-ish. Stats: a participation trophy. Betting is open."),
			TEXT("{N} cried in a stairwell on arrival. I have the footage. I have all of the footage."),
			TEXT("Fun fact about {N}: nobody asked, and I'm telling you anyway. That's the whole job."),
			TEXT("{N} will die within the hour, or live a long time and be insufferable. Chat is split."),
			TEXT("Honestly? {N} is a solid six. The audience likes a six. Sixes are cheap and they bleed on cue."),
			TEXT("{N}'s file says \"{J}\". My file says \"a pile of potential and a bad haircut.\" We both stand by it."),
			TEXT("{N} has the energy of someone who just found out the buffet is closed, and has chosen violence."),
			TEXT("Please enjoy {N}, a crawler who'd be great at a job that no longer exists."),
			TEXT("{N}: {H}. Look, we've all got a coping mechanism. Yours at least has a hat."),
			TEXT("Hold your applause for {N}. Actually, don't. Ratings are down and you're making it worse."),
			TEXT("{N} thinks they're the main character. {N} is the B plot. Sorry, B plot."),
			TEXT("Do not trust {N} with a map, a secret, or a snack. The first two I've watched. The third is a rumor."),
			TEXT("{N}'s resume says \"{J}\". The resume is the least interesting thing about {N}, which is saying something.") };

		bool GClean = false;
		bool GCleanRead = false;

		struct FPair { const TCHAR* Crude; const TCHAR* Clean; };
		const FPair CleanMap[] = {
			{ TEXT("bastard"), TEXT("scoundrel") }, { TEXT("damn"), TEXT("darn") }, { TEXT("hell"), TEXT("heck") },
			{ TEXT("crap"), TEXT("junk") }, { TEXT("ass"), TEXT("tail") }, { TEXT("shitty"), TEXT("lousy") }, { TEXT("shit"), TEXT("stuff") },
			{ TEXT("bleed on cue"), TEXT("get scraped on cue") }, { TEXT("bleed"), TEXT("scrape") },
		};

		TSharedPtr<FJsonObject> LoadPartyFile()
		{
			static TSharedPtr<FJsonObject> Cached;
			static bool bTried = false;
			if (bTried)
			{
				return Cached;
			}
			bTried = true;
			FString Text;
			const FString Path = FPaths::ProjectContentDir() / TEXT("DCC/Data/CrawlerDossiers.json");
			if (FFileHelper::LoadFileToString(Text, *Path))
			{
				TSharedPtr<FJsonObject> Root;
				if (FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) && Root.IsValid())
				{
					Cached = Root;
				}
			}
			return Cached;
		}

		FString Fill(FString Text, const FDossier& D, const FString& Last, const FString& Class)
		{
			Text.ReplaceInline(TEXT("{N}"), *D.Name);
			Text.ReplaceInline(TEXT("{J}"), *Last);
			Text.ReplaceInline(TEXT("{H}"), *D.Hobby);
			Text.ReplaceInline(TEXT("{T}"), *Class);
			Text.ReplaceInline(TEXT("{K}"), *D.Hometown);
			return Text;
		}
	}

	const TArray<FString>& PartyNames()
	{
		static const TArray<FString> Names = { TEXT("CJ"), TEXT("Scott"), TEXT("Marcel"), TEXT("Kyle"), TEXT("Vaughn") };
		return Names;
	}

	int32 PartyBody(const FString& Name)
	{
		// The same order DCCRivalLook::BodyPath uses for the party's own five.
		if (Name.Contains(TEXT("CJ"), ESearchCase::CaseSensitive)) { return 0; }
		if (Name.Contains(TEXT("Scott"))) { return 1; }
		if (Name.Contains(TEXT("Kyle"))) { return 2; }
		if (Name.Contains(TEXT("Marcel"))) { return 3; }
		if (Name.Contains(TEXT("Vaughn"))) { return 4; }
		return -1;
	}

	bool IsClean()
	{
		if (!GCleanRead)
		{
			GCleanRead = true;
			GConfig->GetBool(TEXT("DCCDossier"), TEXT("Clean"), GClean, GGameUserSettingsIni);
		}
		return GClean;
	}

	void SetClean(bool bClean)
	{
		GClean = bClean;
		GCleanRead = true;
		GConfig->SetBool(TEXT("DCCDossier"), TEXT("Clean"), bClean, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}

	FString Filter(const FString& Text)
	{
		if (!IsClean())
		{
			return Text;
		}
		FString Out = Text;
		for (const FPair& Pair : CleanMap)
		{
			Out.ReplaceInline(Pair.Crude, Pair.Clean, ESearchCase::IgnoreCase);
		}
		return Out;
	}

	FDossier ForRival(int32 Seed, int32 ClassIndex, const FString& Name)
	{
		FRandomStream Rand(Seed * 2654435 + 91);
		FDossier D;
		D.Name = Name;
		D.Age = Rand.RandRange(19, 61);
		D.Hometown = Pick(Rand, Towns);
		D.Title = ClassTitles[FMath::Clamp(ClassIndex, 0, int32(UE_ARRAY_COUNT(ClassTitles)) - 1)];

		// Two or three jobs, newest first, never the same job twice.
		const int32 JobCount = Rand.RandRange(1, 3);
		TArray<FString> Taken;
		for (int32 i = 0; i < JobCount; ++i)
		{
			FString Job = Pick(Rand, Jobs);
			if (Taken.Contains(Job))
			{
				continue;
			}
			Taken.Add(Job);
			D.Jobs.Add(FString::Printf(TEXT("%s, %d %s"), *Job, Rand.RandRange(1, 12), TEXT("yrs")));
		}
		D.Hobby = Pick(Rand, Hobbies);
		D.Family = Pick(Rand, Families);
		D.Funny = Pick(Rand, Funnies);

		const FString LastJob = Taken.Num() > 0 ? Taken[0] : FString(TEXT("a job"));
		// Half of the arrivals name the job they were doing; the rest are fixed scenes.
		D.Arrival = Rand.FRand() < 0.5f
			? FString::Printf(TEXT("Was on shift (%s) when the floor dropped out."), *LastJob.ToLower())
			: FString(Pick(Rand, ArrivalsFixed));
		D.SystemNote = Fill(Pick(Rand, Notes), D, LastJob, D.Title);
		return D;
	}

	bool ForParty(const FString& Name, FDossier& Out)
	{
		const int32 Body = PartyBody(Name);
		if (Body < 0)
		{
			return false;
		}
		const FString Key = PartyNames()[FMath::Clamp(Body == 0 ? 0 : Body == 1 ? 1 : Body == 2 ? 3 : Body == 3 ? 2 : 4, 0, 4)];
		Out = FDossier();
		Out.Name = Key;
		Out.bAuthored = true;
		Out.Title = TEXT("Crawler");
		if (TSharedPtr<FJsonObject> Root = LoadPartyFile())
		{
			const TSharedPtr<FJsonObject>* One = nullptr;
			if (Root->TryGetObjectField(Key, One) && One)
			{
				double Age = 0;
				(*One)->TryGetNumberField(TEXT("age"), Age);
				Out.Age = int32(Age);
				(*One)->TryGetStringField(TEXT("hometown"), Out.Hometown);
				(*One)->TryGetStringField(TEXT("title"), Out.Title);
				(*One)->TryGetStringField(TEXT("hobby"), Out.Hobby);
				(*One)->TryGetStringField(TEXT("family"), Out.Family);
				(*One)->TryGetStringField(TEXT("funny"), Out.Funny);
				(*One)->TryGetStringField(TEXT("system"), Out.SystemNote);
				(*One)->TryGetStringField(TEXT("arrival"), Out.Arrival);
				const TArray<TSharedPtr<FJsonValue>>* JobList = nullptr;
				if ((*One)->TryGetArrayField(TEXT("jobs"), JobList) && JobList)
				{
					for (const TSharedPtr<FJsonValue>& Job : *JobList)
					{
						Out.Jobs.Add(Job->AsString());
					}
				}
				return true;
			}
		}
		Out.Funny = TEXT("\"Ask me again after the next floor.\"");
		Out.SystemNote = TEXT("A file with this name exists. The file is empty. The System is embarrassed, but only a little.");
		return true;
	}

	int32 WarmthNow(const FMet& Met, float Now)
	{
		// Stamp from another level's clock (or a later one) means no time has been counted: no fade, never growth.
		const float Dt = FMath::Max(0.0f, Now - Met.Stamp);
		const float Minor = Met.Minor * FMath::Pow(0.5f, Dt / MinorHalfLifeSeconds);
		return FMath::Clamp(Met.Warmth + FMath::RoundToInt(Minor), -100, 100);
	}

	FString StanceName(int32 Warmth)
	{
		return Warmth <= HostileWarmth ? TEXT("Hostile") : Warmth <= -10 ? TEXT("Wary") : Warmth < 15 ? TEXT("Neutral") : Warmth < 45 ? TEXT("Friendly") : TEXT("Devoted");
	}

	FLinearColor StanceColour(int32 Warmth)
	{
		return Warmth <= HostileWarmth ? FLinearColor(1.0f, 0.35f, 0.30f) : Warmth <= -10 ? FLinearColor(1.0f, 0.65f, 0.30f)
			: Warmth < 15 ? FLinearColor(0.75f, 0.78f, 0.85f) : FLinearColor(0.55f, 0.95f, 0.60f);
	}

	FString Encode(const FMet& Met)
	{
		FString Name = Met.Name.Replace(TEXT("|"), TEXT("/"));
		FString Place = Met.Place.Replace(TEXT("|"), TEXT("/"));
		const FString Why = Met.Reason.Replace(TEXT("|"), TEXT("/"));
		const FString Fate = Met.Fate.Replace(TEXT("|"), TEXT("/"));
		return FString::Printf(TEXT("%d|%s|%s|%d|%d|%d|%s|%.2f|%.1f|%s"), Met.Code, *Name, *Place, Met.Flags, Met.Met, Met.Warmth, *Why, Met.Minor, Met.Stamp, *Fate);
	}

	bool Decode(const FString& Line, FMet& Out)
	{
		TArray<FString> Bits;
		Line.ParseIntoArray(Bits, TEXT("|"), false);
		if (Bits.Num() < 5)
		{
			return false;
		}
		Out.Code = FCString::Atoi(*Bits[0]);
		Out.Name = Bits[1];
		Out.Place = Bits[2];
		Out.Flags = FCString::Atoi(*Bits[3]);
		Out.Met = FCString::Atoi(*Bits[4]);
		Out.Warmth = Bits.Num() > 5 ? FCString::Atoi(*Bits[5]) : 0;
		Out.Reason = Bits.Num() > 6 ? Bits[6] : FString();
		Out.Minor = Bits.Num() > 7 ? FCString::Atof(*Bits[7]) : 0.0f;
		Out.Stamp = Bits.Num() > 8 ? FCString::Atof(*Bits[8]) : 0.0f;
		Out.Fate = Bits.Num() > 9 ? Bits[9] : FString();
		return Out.Code > 0;
	}
}
