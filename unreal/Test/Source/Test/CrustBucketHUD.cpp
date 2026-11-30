#include "CrustBucketHUD.h"
#include "CrustBucketPawn.h"
#include "DeliveryDropZone.h"
#include "DeliveryOrder.h"
#include "OrderDirector.h"
#include "StyleDriveComponent.h"
#include "TunnelTrack.h"
#include "MenuHost.h"
#include "RunScoring.h"
#include "EnforcerComponent.h"
#include "EnforcerShip.h"
#include "TrafficObject.h"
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
	/** Seconds the ring notice stays up. */
	const float RingNoticeSec = 1.5f;
	/** How long the beam-dodged and Enforcer-down pops show (seconds). */
	const float PopShowSec = 1.4f;
	/** Seconds the style pop text stays up. */
	const float StylePopSec = 1.5f;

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
	if (AOrderDirector* D = FindDirector())
	{
		D->OnOrderDelivered.AddUObject(this, &ACrustBucketHUD::HandleDelivered);
	}
	MenuHost = UMenuHost::Create(this);
}

void ACrustBucketHUD::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (MenuHost) { MenuHost->Shutdown(); MenuHost = nullptr; }
	if (ADeliveryDropZone* Z = Zone.Get())
	{
		Z->OnOrderDelivered.RemoveAll(this);
	}
	if (AOrderDirector* D = Director.Get())
	{
		D->OnOrderDelivered.RemoveAll(this);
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

AOrderDirector* ACrustBucketHUD::FindDirector()
{
	if (!Director.IsValid() && GetWorld())
	{
		for (TActorIterator<AOrderDirector> It(GetWorld()); It; ++It)
		{
			Director = *It;
			break;
		}
	}
	return Director.Get();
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
	PayoutShownAtSec = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
}

void ACrustBucketHUD::UpdateHudData(const ACrustBucketPawn* Pawn, const ADeliveryDropZone* InZone)
{
	UpdateHudData(Pawn, InZone, nullptr);
}

void ACrustBucketHUD::UpdateHudData(const ACrustBucketPawn* Pawn, const ADeliveryDropZone* InZone, const AOrderDirector* Dir)
{
	Data = FCrustBucketHudData();
	if (Pawn)
	{
		// A pop shows for this long (the tests: set at 0.3 s, clear at 3 s).
		constexpr float PopSec = 1.f;
		Data.ReticleOffsetDeg = Pawn->GetReticleOffsetDeg();
		Data.LockProgress = Pawn->GetLockProgress();
		Data.bLockedOn = Pawn->IsLockedOn();
		Data.LockTarget = Pawn->GetLockTarget();
		if (Data.bLockedOn) { Data.LockText = GetUIText(TEXT("UI_HUD_LOCKED")); }
		else if (Data.LockProgress > 0.f && Data.LockProgress < 1.f) { Data.LockText = GetUIText(TEXT("UI_HUD_LOCK_ON")); }
		Data.SecondsSinceLockLost = Pawn->GetSecondsSinceLockLost();
		Data.SecondsSinceSpeedLoss = Pawn->GetSecondsSinceSpeedLoss();
		if (Data.SecondsSinceLockLost < PopSec) { Data.LockLostText = GetUIText(TEXT("UI_HUD_LOCK_LOST")); }
		if (Pawn->GetSecondsSinceBoostRefill() < PopSec) { Data.BoostRefillText = GetUIText(TEXT("UI_HUD_BOOST_REFILL")); }
		if (Data.SecondsSinceSpeedLoss < PopSec) { Data.SpeedLostText = GetUIText(TEXT("UI_HUD_SPEED_LOST")); }
		Data.ScrapCount = Pawn->GetScrap();
		Data.SecondsSinceScrapPickup = Pawn->GetSecondsSinceScrapPickup();
		Data.bScrapPop = Data.SecondsSinceScrapPickup < PopSec;
	}
	Data.ScrapLabel = GetUIText(TEXT("UI_HUD_SCRAP"));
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
	if (Pawn)
	{
		if (const UStyleDriveComponent* Style = Pawn->StyleDrive)
		{
			Data.StyleFraction = Style->GetStyleFraction();
			Data.WarpCharges = Style->GetWarpCharges();
			Data.bWarpReady = Style->HasWarpCharge();
			Data.StyleLabel = GetUIText(TEXT("UI_HUD_STYLE"));
			Data.StyleStateText = GetUIText(Data.bWarpReady ? TEXT("UI_HUD_STYLE_READY") : TEXT("UI_HUD_STYLE_CHARGING"));
			if (Style->IsWarpActive()) { Data.StyleActiveFraction = 1.f - Style->GetActiveProgress(); }
			Data.ChainCount = Style->GetChainCount();
			if (Data.ChainCount >= 2)
			{
				Data.ChainText = FString::Printf(TEXT("%s x%d"), *GetUIText(TEXT("UI_HUD_CHAIN")), Data.ChainCount);
			}
			Data.StyleSecondsSinceEvent = Style->GetSecondsSinceEvent();
			if (Style->GetSecondsSinceEvent() < StylePopSec && Style->GetLastEvent() != EStyleEvent::None)
			{
				const bool bPerfect = Style->GetLastEvent() == EStyleEvent::PerfectDodge || Style->GetLastEvent() == EStyleEvent::PerfectParry;
				Data.StylePopText = bPerfect ? FString::Printf(TEXT("+%d"), FMath::RoundToInt(Style->GetLastEventCharge()))
					: FString::Printf(TEXT("%s +%d"), *GetUIText(TEXT("UI_HUD_NEAR_MISS")), FMath::RoundToInt(Style->GetLastEventCharge()));
			}
		}
		Data.BoostState = Pawn->GetBoostState();
		Data.BoostFraction = Pawn->GetBoostFraction();
		Data.bExtraCrispy = Pawn->IsExtraCrispy();
		Data.bCoolingDown = Pawn->GetFlightModel().IsCoolingDown();
		Data.ExtraCrispyRemainingSec = Pawn->GetFlightModel().GetExtraCrispyTimeRemaining();
		if (Data.bExtraCrispy) { Data.ExtraCrispyText = GetUIText(TEXT("UI_HUD_EXTRA_CRISPY")); }
		else if (Data.bCoolingDown) { Data.ExtraCrispyText = GetUIText(TEXT("UI_HUD_COOLING_DOWN")); }
		if (Pawn->GetSecondsSinceLastRingHit() < RingNoticeSec)
		{
			Data.RingNoticeText = GetUIText(Pawn->DidLastRingExtend() ? TEXT("UI_HUD_EXTRA_CRISPY_EXTENDED") : TEXT("UI_HUD_RING_BOOST"));
		}
		if (Pawn->GetManeuverNotice() == 2)
		{
			Data.ManeuverNoticeText = GetUIText(TEXT("UI_HUD_BARREL_ROLL"));
		}
		Data.LaserCoilFraction = Pawn->GetLaserCoil();
		Data.bLaserOverheated = Pawn->IsLaserOverheated();
		Data.LaserCoilLabel = GetUIText(TEXT("UI_HUD_LASER_COIL"));
		if (Data.bLaserOverheated) { Data.LaserOverheatedText = GetUIText(TEXT("UI_HUD_LASER_OVERHEATED")); }
		Data.SecondsSinceLaserKill = Pawn->GetSecondsSinceLaserKill();
		Data.bLastKillRaisedHeat = Pawn->DidLastKillRaiseHeat();
		if (const UEnforcerComponent* Enf = Pawn->EnforcerComp)
		{
			Data.bBeamCharging = Enf->IsBeamCharging();
			Data.BeamChargeRemainingSec = Enf->GetBeamChargeRemainingSec();
			Data.BeamChargeFraction = Enf->GetBeamChargeFraction();
			Data.BeamChargeShip = Enf->GetChargingEnforcer();
			Data.SecondsSinceEnforcerDown = Enf->GetSecondsSinceEnforcerDown();
			Data.SecondsSinceBeamBroken = Enf->GetSecondsSinceBeamBroken();
			Data.bLockdown = Enf->IsLockedDown();
			if (Data.bLockdown)
			{
				Data.LockdownLabel = GetUIText(TEXT("UI_HUD_LOCKDOWN"));
				Data.MashText = GetUIText(TEXT("UI_HUD_MASH_BOOST"));
				Data.BreakFraction = Enf->GetBreakProgress();
				if (Pawn->StyleDrive && Pawn->StyleDrive->HasWarpCharge()) { Data.OrWarpText = GetUIText(TEXT("UI_HUD_OR_WARP")); }
			}
			if (Data.SecondsSinceBeamBroken < PopShowSec) { Data.BeamSnappedText = GetUIText(TEXT("UI_HUD_BEAM_SNAPPED")); }
		}
		Data.bParryUp = Pawn->IsParryUp();
		Data.SecondsSincePerfectParry = Pawn->GetSecondsSincePerfectParry();
		Data.SecondsSinceParryMiss = Pawn->GetSecondsSinceParryMiss();
		if (Data.SecondsSincePerfectParry < PopShowSec) { Data.PerfectParryText = GetUIText(TEXT("UI_HUD_PERFECT_PARRY")); }
		if (Data.SecondsSinceParryMiss < PopShowSec) { Data.ParryMissText = GetUIText(TEXT("UI_HUD_PARRY_MISS")); }
		Data.BeamChargeLabel = GetUIText(TEXT("UI_HUD_BEAM_CHARGING"));
		if (Data.bBeamCharging) { Data.BeamWarningText = GetUIText(TEXT("UI_HUD_BEAM_INCOMING")); }
		if (Data.bBeamCharging && Data.BeamChargeRemainingSec > 0.f && Data.BeamChargeRemainingSec <= Pawn->ParryCueSec) { Data.BeamTimeParryText = GetUIText(TEXT("UI_HUD_BEAM_TIME_PARRY")); }
		Data.SecondsSinceNoBoost = Pawn->GetSecondsSinceNoBoost();
		if (Data.SecondsSinceNoBoost < PopShowSec) { Data.NoBoostText = GetUIText(TEXT("UI_HUD_NO_BOOST")); }
		if (Pawn->StyleDrive)
		{
			Data.SecondsSincePerfectDodge = Pawn->StyleDrive->GetSecondsSincePerfectDodge();
			if (Data.SecondsSincePerfectDodge < PopShowSec) { Data.PerfectDodgeText = GetUIText(TEXT("UI_HUD_PERFECT_DODGE")); }
		}
		if (Data.SecondsSinceEnforcerDown < PopShowSec) { Data.EnforcerDownText = GetUIText(TEXT("UI_HUD_ENFORCER_DOWN")); }
		Data.HullValue = Pawn->GetHull();
		Data.HullMax = Pawn->GetMaxHull();
		Data.HullFraction = Data.HullMax > 0.f ? FMath::Clamp(Data.HullValue / Data.HullMax, 0.f, 1.f) : 0.f;
		Data.bHullCritical = Data.HullFraction <= 0.25f;
		Data.PizzaCondition = Pawn->GetPizzaCondition();
		Data.SecondsSinceHullDamage = Pawn->GetSecondsSinceHullDamage();
		if (Data.SecondsSinceHullDamage < PopShowSec)
		{
			Data.PizzaDamageText = GetUIText(Data.PizzaCondition > 0.6f ? TEXT("UI_HUD_PIZZA_DMG_1") : (Data.PizzaCondition > 0.3f ? TEXT("UI_HUD_PIZZA_DMG_2") : TEXT("UI_HUD_PIZZA_DMG_3")));
		}
		Data.FailReason = Pawn->GetFailReason();
		Data.bFailed = Data.FailReason != ERunFailReason::None;
		switch (Data.FailReason)
		{
		case ERunFailReason::BlownUp: Data.FailTitle = GetUIText(TEXT("UI_FAIL_TITLE_BOOM")); Data.FailSubtitle = GetUIText(TEXT("UI_FAIL_SUB_BOOM")); break;
		case ERunFailReason::Captured: Data.FailTitle = GetUIText(TEXT("UI_FAIL_TITLE_CAPTURED")); Data.FailSubtitle = GetUIText(TEXT("UI_FAIL_SUB_CAPTURED")); break;
		case ERunFailReason::OutOfTime: Data.FailTitle = GetUIText(TEXT("UI_FAIL_TITLE_TIME")); Data.FailSubtitle = GetUIText(TEXT("UI_FAIL_SUB_TIME")); break;
		default: break;
		}
		if (Data.bFailed)
		{
			Data.FailRetryText = GetUIText(TEXT("UI_FAIL_RETRY_HINT_V2"));
		}
		switch (Data.BoostState)
		{
		case EBoostState::Ready: Data.BoostLabel = GetUIText(TEXT("UI_HUD_BOOST_READY")); break;
		case EBoostState::Draining: Data.BoostLabel = GetUIText(TEXT("UI_HUD_BOOST")); break;
		case EBoostState::Empty: Data.BoostLabel = GetUIText(TEXT("UI_HUD_BOOST_EMPTY")); break;
		default: Data.BoostLabel = GetUIText(TEXT("UI_HUD_BOOST_RECHARGING")); break;
		}
	}

	Data.PizzaLabel = GetUIText(TEXT("UI_HUD_HULL"));

	// The tunnel timer and the review card (T-060).
	if (UWorld* World = Pawn ? Pawn->GetWorld() : GetWorld())
	{
		for (TActorIterator<ATunnelTrack> It(World); It; ++It)
		{
			const ATunnelTrack* Tunnel = *It;
			const UDeliveryOrder* TunnelOrder = Tunnel->GetActiveOrder();
			if (!TunnelOrder)
			{
				break;
			}
			const FTunnelRunOutcome& Out = Tunnel->GetRunOutcome();
			Data.bTunnelTimerActive = true;
			Data.TunnelTimerSec = FMath::Max(0.f, Out.bFinished ? Out.SecondsRemaining : TunnelOrder->GetRemaining());
			Data.bTunnelTimerLow = !Out.bFinished && Data.TunnelTimerSec <= Tunnel->LowTimeWarnSec;
			Data.TunnelTimerLabel = GetUIText(TEXT("UI_HUD_TIMER"));
			if (Data.bTunnelTimerLow) { Data.TunnelTimerLowText = GetUIText(TEXT("UI_HUD_TIMER_LOW")); }
			if (Out.bFinished)
			{
				Data.bReviewShown = true;
				Data.ReviewStars = Out.Stars;
				Data.ReviewScore = Out.Score;
				Data.ReviewPayout = Out.Payout;
				const FString CustId = FRunScoring::CustomerUiId(Out.CustomerType);
				if (!CustId.IsEmpty())
				{
					Data.ReviewCustomerName = GetUIText(CustId);
				}
				Data.ReviewComment = Out.CommentText;
				Data.ReviewScrap = Out.ScrapCollected;
				Data.ReviewScrapCheddar = Out.ScrapCheddar;
				Data.ReviewScrapText = FString::Printf(TEXT("%s: %d"), *GetUIText(TEXT("UI_REVIEW_SCRAP")), Out.ScrapCollected);
				for (const FName& Tag : Out.Tags) { Data.ReviewTags.Add(GetUIText(Tag.ToString())); }
				if (Out.bDelivered) { Data.ReviewContinueText = GetUIText(TEXT("UI_REVIEW_CONTINUE")); }
				Data.ReviewOutcome = Out;
			}
			break;
		}
	}

	if (!Dir || Dir->GetFlow().GetState() == EOrderState::None)
	{
		return;
	}
	// The director's order replaces the single-zone order.
	const FOrderFlow& Flow = Dir->GetFlow();
	Data.OrderState = Flow.GetState();
	Data.bHasOrder = Flow.GetState() == EOrderState::Called || Flow.GetState() == EOrderState::PickedUp;
	Data.bTimerIdle = Flow.GetState() == EOrderState::Called;
	Data.TimerRemainingSec = Flow.GetDeliveryRemainingSec();
	const float TimerSec = Flow.GetSpec().TimerSec;
	Data.Tier = FDeliveryRules::GetTier(TimerSec > 0.f ? Flow.GetDeliveryRemainingSec() / TimerSec : 0.f);
	Data.bLate = Data.bHasOrder && !Data.bTimerIdle && Data.Tier == EDeliveryTier::Late;
	Data.MarkerTarget = Flow.GetState() == EOrderState::Called ? EHudMarkerTarget::Shop : (Data.bHasOrder ? EHudMarkerTarget::Customer : EHudMarkerTarget::None);
	Data.MarkerTargetId = Flow.GetTargetId();
	if (Data.MarkerTarget != EHudMarkerTarget::None)
	{
		// Layout ids are Shop_<Name> / Cust_<Name>; the rows are UI_SHOP_<NAME>_NAME / UI_CUST_<NAME>_NAME.
		const FString Id = Flow.GetTargetId().ToString();
		const bool bShopTarget = Data.MarkerTarget == EHudMarkerTarget::Shop;
		const FString Prefix = bShopTarget ? TEXT("Shop_") : TEXT("Cust_");
		FString Row = Id.StartsWith(Prefix) ? Id.RightChop(Prefix.Len()) : Id;
		Row = (bShopTarget ? TEXT("UI_SHOP_") : TEXT("UI_CUST_")) + Row.ToUpper() + TEXT("_NAME");
		Data.MarkerTargetName = GetUIText(Row);
		if (Data.MarkerTargetName == Row)
		{
			Data.MarkerTargetName = Id;
		}
	}
	if (Data.bTimerIdle)
	{
		const float Par = Flow.GetSpec().PickupParSec;
		Data.PickupBarFraction = Par > 0.f ? FMath::Clamp(1.f - Flow.GetPickupElapsedSec() / Par, 0.f, 1.f) : 0.f;
	}
	FVector Target;
	if (Pawn && Dir->GetMarkerTargetLocation(Target))
	{
		const FVector From = Pawn->GetActorLocation();
		Data.DistanceMeters = static_cast<float>(FVector::Dist(From, Target)) / 100.f;
		Data.HeightDiffMeters = static_cast<float>(Target.Z - From.Z) / 100.f;
		const int32 Metres = FMath::RoundToInt(FMath::Abs(Data.HeightDiffMeters));
		const TCHAR* Word = Metres < 1 ? TEXT("UI_HUD_ALT_LEVEL") : (Data.HeightDiffMeters > 0.f ? TEXT("UI_HUD_ALT_ABOVE") : TEXT("UI_HUD_ALT_BELOW"));
		Data.HeightText = FString::Printf(TEXT("%d %s %s"), Metres, *GetUIText(TEXT("UI_HUD_DISTANCE_UNIT")), *GetUIText(Word));
	}
	if (Dir->GetSecondsSinceLastPickupResult() < 2.f)
	{
		switch (Dir->GetLastPickupResult())
		{
		case EPickupResult::WrongShop: Data.NoticeText = GetUIText(TEXT("UI_HUD_WRONG_SHOP")); break;
		case EPickupResult::PickedUp: Data.NoticeText = GetUIText(TEXT("UI_HUD_PICKED_UP")); break;
		case EPickupResult::PickedUpQuick: Data.NoticeText = GetUIText(TEXT("UI_HUD_QUICK_PICKUP")); break;
		default: break;
		}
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
	const AOrderDirector* Dir = FindDirector();
	UpdateHudData(Pawn, Z, Dir);

	const float SW = Canvas->ClipX;
	const float SH = Canvas->ClipY;
	const float S = FMath::Max(0.6f, SH / 1080.f) * 0.9f;

	// Each drop's payout card clears itself, unless it was the last order of the shift (then it stays with the restart prompt).
	if (bPayoutShown && Dir && !Dir->IsShiftComplete() && GetWorld() && GetWorld()->GetTimeSeconds() - PayoutShownAtSec > PayoutCardSec)
	{
		bPayoutShown = false;
	}

	const float NowSec = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	if (Data.bReviewShown && !bReviewWasShown) { ReviewShownAtSec = NowSec; }
	bReviewWasShown = Data.bReviewShown;
	if (Data.bTunnelTimerActive && !Data.bHasOrder)
	{
		DrawTunnelTimer(S);
	}

	if (Data.bHasOrder)
	{
		const bool bIdle = Data.bTimerIdle;
		const FLinearColor TimerCol = bIdle ? FLinearColor(0.55f, 0.52f, 0.60f) : (Data.bLate ? Red : Cream);

		// Order card, top centre: where to go next.
		if (Dir)
		{
			const bool bPickup = Data.OrderState == EOrderState::Called;
			const FString Verb = bPickup ? GetUIText(TEXT("UI_ORDER_PICKUP")) : GetUIText(TEXT("UI_HUD_DELIVER"));
			DrawPlate(SW * 0.5f - 230.f * S, 24.f * S, 460.f * S, 50.f * S, bPickup ? Orange : Yellow);
			DrawLabel(Verb + TEXT(": ") + Data.MarkerTargetName, SW * 0.5f, 31.f * S, Ink, S * 0.8f, true);
		}
		const float TimerY = Dir ? 90.f * S : 24.f * S;

		// Pizza timer. Before pickup it is greyed and shows the par time.
		const int32 Secs = FMath::CeilToInt(FMath::Abs(Data.TimerRemainingSec));
		const FString Clock = FString::Printf(TEXT("%d:%02d"), Secs / 60, Secs % 60);
		const FLinearColor TierCol = TierColor(Data.Tier);
		DrawPlate(SW * 0.5f - 150.f * S, TimerY, 300.f * S, 92.f * S, Purple);
		DrawLabel(GetUIText(bIdle ? TEXT("UI_HUD_PAR") : TEXT("UI_HUD_TIMER")), SW * 0.5f - 135.f * S, TimerY + 6.f * S, Cream, S * 0.7f);
		DrawLabel((Data.bLate ? FString(TEXT("-")) : FString()) + Clock, SW * 0.5f + 20.f * S, TimerY + 12.f * S, TimerCol, S * 1.3f);

		// Tip tier, under the timer.
		const float TipY = TimerY + 110.f * S;
		DrawPlate(SW * 0.5f - 150.f * S, TipY, 300.f * S, 56.f * S, bIdle ? FLinearColor(0.35f, 0.33f, 0.40f) : TierCol);
		DrawLabel(GetUIText(TEXT("UI_HUD_TIP")) + TEXT(": ") + TierText(Data.Tier), SW * 0.5f, TipY + 8.f * S, Ink, S * 0.9f, true);
		if (bIdle)
		{
			DrawLabel(GetUIText(TEXT("UI_HUD_TIMER_IDLE")), SW * 0.5f, TipY + 70.f * S, Cream, S * 0.6f, true);
		}

		// Distance and height, top right.
		DrawPlate(SW - 360.f * S, 24.f * S, 330.f * S, Data.HeightText.IsEmpty() ? 56.f * S : 96.f * S, Purple);
		DrawLabel(GetUIText(TEXT("UI_HUD_DISTANCE")) + FString::Printf(TEXT(": %d "), FMath::RoundToInt(Data.DistanceMeters)) + GetUIText(TEXT("UI_HUD_DISTANCE_UNIT")),
			SW - 345.f * S, 32.f * S, Cream, S * 0.8f);
		if (!Data.HeightText.IsEmpty())
		{
			DrawLabel(Data.HeightText, SW - 345.f * S, 72.f * S, Blue, S * 0.8f);
		}

		FVector Target = Z ? Z->GetActorLocation() : FVector::ZeroVector;
		const bool bHaveTarget = Dir ? Dir->GetMarkerTargetLocation(Target) : (Z != nullptr);
		if (bHaveTarget)
		{
			DrawDestinationArrow(Pawn, Target);
		}
		if (Data.bLate)
		{
			DrawStamp(SW * 0.5f, SH * 0.30f);
		}
	}

	// Pickup / wrong-shop line, centre screen.
	if (!Data.NoticeText.IsEmpty())
	{
		const bool bWrong = Dir && Dir->GetLastPickupResult() == EPickupResult::WrongShop;
		DrawLabel(Data.NoticeText, SW * 0.5f, SH * 0.36f, bWrong ? Orange : Yellow, S * 1.6f, true);
	}

	// Extra Crispy badge above the boost bar: flames, the hold time left draining, then "Cooling Down".
	if (!Data.ExtraCrispyText.IsEmpty())
	{
		const float BW = 300.f * S, BH = 64.f * S;
		const float BX = SW * 0.5f - BW * 0.5f, BY = SH - 96.f * S - 140.f * S;
		const bool bHold = Data.bExtraCrispy;
		const float Pulse = 0.5f + 0.5f * FMath::Sin((GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f) * 14.f);
		const FLinearColor Flame = bHold ? FMath::Lerp(Orange, Yellow, Pulse) : FLinearColor(0.35f, 0.33f, 0.40f);
		DrawPlate(BX, BY, BW, BH, Red);
		DrawRect(Flame, BX + 6.f * S, BY + 6.f * S, BW - 12.f * S, BH - 12.f * S);
		DrawLabel(Data.ExtraCrispyText, SW * 0.5f, BY + 10.f * S, Ink, S * 1.0f, true);
		// Hold time left drains from full (Design Doc cap 6 s).
		const float Frac = bHold ? FMath::Clamp(Data.ExtraCrispyRemainingSec / 6.f, 0.f, 1.f) : 0.f;
		DrawRect(Ink, BX - 4.f, BY + BH + 6.f, BW + 8.f, 14.f * S);
		DrawRect(Yellow, BX, BY + BH + 10.f, BW * Frac, 14.f * S - 8.f);
	}
	if (!Data.RingNoticeText.IsEmpty())
	{
		DrawLabel(Data.RingNoticeText, SW * 0.5f, SH * 0.52f, Yellow, S * 1.3f, true);
	}

	if (!Data.ManeuverNoticeText.IsEmpty())
	{
		DrawLabel(Data.ManeuverNoticeText, SW * 0.5f, SH * 0.60f, Yellow, S * 1.2f, true);
	}

	// Boost meter, bottom centre: always visible.
	{
		const float BW = 420.f * S, BH = 30.f * S;
		const float BX = SW * 0.5f - BW * 0.5f, BY = SH - 96.f * S;
		FLinearColor Fill = Blue;
		if (Data.BoostState == EBoostState::Draining) { Fill = Yellow; }
		else if (Data.BoostState == EBoostState::Empty) { Fill = Red; }
		else if (Data.BoostState == EBoostState::Recharging) { Fill = Orange; }
		DrawPlate(BX, BY, BW, BH, FLinearColor(0.1f, 0.05f, 0.2f));
		DrawRect(Fill, BX, BY, BW * FMath::Clamp(Data.BoostFraction, 0.f, 1.f), BH);
		// The 25% mark: where boost becomes usable again after running dry.
		DrawRect(Cream, BX + BW * 0.25f - 2.f * S, BY - 6.f * S, 4.f * S, BH + 12.f * S);
		DrawLabel(Data.BoostLabel, SW * 0.5f, BY - 38.f * S, Data.BoostState == EBoostState::Ready || Data.BoostState == EBoostState::Draining ? Cream : Fill, S * 0.8f, true);
	}

	DrawStylePanel(S);
	DrawStylePop(S);
	DrawScrapCounter(S);

	DrawHullBar(S);
	if (!Data.bFailed)
	{
		DrawLaserCoilBar(S);
		DrawBeamWarning(Pawn, S);
		DrawParryShield(Pawn, S);
		DrawLockdown(Pawn, S);
		DrawCrosshair(Pawn, S);
		DrawLockOn(Pawn, S);
		DrawRewardPops(S);
	}
	if (Data.bFailed && !bPayoutShown && !Data.bReviewShown)
	{
		DrawFailPanel(S);
	}
	if (Data.bReviewShown && !bPayoutShown)
	{
		DrawReviewCard(S);
	}

	if (bPayoutShown)
	{
		const bool bFinal = !Dir || Dir->IsShiftComplete();
		DrawPayoutScreen(bFinal);
		if (bFinal)
		{
			if (APlayerController* PC = GetOwningPlayerController())
			{
				if (PC->WasInputKeyJustPressed(EKeys::BackSpace) || PC->WasInputKeyJustPressed(EKeys::Gamepad_Special_Left))
				{
					PC->ConsoleCommand(TEXT("RestartLevel"));
				}
			}
		}
	}
}

void ACrustBucketHUD::DrawHullBar(float S)
{
	const float SW = Canvas->ClipX;
	const float SH = Canvas->ClipY;
	const float PW = 360.f * S, PH = 70.f * S;
	const float PX = SW - PW - 30.f * S, PY = SH - 110.f * S;
	const FLinearColor Fill = Data.bHullCritical ? Red : (Data.HullFraction <= 0.5f ? Yellow : Blue);
	DrawPlate(PX, PY, PW, PH, Purple);
	DrawLabel(Data.bHullCritical ? GetUIText(TEXT("UI_HUD_HULL_CRITICAL")) : Data.PizzaLabel, PX + 15.f * S, PY + 8.f * S,
		Data.bHullCritical ? Orange : Cream, S * 0.7f);
	// The pizza condition as a percentage (round 7: the rating reads the hull damage taken, so this bar only goes down).
	const FString Value = FString::Printf(TEXT("%d%%"), FMath::CeilToInt(Data.PizzaCondition * 100.f));
	float W = 0.f, H = 0.f;
	GetTextSize(Value, W, H, GEngine->GetLargeFont(), S * 0.7f * TextBoost);
	DrawLabel(Value, PX + PW - 15.f * S - W, PY + 8.f * S, Cream, S * 0.7f);
	const float BX = PX + 15.f * S, BY = PY + 44.f * S, BW = PW - 30.f * S, BH = 16.f * S;
	DrawRect(Ink, BX - 3.f, BY - 3.f, BW + 6.f, BH + 6.f);
	DrawRect(FLinearColor(0.1f, 0.05f, 0.2f), BX, BY, BW, BH);
	DrawRect(Fill, BX, BY, BW * Data.HullFraction, BH);
	// A pizza themed cue for a second after a hit.
	if (!Data.PizzaDamageText.IsEmpty())
	{
		DrawLabelRight(Data.PizzaDamageText, PX + PW, PY - 38.f * S, Orange, S * 0.8f);
	}
}

void ACrustBucketHUD::DrawScrapCounter(float S)
{
	// Top right: the scrap counter, popping on each pickup.
	const float SW = Canvas->ClipX;
	const float Pop = Data.bScrapPop ? 1.f + 0.35f * FMath::Clamp(1.f - Data.SecondsSinceScrapPickup / 0.35f, 0.f, 1.f) : 1.f;
	const FString Text = FString::Printf(TEXT("%s: %d"), *Data.ScrapLabel, Data.ScrapCount);
	DrawLabelRight(Text, SW - 40.f * S, 150.f * S, Data.bScrapPop ? Yellow : Cream, S * 0.8f * Pop);
	if (Data.bScrapPop)
	{
		DrawLabelRight(GetUIText(TEXT("UI_HUD_SCRAP_POP")), SW - 40.f * S, 150.f * S + 36.f * S - 20.f * S * FMath::Clamp(Data.SecondsSinceScrapPickup, 0.f, 1.f), Yellow, S * 0.6f);
	}
}

void ACrustBucketHUD::DrawStylePanel(float S)
{
	// Bottom left: the style meter, Ready while a Warp charge is banked, the Warp key hint and the chain.
	const float SH = Canvas->ClipY;
	const float PW = 360.f * S, PH = 100.f * S;
	const float PX = 30.f * S, PY = SH - 140.f * S;
	const float Time = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	const bool bPulse = Data.bWarpReady && FMath::Fmod(Time, 0.6f) < 0.3f;
	const FLinearColor Fill = Data.bWarpReady ? (bPulse ? Yellow : Orange) : Blue;
	DrawPlate(PX, PY, PW, PH, Purple);
	DrawLabel(Data.StyleLabel, PX + 15.f * S, PY + 8.f * S, Cream, S * 0.7f);
	float W = 0.f, H = 0.f;
	GetTextSize(Data.StyleStateText, W, H, GEngine->GetLargeFont(), S * 0.7f * TextBoost);
	DrawLabel(Data.StyleStateText, PX + PW - 15.f * S - W, PY + 8.f * S, Data.bWarpReady ? Yellow : Cream, S * 0.7f);
	const float BX = PX + 15.f * S, BY = PY + 44.f * S, BW = PW - 30.f * S, BH = 16.f * S;
	DrawRect(Ink, BX - 3.f, BY - 3.f, BW + 6.f, BH + 6.f);
	DrawRect(FLinearColor(0.1f, 0.05f, 0.2f), BX, BY, BW, BH);
	DrawRect(Fill, BX, BY, BW * FMath::Clamp(Data.StyleFraction, 0.f, 1.f), BH);
	// The Warp: its key while a charge is banked, or its time left as a thin bar while it runs.
	if (Data.StyleActiveFraction > 0.f)
	{
		DrawLabel(GetUIText(TEXT("UI_ABILITY_WARP_NAME")), PX + PW * 0.5f, PY + 68.f * S, Yellow, S * 0.7f, true);
		DrawRect(Yellow, BX, PY + PH - 6.f * S, BW * FMath::Clamp(Data.StyleActiveFraction, 0.f, 1.f), 4.f * S);
	}
	else if (Data.bWarpReady)
	{
		DrawLabel(GetUIText(TEXT("UI_HUD_WARP_BANKED")), PX + PW * 0.5f, PY + 68.f * S, Yellow, S * 0.7f, true);
	}
	if (!Data.ChainText.IsEmpty())
	{
		DrawLabel(Data.ChainText, PX + PW * 0.5f, PY - 40.f * S, Yellow, S * 0.9f, true);
	}
}

void ACrustBucketHUD::DrawStylePop(float S)
{
	// A short pop near the ship (screen centre, a bit below) for the last charge, and the chain line under it. It drifts up and is gone after a moment.
	if (Data.StylePopText.IsEmpty())
	{
		return;
	}
	const float SW = Canvas->ClipX;
	const float SH = Canvas->ClipY;
	const float Rise = FMath::Clamp(Data.StyleSecondsSinceEvent / StylePopSec, 0.f, 1.f) * 40.f * S;
	const float Y = SH * 0.66f - Rise;
	DrawLabel(Data.StylePopText, SW * 0.5f, Y, Blue, S * 1.1f, true);
	if (!Data.ChainText.IsEmpty())
	{
		DrawLabel(Data.ChainText, SW * 0.5f, Y + 36.f * S, Yellow, S * 1.0f, true);
	}
}

void ACrustBucketHUD::DrawLaserCoilBar(float S)
{
	const float SW = Canvas->ClipX;
	const float SH = Canvas->ClipY;
	const float PW = 360.f * S, PH = 70.f * S;
	const float PX = SW - PW - 30.f * S, PY = SH - 110.f * S - PH - 14.f * S;   // above the hull bar
	const float Time = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	const bool bBlink = Data.bLaserOverheated && FMath::Fmod(Time, 0.4f) < 0.2f;
	FLinearColor Fill = Blue;
	if (Data.bLaserOverheated) { Fill = bBlink ? Orange : Red; }
	else if (Data.LaserCoilFraction >= 0.75f) { Fill = Orange; }
	else if (Data.LaserCoilFraction >= 0.5f) { Fill = Yellow; }
	DrawPlate(PX, PY, PW, PH, Purple);
	DrawLabel(Data.bLaserOverheated ? Data.LaserOverheatedText : Data.LaserCoilLabel, PX + 15.f * S, PY + 8.f * S, Data.bLaserOverheated ? Orange : Cream, S * 0.7f);
	const float BX = PX + 15.f * S, BY = PY + 44.f * S, BW = PW - 30.f * S, BH = 16.f * S;
	DrawRect(Ink, BX - 3.f, BY - 3.f, BW + 6.f, BH + 6.f);
	DrawRect(FLinearColor(0.1f, 0.05f, 0.2f), BX, BY, BW, BH);
	DrawRect(Fill, BX, BY, BW * FMath::Clamp(Data.LaserCoilFraction, 0.f, 1.f), BH);
}

void ACrustBucketHUD::DrawStar(float CX, float CY, float Radius, const FLinearColor& Fill)
{
	// An eight point star: two squares, one turned 45 degrees.
	if (!Canvas || Radius <= 0.5f) { return; }
	const float Side = Radius * 1.45f;
	for (int32 i = 0; i < 2; ++i)
	{
		FCanvasTileItem Tile(FVector2D(CX - Side * 0.5f, CY - Side * 0.5f), FVector2D(Side, Side), Fill);
		Tile.BlendMode = SE_BLEND_Translucent;
		Tile.Rotation = FRotator(0.f, 45.f * i, 0.f);
		Tile.PivotPoint = FVector2D(0.5f, 0.5f);
		Canvas->DrawItem(Tile);
	}
}

void ACrustBucketHUD::DrawBeamWarning(const ACrustBucketPawn* Pawn, float S)
{
	if (!Canvas) { return; }
	const float SW = Canvas->ClipX, SH = Canvas->ClipY;
	const float Time = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;

	// The countdown ring over the charging Cruiser: it closes as the beam gets ready, with the seconds in the middle.
	if (Data.bBeamCharging)
	{
		FVector2D C(SW * 0.5f, SH * 0.35f);
		if (Data.BeamChargeShip)
		{
			const FVector P = Project(Data.BeamChargeShip->GetActorLocation());
			if (P.Z > 0.0) { C = FVector2D(P.X, P.Y); }
		}
		const float Radius = 90.f * S;
		constexpr int32 Segments = 48;
		const bool bPulse = FMath::Fmod(Time, 0.3f) < 0.15f;
		const FLinearColor Lit = Data.BeamChargeFraction > 0.66f ? (bPulse ? FLinearColor(1.f, 0.15f, 0.1f) : Orange) : Orange;
		const int32 On = FMath::RoundToInt(Segments * FMath::Clamp(Data.BeamChargeFraction, 0.f, 1.f));
		for (int32 i = 0; i < Segments; ++i)
		{
			const float A = (i + 0.5f) / Segments * 2.f * PI - PI * 0.5f;
			const FVector2D Pos(C.X + FMath::Cos(A) * Radius, C.Y + FMath::Sin(A) * Radius);
			const float L = 2.f * PI * Radius / Segments * 0.8f, W = 14.f * S;
			FCanvasTileItem Tile(FVector2D(Pos.X - L * 0.5f, Pos.Y - W * 0.5f), FVector2D(L, W), i < On ? Lit : FLinearColor(0.1f, 0.05f, 0.2f, 0.75f));
			Tile.BlendMode = SE_BLEND_Translucent;
			Tile.Rotation = FRotator(0.f, FMath::RadiansToDegrees(A) + 90.f, 0.f);
			Tile.PivotPoint = FVector2D(0.5f, 0.5f);
			Canvas->DrawItem(Tile);
		}
		DrawLabel(FString::Printf(TEXT("%.1f"), Data.BeamChargeRemainingSec), C.X, C.Y - 22.f * S, bPulse ? Yellow : Cream, S * 1.3f, true);
		DrawLabel(Data.BeamChargeLabel, C.X, C.Y - Radius - 40.f * S, Cream, S * 0.7f, true);
		// The warning with the seconds counting down.
		const FString Warn = FString::Printf(TEXT("%s  %.1f"), *Data.BeamWarningText, Data.BeamChargeRemainingSec);
		DrawLabel(Warn, SW * 0.5f, SH * 0.20f, bPulse ? Yellow : Orange, S * 1.3f, true);
	}

	// The last moment of the countdown: parry now.
	if (!Data.BeamTimeParryText.IsEmpty())
	{
		const bool bFlash = FMath::Fmod(Time, 0.2f) < 0.1f;
		DrawRect(FLinearColor(0.9f, 0.05f, 0.02f, bFlash ? 0.22f : 0.12f), 0.f, 0.f, SW, SH);
		DrawLabel(Data.BeamTimeParryText, SW * 0.5f, SH * 0.30f, bFlash ? Yellow : FLinearColor::White, S * 2.0f, true);
	}

	// The pops: the beam snapped, a parry landed or missed, an Enforcer is down.
	if (!Data.BeamSnappedText.IsEmpty())
	{
		const float Pop = 1.f + 0.4f * FMath::Max(0.f, 1.f - Data.SecondsSinceBeamBroken / 0.4f);
		DrawLabel(Data.BeamSnappedText, SW * 0.5f, SH * 0.30f, FLinearColor(0.35f, 1.f, 0.55f), S * 1.8f * Pop, true);
	}
	if (!Data.PerfectParryText.IsEmpty())
	{
		const float Pop = 1.f + 0.5f * FMath::Max(0.f, 1.f - Data.SecondsSincePerfectParry / 0.4f);
		DrawLabel(Data.PerfectParryText, SW * 0.5f, SH * 0.24f, FLinearColor(0.4f, 0.85f, 1.f), S * 2.2f * Pop, true);
	}
	if (!Data.ParryMissText.IsEmpty())
	{
		DrawLabel(Data.ParryMissText, SW * 0.5f, SH * 0.34f, Orange, S * 1.3f, true);
	}
	if (!Data.PerfectDodgeText.IsEmpty())
	{
		const float Pop = 1.f + 0.5f * FMath::Max(0.f, 1.f - Data.SecondsSincePerfectDodge / 0.4f);
		DrawLabel(Data.PerfectDodgeText, SW * 0.5f, SH * 0.24f, FLinearColor(0.4f, 0.85f, 1.f), S * 2.0f * Pop, true);
	}
	if (!Data.NoBoostText.IsEmpty())
	{
		const bool bFlash = FMath::Fmod(Data.SecondsSinceNoBoost, 0.2f) < 0.1f;
		DrawLabel(Data.NoBoostText, SW * 0.5f, SH * 0.52f, bFlash ? Yellow : Orange, S * 1.3f, true);
	}
	if (!Data.EnforcerDownText.IsEmpty())
	{
		const float Pop = 1.f + 0.5f * FMath::Max(0.f, 1.f - Data.SecondsSinceEnforcerDown / 0.4f);
		DrawLabel(Data.EnforcerDownText, SW * 0.5f, SH * 0.40f, Orange, S * 1.6f * Pop, true);
	}
}

void ACrustBucketHUD::DrawParryShield(const ACrustBucketPawn* Pawn, float S)
{
	if (!Canvas || !Pawn || !Data.bParryUp) { return; }
	// A quick bubble round the ship: a ring of cyan segments that flashes.
	const FVector P = Project(Pawn->GetActorLocation());
	if (P.Z <= 0.0) { return; }
	const float Time = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	const float Radius = (150.f + 20.f * FMath::Sin(Time * 60.f)) * S;
	constexpr int32 Segments = 36;
	for (int32 i = 0; i < Segments; ++i)
	{
		const float A = (i + 0.5f) / Segments * 2.f * PI;
		const FVector2D Pos(P.X + FMath::Cos(A) * Radius, P.Y + FMath::Sin(A) * Radius);
		const float L = 2.f * PI * Radius / Segments * 0.9f, W = 12.f * S;
		FCanvasTileItem Tile(FVector2D(Pos.X - L * 0.5f, Pos.Y - W * 0.5f), FVector2D(L, W), FLinearColor(0.4f, 0.9f, 1.f, 0.9f));
		Tile.BlendMode = SE_BLEND_Translucent;
		Tile.Rotation = FRotator(0.f, FMath::RadiansToDegrees(A) + 90.f, 0.f);
		Tile.PivotPoint = FVector2D(0.5f, 0.5f);
		Canvas->DrawItem(Tile);
	}
}

void ACrustBucketHUD::DrawLockdown(const ACrustBucketPawn* Pawn, float S)
{
	if (!Canvas || !Data.bLockdown) { return; }
	const float SW = Canvas->ClipX, SH = Canvas->ClipY;
	const float Time = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	const bool bPulse = FMath::Fmod(Time, 0.2f) < 0.1f;
	DrawRect(FLinearColor(0.05f, 0.9f, 0.4f, 0.10f), 0.f, 0.f, SW, SH);
	DrawLabel(Data.LockdownLabel, SW * 0.5f, SH * 0.16f, FLinearColor(0.35f, 1.f, 0.55f), S * 1.4f, true);
	DrawLabel(Data.MashText, SW * 0.5f, SH * 0.25f, bPulse ? Yellow : FLinearColor::White, S * 2.4f, true);
	// The break free bar: it fills with every press and drains when you stop.
	const float BW = 520.f * S, BH = 38.f * S;
	const float BX = SW * 0.5f - BW * 0.5f, BY = SH * 0.36f;
	DrawPlate(BX, BY, BW, BH, FLinearColor(0.1f, 0.05f, 0.2f));
	DrawRect(FMath::Lerp(Orange, FLinearColor(0.35f, 1.f, 0.55f), FMath::Clamp(Data.BreakFraction, 0.f, 1.f)), BX, BY, BW * FMath::Clamp(Data.BreakFraction, 0.f, 1.f), BH);
	if (!Data.OrWarpText.IsEmpty())
	{
		DrawLabel(Data.OrWarpText, SW * 0.5f, BY + BH + 24.f * S, Cream, S * 1.2f, true);
	}
}

void ACrustBucketHUD::DrawCrosshair(const ACrustBucketPawn* Pawn, float S)
{
	if (!Pawn || Pawn->IsBlownUp()) { return; }
	// Where the bolt would land: on the first target in line, otherwise a good way ahead (the camera sits above the nose line, so a close target
	// projects lower than a far point; drawing the crosshair on the target keeps it on what the player is shooting).
	bool bOnTarget = false;
	const float AimDist = Pawn->GetAimDistanceCm(&bOnTarget);
	// The reticle draws at its nudged position: the aim direction is the nose turned by the offset.
	const FVector Aim = Pawn->GetActorLocation() + Pawn->GetAimDirection() * static_cast<double>(AimDist);
	const FVector P = Project(Aim);
	if (P.Z <= 0.0) { return; }
	const float X = static_cast<float>(P.X), Y = static_cast<float>(P.Y);
	const float KillT = Data.SecondsSinceLaserKill;
	const bool bFlash = KillT < 0.25f;
	const FLinearColor Col = bFlash ? (Data.bLastKillRaisedHeat ? FLinearColor(1.f, 0.1f, 0.05f) : Yellow) : FLinearColor(Cream.R, Cream.G, Cream.B, 0.8f);
	const float Open = (bFlash ? 14.f : (bOnTarget ? 16.f : 22.f)) * S, Arm = (bFlash ? 28.f : 14.f) * S, Th = (bFlash ? 6.f : 3.f) * S;
	DrawRect(Ink, X - Th * 0.5f - 1.f, Y - Th * 0.5f - 1.f, Th + 2.f, Th + 2.f);
	DrawRect(Col, X - Th * 0.5f, Y - Th * 0.5f, Th, Th);
	for (int32 i = 0; i < 4; ++i)
	{
		const bool bHoriz = i < 2;
		const float Sign = (i % 2 == 0) ? -1.f : 1.f;
		const float W = bHoriz ? Arm : Th, H = bHoriz ? Th : Arm;
		const float CX = bHoriz ? X + Sign * (Open + Arm * 0.5f) : X;
		const float CY = bHoriz ? Y : Y + Sign * (Open + Arm * 0.5f);
		DrawRect(Ink, CX - W * 0.5f - 1.f, CY - H * 0.5f - 1.f, W + 2.f, H + 2.f);
		DrawRect(Col, CX - W * 0.5f, CY - H * 0.5f, W, H);
	}
	// A civilian or cargo kill that raises heat also tints the screen red for a moment.
	if (Data.bLastKillRaisedHeat && KillT < 0.4f)
	{
		DrawRect(FLinearColor(0.9f, 0.05f, 0.02f, 0.28f * (1.f - KillT / 0.4f)), 0.f, 0.f, Canvas->ClipX, Canvas->ClipY);
	}
}

void ACrustBucketHUD::DrawLockOn(const ACrustBucketPawn* Pawn, float S)
{
	if (!Pawn || Pawn->IsBlownUp()) { return; }
	const float Time = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	// Where the bracket sits: on the locked target, or on the reticle while a lock builds.
	FVector Where = Pawn->GetActorLocation() + Pawn->GetAimDirection() * static_cast<double>(Pawn->GetAimDistanceCm());
	if (Data.bLockedOn && Data.LockTarget) { Where = Data.LockTarget->GetActorLocation(); }
	else if (!(Data.LockProgress > 0.f)) { Where = FVector::ZeroVector; }
	if (!Where.IsZero())
	{
		const FVector P = Project(Where);
		if (P.Z > 0.0)
		{
			const float X = static_cast<float>(P.X), Y = static_cast<float>(P.Y);
			// Four corner brackets: wide open at the start of the build, closed round the target when locked.
			const float T = Data.bLockedOn ? 1.f : Data.LockProgress;
			const float Half = FMath::Lerp(130.f, 40.f, T) * S;
			const float Arm = 30.f * S, Th = 8.f * S;   // T-077: bigger and bolder while it builds
			const bool bPulse = Data.bLockedOn && FMath::Fmod(Time, 0.3f) < 0.15f;
			const FLinearColor Col = Data.bLockedOn ? (bPulse ? Cream : Red) : FMath::Lerp(FLinearColor(1.f, 1.f, 0.55f, 1.f), FLinearColor(1.f, 0.75f, 0.1f, 1.f), T);   // T-077: fully opaque, bright from the first frame
			for (int32 i = 0; i < 4; ++i)
			{
				const float SX = (i % 2 == 0) ? -1.f : 1.f;
				const float SY = (i < 2) ? -1.f : 1.f;
				const float CX = X + SX * Half, CY = Y + SY * Half;
				const float HX = CX - SX * Arm * 0.5f, VY = CY - SY * Arm * 0.5f;
				DrawRect(Ink, HX - Arm * 0.5f - 1.f, CY - Th * 0.5f - 1.f, Arm + 2.f, Th + 2.f);
				DrawRect(Col, HX - Arm * 0.5f, CY - Th * 0.5f, Arm, Th);
				DrawRect(Ink, CX - Th * 0.5f - 1.f, VY - Arm * 0.5f - 1.f, Th + 2.f, Arm + 2.f);
				DrawRect(Col, CX - Th * 0.5f, VY - Arm * 0.5f, Th, Arm);
			}
			if (!Data.LockText.IsEmpty())
			{
				DrawLabel(Data.LockText, X, Y + Half + 14.f * S, Col, S * 0.7f, true);
			}
		}
	}
	if (!Data.LockLostText.IsEmpty())
	{
		DrawLabel(Data.LockLostText, Canvas->ClipX * 0.5f, Canvas->ClipY * 0.36f, Orange, S * 0.8f, true);
	}
}

void ACrustBucketHUD::DrawRewardPops(float S)
{
	const float SW = Canvas->ClipX;
	const float SH = Canvas->ClipY;
	// Short pops in a stack near the top of the screen: boost refill (blue), cargo cloud (yellow). Speed lost is red and flashes the screen edges.
	float Y = SH * 0.22f;
	if (!Data.BoostRefillText.IsEmpty()) { DrawLabel(Data.BoostRefillText, SW * 0.5f, Y, Blue, S * 0.9f, true); Y += 34.f * S; }
	if (!Data.SpeedLostText.IsEmpty())
	{
		DrawLabel(Data.SpeedLostText, SW * 0.5f, Y, Red, S * 0.9f, true);
	}
	// A short jolt: a red frame round the screen that fades (a HUD flash, so it needs no camera shake and respects reduced motion).
	const float T = Data.SecondsSinceSpeedLoss;
	if (T < 0.4f)
	{
		const float A = 0.35f * (1.f - T / 0.4f);
		const float B = 40.f * S;
		const FLinearColor Col(0.9f, 0.05f, 0.02f, A);
		DrawRect(Col, 0.f, 0.f, SW, B);
		DrawRect(Col, 0.f, SH - B, SW, B);
		DrawRect(Col, 0.f, B, B, SH - 2.f * B);
		DrawRect(Col, SW - B, B, B, SH - 2.f * B);
	}
}

void ACrustBucketHUD::DrawFailPanel(float S)
{
	const float SW = Canvas->ClipX;
	const float SH = Canvas->ClipY;
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.45f), 0.f, 0.f, SW, SH);
	const float PW = 900.f * S, PH = 380.f * S;
	const float PX = SW * 0.5f - PW * 0.5f, PY = SH * 0.5f - PH * 0.5f;
	DrawPlate(PX, PY, PW, PH, Purple);
	DrawRect(Red, PX, PY, PW, 100.f * S);
	DrawLabel(Data.FailTitle, SW * 0.5f, PY + 18.f * S, Cream, S * 1.8f, true);
	DrawLabel(Data.FailSubtitle, SW * 0.5f, PY + 140.f * S, Cream, S * 0.8f, true);
	DrawPlate(SW * 0.5f - 300.f * S, PY + PH - 120.f * S, 600.f * S, 70.f * S, Yellow);
	DrawLabel(Data.FailRetryText, SW * 0.5f, PY + PH - 108.f * S, Ink, S * 1.0f, true);
}

