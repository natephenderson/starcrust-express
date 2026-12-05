// T-162 (code task T-163): helpers and the CONTRACT for M4 world collision in the city. Tests: M4CollisionTests.cpp. Run: python tools/ci/run_tests.py Test.M4Collision
// Spec: design/design_doc.md "World collision" (the 10 rules), "City structure" > "The grid: avenues and alleys", Milestones M4.
// Written before the code exists. It COMPILES today (every new tunable is read by reflection, by name) and the tests fail until the Programmer implements the rules.
// Names are QA's: match them, or tell QA in a task note (never weaken a check).
//
// ===================================================== CONTRACT: tunables on ACrustBucketPawn (UPROPERTY EditAnywhere, category "World Collision")
//   The tests read the CDO (GetDefault) for the design numbers and set values on a deferred-spawned pawn (before BeginPlay) when a test needs a different one. Types are exact enough: float / bool / FVector.
//   NAME                         DEFAULT (design)        MEANING
//   WallGrazeMaxDeg              30                      angle between the velocity and the wall SURFACE: below this is a graze (rule 2). Tests accept a default in 25..35.
//   WallHeadOnMinDeg             70                      steeper than this is head-on. Default 65..75. Between the two is a hit.
//   WallGrazeSpeedLoss           0.125                   fraction of speed one graze episode costs ("about 10 to 15 percent"). Default 0.10..0.15.
//   WallHitSpeedLoss             e.g. 0.35               fraction of speed a hit costs. Must be > graze, < head-on.
//   WallHeadOnSpeedLoss          e.g. 0.60               the biggest speed loss.
//   WallHitHullDamage            e.g. 10                 hull lost by one hit (pizza condition is derived from the hull: PizzaCondition = 1 - HullDamageTaken / MaxHull, so hull cost IS pizza cost).
//   WallHeadOnHullDamage         e.g. 25                 hull lost by one head-on. Must be > hit and < MaxHull (a head-on never ends a run by itself).
//   WallGrazeMaxTotalPizzaCost   0.20                    fraction of MaxHull a graze may cost in total over a long slide (rule 10). Default <= 0.20.
//   WallCushionCm                400                     the repulsion band (rule 4). Default 300..500.
//   bWallCushionEnabled          true                    the expert option that switches the cushion off.
//   WallNoStickSec               1.0                     rule 3. Default 0.75..1.25.
//   AirspaceMinCm / AirspaceMaxCm  FVector               restricted airspace (rule 6): X and Y are the horizontal limits, AirspaceMaxCm.Z is the ceiling. The ground is a wall, so Min.Z is not used.
//                                                        Default (the city): contains the 1 km M4 block, ceiling at least 50 m above the tallest building and at most 3 km.
//   Speed loss is applied ONCE per episode at the contact (a graze is one episode however long it slides); the tests measure speed 0.5 s (graze) or 0.3 s (hit, head-on) after first contact, with
//   Accel set to ~0 so the ship cannot re-accelerate. The tests also use the existing tunables TurnRampSec / VelocityLagSec = 0 (Snappy), InvulnerabilitySec, MaxHull, TopSpeed, BoostSpeed.
// Collision geometry the tests use: AActor with a UBoxComponent root, profile BlockAll, 1 m thick, huge faces. The ship's sphere is swept along its movement (rule 1). The pawn must collide in ANY game world
//   (the tests use an empty world); a tunnel (ATunnelTrack) in the world with bClampOnlyInsideVolume = true must leave world collision to the pawn outside its volume.
// Angles are measured between the velocity and the wall SURFACE (0 = parallel, 90 = straight into the wall), as the Design Doc does.
//
// NOT AUTOMATED (Director to playtest): sparks, scrape sound, camera shake on a head-on, how a cushion feels, Enforcers responding at the airspace limit (rule 6), props and traffic (rule 8), the Warp ray test (rule 9: a
//   later task), the dark night sky (cosmetic). The cushion test only checks the band, the option and that a shallow approach never turns into a hit.
#pragma once

#include "Misc/AutomationTest.h"
#include "CrustBucketPawn.h"
#include "TunnelTrack.h"
#include "WorldTestHelpers.h"
#include "FlightTestHelpers.h"
#include "Components/BoxComponent.h"
#include "UObject/UnrealType.h"
#include "GameFramework/GameStateBase.h"

