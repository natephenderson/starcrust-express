#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "StyleDriveComponent.generated.h"

class ACrustBucketPawn;
class ATunnelTrack;
class ATrafficObject;

/** What last charged the meter (for the HUD pop text). */
enum class EStyleEvent : uint8
{
	None,
	NearMiss,
	/** T-082: a roll or thrust started after the object was predicted to hit and before the contact, then a clean pass. */
	PerfectDodge,
	/** Round 7: a tractor beam met the parry shield (the parry raises it; DebugPerfectParry stands in until then). */
	PerfectParry
};

DECLARE_MULTICAST_DELEGATE(FOnWarpFired);

/**
 * The style drive (T-058, reworked in round 7). A meter 0..MaxStyle that only near misses (+4), perfect dodges (+20) and perfect parries (+30) fill, with a chain
 * for perfect dodges and parries. A collision costs 15 and breaks the chain. A full meter banks one Warp charge (up to MaxWarpCharges) and resets to 0.
 * The Warp is the only ability; X / F fire it.
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class TEST_API UStyleDriveComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UStyleDriveComponent();

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// ---- Tunables (read live) ----
	UPROPERTY(EditAnywhere, Category = "StyleDrive") float MaxStyle = 100.f;
	/** A live object passed without touching it within NearMissDistanceCm (surface to surface). Neutral for the chain. */
	UPROPERTY(EditAnywhere, Category = "StyleDrive") float NearMissCharge = 4.f;
	/** 3 m. */
	UPROPERTY(EditAnywhere, Category = "StyleDrive") float NearMissDistanceCm = 300.f;
	UPROPERTY(EditAnywhere, Category = "StyleDrive") float PerfectParryCharge = 30.f;
	/** A perfect dodge or parry within this many seconds of the previous one is a chain step. */
	UPROPERTY(EditAnywhere, Category = "StyleDrive") float StyleChainWindowSec = 4.f;
	/** Each chain step adds this to the gain multiplier (1 + bonus x steps), capped at StyleChainMaxMultiplier. */
	UPROPERTY(EditAnywhere, Category = "StyleDrive") float StyleChainStepBonus = 0.5f;
	UPROPERTY(EditAnywhere, Category = "StyleDrive") float StyleChainMaxMultiplier = 3.f;
	/** Meter lost to a collision with any traffic object or Enforcer. */
	UPROPERTY(EditAnywhere, Category = "StyleDrive") float CollisionStylePenalty = 15.f;
	/** Warp charges that can be banked. A full meter banks one and resets; at the cap the meter only fills. */
	UPROPERTY(EditAnywhere, Category = "StyleDrive") int32 MaxWarpCharges = 1;
	// ---- Perfect dodge (T-082): judged by prediction. A roll or thrust that starts after an object was predicted to touch the ship (within the lookahead) and before the contact, then a clean pass. ----
	UPROPERTY(EditAnywhere, Category = "PerfectDodge") float PerfectDodgeLookaheadSec = 0.3f;
	UPROPERTY(EditAnywhere, Category = "PerfectDodge") float PerfectDodgeCharge = 20.f;
	/** Seconds of game time at (at least) boost speed, without draining the meter. */
	UPROPERTY(EditAnywhere, Category = "PerfectDodge") float PerfectDodgeSpeedSec = 1.f;
	/** Bullet time: global time dilation SlowMoScale for SlowMoSec of REAL time, easing back to 1 over the last SlowMoEaseSec. */
	UPROPERTY(EditAnywhere, Category = "PerfectDodge") float SlowMoScale = 0.3f;
	UPROPERTY(EditAnywhere, Category = "PerfectDodge") float SlowMoSec = 0.6f;
	UPROPERTY(EditAnywhere, Category = "PerfectDodge") float SlowMoEaseSec = 0.15f;
	/** A perfect parry's bullet time: SlowMoScale for this many seconds of REAL time, then it eases back over SlowMoEaseSec (back to 1.0 by 0.55 s). */
	UPROPERTY(EditAnywhere, Category = "PerfectDodge") float ParrySlowMoSec = 0.4f;
	/** Real seconds from one perfect dodge to the next one that counts. */
	UPROPERTY(EditAnywhere, Category = "PerfectDodge") float PerfectDodgeCooldownSec = 2.f;
	UPROPERTY(EditAnywhere, Category = "StyleWarp") float WarpDistanceCm = 80000.f;
	/** How long the jump itself takes (invulnerable throughout). */
	UPROPERTY(EditAnywhere, Category = "StyleWarp") float WarpJumpSec = 0.8f;
	UPROPERTY(EditAnywhere, Category = "StyleWarp") float WarpSteerLockSec = 1.f;

	// ---- Meter ----
	float GetStyle() const { return Style; }
	float GetStyleFraction() const { return MaxStyle > 0.f ? FMath::Clamp(Style / MaxStyle, 0.f, 1.f) : 0.f; }
	/** Only ever true while a charge is banked: the meter then caps at full. */
	bool IsStyleFull() const { return Style >= MaxStyle; }
	/** Total style GAINED this run (gains only; penalties and the bank reset do not lower it). */
	float GetStyleEarned() const { return StyleEarned; }
	/** Test and console hook: a plain gain of Amount (not a chain event), through the banking rules. Amount <= 0 is ignored. */
	void AddStyleCharge(float Amount);
	/** Console hook: sets the meter to Value (clamped to 0..MaxStyle - 1: it never banks). */
	void SetStyle(float Value);

	// ---- Banked Warp ----
	int32 GetWarpCharges() const { return WarpCharges; }
	bool HasWarpCharge() const { return WarpCharges > 0; }
	/** X / F. Needs a banked charge and no Warp running. Spends the charge; the meter is untouched. */
	bool FireWarp();
	FOnWarpFired OnWarpFired;

	bool IsWarpActive() const { return bActive; }
	bool IsSteeringLocked() const { return SteerLockLeft > 0.f; }
	/** Meter 0, banked charges 0, running Warp ended, chain cleared. */
	void ResetForRetry();

	// ---- Pawn hooks ----
	/** Called by the pawn each tick while a Warp jump runs: moves the ship along the tunnel. */
	void AdvanceWarp(float DeltaSeconds);
	/** Invulnerable through the Warp jump. */
	bool GrantsInvulnerability() const { return bActive; }
	bool IsWarpJumping() const { return bActive; }
	/** Flying through traffic without a collision (the Warp jump): no hull damage, no ram heat, no style loss. */
	bool IsPhasing() const { return bActive; }
	/** 0 at the start of the Warp, 1 at its end. */
	float GetActiveProgress() const;
	float GetSecondsSinceFire() const { return SinceFire; }
	/** The ship hit a traffic object or Enforcer (one overlap episode): costs CollisionStylePenalty and breaks the chain. */
	void NotifyCollision();

	// ---- Chain and the hooks the perfect dodge and the parry go through ----
	/** Perfect dodges and parries in the live chain; 0 with no chain (the window ran out or a collision broke it). */
	int32 GetChainCount() const;
	/** What a detected perfect dodge does to the meter (gain, chain, event, bank). No slow-mo, no speed burst. */
	void DebugPerfectDodge() { RegisterPerfectEvent(EStyleEvent::PerfectDodge, PerfectDodgeCharge); }
	/** What a perfect parry does to the meter (the parry calls it). */
	void DebugPerfectParry() { RegisterPerfectEvent(EStyleEvent::PerfectParry, PerfectParryCharge); }
	/** A beam met the parry shield: the meter, the chain and the bullet time (honours the pawn's bSlowMoEnabled). */
	void StartPerfectParry();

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
	/** The gain of the last event after the chain multiplier and before the meter cap or banking. */
	float GetLastEventCharge() const { return LastEventCharge; }
	float GetSecondsSinceEvent() const { return SinceEvent; }

private:
	struct FPassState
	{
		float MinGap = 1.0e9f;
		bool bTouched = false;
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
	/** A perfect dodge or parry: the chain, the multiplier, the gain. */
	void RegisterPerfectEvent(EStyleEvent Event, float Base);
	/** The one place the meter fills: banking, the cap and the earned total. */
	void ApplyGain(float Amount);
	void TickNearMisses();
	void StartWarp();
	void EndWarp();
	void StartPerfectDodge();
	/** Sets the global time dilation from the bullet time clock (real time); ends it with an exact 1.0. */
	void UpdateSlowMo();
	void EndSlowMo();
	float Now() const;

	float Style = 0.f;
	float StyleEarned = 0.f;
	int32 WarpCharges = 0;
	bool bActive = false;
	float ActiveTotal = 1.f;
	float SteerLockLeft = 0.f;
	float SinceFire = 1.0e6f;

	// Chain and pop text.
	bool bHasLastPerfect = false;
	float LastPerfectTime = 0.f;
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
	/** Real seconds the running bullet time lasts, the ease included. */
	float SlowTotalSec = 0.6f;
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
