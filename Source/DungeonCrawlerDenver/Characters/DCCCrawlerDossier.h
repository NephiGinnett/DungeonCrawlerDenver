#pragma once

#include "CoreMinimal.h"

/**
 * Who a crawler was before the System got them (2026-11-30). A dossier is not stored, it is a function of a seed:
 * the same rival code gives the same name, age, hometown, jobs, hobby, family and one-liner on every machine, so a
 * hundred crawlers cost no data at all. The party's own five are authored instead, in Content/DCC/Data/CrawlerDossiers.json
 * (editable with the game closed, no build), because their pages are Zoe's to write.
 *
 * The System's note is the AI's voice, which is crude on purpose. {@link Language} swaps the swearing for something
 * gentler on one machine, for streams and little siblings.
 */
namespace DCCDossier
{
	struct FDossier
	{
		FString Name;
		int32 Age = 0;            // 0 = not stated
		FString Hometown;
		FString Title;            // "Mile Runner", from the class, or the party member's own line
		TArray<FString> Jobs;     // most recent first, each "Role, N years"
		FString Hobby;
		FString Family;
		FString Funny;            // what they say about themselves
		FString SystemNote;       // what the System says about them
		FString Arrival;          // how they came to the dungeon
		bool bAuthored = false;   // true for the party
	};

	/** A generated person. Name comes from the caller (rivals are named by hand on the rock); everything else from the seed. */
	FDossier ForRival(int32 Seed, int32 ClassIndex, const FString& Name);

	/** An authored person. Looks the display name up in CrawlerDossiers.json, else a short built-in page. */
	bool ForParty(const FString& Name, FDossier& Out);

	/** The names the party pages are for, in the order the Crawlers page lists them. */
	const TArray<FString>& PartyNames();

	/** The System's language on this machine. Crude by default. */
	bool IsClean();
	void SetClean(bool bClean);
	FString Filter(const FString& Text);

	/** Which body a party name wears (index into DCCRivalLook::BodyPath), or -1. */
	int32 PartyBody(const FString& Name);

	// ---- the met book: one string per person, saved on the skill component ----------------------------------------
	enum EMetFlags : int32
	{
		MetTalked = 1,      // had a real conversation: shows their name, hometown and job
		MetHistory = 2,     // asked about their past: shows the whole page
		MetGear = 4,        // looked through their things
	};

	struct FMet
	{
		int32 Code = 0;       // the rival look code, which rebuilds their look, name seed and dossier
		FString Name;
		FString Place;        // where you first met
		int32 Flags = 0;
		int32 Met = 1;        // times you have run into them
		int32 Warmth = 0;     // what they think of you, -100 to 100 (the relationship web, phase 1)
		FString Reason;       // the last thing that moved it, in their words
		float Minor = 0.0f;   // the part of Warmth from small things; it fades (half in 3 minutes of play)
		float Stamp = 0.0f;   // world time Minor was last brought up to date
		FString Fate;         // how they ended up on this floor: empty while they are still on it
	};

	/** Core plus the faded Minor, at world time Now. */
	int32 WarmthNow(const FMet& Met, float Now);
	/** Deeds smaller than this fade; bigger ones stay (a robbery is not forgotten in three minutes). */
	constexpr int32 LastingDeed = 15;
	constexpr float MinorHalfLifeSeconds = 180.0f;

	/** Hostile <= -30, Wary <= -10, Neutral, Friendly >= 15, Devoted >= 45. */
	FString StanceName(int32 Warmth);
	FLinearColor StanceColour(int32 Warmth);
	constexpr int32 HostileWarmth = -30;

	FString Encode(const FMet& Met);
	bool Decode(const FString& Line, FMet& Out);
}
