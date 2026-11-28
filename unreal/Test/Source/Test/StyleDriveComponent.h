#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "StyleDriveComponent.generated.h"

class ACrustBucketPawn;
class ATunnelTrack;
class ATrafficObject;

/** The style abilities. The order is the order of the keys 1 / 2 / 3 and of D-pad right. */
UENUM()
enum class EStyleAbility : uint8
{
	Blink = 0,
	CrustShield = 1,
	Warp = 2
};

/** What last charged the meter (for the HUD pop text). */
enum class EStyleEvent : uint8
{
	None,
	NearMiss,
	Gate,
	RollGap,
	/** T-082: a roll or thrust started after the object was predicted to hit and before the contact, then a clean pass. Replaces the near miss. */
	PerfectDodge
};

DECLARE_MULTICAST_DELEGATE_OneParam(FOnStyleAbilityFired, EStyleAbility);

/**
 * The style drive (T-058, Design Doc: Style drive and abilities). A meter 0..MaxStyle that fills from near misses, boost gates and barrel rolls
 * through gaps (with a chain bonus), and is spent whole on the selected ability: Blink, Crust Shield or Warp.
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class TEST_API UStyleDriveComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UStyleDriveComponent();

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// ---- Tunables (Design Doc defaults; read live) ----
	UPROPERTY(EditAnywhere, Category = "StyleDrive") float MaxStyle = 100.f;
	/** A live object passed without touching it within NearMissDistanceCm (surface to surface). */
	UPROPERTY(EditAnywhere, Category = "StyleDrive") float NearMissCharge = 10.f;
	UPROPERTY(EditAnywhere, Category = "StyleDrive") float GateCharge = 15.f;
	/** A near miss while a barrel roll runs charges this instead of NearMissCharge. */
	UPROPERTY(EditAnywhere, Category = "StyleDrive") float RollGapCharge = 20.f;
	/** The n-th event of a chain charges its base + ChainBonus * (n - 1). */
	UPROPERTY(EditAnywhere, Category = "StyleDrive") float ChainBonus = 5.f;
	UPROPERTY(EditAnywhere, Category = "StyleDrive") float ChainWindowSec = 2.f;
	/** Style a cargo cloud gives when flown through (T-074). Not a chain event. */
	UPROPERTY(EditAnywhere, Category = "StyleDrive") float CargoCloudCharge = 5.f;
	/** 3 m. */
	UPROPERTY(EditAnywhere, Category = "StyleDrive") float NearMissDistanceCm = 300.f;
	// ---- Perfect dodge (T-082): judged by prediction. A roll or thrust that starts after an object was predicted to touch the ship (within the lookahead) and before the contact, then a clean pass. ----
	UPROPERTY(EditAnywhere, Category = "PerfectDodge") float PerfectDodgeLookaheadSec = 0.3f;
	UPROPERTY(EditAnywhere, Category = "PerfectDodge") float PerfectDodgeCharge = 40.f;
	/** Seconds of game time at (at least) boost speed, without draining the meter. */
	UPROPERTY(EditAnywhere, Category = "PerfectDodge") float PerfectDodgeSpeedSec = 1.f;
	/** Bullet time: global time dilation SlowMoScale for SlowMoSec of REAL time, easing back to 1 over the last SlowMoEaseSec. */
	UPROPERTY(EditAnywhere, Category = "PerfectDodge") float SlowMoScale = 0.3f;
	UPROPERTY(EditAnywhere, Category = "PerfectDodge") float SlowMoSec = 0.6f;
	UPROPERTY(EditAnywhere, Category = "PerfectDodge") float SlowMoEaseSec = 0.15f;
	/** Real seconds from one perfect dodge to the next one that counts. */
	UPROPERTY(EditAnywhere, Category = "PerfectDodge") float PerfectDodgeCooldownSec = 2.f;
	/** Prototype: every ability is owned. Off: only Blink (the Garage unlocks the rest later). */
	UPROPERTY(EditAnywhere, Category = "StyleDrive") bool bPrototypeUnlockAllAbilities = true;
	UPROPERTY(EditAnywhere, Category = "StyleBlink") float BlinkDistanceCm = 6000.f;
	/** Invulnerable (and passing through objects) for this long after a Blink. */
	UPROPERTY(EditAnywhere, Category = "StyleBlink") float BlinkInvulnSec = 0.6f;
	UPROPERTY(EditAnywhere, Category = "StyleShield") float CrustShieldSec = 4.f;
	UPROPERTY(EditAnywhere, Category = "StyleWarp") float WarpDistanceCm = 80000.f;
	/** How long the jump itself takes (invulnerable throughout). */
	UPROPERTY(EditAnywhere, Category = "StyleWarp") float WarpJumpSec = 0.8f;
	UPROPERTY(EditAnywhere, Category = "StyleWarp") float WarpSteerLockSec = 1.f;

	// ---- Meter ----
	float GetStyle() const { return Style; }
	float GetStyleFraction() const { return MaxStyle > 0.f ? FMath::Clamp(Style / MaxStyle, 0.f, 1.f) : 0.f; }
	bool IsStyleFull() const { return Style >= MaxStyle; }
	/** Total style charged this run (T-060: the score reads it). Counts what AddStyleCharge actually added; firing an ability does not lower it. */
	float GetStyleEarned() const { return StyleEarned; }
	/** Console and test hook: adds Amount, clamped to 0..MaxStyle. Not a charge event (no chain). Amount <= 0 is ignored. */
	void AddStyleCharge(float Amount);
	/** Console hook: sets the meter to Value (clamped). */
	void SetStyle(float Value);

	// ---- Selection ----
	EStyleAbility GetSelectedAbility() const { return Selected; }
	bool IsAbilityOwned(EStyleAbility Ability) const;
	/** False (selection unchanged) when the ability is not owned. */
	bool SelectAbility(EStyleAbility Ability);
	/** +1 = D-pad right (Blink, Crust Shield, Warp, Blink), -1 = left. Wraps and skips unowned abilities. */
	void CycleSelection(int32 Direction);

	// ---- Firing ----
	/** Y / F. Needs a full meter and no running ability. Drains the meter to 0. */
	bool FireSelectedAbility();
	bool IsAbilityActive() const { return bActive; }
	EStyleAbility GetActiveAbility() const { return ActiveAbility; }
	bool IsSteeringLocked() const { return SteerLockLeft > 0.f; }
	FOnStyleAbilityFired OnAbilityFired;
	/** Meter 0, running ability ended, chain cleared. The selection stays. */
	void ResetForRetry();

	// ---- Pawn hooks ----
	/** The ship flew through a boost gate. */
	void NotifyGateFlown();
	/** Called by the pawn each tick while a Warp jump runs: moves the ship along the tunnel. */
	void AdvanceWarp(float DeltaSeconds);
	/** Invulnerable through the ability (Blink window, Crust Shield, Warp jump). */
	bool GrantsInvulnerability() const { return bActive; }
	bool IsShieldActive() const { return bActive && ActiveAbility == EStyleAbility::CrustShield; }
	bool IsWarpJumping() const { return bActive && ActiveAbility == EStyleAbility::Warp; }
	/** Flying through traffic without a collision (Blink window, Warp jump): no hull damage and no ram heat. */
	bool IsPhasing() const { return bActive && ActiveAbility != EStyleAbility::CrustShield; }
	/** 0 at the start of the running ability, 1 at its end. */
	float GetActiveProgress() const;
	float GetSecondsSinceFire() const { return SinceFire; }
	/** Where the last Blink left from (world), for the trail. */
	FVector GetBlinkFrom() const { return BlinkFrom; }

	// ---- Perfect dodge queries ----
	int32 GetPerfectDodgeCount() const { return PerfectDodgeCount; }
	/** REAL seconds since the last perfect dodge this run; 1e6 before the first. */
	float GetSecondsSincePerfectDodge() const;
	/** REAL seconds until the next perfect dodge may count; 0 when ready. */
	float GetPerfectDodgeCooldownLeftSec() const;
	bool IsPerfectDodgeBurstActive() const { return BurstLeft > 0.f; }

	// ---- Collision prediction (evaluated on the last tick) ----
	/** O is predicted to touch the ship within PerfectDodgeLookaheadSec. */
	bool IsThreatPredicted(const ATrafficObject* O) const;
	bool HasPredictedThreat() const { return GetPredictedThreat() != nullptr; }
	/** The soonest predicted contact, nullptr when none. */
	ATrafficObject* GetPredictedThreat() const;
	/** Seconds to that contact (0 < t <= lookahead); a negative number when there is none. */
	float GetPredictedContactSec() const;

	// ---- HUD pop text ----
	EStyleEvent GetLastEvent() const { return LastEvent; }
	float GetLastEventCharge() const { return LastEventCharge; }
	int32 GetLastChainLength() const { return ChainLength; }
	float GetSecondsSinceEvent() const { return SinceEvent; }

