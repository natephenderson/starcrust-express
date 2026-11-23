// T-035 (code task T-036): thruster maneuvers at model level. Written before the code exists.
// T-038 (code task T-039) CHANGES, per Design Doc T-037 (all TUNE): thrust up is a BURST, not a hold; barrel roll takes 0.6 s and spins with an ease-out.
//   FShipFlightModel::ThrustBurstSec = 0.35, ThrustBurstPeakSpeed = 2500 (cm/s, peak at the start, easing out to 0), ThrustCooldownSec = 1.2,
//   bool IsThrustOnCooldown() const (true from the accepted press until a new press would work again).
//   BarrelRollSec = 0.6; the spin angle follows ease-out cubic: 360 * (1 - (1 - s)^3), s = elapsed / BarrelRollSec. Slide distance (3000 cm) unchanged.
//   Thrust cooldown: tests accept it measured from the press or from the end of the burst (they press at about 1 s = must be rejected, and at 1.77 s = must work).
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
		bool bRollingAt60 = true;     // IsBarrelRolling() at ~0.70 s (the roll is 0.6 s)
		float ScaleMid = 0.f;         // hitbox scale at ~0.25 s
		float ScaleAfter = 0.f;       // hitbox scale at ~0.70 s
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
			if (i == 41) { T.bRollingAt60 = M.IsBarrelRolling(); T.ScaleAfter = M.GetHitboxScale(); }
		}
		return T;
	}

	inline bool Near(float A, float B, float Tol) { return FMath::Abs(A - B) <= Tol; }
}
using namespace ThrusterModel;

// ---------------------------------------------------------------- thrust up

namespace ThrusterModel
{
	struct FBurstTrace
	{
		TArray<float> Up;               // velocity along the ship's own up axis, one entry per frame (after the step)
		FVector Disp = FVector::ZeroVector;
		float PeakUp = 0.f;
		int32 PeakFrame = -1;
		float LastMovingSec = 0.f;      // end of the last frame with a maneuver velocity above 0.5 cm/s
		float OffAxis = 0.f;            // largest component of the velocity off the up axis
		bool bNegative = false;
		int32 Bursts = 0;               // rises from rest to above 1000 cm/s
	};

	/** Presses on frame 0 and holds the button for the whole trace (bHold) or lets go after that one frame. */
	inline FBurstTrace TraceBurst(FShipFlightModel& M, float Seconds, bool bHold)
	{
		FBurstTrace Tr;
		const int32 Frames = FMath::RoundToInt(Seconds / Dt);
		float Prev = 0.f;
		for (int32 i = 0; i < Frames; ++i)
		{
			M.Step(Dt, Thr(bHold || i == 0));
			const FVector V = M.GetManeuverVelocity();
			const FVector UpAxis = M.GetOrientation().GetUpVector();
			const float Along = static_cast<float>(FVector::DotProduct(V, UpAxis));
			Tr.Up.Add(Along);
			Tr.Disp += V * Dt;
			if (Along > Tr.PeakUp) { Tr.PeakUp = Along; Tr.PeakFrame = i; }
			if (Along < -0.01f) { Tr.bNegative = true; }
			if (V.Size() > 0.5) { Tr.LastMovingSec = (i + 1) * Dt; }
			Tr.OffAxis = FMath::Max(Tr.OffAxis, static_cast<float>((V - UpAxis * static_cast<double>(Along)).Size()));
			if (Prev < 1.f && Along > 1000.f) { ++Tr.Bursts; }
			Prev = Along;
		}
		return Tr;
	}
}

