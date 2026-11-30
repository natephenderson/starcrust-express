#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "DeliveryRules.h"
#include "OrderFlow.h"
#include "ShipFlightModel.h"
#include "RunTypes.h"
#include "CrustBucketHUD.generated.h"

class ACrustBucketPawn;
class ADeliveryDropZone;
class AOrderDirector;
class UMenuHost;
class UTechlineHudWidget;
enum class EHudElement : uint8;

/** What the HUD marker points at. */
enum class EHudMarkerTarget : uint8
{
	None,
	Shop,
	Customer
};

/** What the HUD shows this frame. */
struct TEST_API FCrustBucketHudData
{
	bool bHasOrder = false;
	/** Seconds left on the pizza timer; negative once late. */
	float TimerRemainingSec = 0.f;
	EDeliveryTier Tier = EDeliveryTier::Blazing;
	/** Distance from the pawn to the drop zone in metres (cm / 100). */
	float DistanceMeters = 0.f;
	bool bLate = false;

	// ---- Order pickup loop (set when a director has an order) ----
	EOrderState OrderState = EOrderState::None;
	EHudMarkerTarget MarkerTarget = EHudMarkerTarget::None;
	FName MarkerTargetId;
	/** Display name of the shop or customer the marker points at (ui_text.csv UI_SHOP_<ID>_NAME / UI_CUST_<ID>_NAME); the raw id if there is no row; empty with no target. */
	FString MarkerTargetName;
	/** Target Z minus pawn Z in metres; positive means above. */
	float HeightDiffMeters = 0.f;
	/** "80 m above" / "150 m below" / "0 m level", from ui_text.csv. */
	FString HeightText;
	/** True while the order is Called: the timer is greyed and shows the par time. */
	bool bTimerIdle = false;
	/** Quick Pickup bar: 1 at the call, 0 at the pickup par. */
	float PickupBarFraction = 0.f;
	/** The line shown right after a hatch pass (wrong shop, picked up, quick pickup); empty otherwise. */
	FString NoticeText;

	// ---- Extra Crispy ----
	bool bExtraCrispy = false;
	bool bCoolingDown = false;
	float ExtraCrispyRemainingSec = 0.f;
	/** Badge line (UI_HUD_EXTRA_CRISPY during the hold, UI_HUD_COOLING_DOWN during the ease-down), empty otherwise. */
	FString ExtraCrispyText;
	/** About 1.5 s after a Pepperoni Ring: UI_HUD_RING_BOOST, or UI_HUD_EXTRA_CRISPY_EXTENDED if the ring added to a running hold. */
	FString RingNoticeText;
	/** UI_HUD_BARREL_ROLL for about a second after a roll starts, otherwise empty. */
	FString ManeuverNoticeText;

	// ---- Boost meter (always) ----
	EBoostState BoostState = EBoostState::Ready;
	float BoostFraction = 1.f;
	FString BoostLabel;

	// ---- Pizza condition (round 7: the hull bar, relabelled) ----
	/** 1 - the hull the ship lost this run / max hull, 0..1: what the rating reads. */
	float PizzaCondition = 1.f;
	/** The UI_HUD_HULL text, always. */
	FString PizzaLabel;
	/** UI_HUD_PIZZA_DMG_1..3 for about a second after a hit (by how ruined the pizza is), else empty. */
	FString PizzaDamageText;
	float SecondsSinceHullDamage = 1.0e6f;

	// ---- Scrap (round 7) ----
	/** The pawn's scrap this run. */
	int32 ScrapCount = 0;
	/** UI_HUD_SCRAP, always. */
	FString ScrapLabel;
	/** True for about a second after a pickup (the counter pops). */
	bool bScrapPop = false;
	float SecondsSinceScrapPickup = 1.0e6f;
	/** The review card: the outcome's scrap, its sale value, and "Scrap Salvaged: N" (UI_REVIEW_SCRAP). Empty text while no review shows. */
	int32 ReviewScrap = 0;
	int32 ReviewScrapCheddar = 0;
	FString ReviewScrapText;

