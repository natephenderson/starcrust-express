// T-162 (code task T-163): world collision in the M4 city. Contract, tolerances and tunable names: M4CollisionHelpers.h. Run: python tools/ci/run_tests.py Test.M4Collision
// Behaviour tests in a transient game world (a pawn, plane walls, optionally a tunnel), ticked with World->Tick. Design numbers are read from the pawn's tunables, never hard-coded.
// Design Doc rule -> test group:  1 sweep -> Sweep.*   2 graze / hit / head-on -> Outcome.*   2 "nothing ends a run" -> NoDeath.*   3 no-stick -> NoStick.*   4 cushion -> Cushion.*
//   6 boundary and ceiling -> Airspace.*   7 tunnels -> Tunnel.*   10 fairness -> Fairness.*   (T-163 criteria) building heights -> City.*   5 simple collision is already covered by Test.M4City.Collision.*
//   Rules 8 (props and traffic) and 9 (Warp ray test) are not part of this task.

#include "M4CollisionHelpers.h"
#include "M3ArtHelpers.h"
#include "M4CityHelpers.h"

using namespace M4Coll;

namespace
{
	FVector AlongOf(const FVector& N) { return FVector::CrossProduct(N, FVector::ZAxisVector).GetSafeNormal(); }
}

// ===================================================================== tunables

M4COLL_TEST(FM4CollTunables, "Test.M4Collision.Tunables.ExistWithTheDesignNumbers")
bool FM4CollTunables::RunTest(const FString&)
{
	FTune T;
	if (!T.Load(*this)) { return false; }
	TestTrue(FString::Printf(TEXT("Graze limit about 30 degrees (%.1f)"), T.GrazeMaxDeg), T.GrazeMaxDeg >= 25.0 && T.GrazeMaxDeg <= 35.0);
	TestTrue(FString::Printf(TEXT("Head-on limit about 70 degrees (%.1f)"), T.HeadOnMinDeg), T.HeadOnMinDeg >= 65.0 && T.HeadOnMinDeg <= 75.0);
	TestTrue(TEXT("Graze limit is below head-on limit"), T.GrazeMaxDeg < T.HeadOnMinDeg);
	TestTrue(FString::Printf(TEXT("Graze speed loss about 10 to 15 percent (%.3f)"), T.GrazeLoss), T.GrazeLoss >= 0.10 - 1e-6 && T.GrazeLoss <= 0.15 + 1e-6);
	TestTrue(TEXT("Hit loses more speed than a graze"), T.HitLoss > T.GrazeLoss);
	TestTrue(TEXT("Head-on loses the most speed"), T.HeadOnLoss > T.HitLoss && T.HeadOnLoss < 1.0);
	TestTrue(TEXT("Hit costs hull"), T.HitHull > 0.0);
	TestTrue(TEXT("Head-on costs more hull than a hit"), T.HeadOnHull > T.HitHull);
	const double MaxHull = GetDefault<ACrustBucketPawn>()->MaxHull;
	TestTrue(FString::Printf(TEXT("A head-on never ends a run by itself: %.1f < max hull %.1f"), T.HeadOnHull, MaxHull), T.HeadOnHull < MaxHull);
	TestTrue(FString::Printf(TEXT("Graze total cap at most one star (%.3f)"), T.GrazeTotalCap), T.GrazeTotalCap > 0.0 && T.GrazeTotalCap <= kOneStarPizza + 1e-6);
	TestTrue(FString::Printf(TEXT("Cushion band 3 to 5 m (%.0f cm)"), T.CushionCm), T.CushionCm >= 300.0 && T.CushionCm <= 500.0);
	TestTrue(TEXT("Cushion is on by default"), T.bCushion);
	TestTrue(FString::Printf(TEXT("No-stick time about 1 s (%.2f)"), T.NoStickSec), T.NoStickSec >= 0.75 && T.NoStickSec <= 1.25);
	return true;
}

// ===================================================================== rule 1: sweep

namespace
{
	// A ship at boost flies at a 1 m wall from far away. It must never get its centre behind the front face. Dts may be a cycle (jitter).
	void SweepOne(FAutomationTestBase& T, double ThetaDeg, const TArray<float>& DtCycle, const FString& Label)
	{
		FRig Rig;
		if (!T.TestTrue(TEXT("Test world"), Rig.Ready())) { return; }
		Rig.AddWall(FVector::ZeroVector, FVector::XAxisVector, 100.0);
		const double Th = FMath::DegreesToRadians(ThetaDeg);
		const FVector H = (FVector::YAxisVector * FMath::Cos(Th) - FVector::XAxisVector * FMath::Sin(Th)).GetSafeNormal();
		const double Radius = GetDefault<ACrustBucketPawn>()->GetShipRadius();
		const double D = (Radius + 25000.0) / FMath::Max(FMath::Sin(Th), 1.0e-3);   // 250 m: the boost is up to speed on arrival and still lasts (the meter holds about 8 s)
		Rig.SpawnPawn(-H * D, H);
		if (!T.TestNotNull(TEXT("Pawn"), Rig.Pawn)) { return; }
		Rig.Pawn->SetDebugInput(FlightTest::MakeInput(true));
		const double Boost = Rig.Pawn->BoostSpeed;
		double MaxSpeed = 0.0, MinSide = 1.0e12, MinGap = 1.0e12, Tn = 0.0;
		bool bTouched = false;
		for (int32 i = 0; Tn < 12.0; ++i)
		{
			const float Dt = DtCycle[i % DtCycle.Num()];
			Rig.Step(Dt);
			Tn += Dt;
			MinSide = FMath::Min(MinSide, Rig.CentreSide());
			MinGap = FMath::Min(MinGap, Rig.MinGap());
			if (!bTouched) { MaxSpeed = FMath::Max(MaxSpeed, Rig.Speed()); }
			if (Rig.MinGap() <= kContactGapCm || Rig.Pawn->GetHullDamageTaken() > 0.f) { bTouched = true; }
		}
		T.TestTrue(FString::Printf(TEXT("%s: the ship reached the wall at boost speed (%.0f of %.0f cm/s)"), *Label, MaxSpeed, Boost), bTouched && MaxSpeed >= 0.95 * Boost);
		T.TestTrue(FString::Printf(TEXT("%s: the ship centre never passed the wall face (closest %.1f cm)"), *Label, MinSide), MinSide > 0.0);
		T.TestTrue(FString::Printf(TEXT("%s: the ship sphere never sank into the wall (gap %.1f cm)"), *Label, MinGap), MinGap >= -kPenTolCm);
	}
}

