// T-066 (code task T-067): the chase camera must stay inside the warp tunnel. Written before the fix.
// Problem (T-048 handoff, work/T-048/tunnel_2.png): in tight bends the spring arm swings the camera outside the shell, because the shell has
// no collision, so the tube cannot be read.
//
// API the Programmer must provide (only ONE new name; everything else already exists):
//   ATunnelTrack::ShellOpacity   UPROPERTY(EditAnywhere, Category = "Tunnel") float ShellOpacity   // shell material Opacity, 0..1, default >= 0.2
//                                (T-048 left it at 0.10, too faint to read). It must be a public UPROPERTY on ATunnelTrack and the saved value in
//                                /Game/Maps/T2_TunnelGreybox must also be >= 0.2. Drives the M_TunnelShell "Opacity" parameter however the Programmer likes.
//
// How the camera is kept inside is NOT prescribed (clamp the camera to the tube, pull the arm in, a custom probe, ...). The tests only look at the
// result: ACrustBucketPawn::Camera->GetComponentLocation() after every world tick, against ATunnelTrack::IsInside.
//
// What the tests do. The T2 map is read from the level, its ControlPoints / RadiusProfile are copied into a track in a bare game world (the
// same way the other tunnel world tests build a track), and a real ACrustBucketPawn is flown through it by a steering bot that feeds
// ACrustBucketPawn::SetDebugInput (Steer.X yaw, Steer.Y pitch, bBoost), 60 Hz fixed frames:
//   * Centre bot: steers at a point about 0.7 s ahead on the centre line.
//   * Wall bot:   same, but aims at the OUTER wall of each bend (radius - 500 cm from the centre line, scaled by how sharp the bend is), so the ship
//                 hugs and scrapes the outside of every curve. That is the worst case for the camera.
//   Each bot runs the whole map at cruise and at boost (boost held from the start; the meter runs dry after about 8 s and the ship falls back to cruise,
//   so boost is also flown through the tightest bend of the map from 200 m before it, which is where it matters).
// Checked on every frame of every run:
//   1. Camera world location IsInside(cam, 300 cm): the camera is 3 m clear of the shell.
//   2. Smooth: |camera step| <= |ship step| + 500 cm (about speed*dt + 500).
//   3. Behind the ship: dot(ship - camera, ship forward) > 0. No pan or look back is used, so there is no exception.
//   4. Not vacuous: the ship really got to the end of the run section, and the ship itself never left the tube.
//
// Existing camera behaviour (barrel roll camera, loops follow the ship up, pan, look back, recentre) is covered by Test.Camera.* and
// Test.Loop.Camera.*: run those as the regression (python tools/ci/run_tests.py Test.Camera, then Test.Loop). They are not duplicated here.
//
// NOT AUTOMATED: how the camera looks and feels in a bend (Director playtest), whether the shell is pleasant to look through.

#include "Misc/AutomationTest.h"
#include "TunnelTrack.h"
#include "CrustBucketPawn.h"
#include "WorldTestHelpers.h"
#include "FlightTestHelpers.h"
#include "Misc/PackageName.h"
#include "Editor.h"
#include "FileHelpers.h"
#include "EngineUtils.h"
#include "Camera/CameraComponent.h"

#define TCAM_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define TCAM_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, TCAM_FLAGS)

namespace TunnelCam
{
	constexpr float CamMarginCm = 300.f;
	constexpr float JumpSlackCm = 500.f;
	constexpr float Dt = 1.f / 60.f;
	const TCHAR* const T2Path = TEXT("/Game/Maps/T2_TunnelGreybox");

	struct FMapTunnel
	{
		TArray<FVector> Points;
		TArray<FTunnelRadiusKey> Profile;
		float Radius = 6000.f;
		float ShellOpacity = -1.f;
		bool bOk = false;
	};

	/** Reads the saved tunnel out of the T2 map (editor world, not played). */
	inline FMapTunnel ReadT2(FAutomationTestBase& T)
	{
		FMapTunnel M;
		if (!T.TestTrue(TEXT("Map /Game/Maps/T2_TunnelGreybox exists"), FPackageName::DoesPackageExist(T2Path))) { return M; }
		if (!T.TestTrue(TEXT("Map loads"), FEditorFileUtils::LoadMap(T2Path, false, false))) { return M; }
		UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
		if (!T.TestNotNull(TEXT("Editor world"), World)) { return M; }
		ATunnelTrack* Track = nullptr;
		for (TActorIterator<ATunnelTrack> It(World); It; ++It) { Track = *It; break; }
		if (!T.TestNotNull(TEXT("The map has a tunnel track"), Track)) { return M; }
		M.Points = Track->ControlPoints;
		M.Profile = Track->RadiusProfile;
		M.Radius = Track->DefaultRadiusCm;
		M.ShellOpacity = Track->ShellOpacity;
		M.bOk = T.TestTrue(TEXT("The track has control points"), M.Points.Num() >= 2);
		return M;
	}

