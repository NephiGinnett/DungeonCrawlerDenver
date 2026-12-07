#include "UI/DCCFloatingText.h"

#include "Arcade/DCCCosmetics.h"
#include "Arcade/DCCWalletComponent.h"
#include "Characters/DCCAllyCharacters.h"
#include "Characters/DCCCharacterBase.h"
#include "GameFramework/PlayerState.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "UI/DCCDamageSkins.h"

// Everything a player deals is green until they buy a damage skin (2026-11-29, Zoe: "make player inflicted damage numbers
// green from the start just so we can tell things apart"; Marcel could not tell his own from the rest). The old per-player
// colours (DCCDamageSkins::PlayerColour) are behind this switch: dcc.DamageColourByPlayer 1.
static TAutoConsoleVariable<int32> CVarDamageColourByPlayer(TEXT("dcc.DamageColourByPlayer"), 0,
	TEXT("1: damage numbers come out in each player's own colour. 0 (default): every player's are green."));

// (dev) Every player's numbers in one skin, owned or not, without touching anyone's profile: for test runs and a look at a
// new sheet. Empty (default) is off. Example: dcc.DamageSkinPreview SkinOreVein
static TAutoConsoleVariable<FString> CVarDamageSkinPreview(TEXT("dcc.DamageSkinPreview"), TEXT(""),
	TEXT("(dev) a damage skin id (e.g. SkinOreVein) every player's numbers are drawn in. Empty: each player's own."));

#include "Components/TextRenderComponent.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Pawn.h"
#include "CollisionQueryParams.h"

ADCCFloatingText::ADCCFloatingText()
{
	PrimaryActorTick.bCanEverTick = true;

	// Never replicated: every machine spawns its own from a delegate that already
	// fires everywhere.
	bReplicates = false;

	Text = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Text"));
	SetRootComponent(Text);

	// Movable is load-bearing, not tidiness. Scene components default to Static,
	// and a Static root silently refuses both the spawn transform and the
	// per-frame rise - the number ends up stranded at the world origin, buried
	// under the level, spawning correctly and visible to nobody.
	Text->SetMobility(EComponentMobility::Movable);

	Text->SetHorizontalAlignment(EHTA_Center);
	Text->SetVerticalAlignment(EVRTA_TextCenter);
	Text->SetWorldSize(48.0f);

	// No collision and no shadow - this is a readout, not an object in the world.
	Text->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Text->SetCastShadow(false);

	Glow = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Glow"));
	Glow->SetupAttachment(Text);
	Glow->SetMobility(EComponentMobility::Movable);
	Glow->SetHorizontalAlignment(EHTA_Center);
	Glow->SetVerticalAlignment(EVRTA_TextCenter);
	Glow->SetRelativeLocation(FVector(-3.0f, 0.0f, 0.0f)); // just behind the number, seen from the camera
	Glow->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Glow->SetCastShadow(false);
	Glow->SetVisibility(false);
}

// Live picture-skin numbers, for the HUD to draw (DrawSprites).
static TArray<TWeakObjectPtr<ADCCFloatingText>> GSpriteNumbers;

// Tools/cut_damage_digits.py pads every digit by PAD=18 pixels on a 256-pixel glyph (292 tall): the glow lives there.
static constexpr float DigitPadFraction = 18.0f / 292.0f;
static constexpr float DigitGlyphFraction = 256.0f / 292.0f;