THR_TEST(FThrustBurstPeak, "Test.Thruster.Model.ThrustUpBurstPeaksAt2500AlongShipUp")
bool FThrustBurstPeak::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	const FBurstTrace Tr = TraceBurst(M, 1.f, true);
	TestTrue(FString::Printf(TEXT("Peak speed along ship up is 2500 cm/s (got %f)"), Tr.PeakUp), Near(Tr.PeakUp, 2500.f, 10.f) && Tr.PeakUp <= 2500.5f);
	TestTrue(FString::Printf(TEXT("The peak is at the start of the burst (frame %d)"), Tr.PeakFrame), Tr.PeakFrame >= 0 && Tr.PeakFrame <= 2);
	TestTrue(FString::Printf(TEXT("Nothing off the up axis (%f)"), Tr.OffAxis), Tr.OffAxis < 1.f);
	TestFalse(TEXT("Never thrusts down"), Tr.bNegative);
	TestEqual(TEXT("Thrust up is not a barrel roll"), M.GetBarrelRollCount(), 0);
	TestFalse(TEXT("Not rolling"), M.IsBarrelRolling());
	return true;
}

THR_TEST(FThrustBurstTilted, "Test.Thruster.Model.ThrustUpBurstFollowsTheShipsOwnUpAxisWhenPitched")
bool FThrustBurstTilted::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	Run(M, 0.5f, MakeInput(false, false, FVector2D(0, 1)));   // nose up ~45 deg; pitch holds when the stick is let go
	const float Pitch = M.GetPitchDeg();
	if (!TestTrue(FString::Printf(TEXT("Set up: pitched up (%f)"), Pitch), Pitch > 30.f)) { return false; }
	const FVector Fwd0 = M.GetForward();
	const FBurstTrace Tr = TraceBurst(M, 0.6f, false);
	TestTrue(FString::Printf(TEXT("Burst speed 2500 (got %f)"), Tr.PeakUp), Near(Tr.PeakUp, 2500.f, 10.f));
	TestTrue(FString::Printf(TEXT("Thrust stays on the ship's up axis (off axis %f cm/s)"), Tr.OffAxis), Tr.OffAxis < 1.f);
	TestTrue(FString::Printf(TEXT("Pitch and heading kept (%f deg)"), AngleDeg(Fwd0, M.GetForward())), AngleDeg(Fwd0, M.GetForward()) < 0.01f);
	return true;
}

THR_TEST(FThrustBurstEasesOut, "Test.Thruster.Model.ThrustUpBurstStartsAtThePeakEasesOutAndEndsAtZeroAfterAbout035Seconds")
bool FThrustBurstEasesOut::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	const FBurstTrace Tr = TraceBurst(M, 1.f, false);
	TestTrue(FString::Printf(TEXT("Moving from the first frame, already near the peak (%f)"), Tr.Up[0]), Tr.Up[0] > 1800.f);
	// Never speeds up again after the peak, never negative: an ease-out.
	bool bRose = false;
	for (int32 i = Tr.PeakFrame + 1; i < Tr.Up.Num(); ++i)
	{
		if (Tr.Up[i] > Tr.Up[i - 1] + 0.01f) { bRose = true; AddError(FString::Printf(TEXT("Speed rose at frame %d (%f -> %f)"), i, Tr.Up[i - 1], Tr.Up[i])); break; }
	}
	TestFalse(TEXT("Speed only falls after the peak"), bRose);
	const float At10 = Tr.Up[5], At20 = Tr.Up[11], At30 = Tr.Up[17];   // about 0.1, 0.2, 0.3 s
	TestTrue(FString::Printf(TEXT("Falls through the burst (%f > %f > %f > 0)"), At10, At20, At30), At10 > At20 && At20 > At30 && At30 > 0.f);
	TestTrue(FString::Printf(TEXT("Well below the peak by 0.1 s (%f)"), At10), At10 < 2450.f);
	TestTrue(FString::Printf(TEXT("Burst is over by about 0.35 s: last motion at %f s"), Tr.LastMovingSec), Tr.LastMovingSec >= 0.30f && Tr.LastMovingSec <= 0.42f);
	TestTrue(TEXT("Exactly zero afterwards"), M.GetManeuverVelocity().Size() == 0.0);
	TestFalse(TEXT("Never thrusts down"), Tr.bNegative);
	return true;
}

