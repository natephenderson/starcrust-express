// T-164 (code task T-165): helpers and tunable thresholds for the M4 city camera tests. Tests: M4CameraTests.cpp. Run: python tools/ci/run_tests.py Test.M4Camera
// Spec: design/design_doc.md "Camera" (Look back bullet, "In the city (T-155)": collision-aware spring arm, look-ahead into corners, shorter arm and different FOV in alleys,
// barrel-roll and up-vector rules kept) and Milestones M4 go/no-go item 3 (no clipping through a wall in the test alley, no snap more than a few times per 10 minutes).
// Written before the code exists. It compiles against the CURRENT pawn: the tests need no new names. They read ACrustBucketPawn::Camera / SpringArm and the flight model only.
//
// HOW THE TESTS WORK. A transient game world (FRig from M4CollisionHelpers.h), simple BlockAll box walls and a floor, and a real ACrustBucketPawn flown by a steering bot (below) that follows
// a polyline at 60 Hz fixed frames. The bot brakes before corners, uses the sharp-turn button and steers with SetDebugInput, so a corner can be taken in a 55 m alley. Each frame the harness
// measures the camera against the world, then every test asserts a share of the measurements. The corridors use the city's own widths (M4City: 55 m tight alley, 70 m alley).
//   * One test (Test.M4Camera.City.*) rebuilds the real M4_CityBlock buildings and floor as boxes (collision bounds of the tagged actors) and flies the tagged alleys.
//
// THE NUMBERS BELOW ARE QA'S TUNABLES. The Programmer may propose a change only with a task note to QA (never edit to make a test pass). All are about what the criteria say, not about feel.
//   kCamSphereCm        the camera's near-plane sphere. Must be inside the arm's own probe (ProbeSize 20) so a correct spring arm passes.
//   kLosGraceSec        the ship may be hidden behind geometry for at most this long in one stretch (a corner may block the view for a moment).
//   kSnapOffsetCm / kSnapRotDeg   one frame in which the camera-to-ship offset jumps by more than this, or the camera turns by more than this, is a "snap".
//   kSnapsPer10Min      the go/no-go budget ("no more than a few"). The long run scales it by its length.
//   kLeadMinDeg         the camera's view direction leads the ship's velocity direction into a sustained turn by at least this much (mean over the sustained part).
//   kAlleyArmShortenMinCm / kAlleyFovDiffMinDeg   the alley rule: in an alley the camera sits at least this much closer to the ship than in open space, and the FOV differs by at least this.
//   kReturnSec / kOffsetTolCm / kFovTolDeg        after leaving the alleys the camera is back at the open-space offset within this tolerance after this long.
// NOT AUTOMATED (Director to playtest): how the look-ahead feels, whether the alley FOV looks good, the barrel-roll camera in the city (the existing Test.Camera.* barrel roll and Test.Loop.Camera.* tests cover the
//   rules and must stay green: run them as the regression), the Look back view, speed lines and shake.
#pragma once

#include "M4CollisionHelpers.h"
#include "M4CityHelpers.h"
#include "M3ArtHelpers.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Algo/Reverse.h"

#define M4CAM_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define M4CAM_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, M4CAM_FLAGS)

namespace M4Cam
{
	using namespace M4Coll;

	// ------------------------------------------------------------------ tunable thresholds
	constexpr double kCamSphereCm = 15.0;
	constexpr double kLosGraceSec = 0.35;
	constexpr double kSnapOffsetCm = 220.0;        // per 1/60 s frame, camera-to-ship offset change (the Design Doc's own smoothness bound is 120 cm per frame for the kick)
	constexpr double kSnapRotDeg = 8.0;            // per frame (a hard turn is about 2 degrees per frame)
	constexpr double kSnapsPer10Min = 3.0;
	constexpr double kLongRunSec = 300.0;          // the long scripted alley run
	constexpr double kLeadMinDeg = 3.0, kLeadMaxDeg = 60.0;
	constexpr double kSustainedRateDegSec = 20.0, kSustainSec = 0.4;
	constexpr int32  kMinSustainedFrames = 30;
	constexpr double kAlleyArmShortenMinCm = 100.0, kAlleyFovDiffMinDeg = 1.0;
	constexpr double kReturnSec = 3.0, kOffsetTolCm = 120.0, kFovTolDeg = 0.6;
	constexpr double kTunnelMarginCm = 300.0;      // the same margin as TunnelCameraTests.cpp
	constexpr int32  kWarmupFrames = 30;           // the camera snaps to the ship on the first frames after spawn: not counted

