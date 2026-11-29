// T-059 (code task T-060), reworked in T-090 (code task T-091): shared rig for the score, star rating, review card and payout tests.
// Round 7 changed the rating: score = time left x 6 + pizza condition x 300, and nothing else (no style, heat, civilians or kills). The API contract of the new score, pools, tags and outcome is in
// Round7AHelpers.h (read it first). Design Doc: "Rating and reviews", HUD (timer); Story Bible: Recurring customer types; Script: REV_* pools (design/dialogue.csv).

#pragma once

#include "Misc/AutomationTest.h"
#include "TunnelTrack.h"
#include "TrafficTypes.h"
#include "TrafficObject.h"
#include "RunTypes.h"
#include "RunScoring.h"
#include "CrustBucketPawn.h"
#include "CrustBucketHUD.h"
#include "EnforcerComponent.h"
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
		 * A run with a bit of everything that still matters: a civilian ship rammed about 3 s in (it costs hull: condition under 1), a style event, delivered 0.3 s later.
		 * Needs the run started (Start()).
		 */
		const FTunnelRunOutcome& PlayStandardRun()
		{
			PlaceAt(ETrafficType::Civilian, 16000.f);
			W.Tick(4.f);
			P->StyleDrive->AddStyleCharge(30.f);
			W.Tick(0.3f);
			return Deliver();
		}
	};
}
using namespace RatingTest;