M4COLL_TEST(FM4CollSweepDts, "Test.M4Collision.Sweep.NoTunnellingAtBoostAcrossFrameTimes")
bool FM4CollSweepDts::RunTest(const FString&)
{
	const float Dts[] = { 1.f / 144.f, 1.f / 60.f, 1.f / 30.f, 1.f / 20.f, 1.f / 10.f };
	for (const float Dt : Dts)
	{
		for (const double Theta : { 90.0, 60.0, 30.0, 20.0 })
		{
			SweepOne(*this, Theta, { Dt }, FString::Printf(TEXT("dt 1/%.0f, %.0f deg"), 1.f / Dt, Theta));
		}
	}
	return true;
}

M4COLL_TEST(FM4CollSweepJitter, "Test.M4Collision.Sweep.NoTunnellingWithJitteryFrameTimes")
bool FM4CollSweepJitter::RunTest(const FString&)
{
	// A hitch frame (1/8 s: the ship moves 20 m, twenty times the wall) among normal ones.
	const TArray<float> Cycle = { 1.f / 144.f, 1.f / 30.f, 1.f / 60.f, 0.125f, 1.f / 45.f, 1.f / 90.f };
	SweepOne(*this, 90.0, Cycle, TEXT("jitter, 90 deg"));
	SweepOne(*this, 45.0, Cycle, TEXT("jitter, 45 deg"));
	SweepOne(*this, 15.0, Cycle, TEXT("jitter, 15 deg"));
	return true;
}

M4COLL_TEST(FM4CollSweepTilted, "Test.M4Collision.Sweep.NoTunnellingThroughATiltedThinWall")
bool FM4CollSweepTilted::RunTest(const FString&)
{
	// A wall that is not axis aligned (rotated 35 degrees about Z and tipped 20 degrees), 1/30 s frames, boost.
	FRig Rig;
	if (!TestTrue(TEXT("Test world"), Rig.Ready())) { return false; }
	const FVector N = FRotator(20.0, 35.0, 0.0).RotateVector(FVector::XAxisVector).GetSafeNormal();
	Rig.AddWall(FVector::ZeroVector, N, 100.0);
	const FVector H = (-N + AlongOf(N) * 0.5).GetSafeNormal();
	Rig.SpawnPawn(-H * 40000.0, H);
	if (!TestNotNull(TEXT("Pawn"), Rig.Pawn)) { return false; }
	Rig.Pawn->SetDebugInput(FlightTest::MakeInput(true));
	double MinSide = 1.0e12;
	for (int32 i = 0; i < 12 * 30; ++i) { Rig.Step(1.f / 30.f); MinSide = FMath::Min(MinSide, Rig.CentreSide()); }
	TestTrue(FString::Printf(TEXT("The ship never passed the tilted wall (closest %.1f cm)"), MinSide), MinSide > 0.0);
	return true;
}

// ===================================================================== rule 2: three outcomes by angle

namespace
{
	void CheckGraze(FAutomationTestBase& T, const FTune& Tune, double Theta, const FApproach& A)
	{
		const FString L = FString::Printf(TEXT("Graze at %.1f deg"), Theta);
		if (!A.bOk) { return; }
		T.TestTrue(FString::Printf(TEXT("%s: stayed outside the wall (gap %.1f cm)"), *L, A.MinGap), A.MinGap >= -kPenTolCm);
		T.TestTrue(FString::Printf(TEXT("%s: speed loss %.3f is about 10 to 15 percent"), *L, A.Loss), A.Loss >= kGrazeLossLo && A.Loss <= kGrazeLossHi);
		T.TestTrue(FString::Printf(TEXT("%s: speed loss %.3f matches the tunable %.3f"), *L, A.Loss, Tune.GrazeLoss), FMath::Abs(A.Loss - Tune.GrazeLoss) <= kLossTol);
		T.TestTrue(FString::Printf(TEXT("%s: keeps moving along the wall (%.0f of %.0f cm/s)"), *L, A.PostAlong, A.PreSpeed), A.PostAlong >= kGrazeKeepAlong * A.PreSpeed);
		T.TestTrue(FString::Printf(TEXT("%s: slides, no bounce (normal speed %.0f cm/s)"), *L, A.PostNormal), FMath::Abs(A.PostNormal) <= kGrazeNormalMax * A.PreSpeed);
		T.TestTrue(FString::Printf(TEXT("%s: costs far less hull than a hit (%.2f of %.1f)"), *L, A.HullLost, Tune.HitHull), A.HullLost < Tune.HitHull * 0.5);
		T.TestFalse(FString::Printf(TEXT("%s: does not end the run"), *L), A.bBlownUp);
	}

	void CheckBounce(FAutomationTestBase& T, const TCHAR* Kind, double Theta, const FApproach& A, double Loss, double Hull)
	{
		const FString L = FString::Printf(TEXT("%s at %.1f deg"), Kind, Theta);
		if (!A.bOk) { return; }
		T.TestTrue(FString::Printf(TEXT("%s: stayed outside the wall (gap %.1f cm)"), *L, A.MinGap), A.MinGap >= -kPenTolCm);
		T.TestTrue(FString::Printf(TEXT("%s: bounces away from the wall (normal speed %.0f cm/s)"), *L, A.PostNormal), A.PostNormal >= kBounceNormalMin * A.PostSpeed && A.PostNormal > 0.0);
		T.TestTrue(FString::Printf(TEXT("%s: speed loss %.3f matches the tunable %.3f"), *L, A.Loss, Loss), FMath::Abs(A.Loss - Loss) <= kLossTol);
		T.TestTrue(FString::Printf(TEXT("%s: hull cost %.2f matches the tunable %.2f"), *L, A.HullLost, Hull), FMath::Abs(A.HullLost - Hull) <= kHullTol);
		T.TestFalse(FString::Printf(TEXT("%s: does not end the run"), *L), A.bBlownUp);
	}
}

M4COLL_TEST(FM4CollGraze, "Test.M4Collision.Outcome.GrazeSlidesAlongTheWallAndLosesAboutTwelvePercent")
bool FM4CollGraze::RunTest(const FString&)
{
	FTune T;
	if (!T.Load(*this)) { return false; }
	for (const double Th : { T.GrazeMaxDeg * 0.3, T.GrazeMaxDeg * 0.6, T.GrazeMaxDeg - 4.0 })
	{
		CheckGraze(*this, T, Th, FlyAt(*this, Th, kGrazeAfterSec));
	}
	return true;
}

