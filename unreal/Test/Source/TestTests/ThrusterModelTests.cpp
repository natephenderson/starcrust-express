// T-035 (code task T-036): thruster maneuvers at model level. Written before the code exists.
// Spec: Design Doc "Controls" (binding decisions) and "Thruster maneuvers" (T-034), work/T-034/controls.md.
//
// One thruster button plus a direction read from the steer stick at the moment of the press:
//   stick left or right  = barrel roll left / right   (horizontal push past 0.5 AND larger than the vertical push; TUNE)
//   no direction, or up  = thrust up while held
//   stick down           = nothing at all (thrust down is cut)
//
// API the Programmer is expected to provide (ASSUME; names in the T-035 handoff):
//   FShipInput::bThruster                     bool. The thruster button is held this frame. A press = false -> true between Steps.
//   FShipFlightModel::GetManeuverVelocity()   FVector, cm/s, world space: the EXTRA velocity from thruster maneuvers, on top of forward travel
//                                             (Forward * Speed). Zero when no maneuver is active. The pawn adds it to the movement.
//   FShipFlightModel::IsBarrelRolling()       true during the 0.5 s spin only (not the cooldown).
//   FShipFlightModel::GetBarrelRollDirection() -1 left, +1 right while rolling, else 0.
//   FShipFlightModel::GetBarrelRollCount()    int32, rolls started since construction.
//   FShipFlightModel::GetHitboxScale()        1.0, or 0.7 while rolling.
//
// Direction is read from FShipInput::Steer on the press frame (that is the left stick after the pawn's dead zone, or A/D on keyboard).

#include "Misc/AutomationTest.h"
#include "ShipFlightModel.h"
#include "FlightTestHelpers.h"
#include "Math/RandomStream.h"

#define THR_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define THR_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, THR_FLAGS)

using namespace FlightTest;

namespace ThrusterModel
{
	inline FShipInput Thr(bool bHeld, FVector2D Steer = FVector2D::ZeroVector)
	{
		FShipInput In;
		In.bThruster = bHeld;
		In.Steer = Steer;
		return In;
	}

	inline FShipFlightModel Fresh()
	{
		FShipFlightModel M;
		Settle(M);
		return M;
	}

	inline float UpVel(const FShipFlightModel& M) { return static_cast<float>(FVector::DotProduct(M.GetManeuverVelocity(), M.GetOrientation().GetUpVector())); }

	/** Advances Seconds with the button held. The stick is at SteerAtPress on the first frame only, then centred. Returns the displacement from maneuver velocity (cm). */
	inline FVector HoldFromPress(FShipFlightModel& M, float Seconds, FVector2D SteerAtPress = FVector2D::ZeroVector)
	{
		FVector Disp = FVector::ZeroVector;
		const int32 N = FMath::RoundToInt(Seconds / Dt);
		for (int32 i = 0; i < N; ++i)
		{
			M.Step(Dt, Thr(true, i == 0 ? SteerAtPress : FVector2D::ZeroVector));
			Disp += M.GetManeuverVelocity() * Dt;
		}
		return Disp;
	}

	/** Advances Seconds with the button up and the stick centred. Returns the displacement from maneuver velocity (cm). */
	inline FVector Idle(FShipFlightModel& M, float Seconds)
	{
		FVector Disp = FVector::ZeroVector;
		const int32 N = FMath::RoundToInt(Seconds / Dt);
		for (int32 i = 0; i < N; ++i)
		{
			M.Step(Dt, Thr(false));
			Disp += M.GetManeuverVelocity() * Dt;
		}
		return Disp;
	}

	/** One frame press (a tap) with the stick pushed to Steer on that frame, then the button is let go. */
	inline void Tap(FShipFlightModel& M, FVector2D Steer)
	{
		M.Step(Dt, Thr(true, Steer));
	}

	struct FRollTrace
	{
		FVector Disp = FVector::ZeroVector;
		float SpinDeg = 0.f;          // unwrapped roll angle travelled (left = positive, like Q)
		bool bOpposedSlide = false;   // maneuver velocity ever pointed against the roll direction
		float MinUpZ = 1.f;
		float MaxUpZ = -1.f;
		bool bRollingAt40 = false;    // IsBarrelRolling() at ~0.40 s
		bool bRollingAt60 = true;     // IsBarrelRolling() at ~0.60 s
		float ScaleMid = 0.f;         // hitbox scale at ~0.25 s
		float ScaleAfter = 0.f;       // hitbox scale at ~0.60 s
		FVector Right0 = FVector::RightVector;
	};

	/** Taps a roll (Dir -1 left, +1 right; the stick is pushed fully on the press frame, then centred) and traces Seconds. */
	inline FRollTrace TraceRoll(FShipFlightModel& M, int32 Dir, float Seconds, bool bHoldButton = false)
	{
		FRollTrace T;
		T.Right0 = M.GetOrientation().GetRightVector();
		float PrevRoll = M.GetRollDeg();
		const int32 N = FMath::RoundToInt(Seconds / Dt);
		for (int32 i = 0; i < N; ++i)
		{
			const bool bHeld = (i == 0) || bHoldButton;
			M.Step(Dt, Thr(bHeld, i == 0 ? FVector2D(Dir, 0.f) : FVector2D::ZeroVector));
			const FVector V = M.GetManeuverVelocity();
			T.Disp += V * Dt;
			const float Roll = M.GetRollDeg();
			T.SpinDeg += FMath::UnwindDegrees(Roll - PrevRoll);
			PrevRoll = Roll;
			if (FVector::DotProduct(V, T.Right0 * static_cast<double>(Dir)) < -0.5) { T.bOpposedSlide = true; }
			const float UpZ = static_cast<float>(M.GetOrientation().GetUpVector().Z);
			T.MinUpZ = FMath::Min(T.MinUpZ, UpZ);
			T.MaxUpZ = FMath::Max(T.MaxUpZ, UpZ);
			if (i == 14) { T.ScaleMid = M.GetHitboxScale(); }
			if (i == 23) { T.bRollingAt40 = M.IsBarrelRolling(); }
			if (i == 35) { T.bRollingAt60 = M.IsBarrelRolling(); T.ScaleAfter = M.GetHitboxScale(); }
		}
		return T;
	}

