// T-038 (code task T-039): visual lean. Spec: Design Doc "Controls", Visual lean (T-037): the ship model banks into turns in proportion to yaw rate, up to 35 degrees
// (TUNE) at full yaw. A left turn lowers the left side, a right turn lowers the right side. Smoothed over about 0.15 s (TUNE). Cosmetic only: it moves the mesh,
// not the flight model, steering or hitbox, and it is added on top of manual roll and barrel roll. It does not tilt the camera.
//
// API the Programmer is expected to provide (ASSUME; names in the T-038 handoff):
//   float ACrustBucketPawn::GetVisualLeanDeg() const   signed lean in degrees: positive = right side lowered (a right turn), negative = left side lowered.
//                                                       The current smoothed value (0 when flying straight), limited to +-35.
//   The ship meshes (SaucerMesh and the other visual mesh components, parented under a lean component such as UShipLeanComponent) are the only things that tilt.
//   The measurement below is made in world space on ACrustBucketPawn::SaucerMesh, so the component structure is up to the Programmer.
//   Collision (the sphere), the actor transform and the flight model orientation never carry the lean.
//
// The lean is measured two ways and both must agree: GetVisualLeanDeg(), and the world-space bank of SaucerMesh relative to the actor
// (asin of the sideways component of the mesh up vector in the actor frame, so the mesh's authoring yaw does not matter; a baseline taken at rest is subtracted).

#include "ControlsTestHelpers.h"
#include "Components/StaticMeshComponent.h"

#define LEAN_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define LEAN_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, LEAN_FLAGS)

namespace LeanT
{
	/** Sideways component (actor right axis) of the mesh's up vector, in the actor's frame. Independent of the mesh's authoring yaw (a yaw does not move its up vector).
	 *  Right side lowered (the right wing dips, rotating the right axis down and the up axis toward the right) = positive. */
	inline double MeshUpSideways(const ACrustBucketPawn* P)
	{
		return P->GetActorQuat().UnrotateVector(P->SaucerMesh->GetUpVector()).Y;
	}

	/** Bank of the saucer mesh relative to the actor in degrees: positive = the mesh's right side is lower than the actor's right side. */
	inline float LeanMeshRaw(const ACrustBucketPawn* P)
	{
		return FMath::RadiansToDegrees(static_cast<float>(FMath::Asin(FMath::Clamp(MeshUpSideways(P), -1.0, 1.0))));
	}

	struct FLeanRig
	{
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		float Baseline = 0.f;
		bool bOk = false;

		explicit FLeanRig(FAutomationTestBase& T)
		{
			bOk = CtlTest::Setup(T, W, P);
			if (bOk) { Baseline = LeanMeshRaw(P); }
		}
		float MeshLean() const { return LeanMeshRaw(P) - Baseline; }
		/** Holds the left stick at (X, Y) for Seconds. */
		void Hold(float X, float Y, float Seconds)
		{
			CtlTest::FSticks S;
			S.LX = X;
			S.LY = Y;
			CtlTest::Run(W, S, Seconds);
		}
	};
}
using namespace LeanT;

LEAN_TEST(FLeanRight, "Test.Lean.RightTurnLowersTheRightSideBy35DegreesAtFullYaw")
bool FLeanRight::RunTest(const FString&)
{
	FLeanRig R(*this);
	if (!R.bOk) { return false; }
	CtlTest::FReleaseAll Guard(R.W);
	R.Hold(1.f, 0.f, 1.f);
	const float Reported = R.P->GetVisualLeanDeg();
	const float Mesh = R.MeshLean();
	TestTrue(FString::Printf(TEXT("GetVisualLeanDeg is +35 (got %f)"), Reported), Reported > 33.f && Reported <= 35.01f);
	TestTrue(FString::Printf(TEXT("The saucer mesh is banked right by about 35 deg (got %f)"), Mesh), Mesh > 32.f && Mesh < 36.f);
	TestTrue(FString::Printf(TEXT("Mesh and reported lean agree (%f vs %f)"), Mesh, Reported), FMath::Abs(Mesh - Reported) < 2.f);
	const double Sideways = MeshUpSideways(R.P);
	TestTrue(FString::Printf(TEXT("The right side is the lower one (mesh up leans right in the actor frame: %f)"), Sideways), Sideways > 0.4);
	return true;
}

