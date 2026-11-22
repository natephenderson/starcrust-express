#include "CrustBucketHUD.h"
#include "CrustBucketPawn.h"
#include "DeliveryDropZone.h"
#include "DeliveryOrder.h"
#include "PowerUpInventoryComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "CanvasItem.h"

namespace
{
	// The engine font is small at 1080p; every label is drawn this much larger.
	const float TextBoost = 1.6f;

	// Palette from docs/art-style.md (linear).
	const FLinearColor Ink(0.010f, 0.005f, 0.014f);
	const FLinearColor Cream(0.93f, 0.89f, 0.78f);
	const FLinearColor Orange(0.89f, 0.33f, 0.01f);
	const FLinearColor Yellow(0.96f, 0.60f, 0.03f);
	const FLinearColor Red(0.58f, 0.055f, 0.02f);
	const FLinearColor Blue(0.28f, 0.72f, 0.86f);
	const FLinearColor Purple(0.07f, 0.02f, 0.22f);

	const TMap<FString, FString>& UiTable()
	{
		static TMap<FString, FString> Table;
		static bool bLoaded = false;
		if (!bLoaded)
		{
			bLoaded = true;
			// The source of truth, <repo>/design/ui_text.csv, wins whenever it exists (editor and tests; ProjectDir is
			// <repo>/unreal/<Game>/). A packaged build has no design/ folder, so it reads the copy that
			// tools/unreal/package_win64.py stages in Content/Data/. That copy is git-ignored and can be stale on a dev
			// machine, so it must never shadow the source.
			FString Path = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), TEXT("../../design/ui_text.csv")));
			if (!FPaths::FileExists(Path))
			{
				Path = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Data/ui_text.csv"));
			}
			TArray<FString> Lines;
			FFileHelper::LoadFileToStringArray(Lines, *Path);
			for (int32 i = 1; i < Lines.Num(); ++i)
			{
				int32 Comma = INDEX_NONE;
				if (!Lines[i].FindChar(TEXT(','), Comma))
				{
					continue;
				}
				const FString Id = Lines[i].Left(Comma).TrimStartAndEnd();
				FString Text = Lines[i].Mid(Comma + 1).TrimStartAndEnd();
				if (Text.Len() >= 2 && Text.StartsWith(TEXT("\"")) && Text.EndsWith(TEXT("\"")))
				{
					Text = Text.Mid(1, Text.Len() - 2).Replace(TEXT("\"\""), TEXT("\""));
				}
				if (!Id.IsEmpty())
				{
					Table.Add(Id, Text);
				}
			}
		}
		return Table;
	}
}

FString ACrustBucketHUD::GetUIText(const FString& Id)
{
	if (const FString* Found = UiTable().Find(Id))
	{
		return *Found;
	}
	return Id;
}

FString ACrustBucketHUD::TierText(EDeliveryTier Tier)
{
	switch (Tier)
	{
	case EDeliveryTier::Blazing: return GetUIText(TEXT("UI_TIER_BLAZING"));
	case EDeliveryTier::Hot: return GetUIText(TEXT("UI_TIER_HOT"));
	case EDeliveryTier::Warm: return GetUIText(TEXT("UI_TIER_WARM"));
	case EDeliveryTier::Lukewarm: return GetUIText(TEXT("UI_TIER_LUKEWARM"));
	default: return GetUIText(TEXT("UI_TIER_LATE"));
	}
}

FLinearColor ACrustBucketHUD::TierColor(EDeliveryTier Tier)
{
	switch (Tier)
	{
	case EDeliveryTier::Blazing: return FLinearColor(0.95f, 0.85f, 0.35f);
	case EDeliveryTier::Hot: return Yellow;
	case EDeliveryTier::Warm: return Orange;
	case EDeliveryTier::Lukewarm: return Blue;
	default: return Red;
	}
}

void ACrustBucketHUD::BeginPlay()
{
	Super::BeginPlay();
	if (ADeliveryDropZone* Z = FindZone())
	{
		Z->OnOrderDelivered.AddUObject(this, &ACrustBucketHUD::HandleDelivered);
	}
}

void ACrustBucketHUD::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (ADeliveryDropZone* Z = Zone.Get())
	{
		Z->OnOrderDelivered.RemoveAll(this);
	}
	Super::EndPlay(EndPlayReason);
}

ADeliveryDropZone* ACrustBucketHUD::FindZone()
{
	if (!Zone.IsValid() && GetWorld())
	{
		for (TActorIterator<ADeliveryDropZone> It(GetWorld()); It; ++It)
		{
			Zone = *It;
			break;
		}
	}
	return Zone.Get();
}

void ACrustBucketHUD::HandleDelivered(const FDeliveryPayout& Payout, EDeliveryTier Tier)
{
	ShowPayout(Payout, Tier);
}

