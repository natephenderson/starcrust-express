// T-075 (code task T-076): the Enforcers hold station AHEAD of Pip: arrival, station, staggering, facing, speed at cruise and boost, the Warp break and the bolts they fire.
// API and rules: see the header in EnforcerTestHelpers.h. The old "behind the ship" chase tests are changed in HeatEnforcerTests.cpp.

#include "EnforcerTestHelpers.h"

using namespace EnfTest;

// ---------------------------------------------------------------- tunables and retired API

ENF_TEST(FEnfDefaults, "Test.Enforcer.Tunables.StationBeamAndKillDefaultsMatchTheSpec")
bool FEnfDefaults::RunTest(const FString&)
{
	const UHeatComponent* C = GetDefault<UHeatComponent>();
	TestEqual(TEXT("Station starts 60 m ahead"), C->StationAheadMinCm, 6000.f);
	TestEqual(TEXT("Station ends 90 m ahead"), C->StationAheadMaxCm, 9000.f);
	TestTrue(TEXT("A station tolerance of a few metres"), C->StationToleranceCm >= 300.f && C->StationToleranceCm <= 2000.f);
	TestEqual(TEXT("Re-take station about 4 s after a Warp"), C->RetakeStationSec, 4.f);
	TestEqual(TEXT("The beam charges 3 s"), C->BeamChargeSec, 3.f);
	// T-078: the 0.5 s escape window is gone; the evade window (0.5 s) is a pawn tunable, pinned in Test.Thrust.Model.DefaultsMatchTheSpec.
	TestEqual(TEXT("The Cruiser recharges 6 s"), C->BeamRechargeSec, 6.f);
	TestEqual(TEXT("A kill adds half a star on top of the bolts"), C->EnforcerKillHeat, 0.5f);
	TestEqual(TEXT("Each bolt that hits an Enforcer adds a tenth of a star"), C->EnforcerHitHeat, 0.1f);
	TestEqual(TEXT("Civilian and cargo offences stay half a star"), C->OffenceHeat, 0.5f);
	TestEqual(TEXT("Shot 5 hull"), C->ShootDamage, 5.f);
	TestTrue(FString::Printf(TEXT("The beam can reach a Cruiser on station (%.0f vs %.0f)"), C->TractorRangeCm, C->StationAheadMaxCm), C->TractorRangeCm >= C->StationAheadMaxCm);
	TestTrue(TEXT("A small chaser count (1 to 4)"), C->ChaserCount >= 1 && C->ChaserCount <= 4);
	return true;
}

ENF_TEST(FEnfRetiredApi, "Test.Enforcer.Retired.TheRamCaptureProgressAndStaggerApiIsGone")
bool FEnfRetiredApi::RunTest(const FString&)
{
	TestFalse(TEXT("No RamDamage (Enforcers never ram)"), THasRamDamage<UHeatComponent>::value);
	TestFalse(TEXT("No RamIntervalSec"), THasRamInterval<UHeatComponent>::value);
	TestFalse(TEXT("No CaptureSec (no 3 s hold)"), THasCaptureSec<UHeatComponent>::value);
	TestFalse(TEXT("No CaptureDrainSec"), THasCaptureDrain<UHeatComponent>::value);
	TestFalse(TEXT("No BeamReacquireDelaySec (replaced by BeamRechargeSec)"), THasReacquire<UHeatComponent>::value);
	TestFalse(TEXT("No StaggerSec (the stagger is retired)"), THasStaggerSec<UHeatComponent>::value);
	TestFalse(TEXT("No GetCaptureProgress"), THasCaptureProgress<UHeatComponent>::value);
	TestFalse(TEXT("No IsStaggered on the ship"), THasIsStaggered<AEnforcerShip>::value);
	return true;
}

// ---------------------------------------------------------------- arrival and station