	// ------------------------------------------------------------------ geometry
	constexpr double kWallThickCm = 2000.0, kWallHeightCm = 40000.0, kShipZCm = 3000.0;
	constexpr double kTightWidthCm = M4City::kTightAlleyCm, kAlleyWidthCm = M4City::kAlleyCm;
	constexpr double kHugCentreToWallCm = 450.0;   // the ship's CENTRE this far from the wall it hugs (inside the cushion band)

	inline void AddBox(FRig& Rig, const FBox& B)
	{
		if (!B.IsValid) { return; }
		AActor* A = Rig.W.World->SpawnActor<AActor>(AActor::StaticClass(), FTransform(FQuat::Identity, B.GetCenter()));
		UBoxComponent* C = NewObject<UBoxComponent>(A, TEXT("Box"));
		C->SetBoxExtent(B.GetExtent());
		C->SetCollisionProfileName(TEXT("BlockAll"));
		A->SetRootComponent(C);
		C->RegisterComponent();
		A->SetActorLocation(B.GetCenter());
	}
	inline void AddFloor(FRig& Rig, const FBox& Over) { AddBox(Rig, FBox(FVector(Over.Min.X, Over.Min.Y, -1000.0), FVector(Over.Max.X, Over.Max.Y, 0.0))); }

	/** Two walls of a straight alley along +X from X0 to X1, centred on y = Cy, with a floor. */
	inline void AddAlley(FRig& Rig, double X0, double X1, double Width, double Cy = 0.0)
	{
		const double H = Width * 0.5;
		AddBox(Rig, FBox(FVector(X0, Cy + H, 0.0), FVector(X1, Cy + H + kWallThickCm, kWallHeightCm)));
		AddBox(Rig, FBox(FVector(X0, Cy - H - kWallThickCm, 0.0), FVector(X1, Cy - H, kWallHeightCm)));
		AddFloor(Rig, FBox(FVector(X0, Cy - H - kWallThickCm, 0.0), FVector(X1, Cy + H + kWallThickCm, 0.0)));
	}

	/** A square ring alley: the centre line is a square of half side R, the alley is Width wide. Four 90 degree corners per lap. */
	inline void AddRing(FRig& Rig, double R, double Width)
	{
		const double H = Width * 0.5, O = R + H, I = R - H, T = kWallThickCm;
		AddBox(Rig, FBox(FVector(-I, -I, 0.0), FVector(I, I, kWallHeightCm)));                             // inner block
		AddBox(Rig, FBox(FVector(O, -O - T, 0.0), FVector(O + T, O + T, kWallHeightCm)));                  // outer +X
		AddBox(Rig, FBox(FVector(-O - T, -O - T, 0.0), FVector(-O, O + T, kWallHeightCm)));                // outer -X
		AddBox(Rig, FBox(FVector(-O, O, 0.0), FVector(O, O + T, kWallHeightCm)));                          // outer +Y
		AddBox(Rig, FBox(FVector(-O, -O - T, 0.0), FVector(O, -O, kWallHeightCm)));                        // outer -Y
		AddFloor(Rig, FBox(FVector(-O - T, -O - T, 0.0), FVector(O + T, O + T, 0.0)));
	}

	// ------------------------------------------------------------------ a polyline for the bot
	struct FPath
	{
		TArray<FVector> P;
		TArray<double> Cum;
		TArray<double> CornerS;            // arc length of every vertex that turns by 30 degrees or more