M4COLL_TEST(FM4CollGrazeAnyWall, "Test.M4Collision.Outcome.GrazeWorksOnAWallFacingAnyDirection")
bool FM4CollGrazeAnyWall::RunTest(const FString&)
{
	FTune T;
	if (!T.Load(*this)) { return false; }
	const double Th = T.GrazeMaxDeg * 0.5;
	for (const FVector N : { FVector(-1, 0, 0), FVector(0, 1, 0), FVector(0, -1, 0), FVector(1, 1, 0) })
	{
		const FVector Nn = N.GetSafeNormal();
		CheckGraze(*this, T, Th, FlyAt(*this, Th, kGrazeAfterSec, Nn, AlongOf(Nn)));
	}
	return true;
}

M4COLL_TEST(FM4CollGround, "Test.M4Collision.Outcome.TheGroundIsJustAnotherWallToGraze")
bool FM4CollGround::RunTest(const FString&)
{
	FTune T;
	if (!T.Load(*this)) { return false; }
	const double Th = T.GrazeMaxDeg * 0.4;
	CheckGraze(*this, T, Th, FlyAt(*this, Th, kGrazeAfterSec, FVector::ZAxisVector, FVector::XAxisVector));
	return true;
}

M4COLL_TEST(FM4CollHit, "Test.M4Collision.Outcome.HitBouncesWithSpeedHullAndPizzaCost")
bool FM4CollHit::RunTest(const FString&)
{
	FTune T;
	if (!T.Load(*this)) { return false; }
	for (const double Th : { T.GrazeMaxDeg + 4.0, 0.5 * (T.GrazeMaxDeg + T.HeadOnMinDeg), T.HeadOnMinDeg - 4.0 })
	{
		const FApproach A = FlyAt(*this, Th, kHitAfterSec);
		CheckBounce(*this, TEXT("Hit"), Th, A, T.HitLoss, T.HitHull);
		if (A.bOk)
		{
			TestTrue(TEXT("A hit costs clearly more speed than a graze"), A.Loss > T.GrazeLoss + 0.05);
			const double Pizza = 1.0 - A.HullLost / GetDefault<ACrustBucketPawn>()->MaxHull;
			TestTrue(FString::Printf(TEXT("Pizza condition fell with the hull (%.3f)"), Pizza), Pizza < 1.0 && Pizza > 0.0);
		}
	}
	return true;
}

M4COLL_TEST(FM4CollHeadOn, "Test.M4Collision.Outcome.HeadOnIsTheHeaviestHit")
bool FM4CollHeadOn::RunTest(const FString&)
{
	FTune T;
	if (!T.Load(*this)) { return false; }
	for (const double Th : { T.HeadOnMinDeg + 4.0, 80.0, 90.0 })
	{
		const FApproach A = FlyAt(*this, Th, kHitAfterSec);
		CheckBounce(*this, TEXT("Head-on"), Th, A, T.HeadOnLoss, T.HeadOnHull);
		if (A.bOk) { TestTrue(TEXT("A head-on loses more speed than a hit"), A.Loss > T.HitLoss + 0.05); }
	}
	return true;
}

M4COLL_TEST(FM4CollAngleOrder, "Test.M4Collision.Outcome.CostGrowsStepwiseWithTheAngle")
bool FM4CollAngleOrder::RunTest(const FString&)
{
	FTune T;
	if (!T.Load(*this)) { return false; }
	// One sweep over the angle: the class changes exactly at the two thresholds, and the cost never falls as the wall gets steeper.
	double LastLoss = -1.0, LastHull = -1.0;
	for (const double Th : { 8.0, 20.0, T.GrazeMaxDeg - 3.0, T.GrazeMaxDeg + 3.0, 50.0, T.HeadOnMinDeg - 3.0, T.HeadOnMinDeg + 3.0, 85.0 })
	{
		const double After = Th < T.GrazeMaxDeg ? kGrazeAfterSec : kHitAfterSec;
		const FApproach A = FlyAt(*this, Th, After);
		if (!A.bOk) { continue; }
		TestTrue(FString::Printf(TEXT("%.1f deg: speed loss %.3f does not fall below the previous angle's %.3f"), Th, A.Loss, LastLoss), A.Loss >= LastLoss - kLossTol);
		TestTrue(FString::Printf(TEXT("%.1f deg: hull cost %.2f does not fall below the previous angle's %.2f"), Th, A.HullLost, LastHull), A.HullLost >= LastHull - kHullTol);
		LastLoss = A.Loss;
		LastHull = A.HullLost;
	}
	return true;
}

// ===================================================================== rule 2: nothing ends a run except hull 0

M4COLL_TEST(FM4CollNoDeathOne, "Test.M4Collision.NoDeath.AHeadOnAtBoostLeavesTheShipAlive")
bool FM4CollNoDeathOne::RunTest(const FString&)
{
	FTune T;
	if (!T.Load(*this)) { return false; }
	FRig Rig;
	if (!TestTrue(TEXT("Test world"), Rig.Ready())) { return false; }
	Rig.AddWall(FVector::ZeroVector, FVector::XAxisVector);
	Rig.SpawnPawn(FVector(40000.0, 0, 0), -FVector::XAxisVector);
	if (!TestNotNull(TEXT("Pawn"), Rig.Pawn)) { return false; }
	Rig.Pawn->SetDebugInput(FlightTest::MakeInput(true));
	for (int32 i = 0; i < 6 * 60; ++i) { Rig.Step(1.f / 60.f); }
	TestTrue(FString::Printf(TEXT("The head-on landed (hull lost %.1f)"), Rig.Pawn->GetHullDamageTaken()), Rig.Pawn->GetHullDamageTaken() > 0.f);
	TestFalse(TEXT("A full-hull ship is not blown up by one head-on"), Rig.Pawn->IsBlownUp());
	TestTrue(FString::Printf(TEXT("Hull %.1f is above 0"), Rig.Pawn->GetHull()), Rig.Pawn->GetHull() > 0.f);
	TestTrue(TEXT("Still controllable"), Rig.Pawn->IsControllable());
	return true;
}

