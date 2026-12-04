// T-164 (code task T-165): the M4 city camera. Thresholds, the steering bot and the measurements: M4CameraHelpers.h. Run: python tools/ci/run_tests.py Test.M4Camera
// Criteria -> test group:  1 no clipping -> NoClip.*   2 line of sight -> LineOfSight.*   3 look-ahead -> LookAhead.*   4 bounded snap -> Snap.*
//   5 normal behaviour preserved -> Open.*   the alley rule (Design Doc: shorter arm, different FOV in alleys) -> Alley.*   6 inside the Understreet tunnel -> Tunnel.*
// Each corridor run is flown once and shared by the groups that read it (a static cache), so the run time stays small.

#include "M4CameraHelpers.h"

using namespace M4Cam;

namespace
{
	double SnapBudget(double DurationSec) { return FMath::CeilToDouble(kSnapsPer10Min * DurationSec / 600.0); }

	// ------------------------------------------------------------------ the shared runs
	enum class EKind { Straight55, Straight70, HugLeft55, HugRight55, HugLeft70, HugRight70, Corner55, Corner55Rev, Corner70, Corner70Rev, Control, LeaveAlley };

	FString KindName(EKind K)
	{
		switch (K)
		{
		case EKind::Straight55: return TEXT("55 m alley, straight");
		case EKind::Straight70: return TEXT("70 m alley, straight");
		case EKind::HugLeft55: return TEXT("55 m alley, hugging one wall");
		case EKind::HugRight55: return TEXT("55 m alley, hugging the other wall");
		case EKind::HugLeft70: return TEXT("70 m alley, hugging one wall");
		case EKind::HugRight70: return TEXT("70 m alley, hugging the other wall");
		case EKind::Corner55: return TEXT("55 m alley, a lap of 90 degree corners");
		case EKind::Corner55Rev: return TEXT("55 m alley, a lap of 90 degree corners the other way");
		case EKind::Corner70: return TEXT("70 m alley, a lap of 90 degree corners");
		case EKind::Corner70Rev: return TEXT("70 m alley, a lap of 90 degree corners the other way");
		case EKind::Control: return TEXT("open space");
		default: return TEXT("55 m alley, then open space");
		}
	}

	constexpr double kAlleyLenCm = 125000.0, kRunLenCm = 110000.0, kRingR = 20000.0, kLeaveAtCm = 40000.0;
	/** Steady-state window of the straight runs: ship X from here to here (cruise speed for well over 2 s by then). */
	constexpr double kSteadyFromX = 60000.0, kSteadyToX = 90000.0, kAfterFromX = 75000.0, kAfterToX = 100000.0;

	FRun RunKind(FAutomationTestBase& T, EKind K)
	{
		static TMap<int32, FRun> Cache;
		if (const FRun* Hit = Cache.Find(static_cast<int32>(K))) { return *Hit; }
		FRig Rig;
		FRunOpts O;
		FPath Path;
		const bool b55 = K == EKind::Straight55 || K == EKind::HugLeft55 || K == EKind::HugRight55 || K == EKind::Corner55 || K == EKind::Corner55Rev || K == EKind::LeaveAlley;
		const double Width = b55 ? kTightWidthCm : kAlleyWidthCm;
		switch (K)
		{
		case EKind::Straight55: case EKind::Straight70:
			AddAlley(Rig, -5000.0, kAlleyLenCm, Width);
			Path = Straight(0.0, kRunLenCm);
			O.SampleFromX = kSteadyFromX; O.SampleToX = kSteadyToX;
			break;
		case EKind::HugLeft55: case EKind::HugLeft70: case EKind::HugRight55: case EKind::HugRight70:
		{
			const double Side = (K == EKind::HugLeft55 || K == EKind::HugLeft70) ? -1.0 : 1.0;
			AddAlley(Rig, -5000.0, kAlleyLenCm, Width);
			Path = Straight(0.0, kRunLenCm, Side * (Width * 0.5 - kHugCentreToWallCm));
			break;
		}
		case EKind::Corner55: case EKind::Corner70: case EKind::Corner55Rev: case EKind::Corner70Rev:
			AddRing(Rig, kRingR, Width);
			Path = RingPath(kRingR, 1, K == EKind::Corner55Rev || K == EKind::Corner70Rev);
			O.MaxSec = 180.0;
			break;
		case EKind::Control:
			Path = Straight(0.0, kRunLenCm);
			O.SampleFromX = kSteadyFromX; O.SampleToX = kSteadyToX;
			break;
		default:
			AddAlley(Rig, -5000.0, kLeaveAtCm, Width);
			Path = Straight(0.0, kRunLenCm);
			O.SampleFromX = kAfterFromX; O.SampleToX = kAfterToX;
			break;
		}
		const FRun R = Fly(T, Rig, Path, O);
		Cache.Add(static_cast<int32>(K), R);
		return R;
	}