		void Build()
		{
			Cum.Reset();
			CornerS.Reset();
			double S = 0.0;
			for (int32 i = 0; i < P.Num(); ++i)
			{
				if (i > 0) { S += FVector::Dist(P[i - 1], P[i]); }
				Cum.Add(S);
				if (i > 0 && i + 1 < P.Num())
				{
					const FVector A = (P[i] - P[i - 1]).GetSafeNormal(), B = (P[i + 1] - P[i]).GetSafeNormal();
					if (FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(A, B), -1.0, 1.0))) >= 30.0) { CornerS.Add(S); }
				}
			}
		}
		double Length() const { return Cum.Num() ? Cum.Last() : 0.0; }
		FVector At(double S) const
		{
			if (P.Num() == 0) { return FVector::ZeroVector; }
			S = FMath::Clamp(S, 0.0, Length());
			for (int32 i = 1; i < P.Num(); ++i)
			{
				if (S <= Cum[i]) { const double L = FMath::Max(Cum[i] - Cum[i - 1], 1.0e-6); return FMath::Lerp(P[i - 1], P[i], (S - Cum[i - 1]) / L); }
			}
			return P.Last();
		}
		/** Arc length of the point on the path closest to X, searching only near Hint (the path may touch itself). */
		double Project(const FVector& X, double Hint) const
		{
			double Best = Hint, BestD = 1.0e18;
			for (int32 i = 1; i < P.Num(); ++i)
			{
				if (Cum[i] < Hint - 3000.0 || Cum[i - 1] > Hint + 20000.0) { continue; }
				const FVector D = P[i] - P[i - 1];
				const double L2 = FMath::Max(D.SizeSquared(), 1.0e-6);
				const double T = FMath::Clamp(FVector::DotProduct(X - P[i - 1], D) / L2, 0.0, 1.0);
				const double Dist = FVector::Dist(X, P[i - 1] + D * T);
				if (Dist < BestD) { BestD = Dist; Best = Cum[i - 1] + T * FMath::Sqrt(L2); }
			}
			return Best;
		}
		double NextCornerAfter(double S) const { for (double C : CornerS) { if (C > S) { return C; } } return 1.0e12; }
	};

	/** A path along +X at height Z from X0 to X1 and lateral offset Y. */
	inline FPath Straight(double X0, double X1, double Y = 0.0, double Z = kShipZCm)
	{
		FPath Pa;
		Pa.P = { FVector(X0, Y, Z), FVector(X1, Y, Z) };
		Pa.Build();
		return Pa;
	}
	/** Laps of the ring centre line, starting mid-side. bReverse flips the direction (so both a left and a right corner are flown). The last point is the end of the last lap. */
	inline FPath RingPath(double R, int32 Laps, bool bReverse, double Z = kShipZCm)
	{
		TArray<FVector> Lap = { FVector(0, -R, Z), FVector(R, -R, Z), FVector(R, R, Z), FVector(-R, R, Z), FVector(-R, -R, Z) };
		FPath Pa;
		Pa.P.Add(Lap[0]);
		for (int32 L = 0; L < Laps; ++L) { for (int32 i = 1; i < Lap.Num(); ++i) { Pa.P.Add(Lap[i]); } Pa.P.Add(Lap[0]); }
		if (bReverse) { Algo::Reverse(Pa.P); }
		Pa.Build();
		return Pa;
	}

	// ------------------------------------------------------------------ what a run measured
	struct FRun
	{
		bool bOk = false;
		int32 Frames = 0, ClipFrames = 0;
		FVector FirstClip = FVector::ZeroVector;
		double FirstClipT = -1.0;
		double LongestBlockedSec = 0.0, TotalBlockedSec = 0.0;
		int32 Snaps = 0;
		double FirstSnapT = -1.0, WorstOffsetJumpCm = 0.0, WorstRotDeg = 0.0;
		double Duration = 0.0, Progress = 0.0;
		int32 SustainedFrames[2] = { 0, 0 };           // [0] turns one way, [1] the other (sign of the yaw rate)
		double LeadSum[2] = { 0.0, 0.0 };              // sum of the lead (degrees, positive = into the turn) over the sustained frames
		double MaxLead = -1.0e9;
		double MinBehindDot = 1.0e9;                   // dot(ship - camera, ship forward) normalised, at the worst frame
		int32 HullHits = 0;
		double MaxHullLost = 0.0;
		// end state in the ship's local frame, sampled over the last Window seconds (filled by the tests that ask)
		double SampleDistSum = 0.0, SampleFovSum = 0.0;
		FVector SampleOffsetSum = FVector::ZeroVector;
		int32 Samples = 0;
		double Dist() const { return Samples ? SampleDistSum / Samples : 0.0; }
		double Fov() const { return Samples ? SampleFovSum / Samples : 0.0; }
		FVector Offset() const { return Samples ? SampleOffsetSum / Samples : FVector::ZeroVector; }
		double Lead(int32 Side) const { return SustainedFrames[Side] ? LeadSum[Side] / SustainedFrames[Side] : 0.0; }
	};

	struct FRunOpts
	{
		double MaxSec = 120.0;
		bool bCheckGeometry = true;          // overlap and line-of-sight tests against the world boxes (off in the tunnel, whose shell has no collision)
		double SampleFromX = 1.0e18, SampleToX = 1.0e18;   // frames with ship X in this range feed the Sample* fields
		double SampleFromSec = -1.0, SampleToSec = -1.0;   // or a time range
		bool bSnappy = true;
		double Z = kShipZCm;
		TFunction<void(FRig&, double /*t*/)> OnFrame;
	};

	inline double WrapDeg(double D) { while (D > 180.0) { D -= 360.0; } while (D < -180.0) { D += 360.0; } return D; }
	inline double YawDeg(const FVector& V) { return FMath::RadiansToDegrees(FMath::Atan2(V.Y, V.X)); }

	/** Spawns a pawn on the path start, flies the bot along the path and measures the camera every frame. Returns when the path is done, the pawn is dead or MaxSec passes. */
	inline FRun Fly(FAutomationTestBase& T, FRig& Rig, const FPath& Path, const FRunOpts& O = FRunOpts())
	{
		FRun R;
		if (!T.TestTrue(TEXT("Test world"), Rig.Ready())) { return R; }
		const float Dt = 1.f / 60.f;
		FPawnOpts PO;
		PO.bSnappy = O.bSnappy;
		Rig.SpawnPawn(Path.P[0], (Path.P[1] - Path.P[0]), PO);
		if (!T.TestNotNull(TEXT("Pawn"), Rig.Pawn)) { return R; }
		ACrustBucketPawn* P = Rig.Pawn;
		R.bOk = true;
		UWorld* World = Rig.W.World;
		const double ShipR = P->GetShipRadius();

		double S = 0.0, T0 = 0.0, BlockedRun = 0.0;
		FVector PrevOffset = FVector::ZeroVector;
		FQuat PrevRot = FQuat::Identity;
		double PrevVelYaw = 0.0;
		double SustainT[2] = { 0.0, 0.0 };
		bool bHavePrev = false;
		const double CornerSpeed = 3500.0;

		while (T0 < O.MaxSec)
		{
			// ---- the bot
			const FVector Pos = Rig.Pos();
			const double Speed = Rig.Speed();
			S = Path.Project(Pos, S);
			if (S >= Path.Length() - 2500.0) { break; }
			const double Look = FMath::Clamp(Speed * 0.3, 1000.0, 3500.0);
			const FVector Target = Path.At(S + Look);
			const FVector Local = P->GetActorTransform().InverseTransformVectorNoScale(Target - Pos);
			const double YawErr = FMath::RadiansToDegrees(FMath::Atan2(Local.Y, Local.X));
			const double PitchErr = FMath::RadiansToDegrees(FMath::Atan2(Local.Z, FMath::Sqrt(Local.X * Local.X + Local.Y * Local.Y)));
			FShipInput In = FlightTest::MakeInput(false, FVector2D(FMath::Clamp(YawErr / 10.0, -1.0, 1.0), FMath::Clamp(PitchErr / 10.0, -1.0, 1.0)));
			const double ToCorner = Path.NextCornerAfter(S) - S;
			In.bBrake = Speed > CornerSpeed && ToCorner < 1500.0 + (Speed - CornerSpeed) * 2.5;
			In.bSharpTurnRight = YawErr > 20.0;
			In.bSharpTurnLeft = YawErr < -20.0;
			P->SetDebugInput(In);

			Rig.Step(Dt);
			T0 += Dt;
			++R.Frames;
			if (O.OnFrame) { O.OnFrame(Rig, T0); }
			if (P->IsBlownUp()) { break; }

			// ---- the camera
			const FVector Cam = P->Camera->GetComponentLocation();
			const FQuat CamRot = P->Camera->GetComponentQuat();
			const FVector ShipPos = Rig.Pos();
			const FVector Offset = Cam - ShipPos;
			if (R.Frames > kWarmupFrames)
			{
				if (O.bCheckGeometry)
				{
					if (M4City::Overlaps(World, Cam, FQuat::Identity, FCollisionShape::MakeSphere((float)kCamSphereCm)) > 0)
					{
						if (R.ClipFrames == 0) { R.FirstClip = Cam; R.FirstClipT = T0; }
						++R.ClipFrames;
					}
					const double D = Offset.Size();
					const bool bBlocked = D > 1.0 && M4City::CastAnything(World, Cam, -Offset, D) >= 0.0;
					if (bBlocked) { BlockedRun += Dt; R.TotalBlockedSec += Dt; R.LongestBlockedSec = FMath::Max(R.LongestBlockedSec, BlockedRun); }
					else { BlockedRun = 0.0; }
				}
				if (bHavePrev)
				{
					const double Jump = (Offset - PrevOffset).Size();
					const double Rot = FMath::RadiansToDegrees(CamRot.AngularDistance(PrevRot));
					R.WorstOffsetJumpCm = FMath::Max(R.WorstOffsetJumpCm, Jump);
					R.WorstRotDeg = FMath::Max(R.WorstRotDeg, Rot);
					if (Jump > kSnapOffsetCm || Rot > kSnapRotDeg) { if (R.Snaps == 0) { R.FirstSnapT = T0; } ++R.Snaps; }
				}
				R.MinBehindDot = FMath::Min(R.MinBehindDot, FVector::DotProduct((ShipPos - Cam).GetSafeNormal(), P->GetActorForwardVector()));

				// ---- look-ahead: the camera's yaw against the velocity's yaw, in the direction the velocity is turning
				const FVector V = Rig.Vel();
				if (V.Size2D() > 500.0)
				{
					const double VY = YawDeg(V);
					if (bHavePrev)
					{
						const double Rate = WrapDeg(VY - PrevVelYaw) / Dt;
						for (int32 Side = 0; Side < 2; ++Side)
						{
							const bool bThisWay = Side == 0 ? Rate >= kSustainedRateDegSec : Rate <= -kSustainedRateDegSec;
							SustainT[Side] = bThisWay ? SustainT[Side] + Dt : 0.0;
							if (SustainT[Side] >= kSustainSec)
							{
								const double Lead = WrapDeg(YawDeg(P->Camera->GetForwardVector()) - VY) * (Side == 0 ? 1.0 : -1.0);
								++R.SustainedFrames[Side];
								R.LeadSum[Side] += Lead;
								R.MaxLead = FMath::Max(R.MaxLead, Lead);
							}
						}
					}
					PrevVelYaw = VY;
				}
			}
			PrevOffset = Offset;
			PrevRot = CamRot;
			bHavePrev = true;

			const bool bInX = ShipPos.X >= O.SampleFromX && ShipPos.X <= O.SampleToX;
			const bool bInT = O.SampleFromSec >= 0.0 && T0 >= O.SampleFromSec && T0 <= O.SampleToSec;
			if (bInX || bInT)
			{
				R.SampleDistSum += Offset.Size();
				R.SampleFovSum += P->Camera->FieldOfView;
				R.SampleOffsetSum += P->GetActorTransform().InverseTransformVectorNoScale(Offset);
				++R.Samples;
			}
		}
		R.Duration = T0;
		R.Progress = Path.Length() > 0.0 ? S / Path.Length() : 0.0;
		R.MaxHullLost = P->GetHullDamageTaken();
		(void)ShipR;
		return R;
	}

	/** The same checks for every corridor run: not vacuous, never inside geometry. */
	inline bool ReachedTheEnd(FAutomationTestBase& T, const FRun& R, const TCHAR* Label)
	{
		return T.TestTrue(FString::Printf(TEXT("%s: the run is not vacuous, the ship flew the path to the end (%.0f percent in %.1f s)"), Label, R.Progress * 100.0, R.Duration), R.bOk && R.Progress >= 0.97);
	}
	inline void ExpectNoClip(FAutomationTestBase& T, const FRun& R, const TCHAR* Label)
	{
		T.TestEqual(FString::Printf(TEXT("%s: frames with the camera's %.0f cm near sphere inside geometry (first at t=%.2f s, %s)"), Label, kCamSphereCm, R.FirstClipT, *R.FirstClip.ToString()), R.ClipFrames, 0);
	}
	inline void ExpectInSight(FAutomationTestBase& T, const FRun& R, const TCHAR* Label)
	{
		T.TestTrue(FString::Printf(TEXT("%s: the ship is never hidden for more than %.2f s in one stretch (longest %.2f s, total %.2f s)"), Label, kLosGraceSec, R.LongestBlockedSec, R.TotalBlockedSec), R.LongestBlockedSec <= kLosGraceSec);
	}
}