private:
	struct FPassState
	{
		float MinGap = 1.0e9f;
		bool bTouched = false;
		bool bRolled = false;
	};

	/** Per object: the prediction and the perfect dodge latch. */
	struct FPredState
	{
		bool bPredicted = false;
		float ContactSec = -1.f;
		/** A roll or thrust started after the object was predicted and before its contact. */
		bool bArmed = false;
		bool bTouched = false;
	};
	void UpdatePredictions(const ACrustBucketPawn* Pawn, bool bManeuverStart);

	ACrustBucketPawn* GetPawn() const;
	ATunnelTrack* GetTrack();
	void Charge(EStyleEvent Event, float Base);
	void TickNearMisses();
	void StartAbility(EStyleAbility Ability);
	void EndAbility();
	void DoBlink();
	void StartWarp();
	void StartPerfectDodge();
	/** Sets the global time dilation from the bullet time clock (real time); ends it with an exact 1.0. */
	void UpdateSlowMo();
	void EndSlowMo();

	float Style = 0.f;
	float StyleEarned = 0.f;
	EStyleAbility Selected = EStyleAbility::Blink;
	EStyleAbility ActiveAbility = EStyleAbility::Blink;
	bool bActive = false;
	float ActiveLeft = 0.f;
	float ActiveTotal = 1.f;
	float SteerLockLeft = 0.f;
	float SinceFire = 1.0e6f;
	FVector BlinkFrom = FVector::ZeroVector;

	// Chain and pop text.
	bool bHasLastEvent = false;
	float LastEventTime = 0.f;
	int32 ChainLength = 0;
	EStyleEvent LastEvent = EStyleEvent::None;
	float LastEventCharge = 0.f;
	float SinceEvent = 1.0e6f;

	// Perfect dodge state.
	int32 PerfectDodgeCount = 0;
	bool bHadDodge = false;
	double LastDodgeReal = 0.0;
	float BurstLeft = 0.f;
	bool bSlowActive = false;
	double SlowStartReal = 0.0;
	TMap<TWeakObjectPtr<ATrafficObject>, FPredState> Predictions;
	int32 LastRollCount = 0;
	bool bLastThrustHeld = false;
	bool bManeuverSynced = false;

	// Near miss bookkeeping: objects being passed, and objects already judged (so staying near one counts once).
	TMap<TWeakObjectPtr<ATrafficObject>, FPassState> Passing;
	TSet<TWeakObjectPtr<ATrafficObject>> Judged;

	// The Warp jump: start distance and the ship's offset from the centre line in the tunnel frame there.
	float WarpStartDist = 0.f;
	float WarpTravel = 0.f;
	float WarpElapsed = 0.f;
	FVector2D WarpOffset = FVector2D::ZeroVector;
	FVector WarpStartLocation = FVector::ZeroVector;
	FQuat WarpStartOrientation = FQuat::Identity;
	FVector WarpForward = FVector::ForwardVector;

	TWeakObjectPtr<ATunnelTrack> Track;
};