	void CheckCorridor(FAutomationTestBase& T, EKind K, bool bClip, bool bSight)
	{
		const FRun R = RunKind(T, K);
		const FString L = KindName(K);
		if (!ReachedTheEnd(T, R, *L)) { return; }
		if (bClip) { ExpectNoClip(T, R, *L); }
		if (bSight) { ExpectInSight(T, R, *L); }
	}

	// ------------------------------------------------------------------ the real city block, rebuilt from boxes
	struct FCityBoxes
	{
		TArray<FBox> Boxes;
		FPath Tight, Alley;
		bool bOk = false;
	};
	FCityBoxes& CityBoxes(FAutomationTestBase& T)
	{
		static FCityBoxes C;
		static bool bDone = false;
		if (bDone) { return C; }
		bDone = true;
		UWorld* W = M4City::Load(T);
		if (!W) { return C; }
		const FName Tags[] = { M4City::Tag::Building(), M4City::Tag::Megatower(), M4City::Tag::Ground(), M4City::Tag::SkyBridge(), M4City::Tag::Balcony(), M4City::Tag::Rooftop(), M4City::Tag::RooftopPad() };
		for (TActorIterator<AActor> It(W); It; ++It)
		{
			bool bTagged = false;
			for (const FName& N : Tags) { bTagged = bTagged || It->ActorHasTag(N); }
			if (!bTagged) { continue; }
			TArray<UPrimitiveComponent*> Prims;
			It->GetComponents<UPrimitiveComponent>(Prims);
			for (const UPrimitiveComponent* P : Prims)
			{
				const ECollisionEnabled::Type E = P->GetCollisionEnabled();
				if (E == ECollisionEnabled::QueryAndPhysics || E == ECollisionEnabled::QueryOnly) { C.Boxes.Add(P->Bounds.GetBox()); }
			}
		}
		AActor* Block = M4City::One(W, M4City::Tag::Block());
		if (!Block) { T.AddError(TEXT("The M4Block actor is missing")); return C; }
		const FBox B = M4City::BoundsOf(Block);
		bool bGotTight = false, bGotAlley = false;
		for (const M4City::FStreet& S : M4City::Streets(W))
		{
			if (S.bAvenue) { continue; }
			const double Lo = (S.bAxisX ? B.Min.X : B.Min.Y) + 8000.0, Hi = (S.bAxisX ? B.Max.X : B.Max.Y) - 8000.0;
			FPath* Dst = S.bTight ? &C.Tight : &C.Alley;
			if ((S.bTight && bGotTight) || (!S.bTight && bGotAlley)) { continue; }
			Dst->P = { S.At(Lo, M4City::kProbeZCm), S.At(Hi, M4City::kProbeZCm) };
			Dst->Build();
			(S.bTight ? bGotTight : bGotAlley) = true;
		}
		T.TestTrue(TEXT("The city has the tagged tight alley and a 70 m alley"), bGotTight && bGotAlley);
		T.TestTrue(TEXT("The city has collision boxes to copy"), C.Boxes.Num() > 10);
		C.bOk = bGotTight && bGotAlley && C.Boxes.Num() > 10;
		return C;
	}

