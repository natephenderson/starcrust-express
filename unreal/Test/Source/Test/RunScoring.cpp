#include "RunScoring.h"
#include "MetaRules.h"
#include "ProfileStore.h"
#include "StarcrustSaveGame.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
	struct FCommentTable
	{
		TArray<FName> Ids;
		TMap<FName, FString> Lines;
	};

	/** Minimal CSV: quoted fields, doubled quotes, commas and newlines inside quotes. Returns rows of fields. */
	void ParseCsv(const FString& Text, TArray<TArray<FString>>& Rows)
	{
		TArray<FString> Row;
		FString Field;
		bool bQuoted = false;
		const int32 N = Text.Len();
		for (int32 i = 0; i < N; ++i)
		{
			const TCHAR C = Text[i];
			if (bQuoted)
			{
				if (C == TEXT('"'))
				{
					if (i + 1 < N && Text[i + 1] == TEXT('"')) { Field.AppendChar(TEXT('"')); ++i; }
					else { bQuoted = false; }
				}
				else { Field.AppendChar(C); }
			}
			else if (C == TEXT('"')) { bQuoted = true; }
			else if (C == TEXT(',')) { Row.Add(Field); Field.Reset(); }
			else if (C == TEXT('\n') || C == TEXT('\r'))
			{
				if (C == TEXT('\r') && i + 1 < N && Text[i + 1] == TEXT('\n')) { ++i; }
				Row.Add(Field); Field.Reset();
				Rows.Add(MoveTemp(Row)); Row.Reset();
			}
			else { Field.AppendChar(C); }
		}
		if (!Field.IsEmpty() || Row.Num() > 0) { Row.Add(Field); Rows.Add(MoveTemp(Row)); }
	}

	const FCommentTable& Comments()
	{
		static FCommentTable Table;
		static bool bLoaded = false;
		if (!bLoaded)
		{
			bLoaded = true;
			// design/dialogue.csv wins when it exists (editor, tests); a packaged build reads a copy staged in Content/Data/.
			FString Path = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), TEXT("../../design/dialogue.csv")));
			if (!FPaths::FileExists(Path))
			{
				Path = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Data/dialogue.csv"));
			}
			FString Text;
			if (FFileHelper::LoadFileToString(Text, *Path))
			{
				TArray<TArray<FString>> Rows;
				ParseCsv(Text, Rows);
				for (int32 r = 1; r < Rows.Num(); ++r)
				{
					if (Rows[r].Num() >= 3 && Rows[r][0].StartsWith(TEXT("REV_")))
					{
						const FName Id(*Rows[r][0].TrimStartAndEnd());
						Table.Ids.Add(Id);
						Table.Lines.Add(Id, Rows[r][2].TrimStartAndEnd());
					}
				}
			}
		}
		return Table;
	}

	const TCHAR* TypeCode(ECustomerType C)
	{
		switch (C)
		{
		case ECustomerType::ClockWatcher: return TEXT("CLK");
		case ECustomerType::BigSpender: return TEXT("SPN");
		case ECustomerType::Critic: return TEXT("CRT");
		case ECustomerType::Cheapskate: return TEXT("CHP");
		case ECustomerType::HangryHordes: return TEXT("HRD");
		case ECustomerType::SleepyHermit: return TEXT("HRM");
		default: return TEXT("");
		}
	}

	TArray<FName> PoolWithPrefix(const FString& Prefix)
	{
		TArray<FName> Pool;
		for (const FName& Id : Comments().Ids)
		{
			if (Id.ToString().StartsWith(Prefix)) { Pool.Add(Id); }
		}
		if (Pool.Num() == 0) { Pool.Add(FName(*(Prefix + TEXT("010")))); }
		return Pool;
	}
}

FRunScoreTerms FRunScoring::ComputeScore(const FRunScoreInput& In, const FRunScoreTuning& Tuning)
{
	FRunScoreTerms T;
	T.Time = In.SecondsLeft * Tuning.TimePointsPerSec;
	float Condition = FMath::Clamp(In.PizzaCondition, 0.f, 1.f);
	if (In.Customer == ECustomerType::HangryHordes && Tuning.bHangryHordesPerfectCondition) { Condition = 1.f; }
	T.Condition = Condition * Tuning.ConditionPoints;
	if (In.Customer == ECustomerType::ClockWatcher) { T.Time *= Tuning.ClockWatcherTimeMult; T.Condition *= Tuning.ClockWatcherConditionMult; }
	if (In.Customer == ECustomerType::Critic) { T.Time *= Tuning.CriticTimeMult; T.Condition *= Tuning.CriticConditionMult; }
	T.Total = T.Time + T.Condition;
	return T;
}

float FRunScoring::PizzaCondition(float HullDamageTaken, float MaxHull)
{
	if (MaxHull <= 0.f) { return 1.f; }
	return FMath::Clamp(1.f - HullDamageTaken / MaxHull, 0.f, 1.f);
}