#define M4COLL_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define M4COLL_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, M4COLL_FLAGS)

namespace M4Coll
{
	// ------------------------------------------------------------------ tolerances (cm, seconds, fractions). The Programmer may tune one ONLY with a task note to QA.
	constexpr double kPenTolCm = 5.0;             // the ship centre may be this far inside radius + wall plane (swept contact is exact; this is float slack)
	constexpr double kContactGapCm = 15.0;        // gap below this counts as touching (a ship bounced off a wall may be nudged ~10 cm clear)
	constexpr double kStartGapCm = 4000.0;        // the ship starts this far from the wall (outside any cushion band)
	constexpr double kLossTol = 0.04;             // speed loss fraction vs the tunable
	constexpr double kGrazeLossLo = 0.08, kGrazeLossHi = 0.17;   // "about 10 to 15 percent"
	constexpr double kHullTol = 0.6;              // hull points vs the tunable
	constexpr double kGrazeAfterSec = 0.5, kHitAfterSec = 0.3;
	constexpr double kGrazeKeepAlong = 0.7;       // a graze keeps at least this share of the speed along the wall
	constexpr double kGrazeNormalMax = 0.15;      // and |normal speed| <= this share of speed (it slides, no bounce)
	constexpr double kBounceNormalMin = 0.05;     // hit / head-on: speed away from the wall at least this share of speed
	constexpr double kOneStarPizza = 0.20;        // rule 10: one star of five = 20 percent of the pizza condition
	constexpr double kNoStickSlackSec = 0.25;
	constexpr double kAirspaceOvershootCm = 20000.0;   // how far past the limit the push-back may let the ship drift (200 m at 110 m/s)
	constexpr double kTurnWithinSec = 4.0;        // the boundary push-back must turn the ship (outward speed <= 0) within this long of crossing the limit
	constexpr double kStraightTolCm = 5.0;        // a free ship flies this straight
	// T-168: the old 80-400 m range is rescaled by 80 + (h-80)*960/440, so the tallest ordinary building is about 778 m.
	constexpr double kOrdinaryMinCm = 8000.0, kOrdinaryMaxCm = 77818.0, kHeightTolCm = 100.0;
	constexpr double kHeightSpreadCm = 4000.0;    // standard deviation of ordinary building tops at least this (variety)
	constexpr int32  kHeightBuckets = 5;          // distinct 25 m height buckets at least
	constexpr double kCeilingAboveTallestCm = 5000.0, kCeilingMaxCm = 300000.0;

	// ------------------------------------------------------------------ reflection access to the new tunables (so this header compiles before the code exists)
	inline FProperty* FindProp(const UObject* O, const TCHAR* Name) { return O ? O->GetClass()->FindPropertyByName(FName(Name)) : nullptr; }

	inline bool GetNum(const UObject* O, const TCHAR* Name, double& Out)
	{
		FProperty* P = FindProp(O, Name);
		FNumericProperty* N = CastField<FNumericProperty>(P);
		if (!N) { return false; }
		const void* Ptr = P->ContainerPtrToValuePtr<void>(O);
		Out = N->IsFloatingPoint() ? N->GetFloatingPointPropertyValue(Ptr) : static_cast<double>(N->GetSignedIntPropertyValue(Ptr));
		return true;
	}
	inline bool SetNum(UObject* O, const TCHAR* Name, double V)
	{
		FProperty* P = FindProp(O, Name);
		FNumericProperty* N = CastField<FNumericProperty>(P);
		if (!N) { return false; }
		void* Ptr = P->ContainerPtrToValuePtr<void>(O);
		if (N->IsFloatingPoint()) { N->SetFloatingPointPropertyValue(Ptr, V); } else { N->SetIntPropertyValue(Ptr, static_cast<int64>(V)); }
		return true;
	}
	inline bool GetBool(const UObject* O, const TCHAR* Name, bool& Out)
	{
		FBoolProperty* B = CastField<FBoolProperty>(FindProp(O, Name));
		if (!B) { return false; }
		Out = B->GetPropertyValue(B->ContainerPtrToValuePtr<void>(O));
		return true;
	}
	inline bool SetBool(UObject* O, const TCHAR* Name, bool V)
	{
		FBoolProperty* B = CastField<FBoolProperty>(FindProp(O, Name));
		if (!B) { return false; }
		B->SetPropertyValue(B->ContainerPtrToValuePtr<void>(O), V);
		return true;
	}
	inline bool GetVec(const UObject* O, const TCHAR* Name, FVector& Out)
	{
		FStructProperty* S = CastField<FStructProperty>(FindProp(O, Name));
		if (!S || S->Struct != TBaseStructure<FVector>::Get()) { return false; }
		Out = *S->ContainerPtrToValuePtr<FVector>(O);
		return true;
	}
	inline bool SetVec(UObject* O, const TCHAR* Name, const FVector& V)
	{
		FStructProperty* S = CastField<FStructProperty>(FindProp(O, Name));
		if (!S || S->Struct != TBaseStructure<FVector>::Get()) { return false; }
		*S->ContainerPtrToValuePtr<FVector>(O) = V;
		return true;
	}

