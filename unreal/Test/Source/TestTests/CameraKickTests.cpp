// T-085 (code task T-086): THE CAMERA KICK AT BOOST RINGS (M2 round 5, spec work/T-069/m2_round5_spec.md section 3). Nate: "it feels better now because it doesn't just instantly move back, but its too
// slow moving now. It should be a quick but not instantaneous move backwards, to invoke the sense of a quick acceleration that pushes you back in your seat." The camera reads the ship's forward
// acceleration, smoothed (rise CamKickRiseSec 0.06 s, fall CamKickFallSec 0.45 s), and adds trail distance (250 cm per 10000 cm/s^2, cap 400) and FOV (3 degrees per 10000, cap 5); braking gives a
// smaller push forward (0.5 x gain); none during the Warp jump. The ring from drift must pull the camera back by at least 70 percent of its peak within 0.2 s, with no frame changing the camera-to-ship
// distance by 120 cm or more. The shorter gate ramp and the quicker camera smoothing numbers are in GateRampTests.cpp and CameraSmoothingTests.cpp. API and the rules QA defined: Round5Helpers.h.

#include "Round5Helpers.h"
#include "StyleTestHelpers.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"

using namespace FlightTest;
using namespace R5;

namespace CamKick
{
	inline float SpeedOf(const ACrustBucketPawn* P) { return P->GetFlightModel().GetSpeed(); }

	/** A pawn at cruise in a bare world (Init runs before BeginPlay). */
	template <class TInit>
	inline ACrustBucketPawn* Cruising(FQaTestWorld& W, TInit Init)
	{
		if (!W.IsReady()) { return nullptr; }
		ACrustBucketPawn* P = W.SpawnWith<ACrustBucketPawn>(Init);
		if (!P) { return nullptr; }
		P->SetDebugInput(MakeInput());
		W.Tick(2.f);
		return P;
	}

	/** The camera really carries the kick: the arm is longer by it and the FOV is higher by it (not during a Warp). */
	inline bool Applied(const ACrustBucketPawn* P)
	{
		return Near(P->SpringArm->TargetArmLength, P->CameraArmLength + P->GetCameraKickCm(), 0.5f)
			&& Near(P->Camera->FieldOfView, P->GetFlightModel().GetCameraFOV() + P->GetCameraKickFOV(), 0.05f);
	}
}
using namespace CamKick;

R3_TEST(FKickDefaults, "Test.CameraKick.Defaults.TheKickNumbersAreTheTunableDefaults")
bool FKickDefaults::RunTest(const FString&)
{
	const ACrustBucketPawn* P = GetDefault<ACrustBucketPawn>();
	TestEqual(TEXT("CamKickRiseSec 0.06"), P->CamKickRiseSec, 0.06f);
	TestEqual(TEXT("CamKickFallSec 0.45"), P->CamKickFallSec, 0.45f);
	TestEqual(TEXT("CamKickCmPer10k 250"), P->CamKickCmPer10k, 250.f);
	TestEqual(TEXT("CamKickMaxCm 400"), P->CamKickMaxCm, 400.f);
	TestEqual(TEXT("CamKickFOVPer10k 3"), P->CamKickFOVPer10k, 3.f);
	TestEqual(TEXT("CamKickFOVMaxDeg 5"), P->CamKickFOVMaxDeg, 5.f);
	return true;
}