THR_TEST(FThrustBurstDistance, "Test.Thruster.Model.ThrustUpBurstClimbsAFewHundredCmAlongUpWithNoDrift")
bool FThrustBurstDistance::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	const FBurstTrace Tr = TraceBurst(M, 1.f, false);
	// 2500 cm/s easing out to 0 over 0.35 s climbs between a quarter and a half of 2500 * 0.35 = 875 cm, depending on the curve.
	TestTrue(FString::Printf(TEXT("Climb of a few hundred cm (got %f)"), Tr.Disp.Z), Tr.Disp.Z > 150.0 && Tr.Disp.Z < 700.0);
	TestTrue(FString::Printf(TEXT("No sideways or forward drift (%f, %f)"), Tr.Disp.X, Tr.Disp.Y), FMath::Abs(Tr.Disp.X) < 1.0 && FMath::Abs(Tr.Disp.Y) < 1.0);
	return true;
}

THR_TEST(FThrustBurstHoldDoesNothingMore, "Test.Thruster.Model.HoldingTheThrusterButtonGivesNoFurtherThrustAfterTheBurst")
bool FThrustBurstHoldDoesNothingMore::RunTest(const FString&)
{
	FShipFlightModel Tapped = Fresh();
	FShipFlightModel Held = Fresh();
	const FBurstTrace A = TraceBurst(Tapped, 5.f, false);
	const FBurstTrace B = TraceBurst(Held, 5.f, true);   // 5 s held: well past the 1.2 s cooldown
	TestEqual(TEXT("One burst in 5 s of holding"), B.Bursts, 1);
	TestTrue(FString::Printf(TEXT("Holding stops moving by about 0.4 s (last motion %f s)"), B.LastMovingSec), B.LastMovingSec <= 0.42f);
	TestTrue(FString::Printf(TEXT("Same climb held or tapped (%f vs %f)"), B.Disp.Z, A.Disp.Z), Near(static_cast<float>(B.Disp.Z), static_cast<float>(A.Disp.Z), 5.f));
	TestTrue(TEXT("No velocity left after 5 s of holding"), Held.GetManeuverVelocity().Size() == 0.0);
	return true;
}

THR_TEST(FThrustCooldown, "Test.Thruster.Model.SecondThrustPressWithinTheCooldownDoesNothingAndAfterItWorks")
bool FThrustCooldown::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	TestFalse(TEXT("Not on cooldown before the first press"), M.IsThrustOnCooldown());
	M.Step(Dt, Thr(true));
	M.Step(Dt, Thr(false));
	TestTrue(TEXT("On cooldown right after the press"), M.IsThrustOnCooldown());
	Idle(M, 0.93f);   // t = about 0.97 s
	TestTrue(TEXT("Still on cooldown at about 1 s"), M.IsThrustOnCooldown());
	float EarlyMax = 0.f;
	for (int32 i = 0; i < 18; ++i)   // an early press and a short hold, to about 1.27 s
	{
		M.Step(Dt, Thr(i < 6));
		EarlyMax = FMath::Max(EarlyMax, static_cast<float>(M.GetManeuverVelocity().Size()));
	}
	TestTrue(FString::Printf(TEXT("A press inside the cooldown does nothing (max velocity %f)"), EarlyMax), EarlyMax < 0.01f);
	Idle(M, 0.5f);   // t = about 1.77 s: past 0.35 + 1.2 = 1.55 s
	TestFalse(TEXT("Cooldown is over by about 1.8 s"), M.IsThrustOnCooldown());
	float LateMax = 0.f;
	for (int32 i = 0; i < 30; ++i)
	{
		M.Step(Dt, Thr(true));
		LateMax = FMath::Max(LateMax, static_cast<float>(M.GetManeuverVelocity().Size()));
	}
	TestTrue(FString::Printf(TEXT("A press after the cooldown bursts again (peak %f)"), LateMax), Near(LateMax, 2500.f, 10.f));
	TestTrue(TEXT("And is on cooldown again"), M.IsThrustOnCooldown());
	return true;
}