int32 FRunScoring::ComputeStars(float Score, const TArray<float>& Thresholds, ECustomerType Customer, const FRunScoreTuning& Tuning)
{
	const float Scale = Customer == ECustomerType::Cheapskate ? Tuning.CheapskateThresholdScale : 1.f;
	int32 Stars = 1;
	for (float Th : Thresholds)
	{
		// A hair of slack: 100 x 1.2f lands a hair above 120, and a score of exactly 120 must still earn the star.
		if (Score + 0.001f >= Th * Scale) { ++Stars; }
	}
	return FMath::Min(Stars, 5);
}

int32 FRunScoring::ScrapToCheddar(int32 Scrap, const FRunScoreTuning& Tuning)
{
	return FMath::RoundToInt(static_cast<float>(Scrap) * Tuning.ScrapToCheddar);
}

int32 FRunScoring::NumTimeBands() { return 3; }
int32 FRunScoring::NumConditionBands() { return 3; }

int32 FRunScoring::TimeBand(float SecondsLeft, float TimerSec, const FRunScoreTuning& Tuning)
{
	if (SecondsLeft >= Tuning.FastTimeFraction * TimerSec) { return 2; }
	if (SecondsLeft < Tuning.JustInTimeSeconds) { return 0; }
	return 1;
}

int32 FRunScoring::ConditionBand(float PizzaCondition, const FRunScoreTuning& Tuning)
{
	const float C = FMath::Clamp(PizzaCondition, 0.f, 1.f);
	if (C >= Tuning.PristineCondition) { return 2; }
	if (C >= Tuning.DingedCondition) { return 1; }
	return 0;
}

TArray<FName> FRunScoring::GetTimePool(int32 Band)
{
	static const TCHAR* const Prefix[3] = { TEXT("REV_TIME_SLOW_"), TEXT("REV_TIME_OK_"), TEXT("REV_TIME_FAST_") };
	return PoolWithPrefix(Prefix[FMath::Clamp(Band, 0, 2)]);
}

TArray<FName> FRunScoring::GetConditionPool(int32 Band)
{
	static const TCHAR* const Prefix[3] = { TEXT("REV_PZ_SMASHED_"), TEXT("REV_PZ_DINGED_"), TEXT("REV_PZ_PRISTINE_") };
	return PoolWithPrefix(Prefix[FMath::Clamp(Band, 0, 2)]);
}

float FRunScoring::RatingMultiplier(float Rating)
{
	const FMetaTuning& T = FMetaRules::GetTuning();
	return T.RatingMultMin + T.RatingMultPerStar * (FMath::Clamp(Rating, 1.f, 5.f) - 1.f);
}

float FRunScoring::TipShare(int32 Stars)
{
	switch (FMath::Clamp(Stars, 1, 5))
	{
	case 5: return 1.0f;
	case 4: return 0.6f;
	case 3: return 0.3f;
	case 2: return 0.1f;
	default: return 0.f;
	}
}

int32 FRunScoring::FareFor(ETunnelDifficulty Difficulty)
{
	switch (Difficulty)
	{
	case ETunnelDifficulty::Medium: return 70;
	case ETunnelDifficulty::Hard: return 110;
	default: return 40;
	}
}

FRunPay FRunScoring::ComputePay(int32 Fare, int32 Stars, float Rating)
{
	return ComputePay(Fare, Stars, Rating, ECustomerType::None);
}

FRunPay FRunScoring::ComputePay(int32 Fare, int32 Stars, float Rating, ECustomerType Customer)
{
	const FMetaTuning& T = FMetaRules::GetTuning();
	FRunPay P;
	P.Fare = Fare;
	float Tip = Fare * TipShare(Stars);
	if (Customer == ECustomerType::BigSpender)
	{
		if (Stars >= 5) { Tip = FMath::RoundToInt(Tip) * T.BigSpenderTipMultiplier; }
		else if (Stars < T.BigSpenderNoTipBelowStars) { Tip = 0.f; }
	}
	P.Tip = FMath::RoundToInt(Tip);
	P.Multiplier = RatingMultiplier(Rating);
	P.Total = FMath::RoundToInt((P.Fare + P.Tip) * P.Multiplier);
	return P;
}

TArray<FName> FRunScoring::GetCommentPool(ECustomerType Customer, int32 Stars, ERunFailReason FailReason)
{
	if (FailReason != ERunFailReason::None)
	{
		if (Customer == ECustomerType::None)
		{
			const TCHAR* Prefix = FailReason == ERunFailReason::BlownUp ? TEXT("REV_FAILBOOM_") : (FailReason == ERunFailReason::Captured ? TEXT("REV_FAILCAP_") : TEXT("REV_FAILTIME_"));
			return PoolWithPrefix(Prefix);
		}
		const TCHAR* Suffix = FailReason == ERunFailReason::BlownUp ? TEXT("010") : (FailReason == ERunFailReason::Captured ? TEXT("020") : TEXT("030"));
		return { FName(*FString::Printf(TEXT("REV_%s_FAIL_%s"), TypeCode(Customer), Suffix)) };
	}
	Stars = FMath::Clamp(Stars, 1, 5);
	if (Customer == ECustomerType::None)
	{
		// Round 7: no star pools. An untyped delivery picks from the time pool or the pizza condition pool (the run's bands pick which: see ATunnelTrack::FinishRun).
		TArray<FName> All;
		for (int32 B = 0; B < NumTimeBands(); ++B) { All.Append(GetTimePool(B)); }
		for (int32 B = 0; B < NumConditionBands(); ++B) { All.Append(GetConditionPool(B)); }
		return All;
	}
	const TCHAR* Band = Stars <= 2 ? TEXT("LO") : (Stars == 3 ? TEXT("MID") : TEXT("HI"));
	return PoolWithPrefix(FString::Printf(TEXT("REV_%s_%s_"), TypeCode(Customer), Band));
}