LEAN_TEST(FLeanLeft, "Test.Lean.LeftTurnLowersTheLeftSideBy35DegreesAtFullYaw")
bool FLeanLeft::RunTest(const FString&)
{
	FLeanRig R(*this);
	if (!R.bOk) { return false; }
	CtlTest::FReleaseAll Guard(R.W);
	R.Hold(-1.f, 0.f, 1.f);
	const float Reported = R.P->GetVisualLeanDeg();
	const float Mesh = R.MeshLean();
	TestTrue(FString::Printf(TEXT("GetVisualLeanDeg is -35 (got %f)"), Reported), Reported < -33.f && Reported >= -35.01f);
	TestTrue(FString::Printf(TEXT("The saucer mesh is banked left by about 35 deg (got %f)"), Mesh), Mesh < -32.f && Mesh > -36.f);
	const double Sideways = MeshUpSideways(R.P);
	TestTrue(FString::Printf(TEXT("The left side is the lower one (mesh up leans left in the actor frame: %f)"), Sideways), Sideways < -0.4);
	return true;
}

LEAN_TEST(FLeanProportional, "Test.Lean.LeanIsInProportionToTheYawInput")
bool FLeanProportional::RunTest(const FString&)
{
	FLeanRig R(*this);
	if (!R.bOk) { return false; }
	CtlTest::FReleaseAll Guard(R.W);
	R.Hold(0.5f, 0.f, 1.f);
	const float Half = R.P->GetVisualLeanDeg();
	TestTrue(FString::Printf(TEXT("Half a stick leans about half as far (got %f, expected about 17.5)"), Half), Half > 11.f && Half < 24.f);
	R.Hold(1.f, 0.f, 1.f);
	const float Full = R.P->GetVisualLeanDeg();
	TestTrue(FString::Printf(TEXT("Full stick leans further (%f vs %f)"), Full, Half), Full > Half + 8.f);
	return true;
}

LEAN_TEST(FLeanCapped, "Test.Lean.LeanNeverExceeds35DegreesWhateverTheInput")
bool FLeanCapped::RunTest(const FString&)
{
	FLeanRig R(*this);
	if (!R.bOk) { return false; }
	CtlTest::FReleaseAll Guard(R.W);
	float MaxAbs = 0.f;
	for (const FVector2D S : { FVector2D(1, 0), FVector2D(1, 1), FVector2D(-1, 1), FVector2D(-1, 0), FVector2D(0, -1) })
	{
		CtlTest::FSticks Sticks;
		Sticks.LX = S.X;
		Sticks.LY = S.Y;
		for (int32 i = 0; i < 90; ++i)
		{
			CtlTest::Feed(R.W, Sticks);
			R.W.Tick(CtlTest::Frame);
			MaxAbs = FMath::Max(MaxAbs, FMath::Max(FMath::Abs(R.P->GetVisualLeanDeg()), FMath::Abs(R.MeshLean())));
		}
	}
	TestTrue(FString::Printf(TEXT("Never past 35 deg (max %f)"), MaxAbs), MaxAbs <= 35.5f);
	TestTrue(FString::Printf(TEXT("But it did get there (max %f)"), MaxAbs), MaxAbs > 30.f);
	return true;
}

