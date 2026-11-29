#pragma once

#include "CoreMinimal.h"
#include "RunEnums.h"

/** Why a tunnel run failed (Design Doc: Hull and fail states). Captured is a legacy value (round 7: nothing fails a run as Captured any more; an unparried tractor beam is a lockdown). */
enum class ERunFailReason : uint8
{
	None,
	BlownUp,
	Captured,
	OutOfTime,
};

/** What the rating system reads: one per run. */
struct FTunnelRunOutcome
{
	/** The run ended, by a fail or a delivery. */
	bool bFinished = false;
	bool bFailed = false;
	/** Flew through the drop ring before the timer ran out. */
	bool bDelivered = false;
	ERunFailReason FailReason = ERunFailReason::None;
	/** 0 when failed (not delivered). A delivery is 1 to 5 stars, from the score (T-060). */
	int32 Stars = 0;
	/** 0 when failed. */
	int32 Payout = 0;
	float HullLeft = 0.f;
	float SecondsRemaining = 0.f;
	/** Filled on a delivery: the tunnel timer minus SecondsRemaining. The tunnel's save record keeps the smallest. */
	float ElapsedSec = 0.f;
	/** A delivery whose stars or time beat the saved best (set by the profile when the run is applied). */
	bool bNewBest = false;

	// ---- Score, pay and the review card (T-060). All zero / empty / None until the run ends; the score terms and pay stay 0 on a fail. ----
	ECustomerType CustomerType = ECustomerType::None;
	/** Round 7: the pizza condition at the end (1 - hull damage taken / max hull), the hull the ship lost this run, and the score terms (zero on a fail). */
	float PizzaCondition = 1.f;
	float HullDamageTaken = 0.f;
	float ScoreTime = 0.f;
	float ScoreCondition = 0.f;
	float Score = 0.f;
	/** Scrap collected this run and what it sells for (ScrapToCheddar). Banked into the profile's hold (sold in the Garage). Filled on a delivery and on a fail. */
	int32 ScrapCollected = 0;
	int32 ScrapCheddar = 0;
	/** Payout (above) = round((Fare + Tip) x PayMultiplier). */
	int32 Fare = 0;
	int32 Tip = 0;
	float PayMultiplier = 0.f;
	/** The driver rating before this review (the pay uses it) and after it was added. */
	float RatingBefore = 0.f;
	float RatingAfter = 0.f;
	/** The review card: one comment from the pool (dialogue.csv REV_*) and 1 to 3 tag ids (ui_text.csv UI_REVIEW_TAG_*). */
	FName CommentId;
	FString CommentText;
	TArray<FName> Tags;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FOnTunnelRunFailed, const FTunnelRunOutcome&);