ENF_TEST(FEnfArrival, "Test.Enforcer.Station.ChasersArriveFromAheadAndNeverFromBehindOrOnTopOfTheShip")
bool FEnfArrival::RunTest(const FString&)
{
	FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->AddHeat(1.f);
	TSet<const AEnforcerShip*> Seen;
	bool bAllAhead = true, bAllInside = true;
	float Worst = 1.0e9f;
	for (int32 i = 0; i < 20 * 60; ++i)
	{
		R.Run(Frame);
		for (const AEnforcerShip* E : R.H->GetEnforcers())
		{
			if (!E) { continue; }
			const float Ahead = R.AheadOf(E);
			if (!Seen.Contains(E))
			{
				Seen.Add(E);
				TestTrue(FString::Printf(TEXT("First seen ahead of the station band, coming in from the front (%.0f cm ahead)"), Ahead), Ahead >= R.H->StationAheadMinCm);
			}
			const float Clear = E->GetCollisionRadius() + R.P->GetShipRadius();
			bAllAhead = bAllAhead && Ahead > Clear;
			Worst = FMath::Min(Worst, Ahead);
			bAllInside = bAllInside && R.T->IsInside(E->GetActorLocation());
		}
	}
	TestEqual(TEXT("ChaserCount of them came"), Seen.Num(), R.H->ChaserCount);
	TestTrue(FString::Printf(TEXT("Always ahead of the ship and clear of it (closest %.0f cm)"), Worst), bAllAhead);
	TestTrue(TEXT("Always inside the tube"), bAllInside);
	for (const AEnforcerShip* E : R.H->GetEnforcers()) { TestTrue(TEXT("Every Enforcer is on station after 20 s"), E && E->IsOnStation()); }
	return true;
}

ENF_TEST(FEnfHold, "Test.Enforcer.Station.TheyHoldStationSixtyToNinetyMetresAheadAndFacePip")
bool FEnfHold::RunTest(const FString&)
{
	FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->AddHeat(1.5f);
	if (!TestTrue(TEXT("Both chasers settle on station within 15 s"), R.WaitOnStation(R.H->ChaserCount, 15.f))) { return false; }
	const float Lo = R.H->StationAheadMinCm - R.H->StationToleranceCm;
	const float Hi = R.H->StationAheadMaxCm + R.H->StationToleranceCm;
	bool bBand = true, bOn = true, bFacing = true, bInside = true;
	float WorstFacing = 1.f;
	for (int32 i = 0; i < 10 * 60; ++i)
	{
		R.Run(Frame);
		for (const AEnforcerShip* E : R.H->GetEnforcers())
		{
			const float Ahead = R.AheadOf(E);
			bBand = bBand && Ahead >= Lo && Ahead <= Hi;
			bOn = bOn && E->IsOnStation();
			bInside = bInside && R.T->IsInside(E->GetActorLocation());
			const float Facing = static_cast<float>(FVector::DotProduct(E->GetActorForwardVector(), (R.P->GetActorLocation() - E->GetActorLocation()).GetSafeNormal()));
			WorstFacing = FMath::Min(WorstFacing, Facing);
			bFacing = bFacing && Facing >= 0.9f;
		}
	}
	TestEqual(TEXT("They stayed"), R.H->GetEnforcers().Num(), R.H->ChaserCount);
	TestTrue(TEXT("For 10 s they stayed 60 to 90 m ahead (with the tolerance)"), bBand);
	TestTrue(TEXT("IsOnStation held the whole time"), bOn);
	TestTrue(FString::Printf(TEXT("They face back at Pip (worst alignment %.2f)"), WorstFacing), bFacing);
	TestTrue(TEXT("Inside the tube"), bInside);
	return true;
}

ENF_TEST(FEnfStagger, "Test.Enforcer.Station.StationsAreStaggeredAcrossTheTubeAndClearOfPip")
bool FEnfStagger::RunTest(const FString&)
{
	FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->ChaserCount = 3;
	R.H->AddHeat(3.f);   // 3 stars: a Cruiser comes too
	if (!TestTrue(TEXT("Three Enforcers on station"), R.WaitOnStation(3, 20.f))) { return false; }
	TestTrue(TEXT("One of them is a Cruiser (set up)"), R.CountKind(EEnforcerKind::Cruiser) >= 1);
	const TArray<AEnforcerShip*>& L = R.H->GetEnforcers();
	for (int32 i = 0; i < L.Num(); ++i)
	{
		const AEnforcerShip* A = L[i];
		const FVector2D LatA = R.Lateral(A);
		const float Clear = A->GetCollisionRadius() + R.P->GetShipRadius() + 100.f;
		TestTrue(FString::Printf(TEXT("Enforcer %d is clear of Pip's centre line (%.0f cm off, needs %.0f)"), i, LatA.Size(), Clear), LatA.Size() >= Clear);
		TestTrue(TEXT("Inside the tube with its whole body"), R.T->IsInside(A->GetActorLocation(), A->GetCollisionRadius()));
		for (int32 j = i + 1; j < L.Num(); ++j)
		{
			const AEnforcerShip* B = L[j];
			const float Sep = static_cast<float>(FVector::Dist(A->GetActorLocation(), B->GetActorLocation()));
			TestTrue(FString::Printf(TEXT("Enforcers %d and %d do not overlap (%.0f cm apart)"), i, j, Sep), Sep >= A->GetCollisionRadius() + B->GetCollisionRadius());
			TestTrue(TEXT("They sit in different places across the tube"), (R.Lateral(A) - R.Lateral(B)).Size() > 100.f);
		}
	}
	return true;
}