	inline bool Near(float A, float B, float Tol) { return FMath::Abs(A - B) <= Tol; }
}
using namespace ThrusterModel;

// ---------------------------------------------------------------- thrust up

THR_TEST(FThrustUpSpeed, "Test.Thruster.Model.ThrustUpHeldSlidesAlongShipUpAt1800")
bool FThrustUpSpeed::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	HoldFromPress(M, 0.5f);
	const FVector V = M.GetManeuverVelocity();
	const FVector Up = M.GetOrientation().GetUpVector();
	TestTrue(FString::Printf(TEXT("Velocity along ship up is 1800 cm/s (got %f)"), UpVel(M)), Near(UpVel(M), 1800.f, 2.f));
	TestTrue(FString::Printf(TEXT("Nothing off the up axis (%f)"), (V - Up * FVector::DotProduct(V, Up)).Size()), (V - Up * FVector::DotProduct(V, Up)).Size() < 1.0);
	TestEqual(TEXT("Thrust up is not a barrel roll"), M.GetBarrelRollCount(), 0);
	TestFalse(TEXT("Not rolling"), M.IsBarrelRolling());
	return true;
}

THR_TEST(FThrustUpAlongTiltedUp, "Test.Thruster.Model.ThrustUpFollowsTheShipsOwnUpAxisWhenPitched")
bool FThrustUpAlongTiltedUp::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	Run(M, 0.5f, MakeInput(false, false, FVector2D(0, 1)));   // nose up ~45 deg; pitch holds when the stick is let go
	const float Pitch = M.GetPitchDeg();
	if (!TestTrue(FString::Printf(TEXT("Set up: pitched up (%f)"), Pitch), Pitch > 30.f)) { return false; }
	const FVector Fwd0 = M.GetForward();
	for (int32 i = 0; i < 30; ++i) { M.Step(Dt, Thr(true)); }
	const FVector V = M.GetManeuverVelocity();
	const FVector Up = M.GetOrientation().GetUpVector();
	TestTrue(FString::Printf(TEXT("Thrust is along the ship's up axis (cos %f)"), FVector::DotProduct(V.GetSafeNormal(), Up)), FVector::DotProduct(V.GetSafeNormal(), Up) > 0.999);
	TestTrue(FString::Printf(TEXT("Thrust speed 1800 (got %f)"), V.Size()), Near(static_cast<float>(V.Size()), 1800.f, 2.f));
	TestTrue(FString::Printf(TEXT("Pitch and heading kept (%f deg)"), AngleDeg(Fwd0, M.GetForward())), AngleDeg(Fwd0, M.GetForward()) < 0.01f);
	return true;
}

THR_TEST(FThrustUpRampIn, "Test.Thruster.Model.ThrustUpRampsInOverAboutPointOneFiveSeconds")
bool FThrustUpRampIn::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	M.Step(Dt, Thr(true));
	TestTrue(FString::Printf(TEXT("First frame is not instant full thrust (%f)"), UpVel(M)), UpVel(M) < 900.f);
	float Prev = UpVel(M);
	float AtFiftyMs = 0.f;
	for (int32 i = 1; i < 30; ++i)
	{
		M.Step(Dt, Thr(true));
		const float Cur = UpVel(M);
		if (Cur < Prev - 0.01f) { AddError(FString::Printf(TEXT("Ramp-in went backwards at frame %d (%f -> %f)"), i, Prev, Cur)); break; }
		if (Cur > 1800.f + 0.5f) { AddError(FString::Printf(TEXT("Overshoot at frame %d (%f)"), i, Cur)); break; }
		Prev = Cur;
		if (i == 2) { AtFiftyMs = Cur; }
	}
	TestTrue(FString::Printf(TEXT("About 0.05 s in the thrust is still ramping (%f)"), AtFiftyMs), AtFiftyMs < 1500.f && AtFiftyMs > 0.f);
	TestTrue(FString::Printf(TEXT("By 0.5 s it is at full 1800 (%f)"), Prev), Near(Prev, 1800.f, 1.f));
	// Full thrust must be reached by about 0.15 s plus a couple of frames.
	FShipFlightModel M2 = Fresh();
	for (int32 i = 0; i < 12; ++i) { M2.Step(Dt, Thr(true)); }   // 0.2 s
	TestTrue(FString::Printf(TEXT("Full thrust by 0.2 s (%f)"), UpVel(M2)), UpVel(M2) > 1799.f);
	return true;
}

THR_TEST(FThrustUpRampOut, "Test.Thruster.Model.ThrustUpRampsOutOverAboutPointOneFiveSecondsAfterRelease")
bool FThrustUpRampOut::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	HoldFromPress(M, 1.f);
	float Prev = UpVel(M);
	float AtFiftyMs = 0.f;
	for (int32 i = 0; i < 30; ++i)
	{
		M.Step(Dt, Thr(false));
		const float Cur = UpVel(M);
		if (Cur > Prev + 0.01f) { AddError(FString::Printf(TEXT("Ramp-out rose at frame %d (%f -> %f)"), i, Prev, Cur)); break; }
		if (Cur < -0.01f) { AddError(FString::Printf(TEXT("Ramp-out went negative at frame %d (%f)"), i, Cur)); break; }
		Prev = Cur;
		if (i == 2) { AtFiftyMs = Cur; }
	}
	TestTrue(FString::Printf(TEXT("0.05 s after release it has not dropped to zero (%f)"), AtFiftyMs), AtFiftyMs > 300.f);
	TestTrue(FString::Printf(TEXT("0.5 s after release it is zero (%f)"), Prev), FMath::Abs(Prev) < 0.5f);
	TestTrue(TEXT("No leftover maneuver velocity"), M.GetManeuverVelocity().Size() < 0.5);
	return true;
}