	FRun RunCity(FAutomationTestBase& T, bool bTight)
	{
		static TMap<int32, FRun> Cache;
		if (const FRun* Hit = Cache.Find(bTight ? 1 : 0)) { return *Hit; }
		FCityBoxes& C = CityBoxes(T);
		FRun R;
		if (C.bOk)
		{
			FRig Rig;
			for (const FBox& B : C.Boxes) { AddBox(Rig, B); }
			FRunOpts O;
			O.Z = M4City::kProbeZCm;
			R = Fly(T, Rig, bTight ? C.Tight : C.Alley, O);
		}
		Cache.Add(bTight ? 1 : 0, R);
		return R;
	}

	// ------------------------------------------------------------------ the Understreet tunnel
	FPath ArcPath(double RunInCm, double ArcR, double Spacing = 2000.0)
	{
		FPath Pa;
		for (double X = 0.0; X < RunInCm; X += Spacing) { Pa.P.Add(FVector(X, 0.0, 0.0)); }
		const int32 N = FMath::CeilToInt(ArcR * HALF_PI / Spacing);
		for (int32 i = 0; i <= N; ++i)
		{
			const double A = HALF_PI * i / N;
			Pa.P.Add(FVector(RunInCm + ArcR * FMath::Sin(A), ArcR * (1.0 - FMath::Cos(A)), 0.0));
		}
		const FVector End = Pa.P.Last();
		const FVector Dir(0.0, 1.0, 0.0);
		for (double D = Spacing; D <= RunInCm; D += Spacing) { Pa.P.Add(End + Dir * D); }
		Pa.Build();
		return Pa;
	}

	struct FTunnelResult { FRun Run; int32 Outside = 0; bool bOk = false; };
	FTunnelResult RunTunnel(FAutomationTestBase& T, bool bBend)
	{
		FTunnelResult Res;
		FRig Rig;
		ATunnelTrack* Tube = nullptr;
		FPath Path;
		if (bBend)
		{
			Path = ArcPath(30000.0, 30000.0);
			Tube = Rig.W.Spawn<ATunnelTrack>();
			if (Tube) { Tube->BuildFromPoints(Path.P, 6000.f); }
		}
		else
		{
			Tube = M3Art::StraightTrack(Rig.W, 6000.f, 120000.f);
			Path = Straight(0.0, 118000.0, 0.0, 0.0);
		}
		if (!T.TestNotNull(TEXT("Tunnel"), Tube)) { return Res; }
		Tube->bClampOnlyInsideVolume = true;
		FRunOpts O;
		O.bCheckGeometry = false;
		O.Z = 0.0;
		int32 Outside = 0;
		O.OnFrame = [&](FRig& R, double Sec)
		{
			if (Sec > kWarmupFrames / 60.0 && !Tube->IsInside(R.Pawn->Camera->GetComponentLocation(), (float)kTunnelMarginCm)) { ++Outside; }
		};
		Res.Run = Fly(T, Rig, Path, O);
		Res.Outside = Outside;
		Res.bOk = Res.Run.bOk;
		return Res;
	}
}

// ===================================================================== 1 + 2: no clipping, line of sight

M4CAM_TEST(FM4CamNoClip55, "Test.M4Camera.NoClip.FlyingDownThe55MetreAlleyTheCameraSphereIsNeverInsideGeometry")
bool FM4CamNoClip55::RunTest(const FString&) { CheckCorridor(*this, EKind::Straight55, true, false); return true; }

M4CAM_TEST(FM4CamNoClip70, "Test.M4Camera.NoClip.FlyingDownThe70MetreAlleyTheCameraSphereIsNeverInsideGeometry")
bool FM4CamNoClip70::RunTest(const FString&) { CheckCorridor(*this, EKind::Straight70, true, false); return true; }

M4CAM_TEST(FM4CamNoClipHug55, "Test.M4Camera.NoClip.HuggingEitherWallOfThe55MetreAlleyTheCameraSphereIsNeverInsideGeometry")
bool FM4CamNoClipHug55::RunTest(const FString&) { CheckCorridor(*this, EKind::HugLeft55, true, false); CheckCorridor(*this, EKind::HugRight55, true, false); return true; }