FString FRunScoring::GetCommentText(FName Id)
{
	const FString* Line = Comments().Lines.Find(Id);
	return Line ? *Line : FString();
}

TArray<FName> FRunScoring::PickTags(const FRunTagInput& In, const FRunScoreTuning& Tuning)
{
	TArray<FName> Tags;
	if (In.FailReason != ERunFailReason::None)
	{
		Tags.Add(FName(In.FailReason == ERunFailReason::BlownUp ? TEXT("UI_REVIEW_TAG_EXPLODED") : (In.FailReason == ERunFailReason::Captured ? TEXT("UI_REVIEW_TAG_ARRESTED") : TEXT("UI_REVIEW_TAG_LATE"))));
		return Tags;
	}
	if (In.SecondsLeft < Tuning.JustInTimeSeconds) { Tags.Add(FName(TEXT("UI_REVIEW_TAG_JUST_IN_TIME"))); }
	if (In.SecondsLeft >= Tuning.FastTimeFraction * In.TimerSec) { Tags.Add(FName(TEXT("UI_REVIEW_TAG_FAST"))); }
	// The pizza condition tags (time and condition only: no style, heat, civilian or kill tags).
	const float C = FMath::Clamp(In.PizzaCondition, 0.f, 1.f);
	if (C >= 0.999f) { Tags.Add(FName(TEXT("UI_REVIEW_TAG_CLEAN"))); Tags.Add(FName(TEXT("UI_REVIEW_TAG_PRISTINE"))); }
	else if (C >= Tuning.PristineCondition) { Tags.Add(FName(TEXT("UI_REVIEW_TAG_TOASTY"))); }
	else if (C >= Tuning.DingedCondition) { Tags.Add(FName(TEXT("UI_REVIEW_TAG_DENTED"))); }
	else
	{
		Tags.Add(FName(TEXT("UI_REVIEW_TAG_SOGGY")));
		if (C < Tuning.FoldedCondition) { Tags.Add(FName(TEXT("UI_REVIEW_TAG_FOLDED"))); }
	}
	if (Tags.Num() == 0) { Tags.Add(FName(TEXT("UI_REVIEW_TAG_PEPPERONI"))); }
	if (Tags.Num() > 3) { Tags.SetNum(3); }
	return Tags;
}

const TCHAR* FRunScoring::CustomerUiId(ECustomerType Customer)
{
	switch (Customer)
	{
	case ECustomerType::ClockWatcher: return TEXT("UI_CUSTTYPE_CLOCK");
	case ECustomerType::BigSpender: return TEXT("UI_CUSTTYPE_SPENDER");
	case ECustomerType::Critic: return TEXT("UI_CUSTTYPE_CRITIC");
	case ECustomerType::Cheapskate: return TEXT("UI_CUSTTYPE_CHEAP");
	case ECustomerType::HangryHordes: return TEXT("UI_CUSTTYPE_HORDES");
	case ECustomerType::SleepyHermit: return TEXT("UI_CUSTTYPE_HERMIT");
	default: return TEXT("");
	}
}

// ------------------------------------------------------------------------------------------------ driver profile

FDriverProfile& FDriverProfile::Get()
{
	static FDriverProfile Instance;
	return Instance;
}

void FDriverProfile::Reset()
{
	FProfileStore::ResetActive();
}

float FDriverProfile::GetRating() const
{
	return FProfileStore::Get().GetDriverRating();
}

TArray<int32> FDriverProfile::GetReviewStars() const
{
	TArray<int32> Out;
	const TArray<FReviewRecord>& Reviews = FProfileStore::Get().Reviews;
	for (int32 i = FMath::Max(0, Reviews.Num() - FMetaRules::RatingWindow); i < Reviews.Num(); ++i) { Out.Add(Reviews[i].Stars); }
	return Out;
}

void FDriverProfile::AddReview(int32 InStars)
{
	FReviewRecord R;
	R.Stars = InStars;
	FProfileStore::Get().AddReview(R);
}

int32 FDriverProfile::GetCheddar() const
{
	return FProfileStore::Get().Cheddar;
}

void FDriverProfile::AddCheddar(int32 Amount)
{
	UStarcrustSaveGame& P = FProfileStore::Get();
	P.Cheddar += Amount;
	P.TotalCheddarEarned += Amount;
}