THR_TEST(FThrustUpDistance, "Test.Thruster.Model.ThrustUpOneSecondHoldClimbsAbout1800Cm")
bool FThrustUpDistance::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	FVector D = HoldFromPress(M, 1.f);
	D += Idle(M, 0.5f);
	TestTrue(FString::Printf(TEXT("Climb about 1800 cm (got %f)"), D.Z), Near(static_cast<float>(D.Z), 1800.f, 90.f));
	TestTrue(FString::Printf(TEXT("No sideways or forward drift (%f, %f)"), D.X, D.Y), FMath::Abs(D.X) < 1.0 && FMath::Abs(D.Y) < 1.0);
	return true;
}

THR_TEST(FThrustUpControlled, "Test.Thruster.Model.ThrustUpDoesNotChangePitchHeadingOrSpeed")
bool FThrustUpControlled::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	FShipFlightModel C = Fresh();
	// Give both the same attitude first: a yaw and a climb so "heading" and "pitch" are non-trivial.
	Run(M, 0.3f, MakeInput(false, false, FVector2D(1, 0)));
	Run(C, 0.3f, MakeInput(false, false, FVector2D(1, 0)));
	Run(M, 0.3f, MakeInput(false, false, FVector2D(0, 1)));
	Run(C, 0.3f, MakeInput(false, false, FVector2D(0, 1)));
	float MaxAngle = 0.f, MaxSpeed = 0.f, MaxPitch = 0.f;
	for (int32 i = 0; i < 120; ++i)
	{
		M.Step(Dt, Thr(i < 60));
		C.Step(Dt, Thr(false));
		MaxAngle = FMath::Max(MaxAngle, FMath::RadiansToDegrees(M.GetOrientation().AngularDistance(C.GetOrientation())));
		MaxSpeed = FMath::Max(MaxSpeed, FMath::Abs(M.GetSpeed() - C.GetSpeed()));
		MaxPitch = FMath::Max(MaxPitch, FMath::Abs(M.GetPitchDeg() - C.GetPitchDeg()));
	}
	TestTrue(FString::Printf(TEXT("Orientation (heading, pitch, roll) identical to the no-thruster run (max %f deg)"), MaxAngle), MaxAngle < 0.01f);
	TestTrue(FString::Printf(TEXT("Forward speed identical (max %f)"), MaxSpeed), MaxSpeed < 0.01f);
	TestTrue(FString::Printf(TEXT("Pitch identical (max %f)"), MaxPitch), MaxPitch < 0.01f);
	return true;
}

THR_TEST(FThrustUpNoBoostCost, "Test.Thruster.Model.ThrustUpCostsNoBoost")
bool FThrustUpNoBoostCost::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	FShipFlightModel C = Fresh();
	Run(M, 0.3f, MakeInput(true));   // part-drain the meter in both
	Run(C, 0.3f, MakeInput(true));
	Run(M, 0.8f, MakeInput());
	Run(C, 0.8f, MakeInput());
	float MaxDiff = 0.f;
	for (int32 i = 0; i < 90; ++i)
	{
		M.Step(Dt, Thr(true));
		C.Step(Dt, Thr(false));
		MaxDiff = FMath::Max(MaxDiff, FMath::Abs(M.GetBoostMeter() - C.GetBoostMeter()));
	}
	TestTrue(FString::Printf(TEXT("Boost meter identical with and without the thruster (max diff %f)"), MaxDiff), MaxDiff < 1.0e-4f);
	TestTrue(TEXT("Boost state identical"), M.GetBoostState() == C.GetBoostState());
	return true;
}

THR_TEST(FThrustUpExtraCrispyUntouched, "Test.Thruster.Model.ThrustUpDoesNotStartEndOrExtendExtraCrispy")
bool FThrustUpExtraCrispyUntouched::RunTest(const FString&)
{
	// Not running: thrust up does not start it.
	{
		FShipFlightModel M = Fresh();
		HoldFromPress(M, 1.f);
		TestFalse(TEXT("Thrust up does not start Extra Crispy"), M.IsExtraCrispy());
		TestTrue(FString::Printf(TEXT("Speed stays at cruise (%f)"), M.GetSpeed()), Near(M.GetSpeed(), M.CruiseSpeed, 0.5f));
	}
	// Running: thrust up neither ends nor extends it.
	{
		FShipFlightModel M = Fresh();
		FShipFlightModel C = Fresh();
		M.OnPepperoniRingHit();
		C.OnPepperoniRingHit();
		float MaxHold = 0.f, MaxSpeed = 0.f;
		for (int32 i = 0; i < 120; ++i)
		{
			M.Step(Dt, Thr(i < 90));
			C.Step(Dt, Thr(false));
			MaxHold = FMath::Max(MaxHold, FMath::Abs(M.GetExtraCrispyTimeRemaining() - C.GetExtraCrispyTimeRemaining()));
			MaxSpeed = FMath::Max(MaxSpeed, FMath::Abs(M.GetSpeed() - C.GetSpeed()));
			if (M.IsExtraCrispy() != C.IsExtraCrispy()) { AddError(FString::Printf(TEXT("Extra Crispy state differs at frame %d"), i)); break; }
		}
		TestTrue(FString::Printf(TEXT("Hold time identical (max diff %f)"), MaxHold), MaxHold < 1.0e-3f);
		TestTrue(FString::Printf(TEXT("Speed identical (max diff %f)"), MaxSpeed), MaxSpeed < 0.01f);
	}
	return true;
}