M4COLL_TEST(FM4CollNoDeathMany, "Test.M4Collision.NoDeath.OnlyHullZeroEndsTheRun")
bool FM4CollNoDeathMany::RunTest(const FString&)
{
	FTune T;
	if (!T.Load(*this)) { return false; }
	// Two walls 500 m apart: the ship ping-pongs head-on at boost, no invulnerability. First with a huge hull (it must survive every hit), then with the stock hull (blown up exactly when the hull is 0).
	for (const bool bHuge : { true, false })
	{
		FRig Rig;
		if (!TestTrue(TEXT("Test world"), Rig.Ready())) { return false; }
		Rig.AddWall(FVector::ZeroVector, FVector::XAxisVector);
		Rig.AddWall(FVector(50000.0, 0, 0), -FVector::XAxisVector);
		FPawnOpts O;
		O.Invuln = 0.0;
		if (bHuge) { O.MaxHull = 100000.0; }
		Rig.SpawnPawn(FVector(25000.0, 0, 0), -FVector::XAxisVector, O);
		if (!TestNotNull(TEXT("Pawn"), Rig.Pawn)) { return false; }
		Rig.Pawn->SetDebugInput(FlightTest::MakeInput(true));
		bool bBadEnd = false, bEarlyDeath = false;
		for (int32 i = 0; i < 40 * 60; ++i)
		{
			Rig.Step(1.f / 60.f);
			const bool bDead = Rig.Pawn->IsBlownUp();
			if (bDead && Rig.Pawn->GetHull() > 0.f) { bEarlyDeath = true; }
			if (!bDead && Rig.Pawn->GetHull() <= 0.f && !bHuge) { bBadEnd = true; }
			if (bDead) { break; }
		}
		TestFalse(FString::Printf(TEXT("%s hull: the run ended while the hull was above 0"), bHuge ? TEXT("Huge") : TEXT("Stock")), bEarlyDeath);
		TestFalse(TEXT("A ship with hull 0 is blown up"), bBadEnd);
		if (bHuge)
		{
			TestFalse(TEXT("Huge hull: never blown up by collisions"), Rig.Pawn->IsBlownUp());
			TestTrue(FString::Printf(TEXT("Huge hull: at least three head-ons landed (%.0f hull lost)"), Rig.Pawn->GetHullDamageTaken()), Rig.Pawn->GetHullDamageTaken() >= 3.0 * T.HeadOnHull * 0.9);
		}
		else
		{
			TestTrue(TEXT("Stock hull: repeated head-ons do end the run once the hull is gone"), Rig.Pawn->IsBlownUp() && Rig.Pawn->GetHull() <= 0.f);
		}
	}
	return true;
}

// ===================================================================== rule 3: no sticking

namespace
{
	FStick RunStick(FAutomationTestBase& T, FRig& Rig, double Seconds, const FTune& Tune)
	{
		FStick S;
		if (!T.TestNotNull(TEXT("Pawn"), Rig.Pawn)) { return S; }
		S.bOk = true;
		Rig.Pawn->SetDebugInput(FlightTest::MakeBrake());
		double Run = 0.0, Tn = 0.0;
		const float Dt = 1.f / 60.f;
		while (Tn < Seconds)
		{
			Rig.Step(Dt);
			Tn += Dt;
			const double G = Rig.MinGap();
			if (G < kContactGapCm) { Run += Dt; S.LongestContactSec = FMath::Max(S.LongestContactSec, Run); } else { Run = 0.0; }
			if (Tn > Tune.NoStickSec + kNoStickSlackSec) { S.MaxPenCm = FMath::Max(S.MaxPenCm, -G); }
			S.EndGap = G;
		}
		return S;
	}

	void CheckFreed(FAutomationTestBase& T, const FTune& Tune, const FString& L, const FStick& S)
	{
		if (!S.bOk) { return; }
		T.TestTrue(FString::Printf(TEXT("%s: never in contact for more than %.2f s in a row (longest %.2f s)"), *L, Tune.NoStickSec + kNoStickSlackSec, S.LongestContactSec), S.LongestContactSec <= Tune.NoStickSec + kNoStickSlackSec);
		T.TestTrue(FString::Printf(TEXT("%s: not inside the surface after the push-out time (%.1f cm)"), *L, S.MaxPenCm), S.MaxPenCm <= kPenTolCm);
		T.TestTrue(FString::Printf(TEXT("%s: ends clear of the surface (gap %.1f cm)"), *L, S.EndGap), S.EndGap >= -kPenTolCm);
	}
}

M4COLL_TEST(FM4CollStickWall, "Test.M4Collision.NoStick.AShipPinnedInAWallIsPushedOutWithinAboutASecond")
bool FM4CollStickWall::RunTest(const FString&)
{
	FTune Tune;
	if (!Tune.Load(*this)) { return false; }
	FRig Rig;
	if (!TestTrue(TEXT("Test world"), Rig.Ready())) { return false; }
	Rig.AddWall(FVector::ZeroVector, FVector::XAxisVector);
	const double R = GetDefault<ACrustBucketPawn>()->GetShipRadius();
	Rig.SpawnPawn(FVector(R - 80.0, 0, 3000.0), -FVector::XAxisVector);   // sphere 80 cm into the wall, nose in, brake held (slow, so it can not just fly off)
	CheckFreed(*this, Tune, TEXT("Pinned in a wall"), RunStick(*this, Rig, 4.0, Tune));
	return true;
}

M4COLL_TEST(FM4CollStickCorner, "Test.M4Collision.NoStick.ACornerIsNeverATrap")
bool FM4CollStickCorner::RunTest(const FString&)
{
	FTune Tune;
	if (!Tune.Load(*this)) { return false; }
	FRig Rig;
	if (!TestTrue(TEXT("Test world"), Rig.Ready())) { return false; }
	Rig.AddWall(FVector::ZeroVector, FVector::XAxisVector);
	Rig.AddWall(FVector::ZeroVector, FVector::ZAxisVector);   // the ground
	const double R = GetDefault<ACrustBucketPawn>()->GetShipRadius();
	Rig.SpawnPawn(FVector(R - 40.0, 0, R - 40.0), FVector(-1, 0.02, -1));   // wedged into the wall-floor corner, nose into it
	CheckFreed(*this, Tune, TEXT("Wedged in a corner"), RunStick(*this, Rig, 4.0, Tune));
	return true;
}

M4COLL_TEST(FM4CollStickRoof, "Test.M4Collision.NoStick.AShipRestingOnTheGroundIsPushedOff")
bool FM4CollStickRoof::RunTest(const FString&)
{
	FTune Tune;
	if (!Tune.Load(*this)) { return false; }
	FRig Rig;
	if (!TestTrue(TEXT("Test world"), Rig.Ready())) { return false; }
	Rig.AddWall(FVector::ZeroVector, FVector::ZAxisVector);
	const double R = GetDefault<ACrustBucketPawn>()->GetShipRadius();
	Rig.SpawnPawn(FVector(0, 0, R - 60.0), FVector(0.05, 0, -1));   // nose down into the floor, brake held
	CheckFreed(*this, Tune, TEXT("On the ground"), RunStick(*this, Rig, 4.0, Tune));
	return true;
}

// ===================================================================== rule 4: the cushion