void ADCCFloatingText::SpawnDamage(AActor* Target, const FVector& Location, int32 Amount, bool bOnCrawler, const ADCCCharacterBase* Dealer, bool bCrit)
{
	if (Amount <= 0 || !Target)
	{
		return;
	}
	struct FRecent
	{
		TWeakObjectPtr<AActor> Target;
		int32 Amount = 0;
		double Time = 0.0;
		TWeakObjectPtr<ADCCFloatingText> Ticker;
		bool bTagged = false;
	};
	static TArray<FRecent> Recent;
	const double Now = FPlatformTime::Seconds();
	Recent.RemoveAll([Now](const FRecent& R) { return Now - R.Time > 0.6 || !R.Target.IsValid(); });
	const bool bTagged = Dealer != nullptr;
	for (FRecent& R : Recent)
	{
		if (R.Target.Get() != Target || R.Amount != Amount)
		{
			continue;
		}
		if (bTagged && !R.bTagged)
		{
			// The plain number came first: give it its dealer's look.
			R.bTagged = true;
			if (ADCCFloatingText* Ticker = R.Ticker.Get())
			{
				Ticker->ApplyStyle(Dealer, Amount);
				if (bCrit)
				{
					Ticker->MarkCrit();
				}
			}
			return;
		}
		if (!bTagged && R.bTagged)
		{
			return; // already shown, in colour
		}
	}
	ADCCFloatingText* Ticker = Spawn(Target, Location, -Amount, bOnCrawler);
	if (Ticker)
	{
		Ticker->HitActor = Target;
	}
	if (Ticker && Dealer)
	{
		Ticker->ApplyStyle(Dealer, Amount);
	}
	if (Ticker && bCrit)
	{
		Ticker->MarkCrit();
	}
	FRecent Entry;
	Entry.Target = Target;
	Entry.Amount = Amount;
	Entry.Time = Now;
	Entry.Ticker = Ticker;
	Entry.bTagged = bTagged;
	Recent.Add(Entry);
}

void ADCCFloatingText::ApplyStyle(const ADCCCharacterBase* Dealer, int32 Amount)
{
	if (!Text || !Dealer)
	{
		return;
	}
	// Who it belongs to: a player, or the player whose summoned ally dealt it. Enemies keep the plain look.
	FString OwnerName;
	const ADCCCharacterBase* Player = Dealer->IsPlayerControlled() ? Dealer : nullptr;
	if (Player && Player->GetPlayerState())
	{
		OwnerName = Player->GetPlayerState()->GetPlayerName();
	}
	else if (const ADCCSummonedAlly* Ally = Cast<ADCCSummonedAlly>(Dealer))
	{
		OwnerName = Ally->SummonerName;
	}
	const FName* Forced = ForcedSkins.Find(TWeakObjectPtr<const AActor>(Dealer));
	if (Forced)
	{
		OwnerName = Dealer->DisplayName.ToString();
	}
	if (OwnerName.IsEmpty())
	{
		return;
	}
	const APlayerController* Local = GEngine ? GEngine->GetFirstLocalPlayerController(GetWorld()) : nullptr;
	const bool bMine = Local && Player && Local->GetPawn() == Player;
	const bool bAlly = Player == nullptr && !Forced;
	const FLinearColor Green(0.30f, 1.0f, 0.08f); // a hot lime, so it reads apart from the teal of a heal
	BaseColor = (CVarDamageColourByPlayer.GetValueOnGameThread() != 0 ? DCCDamageSkins::PlayerColour(OwnerName) : Green) * (bAlly ? 0.75f : 1.0f);
	BaseColor.A = 1.0f;
	BaseSize = (bMine ? 62.0f : 52.0f) * (bAlly ? 0.85f : 1.0f);
	FString Shown = FText::AsNumber(Amount).ToString();

	// The skin, worn in the Numbers slot. A summoned ally's numbers stay plain, in its summoner's colour.
	const FString Preview = CVarDamageSkinPreview.GetValueOnGameThread();
	const DCCDamageSkins::FSkin* Skin = Forced ? DCCDamageSkins::Find(*Forced)
		: !Player ? nullptr
		: !Preview.IsEmpty() ? DCCDamageSkins::Find(FName(*Preview))
		: Player->Wallet ? DCCDamageSkins::Find(Player->Wallet->WornIn(DCCCosmetics::Numbers)) : nullptr;
	if (Skin)
	{
		BaseColor = Skin->Main;
		GlowColor = Skin->Glow;
		BaseSize *= Skin->Scale;
		Motion = uint8(Skin->Motion);
		Shown = FString(Skin->Prefix) + Shown + Skin->Suffix;
		if (Glow)
		{
			Glow->SetVisibility(true);
			Glow->SetText(FText::FromString(Shown));
			Glow->SetWorldSize(BaseSize * 1.12f);
			Glow->SetTextRenderColor(GlowColor.ToFColor(true));
		}
	}
	UE_LOG(LogTemp, Verbose, TEXT("[DCC Skin] %s's %d drawn as '%s' (%s)"), *OwnerName, Amount, *Shown, Skin ? Skin->Name : TEXT("no skin"));
	Text->SetText(FText::FromString(Shown));
	Text->SetWorldSize(BaseSize);
	Text->SetTextRenderColor(BaseColor.ToFColor(true));

	// A picture skin: the HUD draws the digits, so the text goes. If the pictures are missing the text stays.
	DigitSet = Skin ? DCCDamageSkins::DigitTextures(Skin->Digits) : TArray<UTexture2D*>();
	if (DigitSet.Num() == 10)
	{
		SpriteAmount = Amount;
		Entrance = uint8(Skin->Entrance);
		Text->SetVisibility(false);
		if (Glow)
		{
			Glow->SetVisibility(false);
		}
		GSpriteNumbers.AddUnique(this);
	}
	else
	{
		DigitSet.Reset();
	}
}

