#pragma once

#include "CoreMinimal.h"
#include "RunTypes.h"
#include "RunEnums.h"
#include "RunScoring.generated.h"

/** Every tunable of the score, the tags and the quirks (Design Doc: Rating and reviews). Defaults are the doc; a tunnel can override them (T-061). */
USTRUCT(BlueprintType)
struct TEST_API FRunScoreTuning
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) float PointsPerSecond = 10.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float PointsPerStyle = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float PointsPerHull = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float PointsPerHeatStar = 50.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float PointsPerCivilian = 25.f;
	/** Cheapskate: every star threshold x this. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float CheapskateThresholdScale = 1.2f;
	/** Sleepy Hermit: extra seconds on the tunnel timer. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float HermitExtraSeconds = 10.f;
	/** Tag Fast: seconds left >= this x the run's timer. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float FastTimeFraction = 0.5f;
	/** Tag Just in time: seconds left < this. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float JustInTimeSeconds = 5.f;
	/** Tag Stylish: style earned >= this (one full meter). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float StylishStyle = 100.f;
};

struct TEST_API FRunScoreInput
{
	float SecondsLeft = 0.f;
	float StyleEarned = 0.f;
	float HullLeft = 0.f;
	int32 HeatStars = 0;
	int32 CiviliansHit = 0;
	ECustomerType Customer = ECustomerType::None;
};

/** Time, Style, Hull add; Heat and Civilians are subtracted and stored as positive numbers. Each is after the customer quirk. */
struct TEST_API FRunScoreTerms
{
	float Time = 0.f;
	float Style = 0.f;
	float Hull = 0.f;
	float Heat = 0.f;
	float Civilians = 0.f;
	float Total = 0.f;
};

struct TEST_API FRunPay
{
	int32 Fare = 0;
	int32 Tip = 0;
	float Multiplier = 1.f;
	int32 Total = 0;
};

struct TEST_API FRunTagInput
{
	ERunFailReason FailReason = ERunFailReason::None;
	bool bDelivered = false;
	float SecondsLeft = 0.f;
	float TimerSec = 0.f;
	float StyleEarned = 0.f;
	float HullLeft = 0.f;
	float MaxHull = 100.f;
	int32 HeatPeakStars = 0;
	int32 CiviliansHit = 0;
};

/** Pure rules: score, stars, pay, review comments and tags (T-060). */
struct TEST_API FRunScoring
{
	static FRunScoreTerms ComputeScore(const FRunScoreInput& In, const FRunScoreTuning& Tuning = FRunScoreTuning());
	/** Thresholds = the scores needed for 2, 3, 4 and 5 stars (ascending). A score at a threshold earns it. Cheapskate scales every threshold;
	 *  a Big Spender with no style earned is capped at 3 stars. */
	static int32 ComputeStars(float Score, const TArray<float>& Thresholds, ECustomerType Customer, float StyleEarned, const FRunScoreTuning& Tuning = FRunScoreTuning());
	/** 0.6 + 0.2 x (Rating - 1). */
	static float RatingMultiplier(float Rating);
	/** 5 -> 1.0, 4 -> 0.6, 3 -> 0.3, 2 -> 0.1, 1 -> 0. */
	static float TipShare(int32 Stars);
	static int32 FareFor(ETunnelDifficulty Difficulty);
	static FRunPay ComputePay(int32 Fare, int32 Stars, float Rating);
	/** Comment ids for the card (dialogue.csv REV_*). Never empty. */
	static TArray<FName> GetCommentPool(ECustomerType Customer, int32 Stars, ERunFailReason FailReason);
	/** The Line column of design/dialogue.csv; empty when the id is unknown. */
	static FString GetCommentText(FName Id);
	/** UI_REVIEW_TAG_* ids, 1 to 3, no duplicates. */
	static TArray<FName> PickTags(const FRunTagInput& In, const FRunScoreTuning& Tuning = FRunScoreTuning());
	/** UI_CUSTTYPE_* id, empty for None. */
	static const TCHAR* CustomerUiId(ECustomerType Customer);
};

/** The driver rating and the Cheddar total: a process-wide session singleton (no save game yet). */
class TEST_API FDriverProfile
{
public:
	static FDriverProfile& Get();
	/** 5 placeholder 3-star reviews, 0 Cheddar. */
	void Reset();
	/** Average of the stored stars (the last 20). */
	float GetRating() const;
	/** Oldest first, at most 20. */
	const TArray<int32>& GetReviewStars() const { return Stars; }
	void AddReview(int32 InStars);
	int32 GetCheddar() const { return Cheddar; }
	void AddCheddar(int32 Amount) { Cheddar += Amount; }

	static constexpr int32 MaxReviews = 20;

private:
	FDriverProfile() { Reset(); }

	TArray<int32> Stars;
	int32 Cheddar = 0;
};
