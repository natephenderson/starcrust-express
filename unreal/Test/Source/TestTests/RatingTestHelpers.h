// T-059 (code task T-060): shared rig and API contract for the score, star rating, review card and payout tests.
// Written before the code exists, so these files do not compile until the Programmer adds the API below. Names are QA's: match them, or tell QA in a
// task note (never weaken a check). Design Doc: "Rating and reviews", "Hull and fail states", HUD (timer); Story Bible: Recurring customer types;
// Script: REV_* pools (design/dialogue.csv) and UI_REVIEW_* / UI_HUD_TIMER* / UI_CUSTTYPE_* (design/ui_text.csv).
//
// ===================================================== API (module Test)
// NEW FILE RunScoring.h   (all TEST_API; no UObject needed)
//   enum class ECustomerType   : uint8 { None, ClockWatcher, BigSpender, Critic, Cheapskate, HangryHordes, SleepyHermit };   // None = no quirk (default)
//   enum class ETunnelDifficulty : uint8 { Easy, Medium, Hard };
//   struct FRunScoreTuning {                       // every value of the design doc, defaults = the doc
//       float PointsPerSecond = 10;  float PointsPerStyle = 1;  float PointsPerHull = 1;  float PointsPerHeatStar = 50;  float PointsPerCivilian = 25;
//       float CheapskateThresholdScale = 1.2f;     // Cheapskate: every star threshold x1.2
//       float HermitExtraSeconds = 10;             // Sleepy Hermit: extra seconds on the tunnel timer
//       float FastTimeFraction = 0.5f;             // tag Fast: seconds left >= this x the run's timer
//       float JustInTimeSeconds = 5;               // tag Just in time: seconds left < this
//       float StylishStyle = 100;                  // tag Stylish: style earned >= this (one full meter)
//   };
//   struct FRunScoreInput { float SecondsLeft = 0; float StyleEarned = 0; float HullLeft = 0; int32 HeatStars = 0; int32 CiviliansHit = 0; ECustomerType Customer = None; };
//   struct FRunScoreTerms {                        // the review card reads these. Time, Style, Hull ADD; Heat, Civilians are SUBTRACTED and stored as positive numbers.
//       float Time = 0, Style = 0, Hull = 0, Heat = 0, Civilians = 0, Total = 0;   // each AFTER the customer quirk; Total = Time + Style + Hull - Heat - Civilians
//   };
//   struct FRunPay { int32 Fare = 0; int32 Tip = 0; float Multiplier = 1; int32 Total = 0; };   // Total = RoundToInt((Fare + Tip) * Multiplier)
//   struct FRunTagInput { ERunFailReason FailReason = None; bool bDelivered = false; float SecondsLeft = 0; float TimerSec = 0; float StyleEarned = 0;
//                         float HullLeft = 0; float MaxHull = 100; int32 HeatPeakStars = 0; int32 CiviliansHit = 0; };
//   struct FRunScoring {                           // pure, static
//       static FRunScoreTerms ComputeScore(const FRunScoreInput&, const FRunScoreTuning& = FRunScoreTuning());
//       // Thresholds = the SCORES needed for 2, 3, 4 and 5 stars (4 entries, ascending). Stars = 1 + how many thresholds the score reaches (score >= threshold earns it).
//       // Cheapskate multiplies every threshold by CheapskateThresholdScale. Big Spender: with StyleEarned <= 0 the result is capped at 3 stars (Story Bible).
//       static int32 ComputeStars(float Score, const TArray<float>& Thresholds, ECustomerType, float StyleEarned, const FRunScoreTuning& = FRunScoreTuning());
//       static float RatingMultiplier(float Rating);       // 0.6 + 0.2 x (Rating - 1)
//       static float TipShare(int32 Stars);                // 5 -> 1.0, 4 -> 0.6, 3 -> 0.3, 2 -> 0.1, 1 -> 0 (out of range clamps to 1..5)
//       static int32 FareFor(ETunnelDifficulty);           // Easy 100, Medium 200, Hard 400
//       static FRunPay ComputePay(int32 Fare, int32 Stars, float Rating);   // Tip = RoundToInt(Fare x TipShare(Stars)); Multiplier = RatingMultiplier(Rating)
//       // Comment ids (FName "REV_...") the card may pick from. Delivered (FailReason None): the customer type's pool for the star band (LO = 1 to 2 stars, MID = 3,
//       // HI = 4 to 5) REV_<CLK|SPN|CRT|CHP|HRD|HRM>_<LO|MID|HI>_*, and for ECustomerType::None the generic REV_GEN<stars>_*. Fails: the type's REV_<TYPE>_FAIL_010 (blown up) /
//       // _020 (captured) / _030 (out of time), and for None the generic REV_FAILBOOM_* / REV_FAILCAP_* / REV_FAILTIME_*. Never empty.
//       static TArray<FName> GetCommentPool(ECustomerType, int32 Stars, ERunFailReason FailReason);
//       static FString GetCommentText(FName Id);           // the Line column of design/dialogue.csv; empty when unknown
//       // Tags: FNames "UI_REVIEW_TAG_*", 1 to 3, no duplicates. A fail gets exactly one: BlownUp EXPLODED, Captured ARRESTED, OutOfTime LATE. A delivery gets every one that holds:
//       //   JUST_IN_TIME (SecondsLeft < JustInTimeSeconds), FAST (SecondsLeft >= FastTimeFraction x TimerSec), STYLISH (StyleEarned >= StylishStyle), NO_FLAIR (StyleEarned <= 0),
//       //   RECKLESS (CiviliansHit >= 1 or HeatPeakStars >= 2), CLEAN (CiviliansHit == 0 and HeatPeakStars == 0 and HullLeft >= MaxHull).
//       //   Those pairs exclude each other, so at most 3 hold. If none holds: UI_REVIEW_TAG_PEPPERONI.
//       static TArray<FName> PickTags(const FRunTagInput&, const FRunScoreTuning& = FRunScoreTuning());
//   };
//   // The driver rating and the Cheddar total. Chosen design: a process-wide session singleton (no save game yet; the Profile / save task can persist it later).
//   class TEST_API FDriverProfile {
//       static FDriverProfile& Get();
//       void Reset();                              // 5 placeholder 3-star reviews, 0 Cheddar
//       float GetRating() const;                   // average of the stored stars (the last 20)
//       const TArray<int32>& GetReviewStars() const;   // oldest first, at most 20
//       void AddReview(int32 Stars);               // clamps to 1..5, drops the oldest beyond 20
//       int32 GetCheddar() const;   void AddCheddar(int32 Amount);
//   };
//
// CHANGED RunTypes.h  FTunnelRunOutcome gets (all zero / empty / None by default; the existing fields stay):
//   ECustomerType CustomerType;
//   float StyleEarned;  int32 CiviliansHit;  int32 HeatPeakStars;       // run totals at the end (HeatPeakStars = floor(HeatPeak))
//   float ScoreTime, ScoreStyle, ScoreHull, ScoreHeat, ScoreCivilians, Score;   // = FRunScoreTerms of the run (0 on a fail)
//   int32 Fare, Tip;  float PayMultiplier;  float RatingBefore, RatingAfter;    // Payout (existing) = the paid total; 0 and Fare = Tip = 0 on a fail
//   FName CommentId;  FString CommentText;  TArray<FName> Tags;                // the review card
//   Stars (existing): from the score on a delivery (1..5), 1 on a fail.
//
// CHANGED ATunnelTrack:
//   ECustomerType CustomerType = None;            // UPROPERTY(EditAnywhere), public; read when StartRun / RestartRun begins a run
//   ETunnelDifficulty Difficulty = Easy;          // UPROPERTY(EditAnywhere), public
//   TArray<float> StarThresholds;                 // UPROPERTY(EditAnywhere), the 4 scores for 2..5 stars (default of the Programmer's choice; tests set it)
//   FRunScoreTuning ScoreTuning;                  // public member (not UPROPERTY needed); read live
//   float LowTimeWarnSec = 10;                    // UPROPERTY(EditAnywhere): the HUD low-time warning shows at or under this many seconds left
//   UDeliveryOrder* StartRun();                   // NEW overload: fare = FareFor(Difficulty). StartRun(int32 Fare) stays and uses that fare. The order's timer is
//                                                 // par + grace, plus HermitExtraSeconds when the customer is the Sleepy Hermit.
//   void ContinueRun();                           // after a delivery: for now the same as RestartRun(). Does nothing before the run ended or after a fail.
//   Run end (NotifyRingCrossed, or FailRun): fills the outcome (above), then ONCE per run: FDriverProfile::AddReview(Stars) and AddCheddar(Payout).
//   PAY USES THE RATING BEFORE THIS REVIEW (chosen: the tip already rewards this run's stars, so the multiplier rewards the history). RatingBefore is that rating,
//   RatingAfter the rating once the review was added. A second NotifyRingCrossed or a later FailRun changes nothing; RestartRun adds no review.
//   RestartRun also resets the run's score terms: style earned 0, civilians hit 0, the heat peak (UHeatComponent::ResetForRetry already), the outcome.
//
// CHANGED UStyleDriveComponent:   float GetStyleEarned() const;   // total charged this run (not the meter). AddStyleCharge counts (the amount actually added after the
//                                                                 // clamp); firing an ability does not lower it. ResetForRetry sets it to 0.
//
// CHANGED ACrustBucketPawn (counting, no new API): a civilian or cargo ship hit (the traffic collision event with bCivilianHit) or destroyed by the laser counts 1 civilian hit
//   for the run. Debris, asteroids and Enforcers do not. One per overlap episode (as the collision event already is). The outcome reports it.
//
// CHANGED ACrustBucketPawn input: after a DELIVERY, Enter or Gamepad_FaceButton_Bottom (A) calls ATunnelTrack::ContinueRun() on the tunnel in the pawn's world. At any
//   other time (mid-run, after a fail) these keys do nothing new. R and Gamepad_Special_Left (Back) keep calling RestartRun (already tested by Test.Retry.*).
//
// CHANGED FCrustBucketHudData (filled by UpdateHudData(Pawn, Zone); the tunnel is the one in the pawn's world; the M1 order fields stay as they are):
//   bool    bTunnelTimerActive = false;   // a run was started (StartRun) and not yet restarted away; stays true after the run ended (frozen)
//   float   TunnelTimerSec = 0;           // the order's remaining seconds, never below 0; frozen at the end
//   bool    bTunnelTimerLow = false;      // TunnelTimerSec <= track LowTimeWarnSec while the run is going (false once the run ended)
//   FString TunnelTimerLabel;             // GetUIText("UI_HUD_TIMER") while active
//   FString TunnelTimerLowText;           // GetUIText("UI_HUD_TIMER_LOW") while bTunnelTimerLow, else empty
//   bool    bReviewShown = false;         // the run ended (delivered or failed) and the outcome is final; false again after a restart
//   int32   ReviewStars = 0;  float ReviewScore = 0;  int32 ReviewPayout = 0;      // the outcome's Stars, Score, Payout
//   FString ReviewCustomerName;           // GetUIText of UI_CUSTTYPE_CLOCK / _SPENDER / _CRITIC / _CHEAP / _HORDES / _HERMIT; empty for None
//   FString ReviewComment;                // the outcome's CommentText
//   TArray<FString> ReviewTags;           // GetUIText of each outcome tag, same order
//   FString ReviewContinueText;           // GetUIText("UI_REVIEW_CONTINUE") after a delivery, empty otherwise (a fail shows the Retry text it already has)
//
// NOT AUTOMATED (Director to playtest): the look of the card, the star animation, the count-up of fare and tip, music stings, whether the thresholds and the
//   10 / 1 / 1 / 50 / 25 weights feel fair, how the Cheapskate cheer reads, comment variety, whether 20 reviews is the right window, the Garage / Route map after Continue.