void ADCCFloatingText::MarkCrit()
{
	if (bCrit)
	{
		return;
	}
	bCrit = true;
	BaseSize *= 1.45f;
	if (Motion == uint8(DCCDamageSkins::EMotion::Rise))
	{
		Motion = uint8(DCCDamageSkins::EMotion::Pop); // a crit lands with a punch whatever the skin
	}
	// The burst (pictures) or the glow (text): the skin's own glow pushed toward a hot yellow-white, else plain gold.
	// A picture skin's burst keeps the skin's own colour, saturated (pushed toward white, every skin's crit looked the
	// same cream, 2026-12-05). A text number's glow goes hot.
	const FLinearColor Hot(1.0f, 0.92f, 0.45f);
	GlowColor = !DigitSet.IsEmpty() && GlowColor.A > 0.0f ? GlowColor
		: GlowColor.A > 0.0f ? FMath::Lerp(GlowColor, Hot, 0.5f) : FLinearColor(1.0f, 0.8f, 0.15f);
	GlowColor.A = 1.0f;
	if (!DigitSet.IsEmpty() || !Text)
	{
		return;
	}
	const FString Shown = Text->Text.ToString() + (Text->Text.ToString().EndsWith(TEXT("!")) ? TEXT("") : TEXT("!"));
	Text->SetText(FText::FromString(Shown));
	Text->SetWorldSize(BaseSize);
	if (Glow)
	{
		Glow->SetVisibility(true);
		Glow->SetText(FText::FromString(Shown));
		Glow->SetWorldSize(BaseSize * 1.12f);
		Glow->SetTextRenderColor(GlowColor.ToFColor(true));
	}
}

