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

	/** Round 7: score = SecondsLeft x TimePointsPerSec + PizzaCondition x ConditionPoints, and nothing else. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float TimePointsPerSec = 6.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ConditionPoints = 300.f;
	/** Customer quirks (T-103): multipliers on the time and condition terms. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ClockWatcherTimeMult = 2.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ClockWatcherConditionMult = 0.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float CriticTimeMult = 0.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float CriticConditionMult = 2.f;
	/** Hangry Hordes: the score's condition term uses 1.0 whatever the damage (the card still shows the real condition). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bHangryHordesPerfectCondition = true;
	/** Cheddar one scrap sells for (shown on the review card; selling comes with the M3 Garage). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ScrapToCheddar = 1.f;
	/** Cheapskate: every star threshold x this. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float CheapskateThresholdScale = 1.1f;
	/** Sleepy Hermit: extra seconds on the tunnel timer. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float HermitExtraSeconds = 10.f;
	/** Tag Fast: seconds left >= this x the run's timer. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float FastTimeFraction = 0.5f;
	/** Tag Just in time: seconds left < this. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float JustInTimeSeconds = 5.f;
	/** Pizza condition bands for the review lines and tags (TUNE): at or above Pristine, at or above Dinged, else smashed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float PristineCondition = 0.85f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DingedCondition = 0.40f;
	/** Below this the tags say folded in half. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float FoldedCondition = 0.15f;
};

struct TEST_API FRunScoreInput
{
	float SecondsLeft = 0.f;
	/** 0..1 (clamped). */
	float PizzaCondition = 1.f;
	ECustomerType Customer = ECustomerType::None;
};

/** Time and Condition add. Each is after the customer quirk. */
struct TEST_API FRunScoreTerms
{
	float Time = 0.f;
	float Condition = 0.f;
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
	float PizzaCondition = 1.f;
};

/** Pure rules: score, stars, pay, review comments and tags (T-060). */
struct TEST_API FRunScoring
{
	static FRunScoreTerms ComputeScore(const FRunScoreInput& In, const FRunScoreTuning& Tuning = FRunScoreTuning());
	/** 1 - taken / max, clamped to 0..1. A max hull of 0 or less gives 1. */
	static float PizzaCondition(float HullDamageTaken, float MaxHull);
	/** Thresholds = the scores needed for 2, 3, 4 and 5 stars (ascending). A score at a threshold earns it. Cheapskate scales every threshold. A delivery is 1 to 5 stars. */
	static int32 ComputeStars(float Score, const TArray<float>& Thresholds, ECustomerType Customer, const FRunScoreTuning& Tuning = FRunScoreTuning());
	/** Cheddar the scrap sells for: RoundToInt(Scrap x ScrapToCheddar). */
	static int32 ScrapToCheddar(int32 Scrap, const FRunScoreTuning& Tuning = FRunScoreTuning());
	/** Review lines for an untyped customer (time and pizza condition only). Band 0 is the worst. */
	static int32 NumTimeBands();
	static int32 NumConditionBands();
	static int32 TimeBand(float SecondsLeft, float TimerSec, const FRunScoreTuning& Tuning = FRunScoreTuning());
	static int32 ConditionBand(float PizzaCondition, const FRunScoreTuning& Tuning = FRunScoreTuning());
	static TArray<FName> GetTimePool(int32 Band);
	static TArray<FName> GetConditionPool(int32 Band);
	/** 0.6 + 0.2 x (Clamp(Rating, 1, 5) - 1) (tunables: FMetaTuning). */
	static float RatingMultiplier(float Rating);
	/** 5 -> 1.0, 4 -> 0.6, 3 -> 0.3, 2 -> 0.1, 1 -> 0. */
	static float TipShare(int32 Stars);
	static int32 FareFor(ETunnelDifficulty Difficulty);
	/** The customer of None. */
	static FRunPay ComputePay(int32 Fare, int32 Stars, float Rating);
	/** Tip = round(Fare x TipShare(Stars)); Big Spender: 5 stars doubles the tip, under 4 stars none (before the multiplier). Total = round((Fare + Tip) x multiplier). */
	static FRunPay ComputePay(int32 Fare, int32 Stars, float Rating, ECustomerType Customer);
	/** Comment ids for the card (dialogue.csv REV_*). Never empty. An untyped delivery's real pick is GetTimePool + GetConditionPool; here it lists both pools. */
	static TArray<FName> GetCommentPool(ECustomerType Customer, int32 Stars, ERunFailReason FailReason);
	/** The Line column of design/dialogue.csv; empty when the id is unknown. */
	static FString GetCommentText(FName Id);
	/** UI_REVIEW_TAG_* ids, 1 to 3, no duplicates. */
	static TArray<FName> PickTags(const FRunTagInput& In, const FRunScoreTuning& Tuning = FRunScoreTuning());
	/** UI_CUSTTYPE_* id, empty for None. */
	static const TCHAR* CustomerUiId(ECustomerType Customer);
};

/** Thin facade over the active profile (FProfileStore::Get) so older code and tests keep compiling. */
class TEST_API FDriverProfile
{
public:
	static FDriverProfile& Get();
	/** The active profile becomes a new game (5 placeholder 3-star reviews, 0 Cheddar), in memory. */
	void Reset();
	float GetRating() const;
	/** The stars of the last 20 reviews, oldest first. */
	TArray<int32> GetReviewStars() const;
	void AddReview(int32 InStars);
	int32 GetCheddar() const;
	void AddCheddar(int32 Amount);

	static constexpr int32 MaxReviews = 20;

private:
	FDriverProfile() = default;
};