void ACrustBucketHUD::ShowPayout(const FDeliveryPayout& Payout, EDeliveryTier Tier)
{
	LastPayout = Payout;
	LastPayoutTier = Tier;
	bPayoutShown = true;
}

void ACrustBucketHUD::UpdateHudData(const ACrustBucketPawn* Pawn, const ADeliveryDropZone* InZone)
{
	Data = FCrustBucketHudData();
	const UDeliveryOrder* Order = InZone ? InZone->GetActiveOrder() : nullptr;
	if (Order && !Order->IsComplete())
	{
		Data.bHasOrder = true;
		Data.TimerRemainingSec = Order->GetRemaining();
		Data.Tier = Order->GetTier();
		Data.bLate = Data.Tier == EDeliveryTier::Late;
	}
	if (Pawn && InZone)
	{
		Data.DistanceMeters = static_cast<float>(FVector::Dist(Pawn->GetActorLocation(), InZone->GetActorLocation())) / 100.f;
	}
	if (Pawn && Pawn->GetInventory())
	{
		Data.WarpCharges = Pawn->GetInventory()->GetCharges();
		Data.WarpSlots = Pawn->GetInventory()->Slots;
	}
}

void ACrustBucketHUD::DrawLabel(const FString& Text, float X, float Y, const FLinearColor& Color, float Scale, bool bCentered)
{
	UFont* Font = GEngine->GetLargeFont();
	Scale *= TextBoost;
	float W = 0.f, H = 0.f;
	GetTextSize(Text, W, H, Font, Scale);
	if (bCentered)
	{
		X -= W * 0.5f;
	}
	if (Color.GetLuminance() < 0.05f)
	{
		// Dark text on a light plate needs no outline.
		DrawText(Text, Color, X, Y, Font, Scale);
		return;
	}
	// Outline: four dark offsets, then the text.
	const float O = FMath::Max(1.f, Scale * 1.5f);
	const FVector2D Offsets[4] = { FVector2D(-O, 0), FVector2D(O, 0), FVector2D(0, -O), FVector2D(0, O) };
	for (const FVector2D& D : Offsets)
	{
		DrawText(Text, Ink, X + D.X, Y + D.Y, Font, Scale);
	}
	DrawText(Text, Color, X, Y, Font, Scale);
}

void ACrustBucketHUD::DrawPlate(float X, float Y, float W, float H, const FLinearColor& Fill)
{
	DrawRect(Ink, X - 4.f, Y - 4.f, W + 8.f, H + 8.f);
	DrawRect(Fill, X, Y, W, H);
}

void ACrustBucketHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas)
	{
		return;
	}
	const ACrustBucketPawn* Pawn = Cast<ACrustBucketPawn>(GetOwningPawn());
	const ADeliveryDropZone* Z = FindZone();
	UpdateHudData(Pawn, Z);

	const float SW = Canvas->ClipX;
	const float SH = Canvas->ClipY;
	const float S = FMath::Max(0.6f, SH / 1080.f) * 0.9f;

	if (Data.bHasOrder)
	{
		// Pizza timer, top centre.
		const int32 Secs = FMath::CeilToInt(FMath::Abs(Data.TimerRemainingSec));
		const FString Clock = FString::Printf(TEXT("%d:%02d"), Secs / 60, Secs % 60);
		const FLinearColor TierCol = TierColor(Data.Tier);
		DrawPlate(SW * 0.5f - 150.f * S, 24.f * S, 300.f * S, 92.f * S, Purple);
		DrawLabel(GetUIText(TEXT("UI_HUD_TIMER")), SW * 0.5f - 135.f * S, 30.f * S, Cream, S * 0.7f);
		DrawLabel((Data.bLate ? FString(TEXT("-")) : FString()) + Clock, SW * 0.5f + 20.f * S, 36.f * S, Data.bLate ? Red : Cream, S * 1.3f);

		// Tip tier, under the timer.
		DrawPlate(SW * 0.5f - 150.f * S, 134.f * S, 300.f * S, 56.f * S, TierCol);
		DrawLabel(GetUIText(TEXT("UI_HUD_TIP")) + TEXT(": ") + TierText(Data.Tier), SW * 0.5f, 142.f * S, Ink, S * 0.9f, true);

		// Distance, top right.
		DrawPlate(SW - 330.f * S, 24.f * S, 300.f * S, 56.f * S, Purple);
		DrawLabel(GetUIText(TEXT("UI_HUD_DISTANCE")) + FString::Printf(TEXT(": %d "), FMath::RoundToInt(Data.DistanceMeters)) + GetUIText(TEXT("UI_HUD_DISTANCE_UNIT")),
			SW - 315.f * S, 32.f * S, Cream, S * 0.8f);

		DrawDestinationArrow(Pawn, Z);
		if (Data.bLate)
		{
			DrawStamp(SW * 0.5f, SH * 0.30f);
		}
	}

	// Warp charges, bottom left.
	DrawPlate(30.f * S, SH - 110.f * S, 360.f * S, 70.f * S, Purple);
	DrawLabel(GetUIText(TEXT("UI_HUD_WARP")), 45.f * S, SH - 100.f * S, Cream, S * 0.7f);
	for (int32 i = 0; i < FMath::Max(Data.WarpSlots, 1); ++i)
	{
		const float Px = (250.f + i * 44.f) * S;
		DrawRect(Ink, Px - 3.f, SH - 97.f * S - 3.f, 34.f * S + 6.f, 34.f * S + 6.f);
		DrawRect(i < Data.WarpCharges ? Blue : FLinearColor(0.1f, 0.05f, 0.2f), Px, SH - 97.f * S, 34.f * S, 34.f * S);
	}
	DrawLabel(GetUIText(Data.WarpCharges > 0 ? TEXT("UI_HUD_WARP_READY") : TEXT("UI_HUD_WARP_EMPTY")), 45.f * S, SH - 66.f * S, Data.WarpCharges > 0 ? Blue : Orange, S * 0.55f);

	if (bPayoutShown)
	{
		DrawPayoutScreen();
		if (APlayerController* PC = GetOwningPlayerController())
		{
			if (PC->WasInputKeyJustPressed(EKeys::R))
			{
				PC->ConsoleCommand(TEXT("RestartLevel"));
			}
		}
	}
}