THR_TEST(FThrustUpWhileBoosting, "Test.Thruster.Model.ThrustUpWorksNormallyDuringBoost")
bool FThrustUpWhileBoosting::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	FShipFlightModel C = Fresh();
	for (int32 i = 0; i < 24; ++i)   // 0.4 s: boosting, below Extra Crispy
	{
		FShipInput In = Thr(true);
		In.bBoost = true;
		FShipInput InC = Thr(false);
		InC.bBoost = true;
		M.Step(Dt, In);
		C.Step(Dt, InC);
	}
	TestTrue(FString::Printf(TEXT("Thrust is 1800 while boosting (%f)"), UpVel(M)), Near(UpVel(M), 1800.f, 2.f));
	TestTrue(FString::Printf(TEXT("Boost unaffected: speed %f vs %f"), M.GetSpeed(), C.GetSpeed()), Near(M.GetSpeed(), C.GetSpeed(), 0.01f));
	TestTrue(FString::Printf(TEXT("Boost unaffected: meter %f vs %f"), M.GetBoostMeter(), C.GetBoostMeter()), Near(M.GetBoostMeter(), C.GetBoostMeter(), 1.0e-4f));
	return true;
}

THR_TEST(FNoThrusterNoManeuver, "Test.Thruster.Model.NoThrusterButtonNoManeuverVelocity")
bool FNoThrusterNoManeuver::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	for (const FVector2D S : { FVector2D(0, 0), FVector2D(1, 0), FVector2D(-1, 0), FVector2D(0, 1), FVector2D(0, -1) })
	{
		Run(M, 1.f, MakeInput(false, false, S));
		TestTrue(FString::Printf(TEXT("Steer (%g,%g) without the button: no maneuver velocity"), S.X, S.Y), M.GetManeuverVelocity().Size() == 0.0);
	}
	TestEqual(TEXT("No rolls"), M.GetBarrelRollCount(), 0);
	return true;
}

// ---------------------------------------------------------------- the direction rule

namespace ThrusterModel
{
	enum class EOutcome : uint8 { Up, RollLeft, RollRight, Nothing };

	inline const TCHAR* OutcomeName(EOutcome O)
	{
		switch (O)
		{
		case EOutcome::Up: return TEXT("thrust up");
		case EOutcome::RollLeft: return TEXT("barrel roll left");
		case EOutcome::RollRight: return TEXT("barrel roll right");
		default: return TEXT("nothing");
		}
	}

	// Presses the button with the stick at Steer, holds 0.6 s with the stick centred, reports what happened.
	inline EOutcome Observe(FVector2D Steer)
	{
		FShipFlightModel M = Fresh();
		float MaxUp = 0.f;
		double SideDisp = 0.0;
		for (int32 i = 0; i < 36; ++i)
		{
			M.Step(Dt, Thr(true, i == 0 ? Steer : FVector2D::ZeroVector));
			MaxUp = FMath::Max(MaxUp, FMath::Abs(UpVel(M)));
			SideDisp += M.GetManeuverVelocity().Y * Dt;
		}
		if (M.GetBarrelRollCount() == 1) { return SideDisp < 0.0 ? EOutcome::RollLeft : EOutcome::RollRight; }
		if (M.GetBarrelRollCount() == 0 && MaxUp > 1000.f) { return EOutcome::Up; }
		return EOutcome::Nothing;
	}
}

THR_TEST(FDirectionRule, "Test.Thruster.Model.StickDirectionRulePastHalfAndMoreSidewaysThanVertical")
bool FDirectionRule::RunTest(const FString&)
{
	struct FCase { float X, Y; EOutcome Expect; const TCHAR* Why; };
	const FCase Cases[] = {
		{ 0.f, 0.f, EOutcome::Up, TEXT("no direction") },
		{ 0.3f, 0.f, EOutcome::Up, TEXT("weak right (30 percent) is no direction") },
		{ -0.3f, 0.f, EOutcome::Up, TEXT("weak left (30 percent) is no direction") },
		{ 0.5f, 0.f, EOutcome::Up, TEXT("exactly 50 percent is not past 50 percent") },
		{ -0.5f, 0.f, EOutcome::Up, TEXT("exactly 50 percent left is not past 50 percent") },
		{ 0.51f, 0.f, EOutcome::RollRight, TEXT("just past 50 percent right") },
		{ -0.51f, 0.f, EOutcome::RollLeft, TEXT("just past 50 percent left") },
		{ 1.f, 0.f, EOutcome::RollRight, TEXT("full right") },
		{ -1.f, 0.f, EOutcome::RollLeft, TEXT("full left") },
		{ 0.f, 1.f, EOutcome::Up, TEXT("stick up counts as thrust up") },
		{ 0.8f, 0.8f, EOutcome::Up, TEXT("diagonal, sideways not larger than vertical") },
		{ -0.8f, 0.8f, EOutcome::Up, TEXT("diagonal up-left, sideways not larger than vertical") },
		{ 0.6f, 0.7f, EOutcome::Up, TEXT("past 50 percent sideways but vertical is larger (up)") },
		{ 0.8f, 0.7f, EOutcome::RollRight, TEXT("sideways larger than a vertical push of 0.7") },
		{ -0.8f, 0.7f, EOutcome::RollLeft, TEXT("sideways larger than a vertical push of 0.7 (left)") },
		{ 0.9f, -0.2f, EOutcome::RollRight, TEXT("right with a little down is still right") },
		{ -0.9f, -0.2f, EOutcome::RollLeft, TEXT("left with a little down is still left") },
		{ 0.f, -1.f, EOutcome::Nothing, TEXT("stick down: thrust down is cut, so nothing") },
		{ 0.3f, -1.f, EOutcome::Nothing, TEXT("mostly down: nothing") },
		{ -0.3f, -1.f, EOutcome::Nothing, TEXT("mostly down (left tilt): nothing") },
		{ 0.6f, -0.7f, EOutcome::Nothing, TEXT("down is larger than sideways: nothing, not a roll") },
		{ -0.6f, -0.7f, EOutcome::Nothing, TEXT("down is larger than sideways (left): nothing, not a roll") },
	};
	for (const FCase& C : Cases)
	{
		const EOutcome Got = Observe(FVector2D(C.X, C.Y));
		TestTrue(FString::Printf(TEXT("Stick (%g, %g) %s: expected %s, got %s"), C.X, C.Y, C.Why, OutcomeName(C.Expect), OutcomeName(Got)), Got == C.Expect);
	}
	return true;
}