	/** The design numbers, read from the pawn class defaults. Load() adds one error per tunable that is missing. */
	struct FTune
	{
		double GrazeMaxDeg = 30.0, HeadOnMinDeg = 70.0, GrazeLoss = 0.125, HitLoss = 0.35, HeadOnLoss = 0.6;
		double HitHull = 10.0, HeadOnHull = 25.0, GrazeTotalCap = 0.2, CushionCm = 400.0, NoStickSec = 1.0;
		bool bCushion = true;
		FVector AirMin = FVector::ZeroVector, AirMax = FVector::ZeroVector;

		bool Load(FAutomationTestBase& T)
		{
			const UObject* D = GetDefault<ACrustBucketPawn>();
			bool Ok = true;
			auto Need = [&](const TCHAR* N, double& V) { if (!GetNum(D, N, V)) { T.AddError(FString::Printf(TEXT("Missing tunable ACrustBucketPawn::%s (see M4CollisionHelpers.h)"), N)); Ok = false; } };
			Need(TEXT("WallGrazeMaxDeg"), GrazeMaxDeg);
			Need(TEXT("WallHeadOnMinDeg"), HeadOnMinDeg);
			Need(TEXT("WallGrazeSpeedLoss"), GrazeLoss);
			Need(TEXT("WallHitSpeedLoss"), HitLoss);
			Need(TEXT("WallHeadOnSpeedLoss"), HeadOnLoss);
			Need(TEXT("WallHitHullDamage"), HitHull);
			Need(TEXT("WallHeadOnHullDamage"), HeadOnHull);
			Need(TEXT("WallGrazeMaxTotalPizzaCost"), GrazeTotalCap);
			Need(TEXT("WallCushionCm"), CushionCm);
			Need(TEXT("WallNoStickSec"), NoStickSec);
			if (!GetBool(D, TEXT("bWallCushionEnabled"), bCushion)) { T.AddError(TEXT("Missing tunable ACrustBucketPawn::bWallCushionEnabled")); Ok = false; }
			if (!GetVec(D, TEXT("AirspaceMinCm"), AirMin)) { T.AddError(TEXT("Missing tunable ACrustBucketPawn::AirspaceMinCm (FVector)")); Ok = false; }
			if (!GetVec(D, TEXT("AirspaceMaxCm"), AirMax)) { T.AddError(TEXT("Missing tunable ACrustBucketPawn::AirspaceMaxCm (FVector)")); Ok = false; }
			return Ok;
		}
	};

	// ------------------------------------------------------------------ rig: a transient game world with plane walls and one pawn
	struct FPawnOpts
	{
		TMap<FName, double> Nums;            // tunable overrides by name (reflection), applied before BeginPlay
		TMap<FName, FVector> Vecs;
		TMap<FName, bool> Bools;
		double Accel = -1.0;                 // >= 0: pawn Accel (use 1 so a speed loss is not re-accelerated)
		double MaxHull = -1.0;
		double Invuln = -1.0;
		bool bSnappy = true;                 // TurnRampSec = VelocityLagSec = 0
	};