	inline ATunnelTrack* BuildTrack(FQaTestWorld& W, const FMapTunnel& M)
	{
		ATunnelTrack* T = W.Spawn<ATunnelTrack>();
		if (!T) { return nullptr; }
		if (M.Profile.Num() > 0) { T->BuildFromPoints(M.Points, M.Profile); }
		else { T->BuildFromPoints(M.Points, M.Radius); }
		return T;
	}

	/** Distance along the tunnel where the heading turns fastest (degrees per 20 m, measured over a 40 m window). */
	inline float FindTightestBend(const ATunnelTrack& T, float& OutDegPer20m)
	{
		float BestD = 0.f; OutDegPer20m = 0.f;
		for (float D = 2000.f; D < T.GetLengthCm() - 2000.f; D += 500.f)
		{
			const float A = FlightTest::AngleDeg(T.GetTunnelFrameAt(D - 1000.f).Forward, T.GetTunnelFrameAt(D + 1000.f).Forward) * 0.5f;
			if (A > OutDegPer20m) { OutDegPer20m = A; BestD = D; }
		}
		return BestD;
	}

	/** Steering bot. Aims at a point ahead on the centre line, optionally pushed out to the outer wall of the bend. */
	struct FBot
	{
		const ATunnelTrack* Track = nullptr;
		bool bHugOuterWall = false;
		bool bBoost = false;
		FVector LastOutDir = FVector::RightVector;

		FShipInput Decide(const ACrustBucketPawn& P, float SpeedCmPerSec)
		{
			const FVector Loc = P.GetActorLocation();
			const float D = Track->GetClosestDistanceAlongTunnel(Loc);
			const float Look = D + FMath::Max(3000.f, SpeedCmPerSec * 0.7f);
			const FTunnelFrame F = Track->GetTunnelFrameAt(Look);
			FVector Target = F.Center;
			if (bHugOuterWall)
			{
				const FVector Bend = Track->GetTunnelFrameAt(Look + 1500.f).Forward - Track->GetTunnelFrameAt(Look - 1500.f).Forward;
				const FVector Perp = Bend - F.Forward * FVector::DotProduct(Bend, F.Forward);
				const float Sharp = static_cast<float>(Perp.Size());
				if (Sharp > 1.0e-4f) { LastOutDir = (-Perp / Sharp); }
				const float Scale = FMath::Clamp(Sharp / 0.05f, 0.f, 1.f);
				Target += LastOutDir * Scale * FMath::Max(0.f, Track->GetRadiusAt(Look) - 500.f);
			}
			const FVector Local = P.GetActorTransform().InverseTransformVectorNoScale(Target - Loc);
			const float YawErr = FMath::RadiansToDegrees(FMath::Atan2(static_cast<float>(Local.Y), static_cast<float>(Local.X)));
			const float PitchErr = FMath::RadiansToDegrees(FMath::Atan2(static_cast<float>(Local.Z), static_cast<float>(FVector2D(Local.X, Local.Y).Size())));
			return FlightTest::MakeInput(bBoost, FVector2D(FMath::Clamp(YawErr / 20.f, -1.f, 1.f), FMath::Clamp(PitchErr / 20.f, -1.f, 1.f)));
		}
	};

	struct FRunStats
	{
		int32 Frames = 0;
		int32 CameraOutside = 0;
		float FirstOutsideDist = -1.f;      // distance along the tunnel where the camera first left it
		float WorstOutsideCm = 0.f;         // how far past the margin line the camera got
		int32 Jumps = 0;
		float BiggestJumpExcessCm = 0.f;    // camera step minus (ship step + 500)
		int32 NotBehind = 0;
		int32 ShipOutside = 0;
		bool bFinite = true;
		float EndDist = 0.f;
		float MaxCameraStepCm = 0.f;
	};