THR_TEST(FStickDownDoesNothing, "Test.Thruster.Model.ThrustersWithStickDownDoNothingForTheWholeHold")
bool FStickDownDoesNothing::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	FShipFlightModel C = Fresh();
	float MaxVel = 0.f;
	for (int32 i = 0; i < 180; ++i)   // 3 s held, stick down on the press frame only
	{
		const FVector2D S = (i == 0) ? FVector2D(0.f, -1.f) : FVector2D::ZeroVector;
		M.Step(Dt, Thr(true, S));
		C.Step(Dt, Thr(false, S));
		MaxVel = FMath::Max(MaxVel, static_cast<float>(M.GetManeuverVelocity().Size()));
	}
	TestTrue(FString::Printf(TEXT("No maneuver velocity at any frame (max %f)"), MaxVel), MaxVel < 0.01f);
	TestEqual(TEXT("No barrel roll"), M.GetBarrelRollCount(), 0);
	TestTrue(FString::Printf(TEXT("Ship state identical to the run without the button (%f deg)"), FMath::RadiansToDegrees(M.GetOrientation().AngularDistance(C.GetOrientation()))),
		M.GetOrientation().AngularDistance(C.GetOrientation()) < 1.0e-4f && Near(M.GetSpeed(), C.GetSpeed(), 0.01f));
	return true;
}

THR_TEST(FDirectionReadAtPress, "Test.Thruster.Model.DirectionIsReadWhenTheButtonIsPressedNotWhileHeld")
bool FDirectionReadAtPress::RunTest(const FString&)
{
	// Pressed with no direction: it is thrust up. Pushing the stick sideways later in the hold does not start a roll.
	{
		FShipFlightModel M = Fresh();
		for (int32 i = 0; i < 90; ++i) { M.Step(Dt, Thr(true, i < 10 ? FVector2D::ZeroVector : FVector2D(-1.f, 0.f))); }
		TestEqual(TEXT("Stick pushed left after the press: no roll"), M.GetBarrelRollCount(), 0);
		TestTrue(FString::Printf(TEXT("Still thrusting up (%f)"), UpVel(M)), Near(UpVel(M), 1800.f, 2.f));
	}
	// Pressed with the stick left: roll. Releasing the stick while the button is held does not cancel or repeat it.
	{
		FShipFlightModel M = Fresh();
		FRollTrace T = TraceRoll(M, -1, 40, true);
		TestEqual(TEXT("One roll"), M.GetBarrelRollCount(), 1);
		TestTrue(FString::Printf(TEXT("Rolled the full 360 (%f)"), T.SpinDeg), Near(T.SpinDeg, 360.f, 8.f));
	}
	return true;
}

// ---------------------------------------------------------------- barrel roll

THR_TEST(FRollDistanceDirection, "Test.Thruster.Model.BarrelRollSlides30MetresSidewaysInTheRollDirection")
bool FRollDistanceDirection::RunTest(const FString&)
{
	for (const int32 Dir : { -1, 1 })
	{
		FShipFlightModel M = Fresh();
		const FRollTrace T = TraceRoll(M, Dir, 60);   // 1.0 s: the roll is long over, the slide must be finished
		const float Along = static_cast<float>(FVector::DotProduct(T.Disp, T.Right0 * static_cast<double>(Dir)));
		const FVector Off = T.Disp - T.Right0 * static_cast<double>(Dir) * Along;
		TestTrue(FString::Printf(TEXT("Dir %d: slid %f cm along the roll direction (expected 3000 +- 6 percent)"), Dir, Along), Near(Along, 3000.f, 180.f));
		TestTrue(FString::Printf(TEXT("Dir %d: nothing off the sideways axis (%f cm)"), Dir, Off.Size()), Off.Size() < 150.0);
		TestFalse(TEXT("The slide never points against the roll"), T.bOpposedSlide);
		TestTrue(TEXT("Maneuver velocity is zero afterwards"), M.GetManeuverVelocity().Size() < 0.5);
	}
	return true;
}

THR_TEST(FRollSpin, "Test.Thruster.Model.BarrelRollSpins360DegreesInTheRollDirection")
bool FRollSpin::RunTest(const FString&)
{
	for (const int32 Dir : { -1, 1 })
	{
		FShipFlightModel M = Fresh();
		const FRollTrace T = TraceRoll(M, Dir, 60);
		// Left roll = left wing down = roll angle positive, like Q and the left bumper.
		TestTrue(FString::Printf(TEXT("Dir %d: spun %f deg (expected %d)"), Dir, T.SpinDeg, -Dir * 360), Near(T.SpinDeg, -Dir * 360.f, 8.f));
		TestTrue(FString::Printf(TEXT("Dir %d: upside down at some point (min up.Z %f)"), Dir, T.MinUpZ), T.MinUpZ < -0.95f);
	}
	return true;
}