void ACrustBucketHUD::DrawDestinationArrow(const ACrustBucketPawn* Pawn, const FVector& Target)
{
	APlayerController* PC = GetOwningPlayerController();
	if (!PC || !Pawn)
	{
		return;
	}
	const float SW = Canvas->ClipX;
	const float SH = Canvas->ClipY;
	const float S = FMath::Max(0.6f, SH / 1080.f);
	const bool bShop = Data.MarkerTarget == EHudMarkerTarget::Shop;
	const FLinearColor MarkCol = bShop ? Orange : Yellow;
	// "420 m, 80 m above"
	const FString Readout = FString::Printf(TEXT("%d %s"), FMath::RoundToInt(Data.DistanceMeters), *GetUIText(TEXT("UI_HUD_DISTANCE_UNIT")))
		+ (Data.HeightText.IsEmpty() ? FString() : TEXT(", ") + Data.HeightText);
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
		// Pizza-box marker over the destination, with its distance and height readout.
		DrawRect(Ink, Screen.X - 24.f * S, Screen.Y - 74.f * S, 48.f * S, 48.f * S);
		DrawRect(MarkCol, Screen.X - 19.f * S, Screen.Y - 69.f * S, 38.f * S, 38.f * S);
		DrawRect(Ink, Screen.X - 3.f * S, Screen.Y - 69.f * S, 6.f * S, 38.f * S);
		DrawRect(Ink, Screen.X - 19.f * S, Screen.Y - 53.f * S, 38.f * S, 6.f * S);
		DrawLabel(Readout, Screen.X, Screen.Y - 112.f * S, Cream, S * 0.6f, true);
		DrawLabel(GetUIText(bShop ? TEXT("UI_HUD_PICKUP") : TEXT("UI_HUD_DELIVER")), Screen.X, Screen.Y - 140.f * S, MarkCol, S * 0.7f, true);
		if (bShop)
		{
			DrawPickupBar(Screen.X, Screen.Y - 20.f * S);
		}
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
	// Dark underlay, then the arrow head.
	DrawLine(WingA.X, WingA.Y, Tip.X, Tip.Y, Ink, 13.f * S);
	DrawLine(WingB.X, WingB.Y, Tip.X, Tip.Y, Ink, 13.f * S);
	DrawLine(WingA.X, WingA.Y, WingB.X, WingB.Y, Ink, 13.f * S);
	DrawLine(WingA.X, WingA.Y, Tip.X, Tip.Y, MarkCol, 7.f * S);
	DrawLine(WingB.X, WingB.Y, Tip.X, Tip.Y, MarkCol, 7.f * S);
	DrawLine(WingA.X, WingA.Y, WingB.X, WingB.Y, MarkCol, 7.f * S);
	const FVector2D LabelPos = Tip - D * (L + 40.f * S);
	DrawLabel(Readout, LabelPos.X, LabelPos.Y - 14.f * S, Cream, S * 0.6f, true);
	if (bShop)
	{
		DrawPickupBar(LabelPos.X, LabelPos.Y + 16.f * S);
	}
}

