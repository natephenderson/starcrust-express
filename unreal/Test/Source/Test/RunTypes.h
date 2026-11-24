#pragma once

#include "CoreMinimal.h"
#include "RunEnums.h"

/** Why a tunnel run failed (Design Doc: Hull and fail states). Captured is used by the later heat task. */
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
	/** 1 when failed (a fail is always 1 star). A delivery's stars come from the score (T-060). */
	int32 Stars = 0;
	/** 0 when failed. */
	int32 Payout = 0;
	float HullLeft = 0.f;
	float SecondsRemaining = 0.f;
	/** The highest heat of the run (T-056), set when the run ends. */
	float HeatPeak = 0.f;

	// ---- Score, pay and the review card (T-060). All zero / empty / None until the run ends; the score terms and pay stay 0 on a fail. ----
	ECustomerType CustomerType = ECustomerType::None;
	/** Run totals at the end: the style charged (not the meter), civilian and cargo ships hit or destroyed, floor(HeatPeak). */
	float StyleEarned = 0.f;
	int32 CiviliansHit = 0;
	int32 HeatPeakStars = 0;
	/** The score terms after the customer quirk. Heat and Civilians are positive numbers that were subtracted. */
	float ScoreTime = 0.f;
	float ScoreStyle = 0.f;
	float ScoreHull = 0.f;
	float ScoreHeat = 0.f;
	float ScoreCivilians = 0.f;
	float Score = 0.f;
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