M4COLL_TEST(FM4CollCushionBand, "Test.M4Collision.Cushion.TheBandIsThreeToFiveMetresAndCanBeSwitchedOff")
bool FM4CollCushionBand::RunTest(const FString&)
{
	FTune T;
	if (!T.Load(*this)) { return false; }
	TestTrue(FString::Printf(TEXT("Band %.0f cm is 300 to 500"), T.CushionCm), T.CushionCm >= 300.0 && T.CushionCm <= 500.0);
	FRig Rig;
	if (!TestTrue(TEXT("Test world"), Rig.Ready())) { return false; }
	FPawnOpts O;
	O.Bools.Add(FName(TEXT("bWallCushionEnabled")), false);
	Rig.SpawnPawn(FVector::ZeroVector, FVector::XAxisVector, O);
	if (!TestNotNull(TEXT("Pawn"), Rig.Pawn) || !NoMissing(*this, Rig)) { return false; }
	bool bNow = true;
	TestTrue(TEXT("The option reads back"), GetBool(Rig.Pawn, TEXT("bWallCushionEnabled"), bNow) && !bNow);
	return true;
}

namespace
{
	struct FShallow { bool bOk = false; double MinGap = 1e12, HullLost = 0, FinalAngle = 0, StartAngle = 0, MaxAway = 0, Loss = 0; };

	// A ship that starts INSIDE the band (gap = half the band) heading shallowly at the wall; runs 1 s.
	FShallow RunShallow(FAutomationTestBase& T, const FTune& Tune, bool bCushion, double ThetaDeg)
	{
		FShallow S;
		FRig Rig;
		if (!T.TestTrue(TEXT("Test world"), Rig.Ready())) { return S; }
		Rig.AddWall(FVector::ZeroVector, FVector::XAxisVector);
		FPawnOpts O;
		O.Accel = 1.0;
		O.Bools.Add(FName(TEXT("bWallCushionEnabled")), bCushion);
		const double Th = FMath::DegreesToRadians(ThetaDeg);
		const FVector H = (FVector::YAxisVector * FMath::Cos(Th) - FVector::XAxisVector * FMath::Sin(Th)).GetSafeNormal();
		const double R = GetDefault<ACrustBucketPawn>()->GetShipRadius();
		Rig.SpawnPawn(FVector(R + Tune.CushionCm * 0.5, -5000.0, 3000.0), H, O);
		if (!T.TestNotNull(TEXT("Pawn"), Rig.Pawn) || !NoMissing(T, Rig)) { return S; }
		Rig.Pawn->SetDebugInput(FlightTest::MakeInput());
		Rig.Step(1.f / 60.f);
		const double Pre = Rig.Speed();
		S.StartAngle = ThetaDeg;
		for (int32 i = 0; i < 60; ++i)
		{
			Rig.Step(1.f / 60.f);
			S.MinGap = FMath::Min(S.MinGap, Rig.MinGap());
			S.MaxAway = FMath::Max(S.MaxAway, FVector::DotProduct(Rig.Vel(), FVector::XAxisVector));
		}
		const FVector V = Rig.Vel();
		S.FinalAngle = FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(FMath::Abs(V.X) / FMath::Max(V.Size(), 1.0), 0.0, 1.0)));
		S.HullLost = Rig.Pawn->GetHullDamageTaken();
		S.Loss = 1.0 - Rig.Speed() / FMath::Max(Pre, 1.0);
		S.bOk = true;
		return S;
	}
}

M4COLL_TEST(FM4CollCushionShallow, "Test.M4Collision.Cushion.AShallowApproachInsideTheBandBecomesAGraze")
bool FM4CollCushionShallow::RunTest(const FString&)
{
	FTune T;
	if (!T.Load(*this)) { return false; }
	const double Th = T.GrazeMaxDeg * 0.4;
	const FShallow On = RunShallow(*this, T, true, Th);
	if (!On.bOk) { return false; }
	TestTrue(FString::Printf(TEXT("Never inside the wall (gap %.1f cm)"), On.MinGap), On.MinGap >= -kPenTolCm);
	TestTrue(FString::Printf(TEXT("Costs no more than a graze (hull %.2f)"), On.HullLost), On.HullLost < T.HitHull * 0.5);
	TestTrue(FString::Printf(TEXT("No bounce: no speed away from the wall beyond a nudge (%.0f cm/s)"), On.MaxAway), On.MaxAway <= kGrazeNormalMax * 11000.0);
	TestTrue(FString::Printf(TEXT("Speed loss %.3f is at most a graze's"), On.Loss), On.Loss <= kGrazeLossHi);
	TestTrue(FString::Printf(TEXT("The path ends parallel to the wall or flatter than it began (%.1f deg from %.1f)"), On.FinalAngle, On.StartAngle), On.FinalAngle <= On.StartAngle - 0.5);
	return true;
}

M4COLL_TEST(FM4CollCushionOff, "Test.M4Collision.Cushion.SwitchedOffTheShipGetsNoCloserThanWithIt")
bool FM4CollCushionOff::RunTest(const FString&)
{
	FTune T;
	if (!T.Load(*this)) { return false; }
	const double Th = T.GrazeMaxDeg * 0.4;
	const FShallow On = RunShallow(*this, T, true, Th), Off = RunShallow(*this, T, false, Th);
	if (!On.bOk || !Off.bOk) { return false; }
	TestTrue(FString::Printf(TEXT("With the cushion the closest gap (%.1f cm) is not smaller than without it (%.1f cm)"), On.MinGap, Off.MinGap), On.MinGap >= Off.MinGap - 1.0);
	TestTrue(FString::Printf(TEXT("Without the cushion the ship still never sinks into the wall (%.1f cm)"), Off.MinGap), Off.MinGap >= -kPenTolCm);
	return true;
}

// ===================================================================== rule 10: fairness cap