	/** Flies the ship from StartDist to EndDist (or MaxSeconds) with the bot and samples the camera after every world tick. */
	inline FRunStats FlyRun(FQaTestWorld& W, const ATunnelTrack& Track, FBot Bot, float StartDist, float EndDist, float MaxSeconds)
	{
		FRunStats S;
		const FTunnelFrame F0 = Track.GetTunnelFrameAt(StartDist);
		ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>(F0.Center, FRotationMatrix::MakeFromXZ(F0.Forward, F0.Up).Rotator());
		if (!P || !P->Camera) { S.bFinite = false; return S; }
		Bot.Track = &Track;
		FVector PrevCam = FVector::ZeroVector, PrevShip = FVector::ZeroVector;
		float Speed = P->TopSpeed;   // T-071: the ship's cruise speed (11000), the bot's look-ahead uses it on the first frame
		const int32 MaxFrames = FMath::RoundToInt(MaxSeconds * 60.f);
		for (int32 i = 0; i < MaxFrames; ++i)
		{
			P->SetDebugInput(Bot.Decide(*P, Speed));
			W.Tick(Dt);
			++S.Frames;
			const FVector Cam = P->Camera->GetComponentLocation();
			const FVector Ship = P->GetActorLocation();
			S.bFinite = S.bFinite && FlightTest::IsFiniteVec(Cam) && FlightTest::IsFiniteVec(Ship);
			const float D = Track.GetClosestDistanceAlongTunnel(Ship);
			if (!Track.IsInside(Cam, CamMarginCm))
			{
				if (S.CameraOutside == 0) { S.FirstOutsideDist = D; }
				++S.CameraOutside;
				const float CamD = Track.GetClosestDistanceAlongTunnel(Cam);
				const FTunnelFrame CF = Track.GetTunnelFrameAt(CamD);
				const FVector Rel = Cam - CF.Center;
				const float Radial = static_cast<float>((Rel - CF.Forward * FVector::DotProduct(Rel, CF.Forward)).Size());
				S.WorstOutsideCm = FMath::Max(S.WorstOutsideCm, Radial - (Track.GetRadiusAt(CamD) - CamMarginCm));
			}
			if (!Track.IsInside(Ship)) { ++S.ShipOutside; }
			if (i > 0)
			{
				const float CamStep = static_cast<float>((Cam - PrevCam).Size());
				const float ShipStep = static_cast<float>((Ship - PrevShip).Size());
				Speed = ShipStep / Dt;
				S.MaxCameraStepCm = FMath::Max(S.MaxCameraStepCm, CamStep);
				if (CamStep > ShipStep + JumpSlackCm)
				{
					++S.Jumps;
					S.BiggestJumpExcessCm = FMath::Max(S.BiggestJumpExcessCm, CamStep - ShipStep - JumpSlackCm);
				}
			}
			if (FVector::DotProduct(Ship - Cam, P->GetActorForwardVector()) <= 0.0) { ++S.NotBehind; }
			PrevCam = Cam; PrevShip = Ship;
			S.EndDist = D;
			if (D >= EndDist) { break; }
		}
		P->Destroy();
		return S;
	}

	inline void CheckRun(FAutomationTestBase& T, const FRunStats& S, float StartDist, float EndDist)
	{
		T.TestTrue(TEXT("Run produced finite camera and ship positions"), S.bFinite && S.Frames > 0);
		T.TestTrue(FString::Printf(TEXT("Not vacuous: the ship got from %.0f to %.0f cm along the tunnel (reached %.0f in %d frames)"), StartDist, EndDist, S.EndDist, S.Frames), S.EndDist >= EndDist);
		T.TestEqual(TEXT("The ship itself never left the tube"), S.ShipOutside, 0);
		T.TestEqual(FString::Printf(TEXT("Camera inside the tube with a %.0f cm margin on every frame (first left it at %.0f cm along, worst %.0f cm past the margin line)"), CamMarginCm, S.FirstOutsideDist, S.WorstOutsideCm), S.CameraOutside, 0);
		T.TestEqual(FString::Printf(TEXT("No camera jump bigger than ship step + %.0f cm (biggest excess %.0f cm, biggest camera step %.0f cm)"), JumpSlackCm, S.BiggestJumpExcessCm, S.MaxCameraStepCm), S.Jumps, 0);
		T.TestEqual(TEXT("Camera stays behind the ship on every frame"), S.NotBehind, 0);
	}

	inline void RunWholeMap(FAutomationTestBase& T, bool bHug, bool bBoost)
	{
		const FMapTunnel M = ReadT2(T);
		if (!M.bOk) { return; }
		FQaTestWorld W;
		if (!T.TestTrue(TEXT("World"), W.IsReady())) { return; }
		ATunnelTrack* Track = BuildTrack(W, M);
		if (!T.TestNotNull(TEXT("Track"), Track)) { return; }
		FBot Bot; Bot.bHugOuterWall = bHug; Bot.bBoost = bBoost;
		const float End = Track->GetLengthCm() - 1000.f;
		const FRunStats S = FlyRun(W, *Track, Bot, 0.f, End, Track->GetTimerSeconds() + 20.f);
		CheckRun(T, S, 0.f, End);
	}