THR_TEST(FRollDuration, "Test.Thruster.Model.BarrelRollTakesHalfASecond")
bool FRollDuration::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	const FRollTrace T = TraceRoll(M, 1, 40);
	TestTrue(TEXT("Still rolling at about 0.40 s"), T.bRollingAt40);
	TestFalse(TEXT("Not rolling at about 0.60 s"), T.bRollingAt60);
	// Halfway through (0.25 s) the ship is upside down: the spin is 180 degrees at half the time.
	FShipFlightModel M2 = Fresh();
	for (int32 i = 0; i < 15; ++i) { M2.Step(Dt, Thr(i == 0, i == 0 ? FVector2D(1.f, 0.f) : FVector2D::ZeroVector)); }
	TestTrue(FString::Printf(TEXT("Upside down at 0.25 s (up.Z %f)"), M2.GetOrientation().GetUpVector().Z), M2.GetOrientation().GetUpVector().Z < -0.9);
	return true;
}

THR_TEST(FRollNeverTurnsTheShip, "Test.Thruster.Model.BarrelRollKeepsHeadingPitchAndForwardSpeed")
bool FRollNeverTurnsTheShip::RunTest(const FString&)
{
	for (const int32 Dir : { -1, 1 })
	{
		FShipFlightModel M = Fresh();
		FShipFlightModel C = Fresh();
		// A pitched, yawed ship so heading and pitch are non-trivial. The press frame pushes the stick sideways in both models,
		// so any difference left is the maneuver itself.
		Run(M, 0.3f, MakeInput(false, false, FVector2D(1, 0)));
		Run(C, 0.3f, MakeInput(false, false, FVector2D(1, 0)));
		Run(M, 0.2f, MakeInput(false, false, FVector2D(0, 1)));
		Run(C, 0.2f, MakeInput(false, false, FVector2D(0, 1)));
		// The press frame may legitimately apply the stick's yaw (one frame, the same in both runs, or dropped in the roll run).
		// After that frame the two runs must never drift apart: the roll itself adds no turn.
		float FwdAt1 = 0.f, PitchAt1 = 0.f, MaxFwdDrift = 0.f, MaxPitchDrift = 0.f, MaxSpeed = 0.f;
		for (int32 i = 0; i < 120; ++i)
		{
			const FVector2D S = (i == 0) ? FVector2D(Dir, 0.f) : FVector2D::ZeroVector;
			M.Step(Dt, Thr(i == 0, S));
			C.Step(Dt, Thr(false, S));
			const float Fwd = AngleDeg(M.GetForward(), C.GetForward());
			const float Pit = M.GetPitchDeg() - C.GetPitchDeg();
			if (i == 1) { FwdAt1 = Fwd; PitchAt1 = Pit; }
			if (i > 1)
			{
				MaxFwdDrift = FMath::Max(MaxFwdDrift, FMath::Abs(Fwd - FwdAt1));
				MaxPitchDrift = FMath::Max(MaxPitchDrift, FMath::Abs(Pit - PitchAt1));
			}
			MaxSpeed = FMath::Max(MaxSpeed, FMath::Abs(M.GetSpeed() - C.GetSpeed()));
		}
		TestTrue(FString::Printf(TEXT("Dir %d: at most one frame of stick yaw difference at the press (%f deg)"), Dir, FwdAt1), FwdAt1 < 2.0f);
		TestTrue(FString::Printf(TEXT("Dir %d: heading (forward vector) drifts by nothing during and after the roll (max %f deg)"), Dir, MaxFwdDrift), MaxFwdDrift < 0.05f);
		TestTrue(FString::Printf(TEXT("Dir %d: pitch drifts by nothing (max %f deg)"), Dir, MaxPitchDrift), MaxPitchDrift < 0.05f);
		TestTrue(FString::Printf(TEXT("Dir %d: forward speed unchanged (max %f)"), Dir, MaxSpeed), MaxSpeed < 0.01f);
	}
	return true;
}

THR_TEST(FRollEndsLevelAndAutoLevelDoesNotFight, "Test.Thruster.Model.BarrelRollEndsExactlyWhereItStartedAndAutoLevelDoesNotFightIt")
bool FRollEndsLevelAndAutoLevelDoesNotFight::RunTest(const FString&)
{
	for (const int32 Dir : { -1, 1 })
	{
		FShipFlightModel M = Fresh();
		const FRollTrace T = TraceRoll(M, Dir, 90);   // roll plus 1 s
		TestTrue(FString::Printf(TEXT("Dir %d: roll angle after the roll is level (%f)"), Dir, M.GetRollDeg()), FMath::Abs(M.GetRollDeg()) < 1.5f);
		// If roll auto-level (65 deg/s) fought the spin the total travelled would fall short of 360.
		TestTrue(FString::Printf(TEXT("Dir %d: full 360 travelled (%f)"), Dir, T.SpinDeg), Near(FMath::Abs(T.SpinDeg), 360.f, 8.f));
	}
	// Started from a banked ship (Q held 0.4 s, then let go on the press frame) it still does one clean 360 spin and ends level.
	FShipFlightModel B = Fresh();
	Run(B, 0.4f, MakeInput(false, false, FVector2D::ZeroVector, 1.f));
	TraceRoll(B, 1, 90);
	TestTrue(FString::Printf(TEXT("From a banked ship the roll ends level (%f)"), B.GetRollDeg()), FMath::Abs(B.GetRollDeg()) < 1.5f);
	return true;
}