M4CAM_TEST(FM4CamNoClipHug70, "Test.M4Camera.NoClip.HuggingEitherWallOfThe70MetreAlleyTheCameraSphereIsNeverInsideGeometry")
bool FM4CamNoClipHug70::RunTest(const FString&) { CheckCorridor(*this, EKind::HugLeft70, true, false); CheckCorridor(*this, EKind::HugRight70, true, false); return true; }

M4CAM_TEST(FM4CamNoClipCorner55, "Test.M4Camera.NoClip.ThroughThe90DegreeCornersOfThe55MetreAlleyInBothDirectionsTheCameraSphereIsNeverInsideGeometry")
bool FM4CamNoClipCorner55::RunTest(const FString&) { CheckCorridor(*this, EKind::Corner55, true, false); CheckCorridor(*this, EKind::Corner55Rev, true, false); return true; }

M4CAM_TEST(FM4CamNoClipCorner70, "Test.M4Camera.NoClip.ThroughThe90DegreeCornersOfThe70MetreAlleyInBothDirectionsTheCameraSphereIsNeverInsideGeometry")
bool FM4CamNoClipCorner70::RunTest(const FString&) { CheckCorridor(*this, EKind::Corner70, true, false); CheckCorridor(*this, EKind::Corner70Rev, true, false); return true; }

M4CAM_TEST(FM4CamNoClipCity, "Test.M4Camera.NoClip.FlyingTheRealTightAlleyAndThe70MetreAlleyOfTheCityBlockTheCameraSphereIsNeverInsideGeometry")
bool FM4CamNoClipCity::RunTest(const FString&)
{
	for (const bool bTight : { true, false })
	{
		const FRun R = RunCity(*this, bTight);
		const TCHAR* L = bTight ? TEXT("City tight alley") : TEXT("City 70 m alley");
		if (ReachedTheEnd(*this, R, L)) { ExpectNoClip(*this, R, L); }
	}
	return true;
}

M4CAM_TEST(FM4CamSight55, "Test.M4Camera.LineOfSight.TheShipStaysVisibleInThe55MetreAlleyStraightHuggingAndAroundCorners")
bool FM4CamSight55::RunTest(const FString&)
{
	for (const EKind K : { EKind::Straight55, EKind::HugLeft55, EKind::HugRight55, EKind::Corner55, EKind::Corner55Rev }) { CheckCorridor(*this, K, false, true); }
	return true;
}

M4CAM_TEST(FM4CamSight70, "Test.M4Camera.LineOfSight.TheShipStaysVisibleInThe70MetreAlleyStraightHuggingAndAroundCorners")
bool FM4CamSight70::RunTest(const FString&)
{
	for (const EKind K : { EKind::Straight70, EKind::HugLeft70, EKind::HugRight70, EKind::Corner70, EKind::Corner70Rev }) { CheckCorridor(*this, K, false, true); }
	return true;
}

M4CAM_TEST(FM4CamSightCity, "Test.M4Camera.LineOfSight.TheShipStaysVisibleInTheRealAlleysOfTheCityBlock")
bool FM4CamSightCity::RunTest(const FString&)
{
	for (const bool bTight : { true, false })
	{
		const FRun R = RunCity(*this, bTight);
		const TCHAR* L = bTight ? TEXT("City tight alley") : TEXT("City 70 m alley");
		if (ReachedTheEnd(*this, R, L)) { ExpectInSight(*this, R, L); }
	}
	return true;
}

// ===================================================================== 3: look-ahead into corners

namespace
{
	void CheckLead(FAutomationTestBase& T, EKind K)
	{
		const FRun R = RunKind(T, K);
		const FString L = KindName(K);
		if (!ReachedTheEnd(T, R, *L)) { return; }
		const int32 Side = R.SustainedFrames[0] >= R.SustainedFrames[1] ? 0 : 1;
		if (!T.TestTrue(FString::Printf(TEXT("%s: the ship turned for long enough to measure (%d sustained frames)"), *L, R.SustainedFrames[Side]), R.SustainedFrames[Side] >= kMinSustainedFrames)) { return; }
		T.TestTrue(FString::Printf(TEXT("%s: through a sustained turn the camera view leads the velocity into the turn by at least %.1f degrees on average (mean %.2f)"), *L, kLeadMinDeg, R.Lead(Side)), R.Lead(Side) >= kLeadMinDeg);
		T.TestTrue(FString::Printf(TEXT("%s: and never by more than %.0f degrees, so the ship stays in the frame (max %.1f)"), *L, kLeadMaxDeg, R.MaxLead), R.MaxLead <= kLeadMaxDeg);
	}
}