	// ---- Hull and fail states (T-052) ----
	float HullValue = 100.f;
	float HullMax = 100.f;
	/** HullValue / HullMax, 0..1. */
	float HullFraction = 1.f;
	bool bHullCritical = false;
	bool bFailed = false;
	ERunFailReason FailReason = ERunFailReason::None;
	/** Fail panel lines from ui_text.csv (UI_FAIL_TITLE_*, UI_FAIL_SUB_*, UI_FAIL_RETRY plus the keys); empty while the run is going. */
	FString FailTitle;
	FString FailSubtitle;
	FString FailRetryText;

	// ---- Laser coil (T-054) ----
	/** The pawn's laser coil, 0..1. */
	float LaserCoilFraction = 0.f;
	bool bLaserOverheated = false;
	/** UI_HUD_LASER_COIL. */
	FString LaserCoilLabel;
	/** UI_HUD_LASER_OVERHEATED while locked out, else empty. */
	FString LaserOverheatedText;
	/** Seconds since the laser last destroyed something (large before the first) and whether it raised heat: the crosshair and screen flash. */
	float SecondsSinceLaserKill = 1.0e6f;
	bool bLastKillRaisedHeat = false;

	// ---- Reticle, lock-on and the laser rewards (T-074) ----
	/** The pawn's reticle offset from the nose in degrees (X right, Y up). */
	FVector2D ReticleOffsetDeg = FVector2D::ZeroVector;
	/** 0..1 while a lock builds, 1 while locked. */
	float LockProgress = 0.f;
	bool bLockedOn = false;
	class ATrafficObject* LockTarget = nullptr;
	/** UI_HUD_LOCK_ON while building, UI_HUD_LOCKED while locked, else empty. */
	FString LockText;
	/** UI_HUD_LOCK_LOST for about a second after a lock breaks, else empty. */
	FString LockLostText;
	/** Short pops for about a second: a kill refilled the boost, a collision cost speed. */
	FString BoostRefillText;
	FString SpeedLostText;
	/** Seconds since each pop started (the draw code fades with them). */
	float SecondsSinceSpeedLoss = 1.0e6f;
	float SecondsSinceLockLost = 1.0e6f;

	// ---- The tractor beam, the lockdown and the parry (rounds 3 and 7) ----
	/** A Cruiser is counting down its tractor beam charge (T-076). */
	bool bBeamCharging = false;
	/** Seconds until that beam fires; 0 when none charges. */
	float BeamChargeRemainingSec = 0.f;
	/** 0..1, the countdown ring closing; 0 when none charges. */
	float BeamChargeFraction = 0.f;
	/** The Cruiser the ring is drawn over; null when none charges. */
	class AEnforcerShip* BeamChargeShip = nullptr;
	/** UI_HUD_BEAM_CHARGING, always. */
	FString BeamChargeLabel;
	/** UI_HUD_BEAM_INCOMING while a beam charges, else empty. */
	FString BeamWarningText;
	/** UI_HUD_BEAM_TIME_PARRY while a beam charges and 0 < remaining <= the pawn's ParryCueSec (the moment to parry), else empty. */
	FString BeamTimeParryText;
	/** UI_HUD_NO_BOOST for about a second after a barrel roll was refused for lack of boost, else empty. */
	FString NoBoostText;
	/** UI_HUD_PERFECT_DODGE for about a second after a Perfect Dodge, else empty. */
	FString PerfectDodgeText;
	float SecondsSinceNoBoost = 1.0e6f;
	float SecondsSincePerfectDodge = 1.0e6f;
	/** UI_HUD_ENFORCER_DOWN for about a second after an Enforcer was shot down, else empty. */
	FString EnforcerDownText;
	/** Seconds since the last Enforcer kill (for the pop animation). */
	float SecondsSinceEnforcerDown = 1.0e6f;