void ACrustBucketHUD::DrawPickupBar(float CenterX, float Y)
{
	// Thin Quick Pickup bar: full at the call, empty at the pickup par.
	const float S = FMath::Max(0.6f, Canvas->ClipY / 1080.f);
	const float W = 150.f * S, H = 10.f * S;
	DrawRect(Ink, CenterX - W * 0.5f - 3.f, Y - 3.f, W + 6.f, H + 6.f);
	DrawRect(FLinearColor(0.1f, 0.05f, 0.2f), CenterX - W * 0.5f, Y, W, H);
	DrawRect(Yellow, CenterX - W * 0.5f, Y, W * FMath::Clamp(Data.PickupBarFraction, 0.f, 1.f), H);
	DrawLabel(GetUIText(TEXT("UI_HUD_PAR")), CenterX, Y + 14.f * S, Data.PickupBarFraction > 0.f ? Yellow : FLinearColor(0.55f, 0.52f, 0.60f), S * 0.45f, true);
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

void ACrustBucketHUD::DrawPayoutScreen(bool bShowRestart)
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
	Row(GetUIText(TEXT("UI_PAYOUT_FARE")), LastPayout.Fare, PY + 225.f * S, Cream, 1.2f);
	Row(GetUIText(TEXT("UI_PAYOUT_TIP")), LastPayout.Tip, PY + 280.f * S, Cream, 1.2f);
	if (LastPayout.QuickBonus > 0)
	{
		Row(GetUIText(TEXT("UI_PAYOUT_QUICK")), LastPayout.QuickBonus, PY + 335.f * S, Yellow, 1.2f);
	}
	DrawRect(Cream, Lx, PY + 395.f * S, Rx - Lx, 4.f * S);
	Row(GetUIText(TEXT("UI_PAYOUT_TOTAL")), LastPayout.Total(), PY + 415.f * S, Yellow, 1.6f);

	if (bLate)
	{
		DrawLabel(GetUIText(TEXT("UI_PAYOUT_LATE_NOTE")), SW * 0.5f, PY + 490.f * S, Red, S * 0.9f, true);
		DrawStamp(SW * 0.5f, PY + PH * 0.62f);
	}
	if (bShowRestart)
	{
		DrawLabel(GetUIText(TEXT("UI_PAYOUT_RESTART_V2")), SW * 0.5f, PY + PH - 90.f * S, Cream, S * 1.0f, true);
	}
}