#pragma once

#include "Misc/AutomationTest.h"
#include "TunnelTrack.h"
#include "TrafficTypes.h"
#include "TrafficObject.h"
#include "RunTypes.h"
#include "RunScoring.h"
#include "CrustBucketPawn.h"
#include "CrustBucketHUD.h"
#include "HeatComponent.h"
#include "StyleDriveComponent.h"
#include "DeliveryOrder.h"
#include "PlayerWorldHelpers.h"
#include "FlightTestHelpers.h"

#define RATING_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define RATING_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, RATING_FLAGS)

namespace RatingTest
{
	constexpr float Frame = 1.f / 60.f;

	inline FString Ui(const TCHAR* Id) { return ACrustBucketHUD::GetUIText(Id); }

	inline const TCHAR* CustomerUiId(ECustomerType C)
	{
		switch (C)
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

	inline const TCHAR* CustomerName(ECustomerType C)
	{
		switch (C)
		{
		case ECustomerType::None: return TEXT("None");
		case ECustomerType::ClockWatcher: return TEXT("ClockWatcher");
		case ECustomerType::BigSpender: return TEXT("BigSpender");
		case ECustomerType::Critic: return TEXT("Critic");
		case ECustomerType::Cheapskate: return TEXT("Cheapskate");
		case ECustomerType::HangryHordes: return TEXT("HangryHordes");
		default: return TEXT("SleepyHermit");
		}
	}

	inline TArray<ECustomerType> AllCustomers()
	{
		return { ECustomerType::None, ECustomerType::ClockWatcher, ECustomerType::BigSpender, ECustomerType::Critic,
			ECustomerType::Cheapskate, ECustomerType::HangryHordes, ECustomerType::SleepyHermit };
	}

	inline bool SameSet(const TArray<FName>& A, const TArray<FName>& B)
	{
		if (A.Num() != B.Num()) { return false; }
		for (const FName& N : A) { if (!B.Contains(N)) { return false; } }
		return true;
	}

	inline FString Join(const TArray<FName>& A)
	{
		FString S;
		for (const FName& N : A) { S += N.ToString() + TEXT(" "); }
		return S;
	}

	/** Every id in the pool starts with Prefix and the pool is not empty. */
	inline bool PoolIs(const TArray<FName>& Pool, const FString& Prefix)
	{
		if (Pool.Num() == 0) { return false; }
		for (const FName& N : Pool) { if (!N.ToString().StartsWith(Prefix)) { return false; } }
		return true;
	}

	/**
	 * A straight 1.2 km tunnel along +X (timer about 37 s at cruise), a player world with the ship possessed and at the start, hands off,
	 * the driver profile reset, star thresholds 100 / 200 / 300 / 400. The run is NOT started: call Start().
	 */
	struct FRunRig
	{
		FQaPlayerWorld W;
		ATunnelTrack* T = nullptr;
		ACrustBucketPawn* P = nullptr;

		explicit FRunRig(ECustomerType Customer = ECustomerType::None, float LengthCm = 120000.f, ETunnelDifficulty Diff = ETunnelDifficulty::Easy)
		{
			FDriverProfile::Get().Reset();
			if (!W.IsReady() || !W.PC) { return; }
			T = W.Spawn<ATunnelTrack>();
			if (!T) { return; }
			T->CustomerType = Customer;
			T->Difficulty = Diff;
			T->StarThresholds = { 100.f, 200.f, 300.f, 400.f };
			TArray<FVector> Pts;
			for (int32 i = 0; i <= 10; ++i) { Pts.Add(FVector(LengthCm / 10.f * i, 0, 0)); }
			T->BuildFromPoints(Pts, 6000.f);
			P = W.SpawnAndPossess<ACrustBucketPawn>();
			if (!P) { return; }
			const FTransform S = T->GetStartTransform();
			P->SetActorLocationAndRotation(S.GetLocation(), S.Rotator());
			FlightTest::Fly(P);
		}

		bool Valid() const { return T && P && W.IsReady(); }

		UDeliveryOrder* Start() { return T->StartRun(); }

		/** A traffic object at a distance along the tunnel (it stays there). */
		ATrafficObject* PlaceAt(ETrafficType Type, float DistanceCm, ETunnelLane Lane = ETunnelLane::Centre)
		{
			ATrafficObject* O = W.Spawn<ATrafficObject>();
			if (O) { O->InitOnTrack(T, Type, Lane, DistanceCm, 0.f); }
			return O;
		}

		/** The ship flew through the drop ring. */
		const FTunnelRunOutcome& Deliver()
		{
			T->NotifyRingCrossed();
			return T->GetRunOutcome();
		}

		/**
		 * A run with a bit of everything: a civilian ship rammed (about 3 s in: 1 civilian hit, hull 80), heat set to 2 stars, a full style meter fired (Blink) and 30 more
		 * charged (earned 130, meter 30), then delivered 0.3 s later. Needs the run started (Start()).
		 */
		const FTunnelRunOutcome& PlayStandardRun()
		{
			PlaceAt(ETrafficType::Civilian, 16000.f);
			W.Tick(4.f);
			P->HeatComp->SetHeat(2.f);
			P->StyleDrive->AddStyleCharge(100.f);
			P->StyleDrive->FireSelectedAbility();
			P->StyleDrive->AddStyleCharge(30.f);
			W.Tick(0.3f);
			return Deliver();
		}
	};
}
using namespace RatingTest;