M4COLL_TEST(FM4CollFairness, "Test.M4Collision.Fairness.ALongWallSlideCostsAtMostOneStarOfPizzaCondition")
bool FM4CollFairness::RunTest(const FString&)
{
	FTune T;
	if (!T.Load(*this)) { return false; }
	FRig Rig;
	if (!TestTrue(TEXT("Test world"), Rig.Ready())) { return false; }
	Rig.AddWall(FVector::ZeroVector, FVector::XAxisVector);
	const double Th = FMath::DegreesToRadians(T.GrazeMaxDeg * 0.35);
	const FVector H = (FVector::YAxisVector * FMath::Cos(Th) - FVector::XAxisVector * FMath::Sin(Th)).GetSafeNormal();
	const double R = GetDefault<ACrustBucketPawn>()->GetShipRadius();
	FPawnOpts O;
	O.Invuln = 0.0;
	Rig.SpawnPawn(FVector(R + 1500.0, -50000.0, 3000.0), H, O);
	if (!TestNotNull(TEXT("Pawn"), Rig.Pawn)) { return false; }
	const double Y0 = Rig.Pos().Y;
	double ContactSec = 0.0;
	const float Dt = 1.f / 60.f;
	for (int32 i = 0; i < 15 * 60; ++i)
	{
		// Keep steering into the wall: the stick is held toward it all the way.
		const double Side = FVector::DotProduct(-FVector::XAxisVector, Rig.Pawn->GetActorRightVector()) >= 0.0 ? 1.0 : -1.0;
		Rig.Pawn->SetDebugInput(FlightTest::MakeInput(false, FVector2D(Side, 0.0)));
		Rig.Step(Dt);
		if (Rig.MinGap() < 100.0) { ContactSec += Dt; }
	}
	const double Along = Rig.Pos().Y - Y0;
	const double MaxHull = Rig.Pawn->MaxHull;
	const double Cost = Rig.Pawn->GetHullDamageTaken() / MaxHull;
	AddInfo(FString::Printf(TEXT("Slid %.0f m along the wall, %.1f s in contact, pizza cost %.3f of the condition"), Along / 100.0, ContactSec, Cost));
	TestTrue(FString::Printf(TEXT("The ship slid along the wall (%.0f m) and was in contact for a long time (%.1f s)"), Along / 100.0, ContactSec), Along > 50000.0 && ContactSec >= 3.0);
	TestTrue(FString::Printf(TEXT("A long slide costs at most one star: %.3f of the pizza condition"), Cost), Cost <= kOneStarPizza + 1e-3);
	TestTrue(FString::Printf(TEXT("and at most the tunable cap %.3f"), T.GrazeTotalCap), Cost <= T.GrazeTotalCap + 1e-3);
	TestTrue(FString::Printf(TEXT("A slide costs something (%.3f): the graze takes a small continuous cost"), Cost), Cost > 0.0);
	TestFalse(TEXT("The slide does not end the run"), Rig.Pawn->IsBlownUp());
	return true;
}

// ===================================================================== rule 6: boundary and ceiling

namespace
{
	// Starts inside a small airspace, flies at the limit, runs for Seconds. Returns the worst overshoot (cm) past the limit along Out and the outward speed at the end.
	void FlyIntoLimit(FAutomationTestBase& T, const FVector& Out, bool bCeiling, double& Overshoot, double& OutwardAtEnd, bool& bFinite, double* TurnSec = nullptr)
	{
		FRig Rig;
		if (!T.TestTrue(TEXT("Test world"), Rig.Ready())) { return; }
		FPawnOpts O;
		O.Vecs.Add(FName(TEXT("AirspaceMinCm")), FVector(-50000.0, -50000.0, -1000000.0));
		O.Vecs.Add(FName(TEXT("AirspaceMaxCm")), FVector(50000.0, 50000.0, 30000.0));
		const FVector Start = bCeiling ? FVector(0, 0, 5000.0) : FVector(0, 0, 8000.0);
		Rig.SpawnPawn(Start, bCeiling ? FVector(0.5, 0.0, 0.866) : Out, O);
		if (!T.TestNotNull(TEXT("Pawn"), Rig.Pawn) || !NoMissing(T, Rig)) { return; }
		Rig.Pawn->SetDebugInput(FlightTest::MakeInput());
		const double Limit = bCeiling ? 30000.0 : 50000.0;
		Overshoot = -1.0e12;
		double Crossed = -1.0, Turned = -1.0;
		const FVector Dir0 = bCeiling ? FVector::ZAxisVector : Out;
		for (int32 i = 0; i < 20 * 60; ++i)
		{
			Rig.Step(1.f / 60.f);
			const double Now = (i + 1) / 60.0;
			const double D = bCeiling ? Rig.Pos().Z : FVector::DotProduct(Rig.Pos(), Out);
			Overshoot = FMath::Max(Overshoot, D - Limit);
			if (Crossed < 0.0 && D > Limit) { Crossed = Now; }
			if (Crossed >= 0.0 && Turned < 0.0 && FVector::DotProduct(Rig.Vel(), Dir0) <= 0.0) { Turned = Now; }
		}
		if (TurnSec) { *TurnSec = (Crossed < 0.0) ? 0.0 : (Turned < 0.0 ? 1.0e9 : Turned - Crossed); }
		const FVector Dir = bCeiling ? FVector::ZAxisVector : Out;
		OutwardAtEnd = FVector::DotProduct(Rig.Vel(), Dir);
		bFinite = FlightTest::IsFiniteVec(Rig.Pos()) && FlightTest::IsFiniteVec(Rig.Vel());
	}
}

M4COLL_TEST(FM4CollBoundary, "Test.M4Collision.Airspace.PastTheBoundaryAPushBackTurnsTheShipAround")
bool FM4CollBoundary::RunTest(const FString&)
{
	for (const FVector Out : { FVector(1, 0, 0), FVector(-1, 0, 0), FVector(0, 1, 0), FVector(0, -1, 0) })
	{
		double Over = 0, Outward = 0, TurnSec = 0; bool bFinite = false;
		FlyIntoLimit(*this, Out, false, Over, Outward, bFinite, &TurnSec);
		const FString L = Out.ToString();
		TestTrue(FString::Printf(TEXT("Heading %s: finite state"), *L), bFinite);
		TestTrue(FString::Printf(TEXT("Heading %s: overshoot %.0f cm is at most %.0f cm"), *L, Over, kAirspaceOvershootCm), Over <= kAirspaceOvershootCm);
		// The turned ship may cross the small test box and be turned again at the far side, so the check is the turn itself: outward speed reaches 0 or less soon after the limit is crossed.
		TestTrue(FString::Printf(TEXT("Heading %s: outward velocity reached 0 or less within %.1f s of crossing the limit (took %.2f s)"), *L, kTurnWithinSec, TurnSec), TurnSec <= kTurnWithinSec);
	}
	return true;
}

M4COLL_TEST(FM4CollCeiling, "Test.M4Collision.Airspace.AboveTheCeilingAPushBackTurnsTheShipDown")
bool FM4CollCeiling::RunTest(const FString&)
{
	double Over = 0, Outward = 0; bool bFinite = false;
	FlyIntoLimit(*this, FVector::ZAxisVector, true, Over, Outward, bFinite);
	TestTrue(TEXT("Finite state"), bFinite);
	TestTrue(FString::Printf(TEXT("Ceiling overshoot %.0f cm is at most %.0f cm"), Over, kAirspaceOvershootCm), Over <= kAirspaceOvershootCm);
	TestTrue(FString::Printf(TEXT("After 20 s the ship is no longer climbing (%.0f cm/s)"), Outward), Outward <= 0.0);
	return true;
}