R3_TEST(FKickFormula, "Test.CameraKick.Pawn.AtASteadyAccelerationTheKickIsTwoHundredFiftyCentimetresAndThreeDegreesPerTenThousandAndTheCameraCarriesIt")
bool FKickFormula::RunTest(const FString&)
{
	FQaTestWorld W;
	ACrustBucketPawn* P = Cruising(W, [](ACrustBucketPawn* Pawn) { Pawn->Accel = 12000.f; });
	if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
	TestTrue(FString::Printf(TEXT("At cruise there is no kick (%f cm, %f degrees)"), P->GetCameraKickCm(), P->GetCameraKickFOV()), FMath::Abs(P->GetCameraKickCm()) < 1.f && FMath::Abs(P->GetCameraKickFOV()) < 0.05f);
	TestTrue(TEXT("and the camera is the plain camera"), Applied(P));
	P->SetDebugInput(MakeInput(true));
	float Prev = SpeedOf(P), A = 0.f;
	bool bApplied = true;
	for (int32 i = 0; i < 15; ++i)   // 0.25 s of boost at 12000 cm/s^2: from 11000 to 14000, under the Extra Crispy entry speed
	{
		W.Tick(Dt);
		A = (SpeedOf(P) - Prev) / Dt;
		Prev = SpeedOf(P);
		bApplied = bApplied && Applied(P);
	}
	if (!TestTrue(FString::Printf(TEXT("Set up: accelerating at about 12000 cm/s^2 (%f)"), A), Near(A, 12000.f, 600.f))) { return false; }
	const float WantCm = A * P->CamKickCmPer10k / 10000.f;
	const float WantFov = A * P->CamKickFOVPer10k / 10000.f;
	TestTrue(FString::Printf(TEXT("0.25 s into a steady push the camera is pulled back %f cm (about %f)"), P->GetCameraKickCm(), WantCm), Near(P->GetCameraKickCm(), WantCm, 0.1f * WantCm + 5.f));
	TestTrue(FString::Printf(TEXT("and the FOV is %f degrees wider (about %f)"), P->GetCameraKickFOV(), WantFov), Near(P->GetCameraKickFOV(), WantFov, 0.1f * WantFov + 0.15f));
	TestTrue(TEXT("On every frame the arm is CameraArmLength plus the kick and the FOV is the flight FOV plus the kick FOV"), bApplied);
	return true;
}

R3_TEST(FKickCaps, "Test.CameraKick.Pawn.AHugeAccelerationIsCappedAtFourHundredCentimetresAndFiveDegrees")
bool FKickCaps::RunTest(const FString&)
{
	FQaTestWorld W;
	ACrustBucketPawn* P = Cruising(W, [](ACrustBucketPawn* Pawn) { Pawn->Accel = 40000.f; });
	if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
	P->SetDebugInput(MakeInput(true));
	float MaxCm = 0.f, MaxFov = 0.f;
	for (int32 i = 0; i < 6; ++i)   // 0.1 s: 11000 to 15000
	{
		W.Tick(Dt);
		MaxCm = FMath::Max(MaxCm, P->GetCameraKickCm());
		MaxFov = FMath::Max(MaxFov, P->GetCameraKickFOV());
	}
	TestTrue(FString::Printf(TEXT("The kick distance stops at the cap (%f)"), MaxCm), Near(MaxCm, P->CamKickMaxCm, 1.f));
	TestTrue(FString::Printf(TEXT("and so does the FOV kick (%f)"), MaxFov), Near(MaxFov, P->CamKickFOVMaxDeg, 0.02f));
	return true;
}

R3_TEST(FKickRise, "Test.CameraKick.Pawn.TheKickRisesWithinAboutSixHundredthsOfASecondNotInOneFrame")
bool FKickRise::RunTest(const FString&)
{
	FQaTestWorld W;
	ACrustBucketPawn* P = Cruising(W, [](ACrustBucketPawn* Pawn) { Pawn->Accel = 12000.f; });
	if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
	P->SetDebugInput(MakeInput(true));
	TArray<float> K;
	for (int32 i = 0; i < 15; ++i) { W.Tick(Dt); K.Add(P->GetCameraKickCm()); }
	const float Steady = K.Last();
	if (!TestTrue(FString::Printf(TEXT("Set up: a steady kick (%f)"), Steady), Steady > 150.f)) { return false; }
	TestTrue(FString::Printf(TEXT("One frame into the push the kick is under 30 percent of the steady value (%f of %f)"), K[0], Steady), K[0] >= 0.f && K[0] < 0.3f * Steady);
	TestTrue(FString::Printf(TEXT("CamKickRiseSec (0.06 s, four frames) in, it is about two thirds of the way (%f of %f)"), K[3], Steady), K[3] > 0.45f * Steady && K[3] < 0.8f * Steady);
	bool bRising = true;
	for (int32 i = 1; i < K.Num(); ++i) { bRising = bRising && K[i] >= K[i - 1] - 0.5f; }
	TestTrue(TEXT("and it only rises while the acceleration holds"), bRising);
	return true;
}