M4CAM_TEST(FM4CamLead55, "Test.M4Camera.LookAhead.InThe55MetreAlleyCornersTheCameraViewLeadsTheVelocityIntoTheTurnBothWays")
bool FM4CamLead55::RunTest(const FString&) { CheckLead(*this, EKind::Corner55); CheckLead(*this, EKind::Corner55Rev); return true; }

M4CAM_TEST(FM4CamLead70, "Test.M4Camera.LookAhead.InThe70MetreAlleyCornersTheCameraViewLeadsTheVelocityIntoTheTurnBothWays")
bool FM4CamLead70::RunTest(const FString&) { CheckLead(*this, EKind::Corner70); CheckLead(*this, EKind::Corner70Rev); return true; }

// ===================================================================== 4: bounded snap

M4CAM_TEST(FM4CamSnapShort, "Test.M4Camera.Snap.NoSnapInTheStraightHuggingAndCornerAlleyRuns")
bool FM4CamSnapShort::RunTest(const FString&)
{
	for (const EKind K : { EKind::Straight55, EKind::Straight70, EKind::HugLeft55, EKind::HugRight55, EKind::HugLeft70, EKind::HugRight70, EKind::Corner55, EKind::Corner55Rev, EKind::Corner70, EKind::Corner70Rev })
	{
		const FRun R = RunKind(*this, K);
		if (!ReachedTheEnd(*this, R, *KindName(K))) { continue; }
		TestTrue(FString::Printf(TEXT("%s: snaps %d within the budget %.0f for %.0f s (first at t=%.2f s; worst offset jump %.0f cm, worst turn %.1f degrees per frame)"), *KindName(K), R.Snaps, SnapBudget(R.Duration), R.Duration, R.FirstSnapT, R.WorstOffsetJumpCm, R.WorstRotDeg), R.Snaps <= SnapBudget(R.Duration));
	}
	return true;
}

M4CAM_TEST(FM4CamSnapLong, "Test.M4Camera.Snap.ALongScriptedRunAroundTheAlleyRingStaysWithinTheSnapBudgetPer10Minutes")
bool FM4CamSnapLong::RunTest(const FString&)
{
	FRig Rig;
	AddRing(Rig, kRingR, kTightWidthCm);
	FRunOpts O;
	O.MaxSec = kLongRunSec * 2.0;
	// Laps until the run is at least kLongRunSec long: a lap of this ring is about 1600 m with four braked corners.
	const FPath Path = RingPath(kRingR, 14, false);
	const FRun R = Fly(*this, Rig, Path, O);
	if (!TestTrue(FString::Printf(TEXT("The run lasted at least %.0f s (%.1f s, %.0f percent of the path)"), kLongRunSec, R.Duration, R.Progress * 100.0), R.bOk && R.Duration >= kLongRunSec)) { return false; }
	const double Budget = SnapBudget(R.Duration);
	TestTrue(FString::Printf(TEXT("Snaps %d over %.0f s stay within %.0f (%.0f per 10 minutes); first at t=%.2f s, worst offset jump %.0f cm, worst turn %.1f degrees per frame"), R.Snaps, R.Duration, Budget, kSnapsPer10Min, R.FirstSnapT, R.WorstOffsetJumpCm, R.WorstRotDeg), R.Snaps <= Budget);
	TestEqual(TEXT("and the camera is never inside geometry on the long run"), R.ClipFrames, 0);
	ExpectInSight(*this, R, TEXT("Long run"));
	return true;
}