	/** The tractor lockdown: UI_HUD_LOCKDOWN and UI_HUD_MASH_BOOST while locked, the break free bar (0..1), and UI_HUD_OR_WARP while a Warp is banked. */
	bool bLockdown = false;
	FString LockdownLabel;
	FString MashText;
	float BreakFraction = 0.f;
	FString OrWarpText;
	/** UI_HUD_BEAM_SNAPPED for about a second after a break free, else empty. */
	FString BeamSnappedText;
	float SecondsSinceBeamBroken = 1.0e6f;
	/** The parry shield is up; the pops for about a second after a perfect parry (UI_HUD_PERFECT_PARRY) and after a mistimed one (UI_HUD_PARRY_MISS). */
	bool bParryUp = false;
	FString PerfectParryText;
	FString ParryMissText;
	float SecondsSincePerfectParry = 1.0e6f;
	float SecondsSinceParryMiss = 1.0e6f;

	// ---- Style drive (round 7: the meter banks one Warp charge) ----
	/** The style meter, 0..1. */
	float StyleFraction = 0.f;
	/** A Warp charge is banked (X / F fire it). */
	bool bWarpReady = false;
	int32 WarpCharges = 0;
	/** UI_HUD_STYLE. */
	FString StyleLabel;
	/** UI_HUD_STYLE_READY while a Warp is banked, else UI_HUD_STYLE_CHARGING. */
	FString StyleStateText;
	/** The Warp is running: its time left as a 0..1 fraction (1 at the start), 0 when not. */
	float StyleActiveFraction = 0.f;
	/** Pop text for the last charge: "Near Miss! +4" or "+20" for a perfect dodge, empty after about a second and a half. */
	FString StylePopText;
	/** Perfect dodges and parries in the live chain, and "Chain x3" (UI_HUD_CHAIN) while it is 2 or more, else empty. */
	int32 ChainCount = 0;
	FString ChainText;
	/** Seconds since the last charge. */
	float StyleSecondsSinceEvent = 1.0e6f;

	// ---- Tunnel timer and review card (T-060). The tunnel is the one in the pawn's world. ----
	/** A run was started and not restarted away; stays true after the run ended (the clock freezes). */
	bool bTunnelTimerActive = false;
	/** The order's remaining seconds, never below 0, frozen at the end. */
	float TunnelTimerSec = 0.f;
	/** TunnelTimerSec <= the tunnel's LowTimeWarnSec while the run is going. */
	bool bTunnelTimerLow = false;
	/** UI_HUD_TIMER while active. */
	FString TunnelTimerLabel;
	/** UI_HUD_TIMER_LOW while low, else empty. */
	FString TunnelTimerLowText;
	/** The run ended (delivered or failed) and the outcome is final; false again after a restart. */
	bool bReviewShown = false;
	int32 ReviewStars = 0;
	float ReviewScore = 0.f;
	int32 ReviewPayout = 0;
	/** UI_CUSTTYPE_* name of the reviewer, empty without a customer type. */
	FString ReviewCustomerName;
	FString ReviewComment;
	/** The UI text of each outcome tag, same order. */
	TArray<FString> ReviewTags;
	/** UI_REVIEW_CONTINUE after a delivery, empty after a fail (a fail shows the Retry text). */
	FString ReviewContinueText;
	/** The whole outcome, for the card's breakdown (score terms, fare, tip, multiplier, driver rating before and after). */
	FTunnelRunOutcome ReviewOutcome;
};

/** Canvas HUD: pizza timer, tip tier, destination arrow and distance, style meter, late stamp and the payout screen. */
UCLASS()
class TEST_API ACrustBucketHUD : public AHUD
{
	GENERATED_BODY()

public:
	ACrustBucketHUD() { PrimaryActorTick.bCanEverTick = false; }
	virtual void DrawHUD() override;