// ---------------------------------------------------------------- speed

namespace EnfTest
{
	/** Average along-tunnel speed of an actor over Seconds, with the rig running. */
	inline float AlongSpeed(FEnfRig& R, const AActor* A, float Seconds)
	{
		const float D0 = R.DistOf(A);
		R.Run(Seconds);
		return (R.DistOf(A) - D0) / Seconds;
	}
}

ENF_TEST(FEnfSpeedCruise, "Test.Enforcer.Speed.TheyKeepPaceWithPipAtCruiseSpeed")
bool FEnfSpeedCruise::RunTest(const FString&)
{
	FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->AddHeat(1.f);
	if (!TestTrue(TEXT("On station"), R.WaitOnStation(R.H->ChaserCount, 15.f))) { return false; }
	R.Run(2.f);
	const float PipD0 = R.Dist();
	TArray<float> D0;
	for (const AEnforcerShip* E : R.H->GetEnforcers()) { D0.Add(R.DistOf(E)); }
	R.Run(2.f);
	const float PipSpeed = (R.Dist() - PipD0) / 2.f;
	TestTrue(FString::Printf(TEXT("Pip cruises (set up): %.0f cm/s"), PipSpeed), PipSpeed > 0.9f * R.P->GetFlightModel().TopSpeed);
	for (int32 i = 0; i < R.H->GetEnforcers().Num(); ++i)
	{
		const float S = (R.DistOf(R.H->GetEnforcers()[i]) - D0[i]) / 2.f;
		TestTrue(FString::Printf(TEXT("Enforcer %d keeps pace: %.0f vs %.0f cm/s"), i, S, PipSpeed), FMath::Abs(S - PipSpeed) <= 0.05f * PipSpeed);
	}
	return true;
}

ENF_TEST(FEnfSpeedBoost, "Test.Enforcer.Speed.TheyKeepPaceWithPipWhileBoosting")
bool FEnfSpeedBoost::RunTest(const FString&)
{
	FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->AddHeat(1.f);
	if (!TestTrue(TEXT("On station"), R.WaitOnStation(R.H->ChaserCount, 15.f))) { return false; }
	const float Lo = R.H->StationAheadMinCm - 2.f * R.H->StationToleranceCm;
	const float Hi = R.H->StationAheadMaxCm + 2.f * R.H->StationToleranceCm;
	R.bBoost = true;
	bool bAhead = true, bBand = true;
	for (int32 i = 0; i < 3 * 60; ++i)   // the first 3 s: the ship accelerates, they never end up behind it
	{
		R.Run(Frame);
		for (const AEnforcerShip* E : R.H->GetEnforcers()) { bAhead = bAhead && R.AheadOf(E) > E->GetCollisionRadius() + R.P->GetShipRadius(); }
	}
	const float PipD0 = R.Dist();
	TArray<float> D0;
	for (const AEnforcerShip* E : R.H->GetEnforcers()) { D0.Add(R.DistOf(E)); }
	for (int32 i = 0; i < 2 * 60; ++i)
	{
		R.Run(Frame);
		for (const AEnforcerShip* E : R.H->GetEnforcers()) { bAhead = bAhead && R.AheadOf(E) > E->GetCollisionRadius() + R.P->GetShipRadius(); bBand = bBand && R.AheadOf(E) >= Lo && R.AheadOf(E) <= Hi; }
	}
	const float PipSpeed = (R.Dist() - PipD0) / 2.f;
	TestTrue(FString::Printf(TEXT("Pip is boosting (set up): %.0f cm/s over cruise %.0f"), PipSpeed, R.P->GetFlightModel().TopSpeed), PipSpeed > 1.25f * R.P->GetFlightModel().TopSpeed);
	TestTrue(TEXT("They were never behind the ship or on it"), bAhead);
	TestTrue(TEXT("Between 3 s and 5 s of boost they are back in the station band"), bBand);
	for (int32 i = 0; i < R.H->GetEnforcers().Num(); ++i)
	{
		const float S = (R.DistOf(R.H->GetEnforcers()[i]) - D0[i]) / 2.f;
		TestTrue(FString::Printf(TEXT("Enforcer %d keeps pace at boost: %.0f vs %.0f cm/s"), i, S, PipSpeed), FMath::Abs(S - PipSpeed) <= 0.06f * PipSpeed);
	}
	return true;
}