M4CAM_TEST(FM4CamSnapCity, "Test.M4Camera.Snap.NoSnapFlyingTheRealAlleysOfTheCityBlock")
bool FM4CamSnapCity::RunTest(const FString&)
{
	for (const bool bTight : { true, false })
	{
		const FRun R = RunCity(*this, bTight);
		const TCHAR* L = bTight ? TEXT("City tight alley") : TEXT("City 70 m alley");
		if (!ReachedTheEnd(*this, R, L)) { continue; }
		TestTrue(FString::Printf(TEXT("%s: snaps %d within %.0f (worst offset jump %.0f cm, worst turn %.1f degrees per frame)"), L, R.Snaps, SnapBudget(R.Duration), R.WorstOffsetJumpCm, R.WorstRotDeg), R.Snaps <= SnapBudget(R.Duration));
	}
	return true;
}

// ===================================================================== 5: normal behaviour in the open

M4CAM_TEST(FM4CamOpenNormal, "Test.M4Camera.Open.InOpenSpaceTheCameraSitsBehindAndAboveTheShipAtTheNormalFov")
bool FM4CamOpenNormal::RunTest(const FString&)
{
	FRig Rig;
	FRunOpts O;
	double MaxFovErr = 0.0;
	O.SampleFromX = kSteadyFromX; O.SampleToX = kSteadyToX;
	O.OnFrame = [&](FRig& R, double Sec)
	{
		if (Sec > 3.0) { MaxFovErr = FMath::Max(MaxFovErr, (double)FMath::Abs(R.Pawn->Camera->FieldOfView - (R.Pawn->GetFlightModel().GetCameraFOV() + R.Pawn->GetCameraKickFOV()))); }
	};
	const FRun R = Fly(*this, Rig, Straight(0.0, kRunLenCm), O);
	if (!ReachedTheEnd(*this, R, TEXT("Open space"))) { return false; }
	const ACrustBucketPawn* D = GetDefault<ACrustBucketPawn>();
	const FVector Off = R.Offset();
	TestTrue(FString::Printf(TEXT("The camera is behind the ship (local X %.0f)"), Off.X), Off.X < 0.0);
	TestTrue(FString::Printf(TEXT("and above it (local Z %.0f)"), Off.Z), Off.Z > 0.0);
	TestTrue(FString::Printf(TEXT("at about the chase distance: %.0f cm, arm %.0f, up to %.0f cm of lag"), R.Dist(), (double)D->CameraArmLength, (double)D->CameraLagMaxCm), R.Dist() >= D->CameraArmLength * 0.8 && R.Dist() <= D->CameraArmLength + D->CameraLagMaxCm + 500.0);
	TestTrue(FString::Printf(TEXT("The FOV is the flight model's speed FOV plus the kick, as before (worst error %.2f degrees)"), MaxFovErr), MaxFovErr < 0.1);
	TestEqual(TEXT("Open space: no clipping and no snap"), R.ClipFrames + R.Snaps, 0);
	return true;
}

M4CAM_TEST(FM4CamOpenReturn, "Test.M4Camera.Open.AfterLeavingTheAlleyTheCameraReturnsToTheOpenSpaceOffsetAndFov")
bool FM4CamOpenReturn::RunTest(const FString&)
{
	const FRun Control = RunKind(*this, EKind::Control);
	const FRun Left = RunKind(*this, EKind::LeaveAlley);
	if (!ReachedTheEnd(*this, Control, TEXT("Open space control")) || !ReachedTheEnd(*this, Left, TEXT("Alley, then open"))) { return false; }
	if (!TestTrue(TEXT("Samples were taken"), Control.Samples > 10 && Left.Samples > 10)) { return false; }
	const double OffErr = (Left.Offset() - Control.Offset()).Size();
	TestTrue(FString::Printf(TEXT("%.0f s after the alley ends the camera offset is within %.0f cm of the open-space offset (off by %.0f cm: %s against %s)"), kReturnSec, kOffsetTolCm, OffErr, *Left.Offset().ToString(), *Control.Offset().ToString()), OffErr <= kOffsetTolCm);
	TestTrue(FString::Printf(TEXT("and the FOV within %.1f degrees (%.2f against %.2f)"), kFovTolDeg, Left.Fov(), Control.Fov()), FMath::Abs(Left.Fov() - Control.Fov()) <= kFovTolDeg);
	TestEqual(TEXT("Leaving the alley: no clipping"), Left.ClipFrames, 0);
	TestTrue(FString::Printf(TEXT("Leaving the alley: snaps %d within the budget"), Left.Snaps), Left.Snaps <= SnapBudget(Left.Duration));
	return true;
}