LEAN_TEST(FLeanSmoothed, "Test.Lean.LeanIsSmoothedOverAboutAFifthOfASecondNotInstant")
bool FLeanSmoothed::RunTest(const FString&)
{
	{
	FLeanRig R(*this);
	if (!R.bOk) { return false; }
	CtlTest::FReleaseAll Guard(R.W);
	R.Hold(1.f, 0.f, 3.f / 60.f);   // 0.05 s
	const float At50ms = R.P->GetVisualLeanDeg();
	TestTrue(FString::Printf(TEXT("0.05 s in it has started but is nowhere near full (%f)"), At50ms), At50ms > 1.f && At50ms < 28.f);
	R.Hold(1.f, 0.f, 0.1f);   // 0.15 s
	const float At150ms = R.P->GetVisualLeanDeg();
	TestTrue(FString::Printf(TEXT("0.15 s in it is between a third and 95 percent of the way (%f)"), At150ms), At150ms > 12.f && At150ms < 33.5f);
	R.Hold(1.f, 0.f, 0.85f);   // 1.0 s
	TestTrue(FString::Printf(TEXT("After a second it is at the full lean (%f)"), R.P->GetVisualLeanDeg()), R.P->GetVisualLeanDeg() > 33.f);
	}
	// And it increases steadily: no jitter. (A second world, after the first is gone.)
	FLeanRig R2(*this);
	if (!R2.bOk) { return false; }
	CtlTest::FReleaseAll Guard2(R2.W);
	float Prev = 0.f;
	for (int32 i = 0; i < 30; ++i)
	{
		R2.Hold(1.f, 0.f, 1.f / 60.f);
		const float Now = R2.P->GetVisualLeanDeg();
		if (Now < Prev - 0.01f) { AddError(FString::Printf(TEXT("Lean went backwards at frame %d (%f -> %f)"), i, Prev, Now)); break; }
		Prev = Now;
	}
	return true;
}

LEAN_TEST(FLeanReturnsToZero, "Test.Lean.LeanReturnsToZeroWithNoYawAndDoesNotOvershoot")
bool FLeanReturnsToZero::RunTest(const FString&)
{
	FLeanRig R(*this);
	if (!R.bOk) { return false; }
	CtlTest::FReleaseAll Guard(R.W);
	R.Hold(1.f, 0.f, 1.f);
	TestTrue(FString::Printf(TEXT("Leaning (%f)"), R.P->GetVisualLeanDeg()), R.P->GetVisualLeanDeg() > 30.f);
	float Min = 100.f;
	for (int32 i = 0; i < 60; ++i)   // 1 s with the stick centred
	{
		R.Hold(0.f, 0.f, 1.f / 60.f);
		Min = FMath::Min(Min, R.P->GetVisualLeanDeg());
	}
	TestTrue(FString::Printf(TEXT("Back to level after a second (%f)"), R.P->GetVisualLeanDeg()), FMath::Abs(R.P->GetVisualLeanDeg()) < 1.f);
	TestTrue(FString::Printf(TEXT("The mesh is level again (%f)"), R.MeshLean()), FMath::Abs(R.MeshLean()) < 1.5f);
	TestTrue(FString::Printf(TEXT("It never swung through to the other side (min %f)"), Min), Min > -1.f);
	return true;
}

LEAN_TEST(FLeanOnlyFromYaw, "Test.Lean.PitchAloneAndStraightFlightDoNotLean")
bool FLeanOnlyFromYaw::RunTest(const FString&)
{
	FLeanRig R(*this);
	if (!R.bOk) { return false; }
	CtlTest::FReleaseAll Guard(R.W);
	R.Hold(0.f, 0.f, 0.5f);
	TestTrue(FString::Printf(TEXT("Straight flight: no lean (%f)"), R.P->GetVisualLeanDeg()), FMath::Abs(R.P->GetVisualLeanDeg()) < 0.5f);
	R.Hold(0.f, 1.f, 1.f);
	TestTrue(FString::Printf(TEXT("Pitching up with no yaw: no lean (%f)"), R.P->GetVisualLeanDeg()), FMath::Abs(R.P->GetVisualLeanDeg()) < 2.f);
	R.Hold(0.f, -1.f, 1.f);
	TestTrue(FString::Printf(TEXT("Pitching down with no yaw: no lean (%f)"), R.P->GetVisualLeanDeg()), FMath::Abs(R.P->GetVisualLeanDeg()) < 2.f);
	return true;
}