	inline void RunTightestBend(FAutomationTestBase& T, bool bHug)
	{
		const FMapTunnel M = ReadT2(T);
		if (!M.bOk) { return; }
		FQaTestWorld W;
		if (!T.TestTrue(TEXT("World"), W.IsReady())) { return; }
		ATunnelTrack* Track = BuildTrack(W, M);
		if (!T.TestNotNull(TEXT("Track"), Track)) { return; }
		float Deg = 0.f;
		const float BendD = FindTightestBend(*Track, Deg);
		T.AddInfo(FString::Printf(TEXT("Tightest bend at %.0f cm along: %.1f degrees per 20 m"), BendD, Deg));
		T.TestTrue(TEXT("The map really has a bend (more than 2 degrees per 20 m)"), Deg > 2.f);
		FBot Bot; Bot.bHugOuterWall = bHug; Bot.bBoost = true;
		const float Start = FMath::Max(0.f, BendD - 20000.f);
		const float End = FMath::Min(Track->GetLengthCm() - 1000.f, BendD + 6000.f);
		const FRunStats S = FlyRun(W, *Track, Bot, Start, End, 30.f);
		CheckRun(T, S, Start, End);
	}
}
using namespace TunnelCam;

// ---------------------------------------------------------------- the whole map

TCAM_TEST(FTCamCentreCruise, "Test.Tunnel.Camera.WholeMapOnTheCentreLineAtCruiseKeepsTheCameraInsideSmoothAndBehind")
bool FTCamCentreCruise::RunTest(const FString&) { RunWholeMap(*this, false, false); return true; }

TCAM_TEST(FTCamCentreBoost, "Test.Tunnel.Camera.WholeMapOnTheCentreLineWithBoostHeldKeepsTheCameraInsideSmoothAndBehind")
bool FTCamCentreBoost::RunTest(const FString&) { RunWholeMap(*this, false, true); return true; }

TCAM_TEST(FTCamWallCruise, "Test.Tunnel.Camera.WholeMapHuggingTheOuterWallAtCruiseKeepsTheCameraInsideSmoothAndBehind")
bool FTCamWallCruise::RunTest(const FString&) { RunWholeMap(*this, true, false); return true; }

TCAM_TEST(FTCamWallBoost, "Test.Tunnel.Camera.WholeMapHuggingTheOuterWallWithBoostHeldKeepsTheCameraInsideSmoothAndBehind")
bool FTCamWallBoost::RunTest(const FString&) { RunWholeMap(*this, true, true); return true; }

// ---------------------------------------------------------------- the tightest bend at boost (boost is certainly active there)

TCAM_TEST(FTCamBendCentreBoost, "Test.Tunnel.Camera.TightestBendAtBoostOnTheCentreLineKeepsTheCameraInside")
bool FTCamBendCentreBoost::RunTest(const FString&) { RunTightestBend(*this, false); return true; }

TCAM_TEST(FTCamBendWallBoost, "Test.Tunnel.Camera.TightestBendAtBoostHuggingTheOuterWallKeepsTheCameraInside")
bool FTCamBendWallBoost::RunTest(const FString&) { RunTightestBend(*this, true); return true; }

// ---------------------------------------------------------------- optional: the shell must be readable

TCAM_TEST(FTCamShellOpacityDefault, "Test.Tunnel.Camera.ShellOpacityDefaultIsAtLeastPointTwo")
bool FTCamShellOpacityDefault::RunTest(const FString&)
{
	const float O = GetDefault<ATunnelTrack>()->ShellOpacity;
	TestTrue(FString::Printf(TEXT("ShellOpacity %f is within 0.2..1"), O), O >= 0.2f && O <= 1.f);
	return true;
}

TCAM_TEST(FTCamShellOpacityMap, "Test.Tunnel.Camera.T2MapShellOpacityIsAtLeastPointTwo")
bool FTCamShellOpacityMap::RunTest(const FString&)
{
	const FMapTunnel M = ReadT2(*this);
	if (!M.bOk) { return false; }
	TestTrue(FString::Printf(TEXT("T2 track ShellOpacity %f is within 0.2..1"), M.ShellOpacity), M.ShellOpacity >= 0.2f && M.ShellOpacity <= 1.f);
	return true;
}