// ===================================================================== the alley rule: a shorter arm and a different FOV

namespace
{
	void CheckAlleyRule(FAutomationTestBase& T, EKind K)
	{
		const FRun Control = RunKind(T, EKind::Control);
		const FRun R = RunKind(T, K);
		const FString L = KindName(K);
		if (!ReachedTheEnd(T, R, *L) || !ReachedTheEnd(T, Control, TEXT("Open space control"))) { return; }
		if (!T.TestTrue(TEXT("Samples were taken"), R.Samples > 10 && Control.Samples > 10)) { return; }
		T.TestTrue(FString::Printf(TEXT("%s: the camera sits at least %.0f cm closer to the ship than in open space (%.0f cm against %.0f cm)"), *L, kAlleyArmShortenMinCm, R.Dist(), Control.Dist()), R.Dist() <= Control.Dist() - kAlleyArmShortenMinCm);
		T.TestTrue(FString::Printf(TEXT("%s: the FOV differs from open space by at least %.1f degrees (%.2f against %.2f)"), *L, kAlleyFovDiffMinDeg, R.Fov(), Control.Fov()), FMath::Abs(R.Fov() - Control.Fov()) >= kAlleyFovDiffMinDeg);
	}
}

M4CAM_TEST(FM4CamAlley55, "Test.M4Camera.Alley.InThe55MetreAlleyTheArmIsShorterAndTheFovDiffersFromOpenSpace")
bool FM4CamAlley55::RunTest(const FString&) { CheckAlleyRule(*this, EKind::Straight55); return true; }

M4CAM_TEST(FM4CamAlley70, "Test.M4Camera.Alley.InThe70MetreAlleyTheArmIsShorterAndTheFovDiffersFromOpenSpace")
bool FM4CamAlley70::RunTest(const FString&) { CheckAlleyRule(*this, EKind::Straight70); return true; }

// ===================================================================== 6: inside the Understreet tunnel

namespace
{
	void CheckTunnel(FAutomationTestBase& T, bool bBend)
	{
		const FTunnelResult Res = RunTunnel(T, bBend);
		const TCHAR* L = bBend ? TEXT("Tunnel, a 90 degree bend") : TEXT("Tunnel, straight");
		if (!Res.bOk || !ReachedTheEnd(T, Res.Run, L)) { return; }
		T.TestEqual(FString::Printf(TEXT("%s: frames with the camera less than %.0f cm inside the shell"), L, kTunnelMarginCm), Res.Outside, 0);
		T.TestTrue(FString::Printf(TEXT("%s: the camera stays behind the ship (worst dot %.2f)"), L, Res.Run.MinBehindDot), Res.Run.MinBehindDot > 0.0);
		T.TestTrue(FString::Printf(TEXT("%s: snaps %d within the budget %.0f (worst offset jump %.0f cm, worst turn %.1f degrees per frame)"), L, Res.Run.Snaps, SnapBudget(Res.Run.Duration), Res.Run.WorstOffsetJumpCm, Res.Run.WorstRotDeg), Res.Run.Snaps <= SnapBudget(Res.Run.Duration));
	}
}

M4CAM_TEST(FM4CamTunnelStraight, "Test.M4Camera.Tunnel.InsideAStraightUnderstreetTunnelTheCameraStaysInsideBehindAndSmooth")
bool FM4CamTunnelStraight::RunTest(const FString&) { CheckTunnel(*this, false); return true; }

M4CAM_TEST(FM4CamTunnelBend, "Test.M4Camera.Tunnel.InsideAnUnderstreetTunnelBendTheCameraStaysInsideBehindAndSmooth")
bool FM4CamTunnelBend::RunTest(const FString&) { CheckTunnel(*this, true); return true; }