LEAN_TEST(FLeanCosmeticOnly, "Test.Lean.LeanMovesTheMeshOnlyNotTheActorFlightModelHitboxOrCamera")
bool FLeanCosmeticOnly::RunTest(const FString&)
{
	FLeanRig R(*this);
	if (!R.bOk) { return false; }
	CtlTest::FReleaseAll Guard(R.W);
	const float RadiusAtRest = R.P->Collision->GetScaledSphereRadius();
	const float Yaw0 = CtlTest::YawDeg(R.P->GetFlightModel().GetForward());
	R.Hold(1.f, 0.f, 1.f);
	TestTrue(FString::Printf(TEXT("Set up: leaning (%f)"), R.P->GetVisualLeanDeg()), R.P->GetVisualLeanDeg() > 30.f);
	// The flight model and the actor carry no lean: the ship is still flat and the actor matches the model.
	TestTrue(FString::Printf(TEXT("Flight model roll is 0 (%f)"), R.P->GetFlightModel().GetRollDeg()), FMath::Abs(R.P->GetFlightModel().GetRollDeg()) < 0.5f);
	TestTrue(FString::Printf(TEXT("Actor rotation equals the flight model orientation (%f rad apart)"), R.P->GetActorQuat().AngularDistance(R.P->GetFlightModel().GetOrientation())), R.P->GetActorQuat().AngularDistance(R.P->GetFlightModel().GetOrientation()) < 0.002f);
	TestTrue(FString::Printf(TEXT("Actor up vector is world up (%f)"), R.P->GetActorUpVector().Z), R.P->GetActorUpVector().Z > 0.9999);
	TestTrue(FString::Printf(TEXT("The hitbox does not tilt (%f rad from the actor)"), R.P->Collision->GetComponentQuat().AngularDistance(R.P->GetActorQuat())), R.P->Collision->GetComponentQuat().AngularDistance(R.P->GetActorQuat()) < 0.002f);
	TestTrue(FString::Printf(TEXT("The hitbox keeps its size (%f vs %f)"), R.P->Collision->GetScaledSphereRadius(), RadiusAtRest), FMath::IsNearlyEqual(R.P->Collision->GetScaledSphereRadius(), RadiusAtRest, 0.01f));
	TestTrue(FString::Printf(TEXT("The hitbox stays on the actor (%f cm)"), (R.P->Collision->GetComponentLocation() - R.P->GetActorLocation()).Size()), (R.P->Collision->GetComponentLocation() - R.P->GetActorLocation()).Size() < 1.f);
	// The camera does not tilt with the lean.
	TestTrue(FString::Printf(TEXT("The camera is not tilted by the lean (%f deg off the actor up)"), FlightTest::AngleDeg(R.P->Camera->GetUpVector(), R.P->GetActorUpVector())), FlightTest::AngleDeg(R.P->Camera->GetUpVector(), R.P->GetActorUpVector()) < 6.f);
	// The lean does not change how the ship steers: full yaw for 1 s turns about 90 degrees.
	const float Turned = FMath::Abs(FMath::UnwindDegrees(CtlTest::YawDeg(R.P->GetFlightModel().GetForward()) - Yaw0));
	TestTrue(FString::Printf(TEXT("Steering unchanged: turned %f deg in 1 s of full yaw (TurnRate 63)"), Turned), Turned > 0.78f * R.P->TurnRate && Turned < 1.05f * R.P->TurnRate);
	return true;
}

LEAN_TEST(FLeanOnTopOfManualRoll, "Test.Lean.LeanIsAddedOnTopOfManualRollAndLeavesTheFlightRollAlone")
bool FLeanOnTopOfManualRoll::RunTest(const FString&)
{
	FLeanRig R(*this);
	if (!R.bOk) { return false; }
	CtlTest::FReleaseAll Guard(R.W);
	// Hold E (roll right) and yaw right together for half a second: the flight model rolls by its own rules, the mesh banks further by the lean.
	R.W.Press(EKeys::E);
	R.Hold(1.f, 0.f, 0.5f);
	const float FlightRoll = R.P->GetFlightModel().GetRollDeg();
	const float Lean = R.P->GetVisualLeanDeg();
	R.W.Release(EKeys::E);
	TestTrue(FString::Printf(TEXT("The flight model rolled with E (%f)"), FlightRoll), FMath::Abs(FlightRoll) > 20.f);
	TestTrue(FString::Printf(TEXT("Lean is on (%f)"), Lean), FMath::Abs(Lean) > 15.f);
	// The actor carries only the flight model's attitude: no lean folded into it.
	TestTrue(FString::Printf(TEXT("Actor rotation equals the flight model orientation (%f rad apart)"), R.P->GetActorQuat().AngularDistance(R.P->GetFlightModel().GetOrientation())),
		R.P->GetActorQuat().AngularDistance(R.P->GetFlightModel().GetOrientation()) < 0.002f);
	return true;
}