R3_TEST(FKickFall, "Test.CameraKick.Pawn.OnceTheAccelerationEndsTheKickFallsBackOverAboutHalfASecond")
bool FKickFall::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>();
	if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
	P->SetDebugInput(MakeBrake());
	W.Tick(2.5f);   // drifting at 1600 cm/s
	P->SetDebugInput(MakeInput());
	for (int32 i = 0; i < 240 && SpeedOf(P) < P->TopSpeed - 0.5f; ++i) { W.Tick(Dt); }   // 8000 cm/s^2 up to cruise (about 1.2 s)
	if (!TestTrue(FString::Printf(TEXT("Set up: back at cruise (%f)"), SpeedOf(P)), SpeedOf(P) >= P->TopSpeed - 0.5f)) { return false; }
	const float K0 = P->GetCameraKickCm();
	TestTrue(FString::Printf(TEXT("At the end of the climb the kick is about 200 cm (%f: 8000 cm/s^2)"), K0), Near(K0, 200.f, 30.f));
	for (int32 i = 0; i < 27; ++i) { W.Tick(Dt); }   // 0.45 s
	TestTrue(FString::Printf(TEXT("CamKickFallSec (0.45 s) after the acceleration ended about a third is left (%f of %f)"), P->GetCameraKickCm(), K0), P->GetCameraKickCm() > 0.28f * K0 && P->GetCameraKickCm() < 0.48f * K0);
	for (int32 i = 0; i < 63; ++i) { W.Tick(Dt); }   // 1.5 s
	TestTrue(FString::Printf(TEXT("1.5 s after it, it is gone (%f)"), P->GetCameraKickCm()), P->GetCameraKickCm() < 0.1f * K0 && P->GetCameraKickCm() > -2.f);
	TestTrue(FString::Printf(TEXT("and so is the FOV kick (%f)"), P->GetCameraKickFOV()), FMath::Abs(P->GetCameraKickFOV()) < 0.2f);
	return true;
}

R3_TEST(FKickBraking, "Test.CameraKick.Pawn.BrakingPushesTheCameraTowardTheShipAtHalfTheGain")
bool FKickBraking::RunTest(const FString&)
{
	FQaTestWorld W;
	ACrustBucketPawn* P = Cruising(W, [](ACrustBucketPawn*) {});
	if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
	P->SetDebugInput(MakeBrake());
	bool bApplied = true;
	for (int32 i = 0; i < 66; ++i)   // 1.1 s: 11000 down to 2200 at 8000 cm/s^2, still above the drift speed
	{
		W.Tick(Dt);
		bApplied = bApplied && Applied(P);
	}
	if (!TestTrue(FString::Printf(TEXT("Set up: braking (%f)"), SpeedOf(P)), SpeedOf(P) < 0.4f * P->TopSpeed && SpeedOf(P) > P->GetFlightModel().BrakeDriftSpeed + 100.f)) { return false; }
	// 8000 cm/s^2 of braking: half of the 200 cm / 2.4 degrees the same acceleration gives.
	TestTrue(FString::Printf(TEXT("The camera is pushed %f cm toward the ship (about -100)"), P->GetCameraKickCm()), P->GetCameraKickCm() < -60.f && P->GetCameraKickCm() > -110.f);
	TestTrue(FString::Printf(TEXT("and the FOV is %f degrees narrower (about -1.2)"), P->GetCameraKickFOV()), P->GetCameraKickFOV() < -0.7f && P->GetCameraKickFOV() > -1.4f);
	TestTrue(TEXT("On every frame the arm and the FOV carry it"), bApplied);
	return true;
}