void ACrustBucketHUD::DrawDestinationArrow(const ACrustBucketPawn* Pawn, const ADeliveryDropZone* InZone)
{
	APlayerController* PC = GetOwningPlayerController();
	if (!PC || !InZone || !Pawn)
	{
		return;
	}
	const float SW = Canvas->ClipX;
	const float SH = Canvas->ClipY;
	const float S = FMath::Max(0.6f, SH / 1080.f);
	const FVector Target = InZone->GetActorLocation();
	FVector CamLoc;
	FRotator CamRot;
	PC->GetPlayerViewPoint(CamLoc, CamRot);
	const bool bInFront = FVector::DotProduct(Target - CamLoc, CamRot.Vector()) > 0.0;
	// Canvas projection stays correct when the canvas size differs from the game viewport (e.g. high-res screenshots).
	const FVector Projected = Project(Target);
	const FVector2D Screen(Projected.X, Projected.Y);
	const bool bOnScreen = bInFront && Screen.X > 80.f && Screen.X < SW - 80.f && Screen.Y > 80.f && Screen.Y < SH - 80.f;
	if (bOnScreen)
	{
		// Small marker over the destination.
		DrawRect(Ink, Screen.X - 20.f * S, Screen.Y - 70.f * S, 40.f * S, 40.f * S);
		DrawRect(Yellow, Screen.X - 15.f * S, Screen.Y - 65.f * S, 30.f * S, 30.f * S);
		return;
	}

	// Off-screen: an arrow on the screen edge pointing the way.
	const FVector Dir = Target - Pawn->GetActorLocation();
	const FRotationMatrix CamMat(CamRot);
	const float Right = static_cast<float>(FVector::DotProduct(Dir, CamMat.GetUnitAxis(EAxis::Y)));
	const float Up = static_cast<float>(FVector::DotProduct(Dir, CamMat.GetUnitAxis(EAxis::Z)));
	FVector2D D(Right, -Up);
	if (D.IsNearlyZero())
	{
		D = FVector2D(0.f, 1.f);
	}
	D.Normalize();
	const FVector2D Centre(SW * 0.5f, SH * 0.5f);
	const float Reach = FMath::Min((SW * 0.5f - 90.f) / FMath::Max(FMath::Abs(static_cast<float>(D.X)), 0.001f), (SH * 0.5f - 90.f) / FMath::Max(FMath::Abs(static_cast<float>(D.Y)), 0.001f));
	const FVector2D Tip = Centre + D * Reach;
	const FVector2D Perp(-D.Y, D.X);
	const float L = 44.f * S;
	const FVector2D Base = Tip - D * L;
	const FVector2D WingA = Base + Perp * (L * 0.5f);
	const FVector2D WingB = Base - Perp * (L * 0.5f);
	// Dark underlay, then the yellow arrow head.
	DrawLine(WingA.X, WingA.Y, Tip.X, Tip.Y, Ink, 13.f * S);
	DrawLine(WingB.X, WingB.Y, Tip.X, Tip.Y, Ink, 13.f * S);
	DrawLine(WingA.X, WingA.Y, WingB.X, WingB.Y, Ink, 13.f * S);
	DrawLine(WingA.X, WingA.Y, Tip.X, Tip.Y, Yellow, 7.f * S);
	DrawLine(WingB.X, WingB.Y, Tip.X, Tip.Y, Yellow, 7.f * S);
	DrawLine(WingA.X, WingA.Y, WingB.X, WingB.Y, Yellow, 7.f * S);
	const FVector2D LabelPos = Tip - D * (L + 40.f * S);
	DrawLabel(FString::Printf(TEXT("%d "), FMath::RoundToInt(Data.DistanceMeters)) + GetUIText(TEXT("UI_HUD_DISTANCE_UNIT")), LabelPos.X, LabelPos.Y - 14.f * S, Cream, S * 0.6f, true);
}