void ADCCFloatingText::DrawSprites(UCanvas* Canvas, const APlayerController* Viewer)
{
	GSpriteNumbers.RemoveAll([](const TWeakObjectPtr<ADCCFloatingText>& T) { return !T.IsValid(); });
	if (GSpriteNumbers.IsEmpty() || !Canvas || !Viewer || !Viewer->PlayerCameraManager)
	{
		return;
	}
	const FVector CamLoc = Viewer->PlayerCameraManager->GetCameraLocation();
	const FQuat CamRot = Viewer->PlayerCameraManager->GetCameraRotation().Quaternion();
	const FVector Forward = CamRot.GetForwardVector();
	const FVector Up = CamRot.GetUpVector();
	using DCCDamageSkins::EEntrance;
	UTexture2D* Burst = DCCDamageSkins::FxTexture(TEXT("T_DamageBurst"));
	UTexture2D* SoftGlow = DCCDamageSkins::FxTexture(TEXT("T_DamageGlow"));
	UTexture2D* Ring = DCCDamageSkins::FxTexture(TEXT("T_DamageRing"));
	UTexture2D* Sparkle = DCCDamageSkins::FxTexture(TEXT("T_DamageSparkle"));
	// One tinted picture, centred, turned Deg degrees about its own middle.
	auto Tile = [Canvas](UTexture2D* Tex, const FVector2D& Centre, const FVector2D& Size, const FLinearColor& Tint, float Deg = 0.0f)
	{
		if (!Tex || !Tex->GetResource() || Tint.A <= 0.0f || Size.X < 1.0f || Size.Y < 1.0f)
		{
			return;
		}
		FCanvasTileItem Item(Centre - Size * 0.5f, Tex->GetResource(), Size, Tint);
		Item.BlendMode = SE_BLEND_Translucent;
		if (Deg != 0.0f)
		{
			Item.Rotation = FRotator(0.0f, Deg, 0.0f);
			Item.PivotPoint = FVector2D(0.5f, 0.5f);
		}
		Canvas->DrawItem(Item);
	};
	for (const TWeakObjectPtr<ADCCFloatingText>& Weak : GSpriteNumbers)
	{
		const ADCCFloatingText* T = Weak.Get();
		if (!T || T->GetWorld() != Viewer->GetWorld() || T->DigitSet.Num() != 10 || T->SpriteAlpha <= 0.0f)
		{
			continue;
		}
		const FVector WorldAt = T->GetActorLocation();
		if (FVector::DotProduct(WorldAt - CamLoc, Forward) < 20.0f)
		{
			continue; // behind the camera
		}
		const FVector S0 = Canvas->Project(WorldAt);
		const FVector S1 = Canvas->Project(WorldAt + Up * T->SpriteSize);
		// The glyph's height on screen, as tall as the text number would have been. Capped so a hit right in your face
		// does not fill the screen.
		const float Glyph = FMath::Min(FMath::Abs(S0.Y - S1.Y), Canvas->SizeY * 0.22f);
		if (Glyph < 4.0f)
		{
			continue;
		}
		const FString Num = FString::FromInt(T->SpriteAmount);
		struct FPiece { UTexture2D* Tex; float W; float H; };
		TArray<FPiece> Pieces;
		float Total = 0.0f;
		for (int32 i = 0; i < Num.Len(); ++i)
		{
			const int32 D = Num[i] - TEXT('0');
			UTexture2D* Tex = (D >= 0 && D <= 9) ? T->DigitSet[D] : nullptr;
			if (!Tex || Tex->GetSizeY() <= 0)
			{
				continue;
			}
			const float H = Glyph / DigitGlyphFraction; // the whole picture, glow margin included
			const float W = H * Tex->GetSizeX() / Tex->GetSizeY();
			Pieces.Add({ Tex, W, H });
			Total += W - 2.0f * H * DigitPadFraction; // margins overlap: the glow of one digit runs under the next
		}
		if (Pieces.IsEmpty())
		{
			continue;
		}
		const float Age = T->ElapsedSeconds;
		float A = T->SpriteAlpha;
		// The number stands ON its spot (30 cm over the head) instead of being centred on it, so neither the digits nor a
		// crit's burst ever cover the face (Zoe, 2026-12-06). The text numbers keep their old place.
		float Lift = Glyph * 0.55f;
		if (T->bCrit)
		{
			Lift = FMath::Max(Lift, FMath::Max(Total * 1.15f, Glyph * 1.5f) * 0.45f); // the burst's edge is soft
		}
		const FVector2D Mid(S0.X, S0.Y - Lift);

		// Hidden the way the old text was, since the HUD draws over everything (Zoe, 2026-12-06: a number on an enemy
		// behind her drew over her back). Behind a wall it goes; with your own body in front of it, it fades to a ghost.
		{
			float Goal = 1.0f;
			FCollisionQueryParams Q(SCENE_QUERY_STAT(DCCDamageNumberSight), false);
			Q.AddIgnoredActor(T);
			if (AActor* Hit = T->HitActor.Get())
			{
				Q.AddIgnoredActor(Hit);
			}
			// The sight channel, so invisible walls never hide a number; characters in the way are skipped (they get the
			// fade below when it is you, and nothing when it is someone else).
			for (int32 Try = 0; Try < 4; ++Try)
			{
				FHitResult Wall;
				if (!T->GetWorld()->LineTraceSingleByChannel(Wall, CamLoc, WorldAt, ECC_Visibility, Q))
				{
					break;
				}
				if (Cast<APawn>(Wall.GetActor()))
				{
					Q.AddIgnoredActor(Wall.GetActor());
					continue;
				}
				Goal = 0.0f;
				break;
			}
			const APawn* Me = Viewer->GetPawn();
			const UCapsuleComponent* Body = Me ? Me->FindComponentByClass<UCapsuleComponent>() : nullptr;
			if (Goal > 0.0f && Body && Me != T->HitActor.Get()
				&& FVector::DistSquared(CamLoc, Body->GetComponentLocation()) < FVector::DistSquared(CamLoc, WorldAt))
			{
				// Your body on screen, as a box, against the number's box.
				const float HalfH = Body->GetScaledCapsuleHalfHeight();
				const FVector Foot = Canvas->Project(Body->GetComponentLocation() - FVector(0, 0, HalfH));
				const FVector Head = Canvas->Project(Body->GetComponentLocation() + FVector(0, 0, HalfH));
				const FVector Side = Canvas->Project(Body->GetComponentLocation() + CamRot.GetRightVector() * Body->GetScaledCapsuleRadius() * 1.3f);
				const float BodyHalfW = FMath::Abs(Side.X - Head.X);
				const float NumHalfW = FMath::Max(Total, Glyph) * 0.5f;
				const bool bOverX = FMath::Abs(Mid.X - Head.X) < BodyHalfW + NumHalfW * 0.6f;
				const bool bOverY = Mid.Y + Glyph * 0.5f > FMath::Min(Head.Y, Foot.Y) && Mid.Y - Glyph * 0.5f < FMath::Max(Head.Y, Foot.Y);
				if (bOverX && bOverY)
				{
					Goal = 0.22f;
				}
			}
			T->SeenAlpha = T->SeenAlpha < 0.0f ? Goal : FMath::FInterpTo(T->SeenAlpha, Goal, T->GetWorld()->GetDeltaSeconds(), 14.0f);
			A *= T->SeenAlpha;
			if (A <= 0.01f)
			{
				continue;
			}
		}
		const FLinearColor Skin = T->GlowColor.A > 0.0f ? T->GlowColor : T->BaseColor;
		auto Tinted = [](FLinearColor C, float Alpha) { C.A = FMath::Clamp(Alpha, 0.0f, 1.0f); return C; };
		// A few specks that belong to this number, the same every frame (embers, snow).
		auto Speck = [T](int32 i, float Salt) { return FMath::Frac(FMath::Sin((T->Seed + i * 12.9898f + Salt) * 78.233f) * 43758.5453f); };

		// What the entrance does to the digits themselves: fade, shake, tilt.
		float DigitAlpha = A;
		FVector2D Shake(0.0f, 0.0f);
		float Tilt = 0.0f;
		switch (static_cast<EEntrance>(T->Entrance))
		{
		case EEntrance::Stamp:
			Tilt = -12.0f + 5.0f * (Speck(0, 1.0f) - 0.5f);
			if (Age > 0.09f && Age < 0.3f) // the impact
			{
				const float K = 1.0f - (Age - 0.09f) / 0.21f;
				Shake = FVector2D(FMath::Sin(Age * 140.0f), FMath::Cos(Age * 115.0f)) * Glyph * 0.05f * K;
			}
			break;
		case EEntrance::NeonFlicker:
			if (Age < 0.4f) // a tube catching: on, off, on, dim, on
			{
				static const float Steps[] = { 0.0f, 1.0f, 0.15f, 1.0f, 0.0f, 0.6f, 1.0f, 0.3f, 1.0f, 1.0f };
				DigitAlpha *= Steps[FMath::Clamp(int32(Age / 0.04f), 0, 9)];
			}
			break;
		case EEntrance::Frost:
			if (Age < 0.25f)
			{
				Shake = FVector2D(FMath::Sin(Age * 190.0f), 0.0f) * Glyph * 0.02f * (1.0f - Age / 0.25f); // a shiver
			}
			break;
		default:
			break;
		}
		const FVector2D At = Mid + Shake;

		// Behind the number.
		const FVector2D Wide(FMath::Max(Total, Glyph) * 1.6f, Glyph * 1.7f);
		switch (static_cast<EEntrance>(T->Entrance))
		{
		case EEntrance::LavaGlow:
			Tile(SoftGlow, At, Wide, Tinted(Skin, A * (0.5f + 0.25f * FMath::Sin(Age * 8.0f + T->Seed))));
			break;
		case EEntrance::Shine:
			Tile(SoftGlow, At, Wide, Tinted(Skin, A * 0.35f));
			break;
		case EEntrance::NeonFlicker:
			Tile(SoftGlow, At, Wide, Tinted(Skin, DigitAlpha * (0.4f + 0.08f * FMath::Sin(Age * 60.0f))));
			break;
		case EEntrance::Frost:
			Tile(SoftGlow, At, Wide, Tinted(FLinearColor(0.85f, 0.95f, 1.0f), A * FMath::Lerp(0.9f, 0.25f, FMath::Clamp(Age / 0.35f, 0.0f, 1.0f))));
			break;
		case EEntrance::Stamp:
			if (Age > 0.08f && Age < 0.45f) // the dust of the impact, spreading
			{
				const float K = (Age - 0.08f) / 0.37f;
				const float Size = FMath::Max(Total, Glyph) * FMath::Lerp(0.9f, 1.9f, K);
				Tile(Ring, At, FVector2D(Size, Size * 0.55f), Tinted(Skin, A * 0.85f * (1.0f - K)));
			}
			break;
		default:
			break;
		}
		if (T->bCrit && Burst)
		{
			const float Size = FMath::Max(Total * 1.15f, Glyph * 1.5f);
			Tile(Burst, At, FVector2D(Size, Size), Tinted(T->GlowColor, A * 0.85f), T->Seed * 36.0f + Age * 45.0f);
		}

		// The digits, tilted about the number's middle when there is a tilt.
		const float Rad = FMath::DegreesToRadians(Tilt);
		float X = -Total * 0.5f;
		for (const FPiece& P : Pieces)
		{
			const float Pad = P.H * DigitPadFraction;
			const float Cx = X - Pad + P.W * 0.5f; // the picture's middle, from the number's middle
			const FVector2D Centre = At + FVector2D(Cx * FMath::Cos(Rad), Cx * FMath::Sin(Rad));
			Tile(P.Tex, Centre, FVector2D(P.W, P.H), FLinearColor(1.0f, 1.0f, 1.0f, DigitAlpha), Tilt);
			X += P.W - 2.0f * Pad;
		}

		// In front of the number.
		switch (static_cast<EEntrance>(T->Entrance))
		{
		case EEntrance::LavaGlow: // embers drifting up and out
			for (int32 i = 0; i < 5; ++i)
			{
				const float Life = FMath::Frac(Age * 0.9f + Speck(i, 2.0f));
				const FVector2D P = At + FVector2D((Speck(i, 3.0f) - 0.5f) * Total * 1.1f + FMath::Sin(Age * 3.0f + i) * Glyph * 0.08f,
					Glyph * (0.3f - 1.1f * Life));
				const float S = Glyph * (0.10f + 0.06f * Speck(i, 4.0f)) * (1.0f - Life * 0.6f);
				Tile(SoftGlow, P, FVector2D(S, S), Tinted(FLinearColor(1.0f, 0.55f, 0.12f), A * (1.0f - Life)));
			}
			break;
		case EEntrance::Shine: // one sparkle crossing the top edge, then a twinkle that stays
			if (Age > 0.05f && Age < 0.5f)
			{
				const float K = (Age - 0.05f) / 0.45f;
				const float S = Glyph * 0.6f * FMath::Sin(K * PI);
				Tile(Sparkle, At + FVector2D(FMath::Lerp(-0.5f, 0.5f, K) * Total, -Glyph * 0.3f), FVector2D(S, S),
					Tinted(FLinearColor(1.0f, 0.97f, 0.85f), A), K * 90.0f);
			}
			else if (Age >= 0.5f)
			{
				const float S = Glyph * 0.32f * (0.7f + 0.3f * FMath::Sin(Age * 10.0f));
				Tile(Sparkle, At + FVector2D(Total * 0.42f, -Glyph * 0.32f), FVector2D(S, S), Tinted(FLinearColor(1.0f, 0.97f, 0.85f), A * 0.9f));
			}
			break;
		case EEntrance::Frost: // snow specks drifting down past it
			for (int32 i = 0; i < 6; ++i)
			{
				const float Life = FMath::Frac(Age * 0.6f + Speck(i, 5.0f));
				const FVector2D P = At + FVector2D((Speck(i, 6.0f) - 0.5f) * Total * 1.2f + FMath::Sin(Age * 2.0f + i * 1.7f) * Glyph * 0.06f,
					Glyph * (-0.6f + 1.2f * Life));
				const float S = Glyph * (0.08f + 0.05f * Speck(i, 7.0f));
				Tile(Sparkle, P, FVector2D(S, S), Tinted(FLinearColor::White, A * 0.9f * FMath::Sin(Life * PI)), Age * 60.0f + i * 20.0f);
			}
			break;
		default:
			break;
		}
	}
}