// ------------------------------------------------------------------------------------------------ tunnel timer and review card (T-060)

void ACrustBucketHUD::DrawLabelRight(const FString& Text, float RightX, float Y, const FLinearColor& Color, float Scale)
{
	float W = 0.f, H = 0.f;
	GetTextSize(Text, W, H, GEngine->GetLargeFont(), Scale * TextBoost);
	DrawLabel(Text, RightX - W, Y, Color, Scale);
}

TArray<FString> ACrustBucketHUD::WrapText(const FString& Text, float MaxWidth, float Scale)
{
	TArray<FString> Lines;
	TArray<FString> Words;
	Text.ParseIntoArray(Words, TEXT(" "), true);
	FString Line;
	for (const FString& Word : Words)
	{
		const FString Try = Line.IsEmpty() ? Word : Line + TEXT(" ") + Word;
		float W = 0.f, H = 0.f;
		GetTextSize(Try, W, H, GEngine->GetLargeFont(), Scale * TextBoost);
		if (W > MaxWidth && !Line.IsEmpty())
		{
			Lines.Add(Line);
			Line = Word;
		}
		else
		{
			Line = Try;
		}
	}
	if (!Line.IsEmpty()) { Lines.Add(Line); }
	return Lines;
}

void ACrustBucketHUD::DrawTunnelTimer(float S)
{
	// Top centre, always on screen during a run. Under the low-time threshold the plate pulses red and "Hurry Up!" shows under it.
	const float SW = Canvas->ClipX;
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	const bool bLow = Data.bTunnelTimerLow;
	const float Pulse = 0.5f + 0.5f * FMath::Sin(Now * 10.f);
	const int32 Secs = FMath::CeilToInt(Data.TunnelTimerSec);
	const FString Clock = FString::Printf(TEXT("%d:%02d"), Secs / 60, Secs % 60);
	const float PX = SW * 0.5f - 150.f * S, PY = 24.f * S;
	DrawPlate(PX, PY, 300.f * S, 92.f * S, bLow ? FMath::Lerp(Red, Orange, Pulse) : Purple);
	DrawLabel(Data.TunnelTimerLabel, PX + 15.f * S, PY + 6.f * S, Cream, S * 0.7f);
	DrawLabel(Clock, SW * 0.5f + 20.f * S, PY + 12.f * S, bLow ? Yellow : Cream, S * 1.3f);
	if (bLow)
	{
		DrawLabel(Data.TunnelTimerLowText, SW * 0.5f, PY + 108.f * S, Yellow, S * 0.9f, true);
	}
}