THR_TEST(FRollTapOrHold, "Test.Thruster.Model.BarrelRollCompletesEvenIfTheButtonIsLetGoImmediately")
bool FRollTapOrHold::RunTest(const FString&)
{
	FShipFlightModel Tapped = Fresh();
	FShipFlightModel Held = Fresh();
	const FRollTrace A = TraceRoll(Tapped, 1, 60, false);
	const FRollTrace B = TraceRoll(Held, 1, 60, true);
	TestTrue(FString::Printf(TEXT("Tap: full spin %f"), A.SpinDeg), Near(FMath::Abs(A.SpinDeg), 360.f, 8.f));
	TestTrue(FString::Printf(TEXT("Hold: full spin %f"), B.SpinDeg), Near(FMath::Abs(B.SpinDeg), 360.f, 8.f));
	TestTrue(FString::Printf(TEXT("Tap vs hold slide %f vs %f"), A.Disp.Y, B.Disp.Y), Near(static_cast<float>(A.Disp.Y), static_cast<float>(B.Disp.Y), 5.f));
	return true;
}

THR_TEST(FRollHitbox, "Test.Thruster.Model.HitboxIs30PercentSmallerOnlyDuringTheRoll")
bool FRollHitbox::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	TestTrue(FString::Printf(TEXT("Normal hitbox before (%f)"), M.GetHitboxScale()), Near(M.GetHitboxScale(), 1.f, 0.001f));
	const FRollTrace T = TraceRoll(M, -1, 36);
	TestTrue(FString::Printf(TEXT("Hitbox scale 0.7 mid-roll (%f)"), T.ScaleMid), Near(T.ScaleMid, 0.7f, 0.01f));
	TestTrue(FString::Printf(TEXT("Hitbox back to 1.0 once the roll ends, during the cooldown (%f)"), T.ScaleAfter), Near(T.ScaleAfter, 1.f, 0.001f));
	Idle(M, 2.f);
	TestTrue(FString::Printf(TEXT("Normal hitbox after the cooldown (%f)"), M.GetHitboxScale()), Near(M.GetHitboxScale(), 1.f, 0.001f));
	return true;
}

THR_TEST(FRollNoBoostNoCrispy, "Test.Thruster.Model.BarrelRollCostsNoBoostAndLeavesExtraCrispyAlone")
bool FRollNoBoostNoCrispy::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	FShipFlightModel C = Fresh();
	Run(M, 0.3f, MakeInput(true));
	Run(C, 0.3f, MakeInput(true));
	M.OnPepperoniRingHit();
	C.OnPepperoniRingHit();
	float MaxMeter = 0.f, MaxHold = 0.f, MaxSpeed = 0.f;
	for (int32 i = 0; i < 180; ++i)
	{
		const FVector2D S = (i == 0) ? FVector2D(-1.f, 0.f) : FVector2D::ZeroVector;
		M.Step(Dt, Thr(i == 0, S));
		C.Step(Dt, Thr(false, S));
		MaxMeter = FMath::Max(MaxMeter, FMath::Abs(M.GetBoostMeter() - C.GetBoostMeter()));
		MaxHold = FMath::Max(MaxHold, FMath::Abs(M.GetExtraCrispyTimeRemaining() - C.GetExtraCrispyTimeRemaining()));
		MaxSpeed = FMath::Max(MaxSpeed, FMath::Abs(M.GetSpeed() - C.GetSpeed()));
	}
	TestEqual(TEXT("The roll happened"), M.GetBarrelRollCount(), 1);
	TestTrue(FString::Printf(TEXT("Boost meter identical (max diff %f)"), MaxMeter), MaxMeter < 1.0e-4f);
	TestTrue(FString::Printf(TEXT("Extra Crispy hold identical (max diff %f)"), MaxHold), MaxHold < 1.0e-3f);
	TestTrue(FString::Printf(TEXT("Speed identical (max diff %f)"), MaxSpeed), MaxSpeed < 0.01f);
	return true;
}

THR_TEST(FRollOncePerPress, "Test.Thruster.Model.HoldingTheButtonAfterARollDoesNotRepeatIt")
bool FRollOncePerPress::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	// Button held for 6 s with the stick kept hard left the whole time.
	for (int32 i = 0; i < 360; ++i) { M.Step(Dt, Thr(true, FVector2D(-1.f, 0.f))); }
	TestEqual(TEXT("Exactly one roll in 6 s of holding"), M.GetBarrelRollCount(), 1);
	return true;
}

THR_TEST(FRollIgnoredDuringRoll, "Test.Thruster.Model.PressesDuringTheRollAreIgnored")
bool FRollIgnoredDuringRoll::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	FVector Disp = FVector::ZeroVector;
	for (int32 i = 0; i < 36; ++i)
	{
		// press-release-press every few frames, alternating directions, during the roll
		const bool bDown = (i % 6) < 3;
		const FVector2D S = (i % 12 == 6) ? FVector2D(1.f, 0.f) : (i == 0 ? FVector2D(-1.f, 0.f) : FVector2D::ZeroVector);
		M.Step(Dt, Thr(bDown, S));
		Disp += M.GetManeuverVelocity() * Dt;
	}
	TestEqual(TEXT("Only the first press rolled"), M.GetBarrelRollCount(), 1);
	TestTrue(FString::Printf(TEXT("Direction stayed left (slide Y %f)"), Disp.Y), Disp.Y < -2500.0);
	return true;
}