R3_TEST(FKickTunables, "Test.CameraKick.Pawn.TheGainsAndTheCapsAreTunables")
bool FKickTunables::RunTest(const FString&)
{
	auto Kick = [](float CmPer10k, float MaxCm, float FovPer10k, float FovMax, float& OutCm, float& OutFov)
	{
		FQaTestWorld W;
		ACrustBucketPawn* P = Cruising(W, [=](ACrustBucketPawn* Pawn) { Pawn->Accel = 12000.f; Pawn->CamKickCmPer10k = CmPer10k; Pawn->CamKickMaxCm = MaxCm; Pawn->CamKickFOVPer10k = FovPer10k; Pawn->CamKickFOVMaxDeg = FovMax; });
		if (!P) { return false; }
		P->SetDebugInput(MakeInput(true));
		W.Tick(0.25f);
		OutCm = P->GetCameraKickCm();
		OutFov = P->GetCameraKickFOV();
		return true;
	};
	float Cm = 0.f, Fov = 0.f;
	if (!TestTrue(TEXT("Zero gain"), Kick(0.f, 400.f, 0.f, 5.f, Cm, Fov))) { return false; }
	TestTrue(FString::Printf(TEXT("Zero gain: no kick (%f cm, %f degrees)"), Cm, Fov), FMath::Abs(Cm) < 0.5f && FMath::Abs(Fov) < 0.01f);
	if (!TestTrue(TEXT("Low caps"), Kick(250.f, 100.f, 3.f, 1.f, Cm, Fov))) { return false; }
	TestTrue(FString::Printf(TEXT("Caps 100 cm and 1 degree: the kick stops there (%f cm, %f degrees)"), Cm, Fov), Near(Cm, 100.f, 0.5f) && Near(Fov, 1.f, 0.01f));
	if (!TestTrue(TEXT("Double gain"), Kick(500.f, 1000.f, 6.f, 10.f, Cm, Fov))) { return false; }
	TestTrue(FString::Printf(TEXT("Double gain and high caps: twice the kick (%f cm of about 590, %f degrees of about 7)"), Cm, Fov), Near(Cm, 590.f, 70.f) && Near(Fov, 7.1f, 0.9f));
	return true;
}

R3_TEST(FKickWarp, "Test.CameraKick.Warp.TheKickDoesNotApplyDuringTheWarpJump")
bool FKickWarp::RunTest(const FString&)
{
	StyleTest::FStyleRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.P->NotifyPepperoniRingHit();
	for (int32 i = 0; i < 6; ++i) { R.W.Tick(Dt); }
	if (!TestTrue(FString::Printf(TEXT("Set up: the ring from cruise pushes the camera (%f cm)"), R.P->GetCameraKickCm()), R.P->GetCameraKickCm() > 100.f)) { return false; }
	if (!TestTrue(TEXT("Set up: the Warp fired"), R.Fire(EStyleAbility::Warp))) { return false; }
	int32 WarpFrames = 0;
	float MaxCm = 0.f, MaxFov = 0.f;
	for (int32 i = 0; i < 60 && R.P->IsWarping(); ++i)
	{
		R.W.Tick(Dt);
		if (!R.P->IsWarping()) { break; }
		++WarpFrames;
		MaxCm = FMath::Max(MaxCm, FMath::Abs(R.P->GetCameraKickCm()));
		MaxFov = FMath::Max(MaxFov, FMath::Abs(R.P->GetCameraKickFOV()));
	}
	TestTrue(FString::Printf(TEXT("Set up: the jump ran for a few frames (%d)"), WarpFrames), WarpFrames >= 3);
	TestTrue(FString::Printf(TEXT("During the jump the kick is none (max %f cm, %f degrees)"), MaxCm, MaxFov), MaxCm < 0.01f && MaxFov < 0.01f);
	return true;
}