void ACrustBucketHUD::DrawReviewCard(float S)
{
	const float SW = Canvas->ClipX;
	const float SH = Canvas->ClipY;
	const FTunnelRunOutcome& O = Data.ReviewOutcome;
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	const float T = FMath::Max(0.f, Now - ReviewShownAtSec);
	const bool bOk = O.bDelivered;
	const FLinearColor Good(0.18f, 0.70f, 0.25f);
	const FLinearColor Dim(0.30f, 0.26f, 0.42f);

	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.55f), 0.f, 0.f, SW, SH);
	const float PW = 1120.f * S, PH = 880.f * S;
	const float PX = SW * 0.5f - PW * 0.5f, PY = SH * 0.5f - PH * 0.5f;
	DrawPlate(PX, PY, PW, PH, Purple);

	// Header: the review title (the fail panel's title replaces it on a fail).
	DrawRect(bOk ? Orange : Red, PX, PY, PW, 84.f * S);
	DrawLabel(bOk ? GetUIText(TEXT("UI_REVIEW_TITLE")) : Data.FailTitle, SW * 0.5f, PY + 14.f * S, Cream, S * 1.5f, true);

	float Y = PY + 100.f * S;
	if (!Data.ReviewCustomerName.IsEmpty())
	{
		DrawLabel(GetUIText(TEXT("UI_REVIEW_BY")) + TEXT(": ") + Data.ReviewCustomerName, SW * 0.5f, Y, Blue, S * 0.7f, true);
	}
	Y += 44.f * S;

	// Stars pop in one by one.
	for (int32 i = 0; i < 5; ++i)
	{
		const float CX = SW * 0.5f + (i - 2) * 110.f * S;
		const float CY = Y + 46.f * S;
		const float Since = T - (0.3f + 0.28f * i);
		const bool bLit = i < Data.ReviewStars && Since > 0.f;
		const float Pop = bLit ? 1.f + 0.35f * FMath::Clamp(1.f - Since * 4.f, 0.f, 1.f) : 1.f;
		DrawStar(CX, CY, 56.f * S * Pop, Ink);
		DrawStar(CX, CY, 46.f * S * Pop, bLit ? Yellow : Dim);
	}
	Y += 108.f * S;

	// The comment, in quotes, wrapped.
	{
		const TArray<FString> Lines = WrapText(TEXT("\"") + Data.ReviewComment + TEXT("\""), PW - 120.f * S, S * 0.72f);
		const int32 Count = FMath::Min(Lines.Num(), 3);
		for (int32 i = 0; i < Count; ++i)
		{
			DrawLabel(Lines[i], SW * 0.5f, Y + i * 40.f * S, Cream, S * 0.72f, true);
		}
		Y += FMath::Max(2, Count) * 40.f * S + 14.f * S;
	}

	// Tag chips.
	{
		float TotalW = 0.f;
		TArray<float> Widths;
		for (const FString& Tag : Data.ReviewTags)
		{
			float W = 0.f, H = 0.f;
			GetTextSize(Tag, W, H, GEngine->GetLargeFont(), S * 0.6f * TextBoost);
			Widths.Add(W + 44.f * S);
			TotalW += W + 44.f * S + 16.f * S;
		}
		float X = SW * 0.5f - (TotalW - 16.f * S) * 0.5f;
		for (int32 i = 0; i < Data.ReviewTags.Num(); ++i)
		{
			DrawPlate(X, Y, Widths[i], 44.f * S, Blue);
			DrawLabel(Data.ReviewTags[i], X + Widths[i] * 0.5f, Y + 5.f * S, Ink, S * 0.6f, true);
			X += Widths[i] + 16.f * S;
		}
		Y += 70.f * S;
	}

	// Two columns: the score breakdown (left) and the pay and driver rating (right).
	const float LX = PX + 50.f * S, LR = PX + PW * 0.5f - 30.f * S;
	const float RX = PX + PW * 0.5f + 30.f * S, RR = PX + PW - 50.f * S;
	const float RowH = 42.f * S;
	const float RowScale = S * 0.62f;
	DrawRect(Dim, PX + PW * 0.5f - 2.f * S, Y, 4.f * S, 330.f * S);
	if (bOk)
	{
		struct FRow { const TCHAR* Id; FString Detail; float Points; };
		const FRow Rows[2] = {
			{ TEXT("UI_REVIEW_TIME_LEFT"), FString::Printf(TEXT("%.1f s"), FMath::Max(0.f, O.SecondsRemaining)), O.ScoreTime },
			{ TEXT("UI_REVIEW_PIZZA_CONDITION"), FString::Printf(TEXT("%d%%"), FMath::RoundToInt(O.PizzaCondition * 100.f)), O.ScoreCondition } };
		for (int32 i = 0; i < 2; ++i)
		{
			const float RY = Y + i * RowH;
			DrawLabel(GetUIText(Rows[i].Id), LX, RY, Cream, RowScale);
			if (T <= 0.2f + 0.12f * i) { continue; }
			DrawLabelRight(Rows[i].Detail, LR - 150.f * S, RY, Blue, RowScale);
			DrawLabelRight(FString::Printf(TEXT("+%d"), FMath::RoundToInt(Rows[i].Points)), LR, RY, Cream, RowScale);
		}
		DrawRect(Cream, LX, Y + 2.f * RowH - 4.f * S, LR - LX, 3.f * S);
		DrawLabel(GetUIText(TEXT("UI_REVIEW_SCORE")), LX, Y + 2.f * RowH + 4.f * S, Yellow, S * 0.8f);
		DrawLabelRight(FString::FromInt(FMath::RoundToInt(O.Score)), LR, Y + 2.f * RowH + 4.f * S, Yellow, S * 0.8f);
	}
	else
	{
		float LY = Y;
		for (const FString& Line : WrapText(Data.FailSubtitle, LR - LX, S * 0.7f))
		{
			DrawLabel(Line, LX, LY, Cream, S * 0.7f);
			LY += 40.f * S;
		}
	}

	// Scrap salvaged: its total and what it will sell for (selling opens at the Garage in M3).
	if (!Data.ReviewScrapText.IsEmpty())
	{
		const float SY = Y + 3.f * RowH + 14.f * S;
		DrawLabel(Data.ReviewScrapText, LX, SY, Yellow, RowScale);
		DrawLabelRight(FString::Printf(TEXT("%d %s"), Data.ReviewScrapCheddar, *GetUIText(TEXT("UI_PAYOUT_CURRENCY"))), LR, SY, Cream, RowScale);
		DrawLabel(GetUIText(TEXT("UI_PAYOUT_SCRAP_NOTE")), LX, SY + RowH, Dim, S * 0.5f);
		if (bOk && O.bNewBest && T > 2.4f) { DrawLabel(GetUIText(TEXT("UI_PAYOUT_NEW_BEST")), LX, SY + 1.7f * RowH, Yellow, S * 0.8f); }
	}

	// Pay: fare + tip x the rating multiplier, counting up.
	const float P = FMath::Clamp((T - 0.9f) / 1.6f, 0.f, 1.f);
	if (bOk)
	{
		DrawLabel(GetUIText(TEXT("UI_PAYOUT_FARE")), RX, Y, Cream, RowScale);
		DrawLabelRight(FString::FromInt(FMath::RoundToInt(O.Fare * P)), RR, Y, Cream, RowScale);
		DrawLabel(GetUIText(TEXT("UI_PAYOUT_TIP")), RX, Y + RowH, Cream, RowScale);
		DrawLabelRight(TEXT("+") + FString::FromInt(FMath::RoundToInt(O.Tip * P)), RR, Y + RowH, Cream, RowScale);
		DrawLabel(GetUIText(TEXT("UI_PAYOUT_MULTIPLIER")), RX, Y + 2.f * RowH, Cream, RowScale);
		DrawLabelRight(FString::Printf(TEXT("x%.2f"), O.PayMultiplier), RR, Y + 2.f * RowH, P > 0.8f ? Yellow : Dim, RowScale);
		DrawRect(Cream, RX, Y + 3.f * RowH - 4.f * S, RR - RX, 3.f * S);
		DrawLabel(GetUIText(TEXT("UI_PAYOUT_TOTAL")), RX, Y + 3.f * RowH + 4.f * S, Yellow, S * 0.8f);
		DrawLabelRight(FString::Printf(TEXT("%d %s"), FMath::RoundToInt(Data.ReviewPayout * P), *GetUIText(TEXT("UI_PAYOUT_CURRENCY"))), RR, Y + 3.f * RowH + 4.f * S, Yellow, S * 0.8f);
	}
	else
	{
		DrawLabel(GetUIText(TEXT("UI_PAYOUT_FAIL_NOTE")), RX, Y, Orange, RowScale);
	}

	// Driver rating before and after, with the up / down arrow.
	if (T > 2.4f)
	{
		const float RatY = Y + 4.5f * RowH + 10.f * S;
		const bool bUp = O.RatingAfter > O.RatingBefore + 0.0001f;
		const bool bDown = O.RatingAfter < O.RatingBefore - 0.0001f;
		const FLinearColor Col = bUp ? Good : (bDown ? Orange : Cream);
		DrawLabel(GetUIText(TEXT("UI_REVIEW_DRIVER_RATING")), RX, RatY, Cream, RowScale);
		DrawLabelRight(FString::Printf(TEXT("%.2f  >  %.2f"), O.RatingBefore, O.RatingAfter), RR - 40.f * S, RatY, Col, RowScale);
		if (bUp || bDown)
		{
			// A little triangle built from three bars.
			const float AX = RR - 18.f * S, AY = RatY + 14.f * S;
			for (int32 i = 0; i < 3; ++i)
			{
				const float W = (6.f + 8.f * (bUp ? i : 2 - i)) * S;
				DrawRect(Col, AX - W * 0.5f, AY + (i * 7.f - 7.f) * S, W, 7.f * S);
			}
			DrawLabelRight(GetUIText(bUp ? TEXT("UI_REVIEW_RATING_UP") : TEXT("UI_REVIEW_RATING_DOWN")), RR, RatY + RowH, Col, S * 0.5f);
		}
	}

	// Buttons: Continue (Enter / A) after a delivery, Retry (R / Back) always.
	const float BY = PY + PH - 96.f * S;
	if (bOk)
	{
		DrawPlate(PX + 60.f * S, BY, 480.f * S, 62.f * S, Yellow);
		DrawLabel(TEXT("[Enter / A]  ") + Data.ReviewContinueText, PX + 300.f * S, BY + 9.f * S, Ink, S * 0.8f, true);
		DrawPlate(PX + PW - 540.f * S, BY, 480.f * S, 62.f * S, Blue);
		DrawLabel(TEXT("[Backspace / Back]  ") + GetUIText(TEXT("UI_FAIL_RETRY")), PX + PW - 300.f * S, BY + 9.f * S, Ink, S * 0.8f, true);
	}
	else
	{
		DrawPlate(SW * 0.5f - 300.f * S, BY, 600.f * S, 62.f * S, Yellow);
		DrawLabel(Data.FailRetryText, SW * 0.5f, BY + 9.f * S, Ink, S * 0.8f, true);
	}
}