M4COLL_TEST(FM4CollAirspaceCity, "Test.M4Collision.Airspace.TheDefaultAirspaceHoldsTheWholeCityBlock")
bool FM4CollAirspaceCity::RunTest(const FString&)
{
	FTune T;
	if (!T.Load(*this)) { return false; }
	UWorld* W = M4City::Load(*this);
	if (!W) { return false; }
	AActor* Block = M4City::One(W, M4City::Tag::Block());
	if (!TestNotNull(TEXT("M4Block"), Block)) { return false; }
	const FBox B = M4City::BoundsOf(Block);
	TestTrue(FString::Printf(TEXT("Airspace X %.0f..%.0f contains the block"), T.AirMin.X, T.AirMax.X), T.AirMin.X <= B.Min.X && T.AirMax.X >= B.Max.X);
	TestTrue(FString::Printf(TEXT("Airspace Y %.0f..%.0f contains the block"), T.AirMin.Y, T.AirMax.Y), T.AirMin.Y <= B.Min.Y && T.AirMax.Y >= B.Max.Y);
	double Tallest = 0.0;
	for (AActor* A : M4City::WithTag(W, M4City::Tag::Building())) { const FBox C = M4City::CollidingBounds(A); if (C.IsValid) { Tallest = FMath::Max(Tallest, C.Max.Z); } }
	TestTrue(FString::Printf(TEXT("Ceiling %.0f cm is at least 50 m above the tallest building (%.0f cm)"), T.AirMax.Z, Tallest), T.AirMax.Z >= Tallest + kCeilingAboveTallestCm);
	TestTrue(FString::Printf(TEXT("Ceiling %.0f cm is at most 3 km"), T.AirMax.Z), T.AirMax.Z <= kCeilingMaxCm);
	return true;
}

// ===================================================================== rule 7: the tunnels keep the tube clamp, only inside the tunnel

namespace
{
	ATunnelTrack* MakeCityTube(FRig& Rig)
	{
		ATunnelTrack* Tube = M3Art::StraightTrack(Rig.W, 6000.f, 120000.f);
		if (Tube) { Tube->bClampOnlyInsideVolume = true; }
		return Tube;
	}
}

M4COLL_TEST(FM4CollTubeInside, "Test.M4Collision.Tunnel.InsideTheTubeTheClampHoldsTheShipAndOnlyTheTubeCharges")
bool FM4CollTubeInside::RunTest(const FString&)
{
	FTune T;
	if (!T.Load(*this)) { return false; }
	FRig Rig;
	if (!TestTrue(TEXT("Test world"), Rig.Ready())) { return false; }
	ATunnelTrack* Tube = MakeCityTube(Rig);
	if (!TestNotNull(TEXT("Tube"), Tube)) { return false; }
	Rig.SpawnPawn(FVector(10000.0, 0, 0), FVector(1, 0.6, 0));   // 31 degrees to the axis: it meets the tube wall
	if (!TestNotNull(TEXT("Pawn"), Rig.Pawn)) { return false; }
	Rig.Pawn->SetDebugInput(FlightTest::MakeInput());
	const double Radius = 6000.0;
	double MaxRadial = 0.0, FirstHit = -1.0, Tn = 0.0;
	for (int32 i = 0; i < 6 * 60; ++i)
	{
		Rig.Step(1.f / 60.f);
		Tn += 1.0 / 60.0;
		MaxRadial = FMath::Max(MaxRadial, FVector2D(Rig.Pos().Y, Rig.Pos().Z).Size());
		if (FirstHit < 0.0 && Rig.Pawn->GetHullDamageTaken() > 0.f) { FirstHit = Tn; }
	}
	TestTrue(FString::Printf(TEXT("The ship met the tube wall (radial %.0f cm)"), MaxRadial), MaxRadial > Radius - 3.0 * Rig.R());
	TestTrue(FString::Printf(TEXT("The clamp kept the ship inside the tube (radial %.0f of %.0f cm)"), MaxRadial, Radius), MaxRadial <= Radius + 1.0);
	// The first wall contact costs the TUBE's wall damage once (the cooldown covers the next 0.3 s). A world-collision cost on top would be a double charge.
	FRig Rig2;
	ATunnelTrack* Tube2 = MakeCityTube(Rig2);
	if (!Tube2) { return false; }
	Rig2.SpawnPawn(FVector(10000.0, 0, 0), FVector(1, 0.6, 0));
	Rig2.Pawn->SetDebugInput(FlightTest::MakeInput());
	for (int32 i = 0; i < 6 * 60 && Rig2.Pawn->GetHullDamageTaken() <= 0.f; ++i) { Rig2.Step(1.f / 60.f); }
	for (int32 i = 0; i < 15; ++i) { Rig2.Step(1.f / 60.f); }
	const double Lost = Rig2.Pawn->GetHullDamageTaken();
	TestTrue(FString::Printf(TEXT("First tube hit costs the tube's %.1f hull, not the world head-on/hit cost (lost %.2f; hit %.1f, head-on %.1f)"), Tube2->WallHullDamage, Lost, T.HitHull, T.HeadOnHull), FMath::Abs(Lost - Tube2->WallHullDamage) <= kHullTol);
	return true;
}

M4COLL_TEST(FM4CollTubeOutside, "Test.M4Collision.Tunnel.OutsideTheTubeVolumeNothingClampsTheShip")
bool FM4CollTubeOutside::RunTest(const FString&)
{
	// Beside the tube, over its roof and below the street under it: the ship flies straight past, as free as in the open city.
	struct FCase { const TCHAR* Name; FVector Start; };
	const FCase Cases[] = { { TEXT("beside the tube"), FVector(5000, 30000, 0) }, { TEXT("over the roof"), FVector(5000, 0, 9500) }, { TEXT("diagonal, grazing the shell"), FVector(5000, 6800, 6800) } };
	for (const FCase& C : Cases)
	{
		FRig Rig;
		if (!TestTrue(TEXT("Test world"), Rig.Ready())) { return false; }
		if (!MakeCityTube(Rig)) { return false; }
		Rig.SpawnPawn(C.Start, FVector::XAxisVector);
		if (!TestNotNull(TEXT("Pawn"), Rig.Pawn)) { return false; }
		Rig.Pawn->SetDebugInput(FlightTest::MakeInput());
		for (int32 i = 0; i < 5 * 60; ++i) { Rig.Step(1.f / 60.f); }
		const FVector D = Rig.Pos() - C.Start;
		TestTrue(FString::Printf(TEXT("%s: flew straight (sideways %.1f, vertical %.1f cm off the line)"), C.Name, D.Y, D.Z), FMath::Abs(D.Y) <= kStraightTolCm && FMath::Abs(D.Z) <= kStraightTolCm);
		TestTrue(FString::Printf(TEXT("%s: flew forward (%.0f cm)"), C.Name, D.X), D.X > 40000.0);
		TestTrue(FString::Printf(TEXT("%s: no damage (%.2f)"), C.Name, Rig.Pawn->GetHullDamageTaken()), Rig.Pawn->GetHullDamageTaken() == 0.f);
	}
	return true;
}