THR_TEST(FThrustNoAutoRepeat, "Test.Thruster.Model.HoldingTheButtonThroughTheCooldownDoesNotFireAgain")
bool FThrustNoAutoRepeat::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	const FBurstTrace Tr = TraceBurst(M, 4.f, true);   // button held for 4 s, the 1.2 s cooldown is long over
	TestEqual(TEXT("Exactly one burst"), Tr.Bursts, 1);
	// Release and press again: that works.
	M.Step(Dt, Thr(false));
	float Peak = 0.f;
	for (int32 i = 0; i < 20; ++i)
	{
		M.Step(Dt, Thr(true));
		Peak = FMath::Max(Peak, static_cast<float>(M.GetManeuverVelocity().Size()));
	}
	TestTrue(FString::Printf(TEXT("A fresh press bursts (peak %f)"), Peak), Near(Peak, 2500.f, 10.f));
	return true;
}

THR_TEST(FThrustBurstWhileBoosting, "Test.Thruster.Model.ThrustUpBurstWorksNormallyDuringBoost")
bool FThrustBurstWhileBoosting::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	FShipFlightModel C = Fresh();
	float Peak = 0.f;
	for (int32 i = 0; i < 24; ++i)   // 0.4 s: boosting, below Extra Crispy
	{
		FShipInput In = Thr(i == 0);
		In.bBoost = true;
		FShipInput InC = Thr(false);
		InC.bBoost = true;
		M.Step(Dt, In);
		C.Step(Dt, InC);
		Peak = FMath::Max(Peak, UpVel(M));
	}
	TestTrue(FString::Printf(TEXT("Burst peaks at 2500 while boosting (%f)"), Peak), Near(Peak, 2500.f, 10.f));
	TestTrue(FString::Printf(TEXT("Boost unaffected: speed %f vs %f"), M.GetSpeed(), C.GetSpeed()), Near(M.GetSpeed(), C.GetSpeed(), 0.01f));
	TestTrue(FString::Printf(TEXT("Boost unaffected: meter %f vs %f"), M.GetBoostMeter(), C.GetBoostMeter()), Near(M.GetBoostMeter(), C.GetBoostMeter(), 1.0e-4f));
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
		TestTrue(FString::Printf(TEXT("The burst is over by now and nothing else started (%f)"), UpVel(M)), FMath::Abs(UpVel(M)) < 0.5f);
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

THR_TEST(FRollDuration, "Test.Thruster.Model.BarrelRollTakesSixTenthsOfASecond")
bool FRollDuration::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	const FRollTrace T = TraceRoll(M, 1, 48);
	TestTrue(TEXT("Still rolling at about 0.40 s"), T.bRollingAt40);
	TestFalse(TEXT("Not rolling at about 0.70 s"), T.bRollingAt60);
	FShipFlightModel M2 = Fresh();
	for (int32 i = 0; i < 32; ++i) { M2.Step(Dt, Thr(i == 0, i == 0 ? FVector2D(1.f, 0.f) : FVector2D::ZeroVector)); }   // 0.53 s
	TestTrue(TEXT("Still rolling at about 0.53 s"), M2.IsBarrelRolling());
	return true;
}