	struct FRig
	{
		FQaTestWorld W;
		ACrustBucketPawn* Pawn = nullptr;
		struct FPlane { FVector Point, Normal; };
		TArray<FPlane> Planes;               // each wall's front face; Normal points to the ship's side
		TArray<FString> Missing;             // tunable overrides the pawn does not have

		bool Ready() const { return W.IsReady(); }

		/** A 1 m thick wall whose front face passes through Point and faces Normal. 8 km square, so it can not be flown round. */
		void AddWall(const FVector& Point, const FVector& NormalIn, double ThicknessCm = 100.0)
		{
			const FVector N = NormalIn.GetSafeNormal();
			AActor* A = W.World->SpawnActor<AActor>(AActor::StaticClass(), FTransform(FRotationMatrix::MakeFromX(N).ToQuat(), Point - N * (ThicknessCm * 0.5)));
			UBoxComponent* B = NewObject<UBoxComponent>(A, TEXT("Wall"));
			B->SetBoxExtent(FVector(ThicknessCm * 0.5, 400000.0, 400000.0));
			B->SetCollisionProfileName(TEXT("BlockAll"));
			A->SetRootComponent(B);
			B->RegisterComponent();
			A->SetActorTransform(FTransform(FRotationMatrix::MakeFromX(N).ToQuat(), Point - N * (ThicknessCm * 0.5)));
			Planes.Add({ Point, N });
		}

		void SpawnPawn(const FVector& Loc, const FVector& Heading, const FPawnOpts& O = FPawnOpts())
		{
			const FTransform Xf(Heading.GetSafeNormal().Rotation(), Loc);
			ACrustBucketPawn* P = W.World->SpawnActorDeferred<ACrustBucketPawn>(ACrustBucketPawn::StaticClass(), Xf, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
			if (!P) { return; }
			if (O.bSnappy) { P->TurnRampSec = 0.f; P->VelocityLagSec = 0.f; }
			if (O.Accel >= 0.0) { P->Accel = static_cast<float>(O.Accel); }
			if (O.MaxHull > 0.0) { P->MaxHull = static_cast<float>(O.MaxHull); }
			if (O.Invuln >= 0.0) { P->InvulnerabilitySec = static_cast<float>(O.Invuln); }
			for (const TPair<FName, double>& KV : O.Nums) { if (!SetNum(P, *KV.Key.ToString(), KV.Value)) { Missing.Add(KV.Key.ToString()); } }
			for (const TPair<FName, FVector>& KV : O.Vecs) { if (!SetVec(P, *KV.Key.ToString(), KV.Value)) { Missing.Add(KV.Key.ToString()); } }
			for (const TPair<FName, bool>& KV : O.Bools) { if (!SetBool(P, *KV.Key.ToString(), KV.Value)) { Missing.Add(KV.Key.ToString()); } }
			P->FinishSpawning(Xf);
			Pawn = P;
		}

		void Step(float Dt)
		{
			++GFrameCounter;
			W.World->Tick(LEVELTICK_All, Dt);
		}

		FVector Pos() const { return Pawn->GetActorLocation(); }
		FVector Vel() const { return Pawn->GetFlightModel().GetVelocity(); }
		double Speed() const { return Pawn->GetFlightModel().GetSpeed(); }
		double R() const { return Pawn->GetShipRadius(); }
		/** Smallest gap between the ship's sphere and any wall front face (negative = penetrating). */
		double MinGap() const
		{
			double G = 1.0e12;
			for (const FPlane& P : Planes) { G = FMath::Min(G, FVector::DotProduct(Pos() - P.Point, P.Normal) - R()); }
			return G;
		}
		/** Signed distance of the ship CENTRE to the wall plane (negative = behind the front face, i.e. through the wall). */
		double CentreSide(int32 PlaneIdx = 0) const { return FVector::DotProduct(Pos() - Planes[PlaneIdx].Point, Planes[PlaneIdx].Normal); }
	};

	/** Reports tunable overrides the pawn does not have; true when none. */
	inline bool NoMissing(FAutomationTestBase& T, const FRig& R)
	{
		for (const FString& M : R.Missing) { T.AddError(FString::Printf(TEXT("Missing tunable ACrustBucketPawn::%s (a test sets it; see M4CollisionHelpers.h)"), *M)); }
		return R.Missing.Num() == 0;
	}