M4COLL_TEST(FM4CollTubeWorld, "Test.M4Collision.Tunnel.OutsideTheTubeWorldCollisionStillActs")
bool FM4CollTubeWorld::RunTest(const FString&)
{
	FTune T;
	if (!T.Load(*this)) { return false; }
	// A building wall 340 m beside the tube, straight on: a world head-on, whatever the tube is doing.
	FRig Rig;
	if (!TestTrue(TEXT("Test world"), Rig.Ready())) { return false; }
	if (!MakeCityTube(Rig)) { return false; }
	Rig.AddWall(FVector(0, 34000.0, 0), -FVector::YAxisVector);
	Rig.SpawnPawn(FVector(40000.0, 24000.0, 0), FVector::YAxisVector);
	if (!TestNotNull(TEXT("Pawn"), Rig.Pawn)) { return false; }
	Rig.Pawn->SetDebugInput(FlightTest::MakeInput());
	double MinGap = 1e12;
	for (int32 i = 0; i < 4 * 60; ++i) { Rig.Step(1.f / 60.f); MinGap = FMath::Min(MinGap, Rig.MinGap()); }
	TestTrue(FString::Printf(TEXT("Never through the wall (gap %.1f cm)"), MinGap), MinGap >= -kPenTolCm);
	TestTrue(FString::Printf(TEXT("A world head-on cost %.2f hull (tunable %.2f)"), Rig.Pawn->GetHullDamageTaken(), T.HeadOnHull), FMath::Abs(Rig.Pawn->GetHullDamageTaken() - T.HeadOnHull) <= kHullTol);
	return true;
}

M4COLL_TEST(FM4CollTubeLeave, "Test.M4Collision.Tunnel.ALeavingShipIsFreeAtTheFarEnd")
bool FM4CollTubeLeave::RunTest(const FString&)
{
	FRig Rig;
	if (!TestTrue(TEXT("Test world"), Rig.Ready())) { return false; }
	if (!MakeCityTube(Rig)) { return false; }
	Rig.SpawnPawn(FVector(100000.0, 0, 0), FVector(1, 0, 0.25));   // inside, 200 m from the far end, heading out through it and climbing
	if (!TestNotNull(TEXT("Pawn"), Rig.Pawn)) { return false; }
	Rig.Pawn->SetDebugInput(FlightTest::MakeInput());
	for (int32 i = 0; i < 6 * 60; ++i) { Rig.Step(1.f / 60.f); }
	TestTrue(FString::Printf(TEXT("Past the end of the tube the ship is above the tube's radius (z %.0f cm) and not held in it"), Rig.Pos().Z), Rig.Pos().X > 120000.0 && Rig.Pos().Z > 6000.0);
	return true;
}

// ===================================================================== T-163 criteria: building heights in the block

M4COLL_TEST(FM4CollHeights, "Test.M4Collision.City.OrdinaryBuildingsAre80To400MetresWithVariety")
bool FM4CollHeights::RunTest(const FString&)
{
	UWorld* W = M4City::Load(*this);
	if (!W) { return false; }
	TArray<double> Tops;
	for (AActor* A : M4City::WithTag(W, M4City::Tag::Building()))
	{
		if (A->ActorHasTag(M4City::Tag::Megatower())) { continue; }
		const FBox C = M4City::CollidingBounds(A);
		if (!C.IsValid) { continue; }
		Tops.Add(C.Max.Z);
		TestTrue(FString::Printf(TEXT("%s top %.0f cm is within 80 to 400 m"), *A->GetActorNameOrLabel(), C.Max.Z), C.Max.Z >= kOrdinaryMinCm - kHeightTolCm && C.Max.Z <= kOrdinaryMaxCm + kHeightTolCm);
	}
	if (!TestTrue(FString::Printf(TEXT("Enough ordinary buildings (%d)"), Tops.Num()), Tops.Num() >= M4City::kMinBuildings - 2)) { return false; }
	double Mean = 0.0;
	for (double V : Tops) { Mean += V; }
	Mean /= Tops.Num();
	double Var = 0.0;
	TSet<int32> Buckets;
	for (double V : Tops) { Var += (V - Mean) * (V - Mean); Buckets.Add(FMath::FloorToInt(V / 2500.0)); }
	const double Sd = FMath::Sqrt(Var / Tops.Num());
	TestTrue(FString::Printf(TEXT("The tops vary (standard deviation %.0f cm, at least %.0f)"), Sd, kHeightSpreadCm), Sd >= kHeightSpreadCm);
	TestTrue(FString::Printf(TEXT("At least %d distinct 25 m height bands (%d)"), kHeightBuckets, Buckets.Num()), Buckets.Num() >= kHeightBuckets);
	return true;
}

M4COLL_TEST(FM4CollMegatowers, "Test.M4Collision.City.TheMegatowersAreTheTallestBuildings")
bool FM4CollMegatowers::RunTest(const FString&)
{
	UWorld* W = M4City::Load(*this);
	if (!W) { return false; }
	double MaxOrdinary = 0.0, MinMega = 1.0e12;
	int32 Mega = 0;
	for (AActor* A : M4City::WithTag(W, M4City::Tag::Building()))
	{
		const FBox C = M4City::CollidingBounds(A);
		if (!C.IsValid) { continue; }
		if (A->ActorHasTag(M4City::Tag::Megatower())) { MinMega = FMath::Min(MinMega, C.Max.Z); ++Mega; }
		else { MaxOrdinary = FMath::Max(MaxOrdinary, C.Max.Z); }
	}
	TestEqual(TEXT("Two megatowers"), Mega, 2);
	TestTrue(FString::Printf(TEXT("Every megatower (lowest top %.0f cm) is taller than every ordinary building (tallest %.0f cm)"), MinMega, MaxOrdinary), MinMega > MaxOrdinary);
	TestTrue(FString::Printf(TEXT("Megatowers are still at least 300 m (%.0f cm)"), MinMega), MinMega >= M4City::kMegatowerMinCm);
	return true;
}