ADCCFloatingText* ADCCFloatingText::Spawn(
	const UObject* WorldContext,
	const FVector& Location,
	int32 Delta,
	bool bOnCrawler)
{
	if (Delta == 0)
	{
		return nullptr;
	}

	UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	if (!World || World->GetNetMode() == NM_DedicatedServer)
	{
		return nullptr;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	ADCCFloatingText* Ticker = World->SpawnActor<ADCCFloatingText>(
		ADCCFloatingText::StaticClass(), Location, FRotator::ZeroRotator, SpawnParams);

	if (!Ticker || !Ticker->Text)
	{
		return nullptr;
	}

	const bool bHealing = Delta > 0;
	const int32 Magnitude = FMath::Abs(Delta);

	// Colour carries who it happened to, which is the thing that is hard to read
	// in a five-player fight: red means one of us is being hurt, green is a player
	// hurting something (ApplyStyle), white is anything else hurting something, and a
	// heal is teal with a plus (it was green until player damage took that, 2026-11-29).
	if (bHealing)
	{
		Ticker->BaseColor = FLinearColor(0.25f, 0.95f, 0.95f);
	}
	else if (bOnCrawler)
	{
		Ticker->BaseColor = FLinearColor(1.0f, 0.25f, 0.2f);
	}
	else
	{
		Ticker->BaseColor = FLinearColor(1.0f, 0.95f, 0.8f);
	}

	Ticker->Text->SetText(bHealing ? FText::FromString(TEXT("+") + FText::AsNumber(Magnitude).ToString()) : FText::AsNumber(Magnitude));
	Ticker->Text->SetTextRenderColor(Ticker->BaseColor.ToFColor(true));

	// Heals read smaller than damage so a big hit still dominates the screen.
	Ticker->BaseSize = bHealing ? 40.0f : 52.0f;
	Ticker->Text->SetWorldSize(Ticker->BaseSize);

	return Ticker;
}

void ADCCFloatingText::BeginPlay()
{
	Super::BeginPlay();

	SetLifeSpan(LifeSeconds);
}

void ADCCFloatingText::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	ElapsedSeconds += DeltaSeconds;

	if (Origin.IsZero())
	{
		Origin = GetActorLocation();
		Seed = FMath::FRand() * 10.0f;
	}
	const float T = ElapsedSeconds;
	FVector Offset(0.0f, 0.0f, RiseSpeed * T);
	float Size = BaseSize;
	FVector Side = FVector::ZeroVector;
	if (const APlayerController* SidePC = GEngine ? GEngine->GetFirstLocalPlayerController(GetWorld()) : nullptr)
	{
		if (SidePC->PlayerCameraManager)
		{
			Side = SidePC->PlayerCameraManager->GetCameraRotation().Quaternion().GetRightVector();
		}
	}
	switch (static_cast<DCCDamageSkins::EMotion>(Motion))
	{
	case DCCDamageSkins::EMotion::Flicker:
		Offset.Z = RiseSpeed * 1.5f * T;
		Size *= 1.0f + 0.08f * FMath::Sin((T + Seed) * 40.0f);
		break;
	case DCCDamageSkins::EMotion::Drift:
		Offset.Z = RiseSpeed * 0.5f * T - 30.0f * FMath::Max(0.0f, T - 0.8f);
		Size *= 1.0f - 0.15f * FMath::Clamp(T / LifeSeconds, 0.0f, 1.0f);
		break;
	case DCCDamageSkins::EMotion::Wobble:
		Offset += Side * 18.0f * FMath::Sin((T + Seed) * 9.0f);
		break;
	case DCCDamageSkins::EMotion::Pop:
		Size *= T < 0.12f ? FMath::Lerp(1.7f, 1.0f, T / 0.12f) : 1.0f;
		Offset.Z = RiseSpeed * 0.8f * T;
		break;
	case DCCDamageSkins::EMotion::Glitch:
		if (FMath::Fmod((T + Seed) * 15.0f, 1.0f) < 0.3f)
		{
			Offset += Side * FMath::FRandRange(-14.0f, 14.0f) + FVector(0, 0, FMath::FRandRange(-6.0f, 6.0f));
		}
		break;
	case DCCDamageSkins::EMotion::Stamp:
		Size *= T < 0.1f ? FMath::Lerp(2.2f, 1.0f, T / 0.1f) : 1.0f;
		Offset.Z = T < 0.6f ? 0.0f : RiseSpeed * 0.6f * (T - 0.6f);
		break;
	default:
		break;
	}
	SetActorLocation(Origin + Offset);
	SpriteSize = Size;
	if (Text)
	{
		Text->SetWorldSize(Size);
	}
	if (Glow && Glow->IsVisible())
	{
		Glow->SetWorldSize(Size * 1.12f);
	}

	// Face the local camera. TextRender draws on a flat quad, so without this the
	// number is edge-on and invisible from most angles.
	//
	// Local, not first: GetFirstPlayerController returns the host on a listen
	// server, which would turn every client's damage numbers edge-on — the exact
	// failure this billboarding exists to prevent.
	if (const APlayerController* PC = GEngine ? GEngine->GetFirstLocalPlayerController(GetWorld()) : nullptr)
	{
		if (const APlayerCameraManager* Camera = PC->PlayerCameraManager)
		{
			const FVector ToCamera = Camera->GetCameraLocation() - GetActorLocation();
			if (!ToCamera.IsNearlyZero())
			{
				SetActorRotation(ToCamera.Rotation());
			}
		}
	}

	// Fade over the back half of the lifetime, so the number is fully readable
	// before it starts disappearing.
	if (Text && LifeSeconds > 0.0f)
	{
		const float Alpha = FMath::Clamp(1.0f - ((ElapsedSeconds / LifeSeconds) - 0.5f) / 0.5f, 0.0f, 1.0f);
		SpriteAlpha = Alpha;

		FLinearColor Faded = BaseColor;
		Faded.A = Alpha;
		Text->SetTextRenderColor(Faded.ToFColor(true));
		if (Glow && Glow->IsVisible())
		{
			FLinearColor GlowFaded = GlowColor;
			GlowFaded.A = Alpha;
			Glow->SetTextRenderColor(GlowFaded.ToFColor(true));
		}
	}
}