THR_TEST(FRollEaseOut, "Test.Thruster.Model.BarrelRollSpinSlowsDownThroughTheRollAndEndsLevelWithNoSnap")
bool FRollEaseOut::RunTest(const FString&)
{
	for (const int32 Dir : { -1, 1 })
	{
		FShipFlightModel M = Fresh();
		TArray<float> Rate;   // degrees turned per frame in the roll direction, frames 1 to 35 (frame 0 also carries the stick's one frame of yaw)
		float Prev = M.GetRollDeg();
		float Total = 0.f;
		float AtHalf = 0.f;
		for (int32 i = 0; i < 40; ++i)
		{
			M.Step(Dt, Thr(i == 0, i == 0 ? FVector2D(Dir, 0.f) : FVector2D::ZeroVector));
			const float Now = M.GetRollDeg();
			const float Delta = -Dir * FMath::UnwindDegrees(Now - Prev);   // positive in the roll direction
			Prev = Now;
			Total += Delta;
			if (i >= 1 && i < 36) { Rate.Add(Delta); }
			if (i == 17) { AtHalf = Total; }   // 0.3 s: half the time
		}
		bool bDecreasing = true;
		for (int32 i = 1; i < Rate.Num(); ++i)
		{
			if (Rate[i] > Rate[i - 1] + 0.05f) { bDecreasing = false; AddError(FString::Printf(TEXT("Dir %d: spin sped up at frame %d (%f -> %f deg per frame)"), Dir, i + 1, Rate[i - 1], Rate[i])); break; }
		}
		TestTrue(FString::Printf(TEXT("Dir %d: spin rate decreases over the roll"), Dir), bDecreasing);
		TestTrue(FString::Printf(TEXT("Dir %d: fast start (%f deg per frame, a linear spin would be 10)"), Dir, Rate[0]), Rate[0] > 20.f);
		TestTrue(FString::Printf(TEXT("Dir %d: slow finish, no snap (last frames %f %f deg per frame)"), Dir, Rate[Rate.Num() - 2], Rate.Last()), Rate.Last() < 2.f && Rate[Rate.Num() - 2] < 4.f);
		TestTrue(FString::Printf(TEXT("Dir %d: more than half the spin is done at half the time (%f deg at 0.3 s)"), Dir, AtHalf), AtHalf > 270.f && AtHalf < 350.f);
		TestTrue(FString::Printf(TEXT("Dir %d: a full 360 in total (%f)"), Dir, Total), Near(Total, 360.f, 5.f));
		Idle(M, 0.2f);
		TestTrue(FString::Printf(TEXT("Dir %d: ends level (roll %f)"), Dir, M.GetRollDeg()), FMath::Abs(M.GetRollDeg()) < 0.1f);
		TestTrue(FString::Printf(TEXT("Dir %d: ship up is world up (%f)"), Dir, M.GetOrientation().GetUpVector().Z), M.GetOrientation().GetUpVector().Z > 0.99999);
	}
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
	const FRollTrace T = TraceRoll(M, -1, 48);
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
	// First roll starts at t = 0 and ends at 0.6 s, so the next one may start at 1.6 s. Second press at 1.3 s (0.7 s into the cooldown) and 1.8 s.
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
		TestEqual(FString::Printf(TEXT("Second dir %d: press 0.7 s into the cooldown does nothing"), SecondDir), M.GetBarrelRollCount(), 1);
		TestTrue(FString::Printf(TEXT("No slide and no thrust up from the early press (max velocity %f)"), MaxVel), MaxVel < 0.01f);
		// Late press: the cooldown is over.
		Idle(M, 1.8f - 1.3f - 10 * Dt);
		M.Step(Dt, Thr(true, FVector2D(SecondDir, 0.f)));
		TestEqual(FString::Printf(TEXT("Second dir %d: press 1.2 s after the roll ended (1.8 s) rolls again"), SecondDir), M.GetBarrelRollCount(), 2);
	}
	return true;
}

THR_TEST(FRollCooldownNoThrustUp, "Test.Thruster.Model.SidewaysPressDuringCooldownIsNotThrustUpButPlainPressIs")
bool FRollCooldownNoThrustUp::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	Tap(M, FVector2D(1.f, 0.f));
	Idle(M, 0.7f);   // 0.1 s into the cooldown (the roll lasts 0.6 s)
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
	float Peak = 0.f;
	for (int32 i = 0; i < 30; ++i) { M.Step(Dt, Thr(true)); Peak = FMath::Max(Peak, UpVel(M)); }
	TestTrue(FString::Printf(TEXT("A plain press during the cooldown still bursts up (peak %f)"), Peak), Near(Peak, 2500.f, 10.f));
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
		Idle(M, 1.8f);   // roll 0.6 + cooldown 1.0 + margin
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