R3_TEST(FKickRestart, "Test.CameraKick.Restart.RestartRunClearsTheKick")
bool FKickRestart::RunTest(const FString&)
{
	StyleTest::FStyleRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.P->NotifyPepperoniRingHit();
	for (int32 i = 0; i < 6; ++i) { R.W.Tick(Dt); }
	if (!TestTrue(FString::Printf(TEXT("Set up: a kick (%f cm, %f degrees)"), R.P->GetCameraKickCm(), R.P->GetCameraKickFOV()), R.P->GetCameraKickCm() > 100.f && R.P->GetCameraKickFOV() > 1.f)) { return false; }
	R.T->RestartRun();
	TestTrue(FString::Printf(TEXT("No kick at once after the restart (%f cm, %f degrees)"), R.P->GetCameraKickCm(), R.P->GetCameraKickFOV()), FMath::Abs(R.P->GetCameraKickCm()) < 0.01f && FMath::Abs(R.P->GetCameraKickFOV()) < 0.01f);
	return true;
}

// ---------------------------------------------------------------- the acceptance test: a ring from drift

R3_TEST(FKickRingFromDrift, "Test.CameraKick.Ring.AGateFromDriftPullsTheCameraBackQuicklyWithNoFrameJumpOfTwelveMetres")
bool FKickRingFromDrift::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>();
	if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
	P->SetDebugInput(MakeBrake());
	W.Tick(2.5f);
	if (!TestNearlyEqual(TEXT("Set up: drifting"), SpeedOf(P), P->GetFlightModel().BrakeDriftSpeed, 5.f)) { return false; }
	auto Dist = [P]() { return static_cast<float>((P->Camera->GetComponentLocation() - P->GetActorLocation()).Size()); };
	const float D0 = Dist();
	P->SetDebugInput(MakeInput());
	P->NotifyPepperoniRingHit();
	TArray<float> D;
	float Prev = D0, MaxJump = 0.f, MaxKick = 0.f, MaxKickFov = 0.f, MaxFovStep = 0.f, PrevFov = P->Camera->FieldOfView;
	for (int32 i = 0; i < 120; ++i)   // 2 s
	{
		W.Tick(Dt);
		const float Now = Dist();
		D.Add(Now);
		MaxJump = FMath::Max(MaxJump, FMath::Abs(Now - Prev));
		Prev = Now;
		MaxKick = FMath::Max(MaxKick, P->GetCameraKickCm());
		MaxKickFov = FMath::Max(MaxKickFov, P->GetCameraKickFOV());
		MaxFovStep = FMath::Max(MaxFovStep, FMath::Abs(P->Camera->FieldOfView - PrevFov));
		PrevFov = P->Camera->FieldOfView;
	}
	float Peak = 0.f;
	for (const float X : D) { Peak = FMath::Max(Peak, X - D0); }
	if (!TestTrue(FString::Printf(TEXT("The camera falls back noticeably (peak pullback %f cm from %f)"), Peak, D0), Peak > 150.f)) { return false; }
	int32 First70 = -1;
	for (int32 i = 0; i < D.Num(); ++i) { if (D[i] - D0 >= 0.7f * Peak) { First70 = i; break; } }
	TestTrue(FString::Printf(TEXT("It has 70 percent of its peak pullback within 0.2 s of the gate (frame %d = %f s)"), First70, (First70 + 1) * Dt), First70 >= 0 && (First70 + 1) * Dt <= 0.2f + 0.001f);
	TestTrue(FString::Printf(TEXT("No frame changes the camera-to-ship distance by 120 cm or more (largest %f)"), MaxJump), MaxJump < 120.f);
	TestTrue(FString::Printf(TEXT("The kick took part: it got well past 250 cm (%f) and stayed under the cap (400)"), MaxKick), MaxKick > 250.f && MaxKick <= P->CamKickMaxCm + 0.5f);
	TestTrue(FString::Printf(TEXT("The FOV kick stayed under its cap (%f)"), MaxKickFov), MaxKickFov > 1.f && MaxKickFov <= P->CamKickFOVMaxDeg + 0.01f);
	TestTrue(FString::Printf(TEXT("No frame moves the camera FOV by 3 degrees or more (%f)"), MaxFovStep), MaxFovStep < 3.f);
	return true;
}