	/** Refreshes the exposed data. Null-safe. Also called from DrawHUD. */
	void UpdateHudData(const ACrustBucketPawn* Pawn, const ADeliveryDropZone* Zone);
	/** As above, and the order director (if any) supplies the order, marker, notices and timer. Null-safe. */
	void UpdateHudData(const ACrustBucketPawn* Pawn, const ADeliveryDropZone* Zone, const AOrderDirector* Director);
	const FCrustBucketHudData& GetHudData() const { return Data; }

	void ShowPayout(const FDeliveryPayout& Payout, EDeliveryTier Tier);
	bool IsPayoutShown() const { return bPayoutShown; }
	const FDeliveryPayout& GetLastPayout() const { return LastPayout; }
	EDeliveryTier GetLastPayoutTier() const { return LastPayoutTier; }

	/** Text for a design/ui_text.csv ID. An unknown ID returns the ID itself so a missing string is visible. */
	static FString GetUIText(const FString& Id);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void HandleDelivered(const FDeliveryPayout& Payout, EDeliveryTier Tier);
	/** Seconds a mid-shift payout card stays up. */
	static constexpr float PayoutCardSec = 4.f;
	ADeliveryDropZone* FindZone();
	AOrderDirector* FindDirector();
	void DrawLabel(const FString& Text, float X, float Y, const FLinearColor& Color, float Scale, bool bCentered = false);
	void DrawPlate(float X, float Y, float W, float H, const FLinearColor& Fill);
	void DrawDestinationArrow(const ACrustBucketPawn* Pawn, const FVector& Target);
	void DrawPickupBar(float CenterX, float Y);
	void DrawStamp(float CenterX, float CenterY);
	void DrawPayoutScreen(bool bShowRestart);
	void DrawFailPanel(float S);
	void DrawReviewCard(float S);
	void DrawLabelRight(const FString& Text, float RightX, float Y, const FLinearColor& Color, float Scale);
	TArray<FString> WrapText(const FString& Text, float MaxWidth, float Scale);
	void DrawStylePop(float S);
	void DrawLockdown(const ACrustBucketPawn* Pawn, float S);
	/** Creates the techline widget on first use and pushes this frame's data into it. Hidden while a card (review, fail, payout) shows. */
	void UpdateTechline(const ACrustBucketPawn* Pawn, bool bHide);
	/** Canvas bits that belong next to the techline plates: chain, warp hint, pizza hit cue. */
	void DrawTechlineExtras(float S);
	/** Top edge in canvas pixels of a techline element, or Fallback without the widget. */
	float TechlineRectTop(EHudElement Element, float Fallback) const;
	void DrawBeamWarning(const ACrustBucketPawn* Pawn, float S);
	void DrawStar(float CX, float CY, float Radius, const FLinearColor& Fill);
	void DrawCrosshair(const ACrustBucketPawn* Pawn, float S);
	void DrawLockOn(const ACrustBucketPawn* Pawn, float S);
	void DrawRewardPops(float S);
	static FLinearColor TierColor(EDeliveryTier Tier);
	static FString TierText(EDeliveryTier Tier);

	FCrustBucketHudData Data;
	FDeliveryPayout LastPayout;
	EDeliveryTier LastPayoutTier = EDeliveryTier::Lukewarm;
	bool bPayoutShown = false;
	float PayoutShownAtSec = 0.f;
	/** When the review card appeared (world seconds), for the star pop and the count-up. */
	bool bReviewWasShown = false;
	float ReviewShownAtSec = 0.f;

	TWeakObjectPtr<ADeliveryDropZone> Zone;
	TWeakObjectPtr<AOrderDirector> Director;
	/** The M3 menu screens on this map (null in the headless tests). */
	UPROPERTY(Transient) TObjectPtr<UMenuHost> MenuHost;
	/** The in-flight HUD plates (headless UMG, built in code). */
	UPROPERTY(Transient) TObjectPtr<UTechlineHudWidget> Techline;
	/** Viewport DPI scale the widget was laid out with (canvas pixels = slate units * this). */
	float TechlineScale = 1.f;
};