	// ------------------------------------------------------------------ one approach to a single wall (wall through the origin, normal +X, along-wall +Y)
	struct FApproach
	{
		bool bOk = false;
		double PreSpeed = 0.0, PostSpeed = 0.0, HullLost = 0.0, Loss = 0.0;
		double PostNormal = 0.0, PostAlong = 0.0;    // velocity components after the measure time (normal: away from the wall is positive)
		double MinGap = 1.0e12, ContactT = -1.0;
		double AngleAfterDeg = 0.0;                  // angle between the velocity and the wall surface at the end
		bool bBlownUp = false;
		double MinCentreSide = 1.0e12;
	};

	/** Flies a cruising ship at the wall at ThetaDeg (angle to the surface) and measures the outcome AfterSec after first contact. Normal defaults to +X; Heading is built in the wall frame. */
	inline FApproach FlyAt(FAutomationTestBase& T, double ThetaDeg, double AfterSec, const FVector& Normal = FVector::XAxisVector, const FVector& Along = FVector::YAxisVector,
		const FPawnOpts* OptsIn = nullptr, double StartGapCm = kStartGapCm, float Dt = 1.f / 60.f)
	{
		FApproach A;
		FRig Rig;
		if (!T.TestTrue(TEXT("Test world"), Rig.Ready())) { return A; }
		Rig.AddWall(FVector::ZeroVector, Normal);
		FPawnOpts O = OptsIn ? *OptsIn : FPawnOpts();
		if (O.Accel < 0.0) { O.Accel = 1.0; }
		const double Th = FMath::DegreesToRadians(ThetaDeg);
		const FVector H = (Along * FMath::Cos(Th) - Normal * FMath::Sin(Th)).GetSafeNormal();
		const double Radius = GetDefault<ACrustBucketPawn>()->GetShipRadius();
		const double D = (Radius + StartGapCm) / FMath::Max(FMath::Sin(Th), 1.0e-3);
		Rig.SpawnPawn(-H * D, H, O);
		if (!T.TestNotNull(TEXT("Pawn"), Rig.Pawn) || !NoMissing(T, Rig)) { return A; }
		Rig.Pawn->SetDebugInput(FlightTest::MakeInput());
		for (int32 i = 0; i < 3; ++i) { Rig.Step(Dt); }
		A.PreSpeed = Rig.Speed();
		double T0 = 3.0 * Dt, Tn = T0;
		const double Limit = 30.0;
		while (Tn < Limit)
		{
			Rig.Step(Dt);
			Tn += Dt;
			A.MinGap = FMath::Min(A.MinGap, Rig.MinGap());
			A.MinCentreSide = FMath::Min(A.MinCentreSide, Rig.CentreSide());
			if (A.ContactT < 0.0 && (Rig.MinGap() <= kContactGapCm || Rig.Speed() < A.PreSpeed * 0.995 || Rig.Pawn->GetHullDamageTaken() > 0.f)) { A.ContactT = Tn; }
			if (A.ContactT >= 0.0 && Tn >= A.ContactT + AfterSec) { break; }
		}
		if (A.ContactT < 0.0) { T.AddError(FString::Printf(TEXT("The ship never reached the wall at %.1f degrees (test setup)"), ThetaDeg)); return A; }
		A.bOk = true;
		const FVector V = Rig.Vel();
		A.PostSpeed = Rig.Speed();
		A.HullLost = Rig.Pawn->GetHullDamageTaken();
		A.Loss = A.PreSpeed > 1.0 ? 1.0 - A.PostSpeed / A.PreSpeed : 0.0;
		A.PostNormal = FVector::DotProduct(V, Normal);
		A.PostAlong = FVector::DotProduct(V, Along);
		const double S = FMath::Max(V.Size(), 1.0);
		A.AngleAfterDeg = FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(FMath::Abs(A.PostNormal) / S, 0.0, 1.0)));
		A.bBlownUp = Rig.Pawn->IsBlownUp();
		return A;
	}

	/** Longest run of consecutive frames (as seconds) the ship's gap stays below kContactGapCm. */
	struct FStick { double LongestContactSec = 0.0, EndGap = 0.0, MaxPenCm = 0.0; bool bOk = false; };
}