// ---------------------------------------------------------------- Warp

namespace EnfTest
{
	/** Heat 1, settle on station, Warp, and time the Enforcers' return to station from the end of the jump. */
	inline bool CheckWarpRetake(FAutomationTestBase& Test, float RetakeSec, float MinSec, float MaxSec)
	{
		FEnfRig R;
		if (!Test.TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		R.H->RetakeStationSec = RetakeSec;
		R.H->AddHeat(1.f);
		if (!Test.TestTrue(TEXT("On station"), R.WaitOnStation(R.H->ChaserCount, 15.f))) { return false; }
		R.Run(1.f);
		const float Hull = R.P->GetHull();
		if (!Test.TestTrue(TEXT("The Warp fires"), R.Style(EStyleAbility::Warp))) { return false; }
		R.W.Tick(Frame * 3.f);
		for (const AEnforcerShip* E : R.H->GetEnforcers()) { Test.TestFalse(TEXT("A Warp breaks station-keeping at once"), E->IsOnStation()); }
		bool bInside = true;
		int32 Guard = 0;
		while (R.P->IsWarping() && Guard++ < 6 * 60) { R.W.Tick(Frame); for (const AEnforcerShip* E : R.H->GetEnforcers()) { bInside = bInside && R.T->IsInside(E->GetActorLocation()); } }
		if (!Test.TestFalse(TEXT("The jump ended within 6 s (set up)"), R.P->IsWarping())) { return false; }
		bool bAnyOn = false;
		for (const AEnforcerShip* E : R.H->GetEnforcers()) { bAnyOn = bAnyOn || E->IsOnStation(); }
		Test.TestFalse(TEXT("When the jump ends they are not back on station yet: they fell behind"), bAnyOn);
		float Back = -1.f;
		for (int32 i = 0; i < 12 * 60; ++i)
		{
			bool bAll = R.H->GetEnforcers().Num() >= 1;
			for (const AEnforcerShip* E : R.H->GetEnforcers())
			{
				bAll = bAll && E->IsOnStation() && R.AheadOf(E) >= R.H->StationAheadMinCm - R.H->StationToleranceCm && R.AheadOf(E) <= R.H->StationAheadMaxCm + R.H->StationToleranceCm;
				bInside = bInside && R.T->IsInside(E->GetActorLocation());
			}
			if (bAll) { Back = i * Frame; break; }
			R.Run(Frame);
		}
		if (!Test.TestTrue(TEXT("They catch up and re-take station within 12 s"), Back >= 0.f)) { return false; }
		Test.TestTrue(FString::Printf(TEXT("Back on station %.2f s after the jump (expected %.1f to %.1f)"), Back, MinSec, MaxSec), Back >= MinSec && Back <= MaxSec);
		Test.TestTrue(TEXT("They stayed inside the tube while catching up"), bInside);
		Test.TestEqual(TEXT("Passing Pip did not cost hull (no collision)"), R.P->GetHull(), Hull);
		Test.TestTrue(TEXT("Nor speed"), R.P->GetSecondsSinceSpeedLoss() > 1.0e5f);
		return true;
	}
}

ENF_TEST(FEnfWarpRetake, "Test.Enforcer.Warp.AWarpBreaksStationAndTheyRetakeItInAboutFourSeconds")
bool FEnfWarpRetake::RunTest(const FString&)
{
	return CheckWarpRetake(*this, 4.f, 1.f, 5.5f);
}

ENF_TEST(FEnfWarpRetakeTuned, "Test.Enforcer.Warp.TheRetakeTimeIsATunable")
bool FEnfWarpRetakeTuned::RunTest(const FString&)
{
	return CheckWarpRetake(*this, 8.f, 4.f, 9.5f);
}

// ---------------------------------------------------------------- bolts

ENF_TEST(FEnfBoltsBelowTwo, "Test.Enforcer.Bolts.NoBoltsBelowTwoStars")
bool FEnfBoltsBelowTwo::RunTest(const FString&)
{
	FEnfRig R(false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->AddHeat(1.5f);
	if (!TestTrue(TEXT("On station"), R.WaitOnStation(R.H->ChaserCount, 15.f))) { return false; }
	int32 MostBolts = 0;
	for (int32 i = 0; i < 12 * 60; ++i) { R.Run(Frame); MostBolts = FMath::Max(MostBolts, LiveBolts(R.W.World).Num()); }
	TestEqual(TEXT("No bolt in 12 s at 1.5 stars"), MostBolts, 0);
	TestEqual(TEXT("No hull lost"), R.P->GetHull(), R.P->GetMaxHull());
	return true;
}

ENF_TEST(FEnfBoltFlies, "Test.Enforcer.Bolts.ABoltIsAProjectileFiredBackwardsAtPipWithTravelTime")
bool FEnfBoltFlies::RunTest(const FString&)
{
	FEnfRig R(false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->ChaserCount = 1;
	R.H->AddHeat(2.f);
	AEnforcerBolt* Bolt = nullptr;
	for (int32 i = 0; i < 15 * 60 && !Bolt; ++i)
	{
		R.Run(Frame);
		const TArray<AEnforcerBolt*> B = LiveBolts(R.W.World);
		if (B.Num() > 0) { Bolt = B[0]; }
	}
	if (!TestNotNull(TEXT("An Enforcer fires within 15 s at 2 stars"), Bolt)) { return false; }
	TestEqual(TEXT("The hull is untouched on the frame the bolt appears (not hitscan)"), R.P->GetHull(), R.P->GetMaxHull());
	const AEnforcerShip* Shooter = R.H->GetEnforcers().Num() > 0 ? R.H->GetEnforcers()[0] : nullptr;
	if (Shooter) { TestTrue(TEXT("It starts at the Enforcer"), FVector::Dist(Bolt->GetActorLocation(), Shooter->GetActorLocation()) < 2500.f); }
	const FVector P0 = Bolt->GetActorLocation();
	TWeakObjectPtr<AEnforcerBolt> Weak(Bolt);
	R.Run(Frame);
	if (TestTrue(TEXT("It is still flying a frame later"), Weak.IsValid()))
	{
		const FVector V = (Weak->GetActorLocation() - P0) / Frame;
		TestTrue(FString::Printf(TEXT("It moves (%.0f cm/s) and backwards, down the tunnel towards the ship (%.0f)"), V.Size(), V.X), V.Size() > 3000.f && V.Size() < 80000.f && V.X < -1000.f);
	}
	int32 Frames = 1;
	while (R.P->GetHull() >= R.P->GetMaxHull() - 0.001f && Frames < 3 * 60) { R.Run(Frame); ++Frames; }
	TestEqual(TEXT("It hit and cost a shot's hull"), R.P->GetHull(), R.P->GetMaxHull() - R.H->ShootDamage);
	TestTrue(FString::Printf(TEXT("It took %.2f s to arrive: a projectile, not a hitscan"), Frames * Frame), Frames * Frame >= 0.1f);
	return true;
}

ENF_TEST(FEnfBoltDodge, "Test.Enforcer.Bolts.APipThatLeavesTheLineIsNotHit")
bool FEnfBoltDodge::RunTest(const FString&)
{
	FEnfRig R(false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->ChaserCount = 1;
	R.H->AddHeat(2.f);
	AEnforcerBolt* Bolt = nullptr;
	for (int32 i = 0; i < 15 * 60 && !Bolt; ++i)
	{
		R.Run(Frame);
		const TArray<AEnforcerBolt*> B = LiveBolts(R.W.World);
		if (B.Num() > 0) { Bolt = B[0]; }
	}
	if (!TestNotNull(TEXT("An Enforcer fires"), Bolt)) { return false; }
	TWeakObjectPtr<AEnforcerBolt> Weak(Bolt);
	R.P->SetActorLocation(R.P->GetActorLocation() + FVector(0.f, 3000.f, 0.f));   // out of the line of fire (the tunnel Right is +Y)
	TestTrue(TEXT("Still inside the tube (set up)"), R.T->IsInside(R.P->GetActorLocation()));
	int32 Frames = 0;
	while (Weak.IsValid() && Frames < 4 * 60) { R.Run(Frame); ++Frames; }
	TestFalse(TEXT("The bolt is gone (it flew past)"), Weak.IsValid());
	TestEqual(TEXT("And it did not hit"), R.P->GetHull(), R.P->GetMaxHull());
	return true;
}