THR_TEST(FRollCooldown, "Test.Thruster.Model.BarrelRollCooldownIsOneSecondAfterTheRollEnds")
bool FRollCooldown::RunTest(const FString&)
{
	// First roll starts at t = 0 and ends at 0.5 s, so the next one may start at 1.5 s. Second press at 1.3 s (0.8 s into the cooldown) and 1.7 s.
	for (const int32 SecondDir : { -1, 1 })
	{
		FShipFlightModel M = Fresh();
		Tap(M, FVector2D(-1.f, 0.f));
		Idle(M, 1.3f - Dt);   // the first roll's slide is long over
		float MaxVel = 0.f;
		for (int32 i = 0; i < 10; ++i)   // early press, inside the cooldown
		{
			M.Step(Dt, Thr(i < 4, i == 0 ? FVector2D(SecondDir, 0.f) : FVector2D::ZeroVector));
			MaxVel = FMath::Max(MaxVel, static_cast<float>(M.GetManeuverVelocity().Size()));
		}
		TestEqual(FString::Printf(TEXT("Second dir %d: press 0.8 s into the cooldown does nothing"), SecondDir), M.GetBarrelRollCount(), 1);
		TestTrue(FString::Printf(TEXT("No slide and no thrust up from the early press (max velocity %f)"), MaxVel), MaxVel < 0.01f);
		// Late press: the cooldown is over.
		Idle(M, 1.7f - 1.3f - 10 * Dt);
		M.Step(Dt, Thr(true, FVector2D(SecondDir, 0.f)));
		TestEqual(FString::Printf(TEXT("Second dir %d: press 1.2 s after the roll ended rolls again"), SecondDir), M.GetBarrelRollCount(), 2);
	}
	return true;
}

THR_TEST(FRollCooldownNoThrustUp, "Test.Thruster.Model.SidewaysPressDuringCooldownIsNotThrustUpButPlainPressIs")
bool FRollCooldownNoThrustUp::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	Tap(M, FVector2D(1.f, 0.f));
	Idle(M, 0.7f);   // 0.2 s into the cooldown
	float MaxVel = 0.f;
	for (int32 i = 0; i < 30; ++i)
	{
		M.Step(Dt, Thr(true, i == 0 ? FVector2D(-1.f, 0.f) : FVector2D::ZeroVector));
		MaxVel = FMath::Max(MaxVel, static_cast<float>(M.GetManeuverVelocity().Size()));
	}
	TestTrue(FString::Printf(TEXT("A left press during the cooldown does nothing at all (max velocity %f)"), MaxVel), MaxVel < 0.01f);
	TestEqual(TEXT("No second roll"), M.GetBarrelRollCount(), 1);
	M.Step(Dt, Thr(false));
	// A plain press (no direction) is thrust up and is not blocked by the roll cooldown.
	for (int32 i = 0; i < 30; ++i) { M.Step(Dt, Thr(true)); }
	TestTrue(FString::Printf(TEXT("A plain press during the cooldown still thrusts up (%f)"), UpVel(M)), Near(UpVel(M), 1800.f, 2.f));
	TestEqual(TEXT("Still one roll"), M.GetBarrelRollCount(), 1);
	return true;
}

THR_TEST(FRollCountsEachRoll, "Test.Thruster.Model.EachRollIsCountedForTheBigSpenderCustomer")
bool FRollCountsEachRoll::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	for (int32 n = 1; n <= 4; ++n)
	{
		Tap(M, FVector2D((n % 2) ? 1.f : -1.f, 0.f));
		Idle(M, 1.6f);   // roll 0.5 + cooldown 1.0 + margin
		TestEqual(FString::Printf(TEXT("%d rolls counted"), n), M.GetBarrelRollCount(), n);
	}
	return true;
}

THR_TEST(FThrusterRobust, "Test.Thruster.Model.RandomThrusterAndStickInputKeepsTheModelFinite")
bool FThrusterRobust::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	FRandomStream Rng(35);
	for (int32 i = 0; i < 3000; ++i)
	{
		FShipInput In;
		In.bThruster = Rng.FRand() < 0.5f;
		In.Steer = FVector2D(Rng.FRandRange(-1.f, 1.f), Rng.FRandRange(-1.f, 1.f));
		In.bBoost = Rng.FRand() < 0.3f;
		In.bAirbrake = Rng.FRand() < 0.1f;
		In.Roll = Rng.FRandRange(-1.f, 1.f);
		const float StepDt = Rng.FRand() < 0.05f ? 0.f : Dt;
		M.Step(StepDt, In);
		if (!IsFiniteVec(M.GetManeuverVelocity()) || !IsFiniteVec(M.GetForward()) || !FMath::IsFinite(M.GetSpeed()))
		{
			AddError(FString::Printf(TEXT("Non-finite state at step %d"), i));
			return false;
		}
		if (M.GetManeuverVelocity().Size() > 12000.0)
		{
			AddError(FString::Printf(TEXT("Absurd maneuver velocity %f at step %d"), M.GetManeuverVelocity().Size(), i));
			return false;
		}
	}
	TestTrue(TEXT("Orientation stays unit length"), FMath::IsNearlyEqual(static_cast<float>(M.GetOrientation().Size()), 1.f, 0.001f));
	return true;
}

THR_TEST(FZeroDtThruster, "Test.Thruster.Model.ZeroDtStepChangesNothingEvenWithThePressed")
bool FZeroDtThruster::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	M.Step(0.f, Thr(true, FVector2D(1.f, 0.f)));
	TestEqual(TEXT("A zero-length step does not start a roll"), M.GetBarrelRollCount(), 0);
	TestTrue(TEXT("No maneuver velocity"), M.GetManeuverVelocity().Size() == 0.0);
	return true;
}