void ACrustBucketHUD::DrawStamp(float CenterX, float CenterY)
{
	const float S = FMath::Max(0.6f, Canvas->ClipY / 1080.f);
	const FString Text = GetUIText(TEXT("UI_STAMP_FREE_PIZZA"));
	float W = 0.f, H = 0.f;
	GetTextSize(Text, W, H, GEngine->GetLargeFont(), S * 2.2f);
	// Tilted like a rubber stamp.
	const FMatrix Tilt = FRotationMatrix(FRotator(0.f, -9.f, 0.f)) * FTranslationMatrix(FVector(CenterX, CenterY, 0.f));
	Canvas->Canvas->PushRelativeTransform(Tilt);
	DrawRect(Red, -W * 0.5f - 30.f * S, -H * 0.5f - 18.f * S, W + 60.f * S, H + 36.f * S);
	DrawRect(Cream, -W * 0.5f - 22.f * S, -H * 0.5f - 10.f * S, W + 44.f * S, H + 20.f * S);
	DrawText(Text, Red, -W * 0.5f, -H * 0.5f, GEngine->GetLargeFont(), S * 2.2f);
	Canvas->Canvas->PopTransform();
}

void ACrustBucketHUD::DrawPayoutScreen()
{
	const float SW = Canvas->ClipX;
	const float SH = Canvas->ClipY;
	const float S = FMath::Max(0.6f, SH / 1080.f);
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.55f), 0.f, 0.f, SW, SH);

	const float PW = 760.f * S, PH = 640.f * S;
	const float PX = SW * 0.5f - PW * 0.5f, PY = SH * 0.5f - PH * 0.5f;
	DrawPlate(PX, PY, PW, PH, Purple);
	DrawRect(Orange, PX, PY, PW, 96.f * S);
	DrawLabel(GetUIText(TEXT("UI_PAYOUT_TITLE")), SW * 0.5f, PY + 18.f * S, Ink, S * 1.6f, true);

	const bool bLate = LastPayoutTier == EDeliveryTier::Late;
	DrawLabel(TierText(LastPayoutTier), SW * 0.5f, PY + 124.f * S, TierColor(LastPayoutTier), S * 2.0f, true);

	const FString Cheddar = TEXT(" ") + GetUIText(TEXT("UI_PAYOUT_CURRENCY"));
	const float Lx = PX + 70.f * S, Rx = PX + PW - 70.f * S;
	auto Row = [&](const FString& Label, int32 Amount, float Y, const FLinearColor& Col, float Scale)
	{
		DrawLabel(Label, Lx, Y, Col, S * Scale);
		const FString Value = FString::FromInt(Amount) + Cheddar;
		float W = 0.f, H = 0.f;
		GetTextSize(Value, W, H, GEngine->GetLargeFont(), S * Scale * TextBoost);
		DrawLabel(Value, Rx - W, Y, Col, S * Scale);
	};
	Row(GetUIText(TEXT("UI_PAYOUT_FARE")), LastPayout.Fare, PY + 250.f * S, Cream, 1.2f);
	Row(GetUIText(TEXT("UI_PAYOUT_TIP")), LastPayout.Tip, PY + 310.f * S, Cream, 1.2f);
	DrawRect(Cream, Lx, PY + 380.f * S, Rx - Lx, 4.f * S);
	Row(GetUIText(TEXT("UI_PAYOUT_TOTAL")), LastPayout.Total(), PY + 400.f * S, Yellow, 1.6f);

	if (bLate)
	{
		DrawLabel(GetUIText(TEXT("UI_PAYOUT_LATE_NOTE")), SW * 0.5f, PY + 490.f * S, Red, S * 0.9f, true);
		DrawStamp(SW * 0.5f, PY + PH * 0.62f);
	}
	DrawLabel(GetUIText(TEXT("UI_PAYOUT_RESTART")), SW * 0.5f, PY + PH - 90.f * S, Cream, S * 1.0f, true);
}
