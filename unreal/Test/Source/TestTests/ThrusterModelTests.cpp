// T-078 (code task T-079): THRUST RETURNS (M2 round 3). The tests below that pinned "thrust is removed" were RETIRED (ThrusterPressWithNoDirectionUpOrDownDoesNothing, RepeatedThrusterPressesWithNoDirection...,
// ThrusterPressWithNoDirectionDoesNothingWhileBoostingToo, StickDownDoesNothing, StickDirectionRule...EverythingElseDoesNothing, BarrelRollCostsNoBoost...) or CHANGED (DirectionIsReadWhenTheButtonIsPressed,
// SidewaysPressDuringCooldown...). The replacements are in ThrustModelTests.cpp. The barrel roll tests are unchanged. See the T-078 handoff.
// T-035 (code task T-036): thruster maneuvers at model level. Rewritten for T-041 (code task T-042): THRUST UP IS REMOVED (Nate's T-039 playtest).
//
// What is pinned now (the barrel roll tests below are unchanged apart from comments):
//   stick left or right on the press (past 0.5 AND larger than the vertical push; TUNE) = barrel roll left / right
//   anything else (no direction, up, down, a weak push)                                   = nothing at all: no velocity, no state, no cooldown
//
// API the Programmer is expected to REMOVE: FShipFlightModel::ThrustBurstSec, ThrustBurstPeakSpeed, ThrustCooldownSec, GetThrustLevel(), IsThrustOnCooldown();
// ACrustBucketPawn's ThrustJet component and the thrust part of GetManeuverNotice(). Nothing is added here.
// Existing API used (unchanged): FShipInput::bThruster, GetManeuverVelocity(), IsBarrelRolling(), GetBarrelRollDirection(), GetBarrelRollCount(), GetHitboxScale().
//
// T-081 (code task T-082, M2 round 4): the slide is 2500 cm along the side vector turned 20 degrees toward the nose, with a carry (see RollSlideTests.cpp); the old "slides 30 m sideways" test is
// RETIRED (replaced by Test.RollSlide.Model.*), FDirectionReadAtPress and FRollCooldownNoThrustUp CHANGED for the A + stick thrust remap, FRollIgnoredDuringRoll CHANGED for the new distance.
// T-085 (code task T-086, M2 round 5): the roll is a PHYSICAL IMPULSE in the ship's one momentum vector (RollImpulseTests.cpp), not a slide in GetManeuverVelocity() (which holds only the thrust now). CHANGED:
// TraceRoll integrates GetVelocity(), FRollNeverTurnsTheShip no longer pins the forward speed (the impulse's nose part adds speed that decays back), FRollIgnoredDuringRoll reads the velocity.
// Barrel roll spin (0.6 s, ease-out cubic), slide (2500 cm, was 3000), 0.6 s cooldown after the roll ends (was 1 s, T-043), 0.7 hitbox: all as before.
// Direction is read from FShipInput::Steer on the press frame (the left stick after the pawn's dead zone, or A/D on keyboard).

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
			const FVector V = M.GetVelocity();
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

// ---------------------------------------------------------------- thrust up is removed (T-041: Nate, "it doesn't feel it adds anything")

THR_TEST(FNoThrusterNoManeuver, "Test.Thruster.Model.NoThrusterButtonNoManeuverVelocity")
bool FNoThrusterNoManeuver::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	for (const FVector2D S : { FVector2D(0, 0), FVector2D(1, 0), FVector2D(-1, 0), FVector2D(0, 1), FVector2D(0, -1) })
	{
		Run(M, 1.f, MakeInput(false, S));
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
		case EOutcome::Up: return TEXT("thrust (removed)");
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
		float MaxAny = 0.f;
		double SideDisp = 0.0;
		for (int32 i = 0; i < 36; ++i)
		{
			M.Step(Dt, Thr(true, i == 0 ? Steer : FVector2D::ZeroVector));
			MaxUp = FMath::Max(MaxUp, FMath::Abs(UpVel(M)));
			SideDisp += M.GetManeuverVelocity().Y * Dt;
			MaxAny = FMath::Max(MaxAny, static_cast<float>(M.GetManeuverVelocity().Size()));
		}
		if (M.GetBarrelRollCount() == 1) { return SideDisp < 0.0 ? EOutcome::RollLeft : EOutcome::RollRight; }
		// Any velocity without a roll is a (removed) thrust.
		if (M.GetBarrelRollCount() == 0 && (MaxUp > 0.5f || MaxAny > 0.5f)) { return EOutcome::Up; }
		return EOutcome::Nothing;
	}
}

THR_TEST(FDirectionReadAtPress, "Test.Thruster.Model.DirectionIsReadWhenTheButtonIsPressedNotWhileHeld")
bool FDirectionReadAtPress::RunTest(const FString&)
{
	// T-081: pressed with a neutral stick it is nothing at all; pushing the stick sideways later in the hold does not start a roll, and pushing it up later does not start a thrust.
	{
		FShipFlightModel M = Fresh();
		for (int32 i = 0; i < 90; ++i) { M.Step(Dt, Thr(true, i < 10 ? FVector2D::ZeroVector : FVector2D(-1.f, 0.f))); }
		TestEqual(TEXT("Stick pushed left after the press: no roll"), M.GetBarrelRollCount(), 0);
		TestTrue(FString::Printf(TEXT("T-081: a neutral press is nothing, no thrust either (%f)"), UpVel(M)), Near(UpVel(M), 0.f, 0.5f));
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

// T-081: FRollDistanceDirection ("BarrelRollSlides30MetresSidewaysInTheRollDirection") is RETIRED: the slide is 2500 cm turned 20 degrees toward the nose with a carry, see Test.RollSlide.Model.*.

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
		Run(M, 0.3f, MakeInput(false, FVector2D(1, 0)));
		Run(C, 0.3f, MakeInput(false, FVector2D(1, 0)));
		Run(M, 0.2f, MakeInput(false, FVector2D(0, 1)));
		Run(C, 0.2f, MakeInput(false, FVector2D(0, 1)));
		// The press frame may legitimately apply the stick's yaw (one frame, the same in both runs, or dropped in the roll run).
		// After that frame the two runs must never drift apart: the roll itself adds no turn.
		float FwdAt1 = 0.f, PitchAt1 = 0.f, MaxFwdDrift = 0.f, MaxPitchDrift = 0.f;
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
		}
		TestTrue(FString::Printf(TEXT("Dir %d: at most one frame of stick yaw difference at the press (%f deg)"), Dir, FwdAt1), FwdAt1 < 2.0f);
		TestTrue(FString::Printf(TEXT("Dir %d: heading (forward vector) drifts by nothing during and after the roll (max %f deg)"), Dir, MaxFwdDrift), MaxFwdDrift < 0.05f);
		TestTrue(FString::Printf(TEXT("Dir %d: pitch drifts by nothing (max %f deg)"), Dir, MaxPitchDrift), MaxPitchDrift < 0.05f);
	}
	return true;
}

THR_TEST(FRollEndsLevelAndAutoLevelDoesNotFight, "Test.Thruster.Model.BarrelRollEndsExactlyWhereItStartedAndNothingFightsIt")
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
	// Started from a banked ship (Q held 0.4 s) it does one clean 360 spin and ends at the bank it started with (nothing levels it: roll auto-level is gone).
	FShipFlightModel B = Fresh();
	Run(B, 0.4f, MakeInput(false, FVector2D::ZeroVector, 1.f));
	const float Bank = B.GetRollDeg();
	TraceRoll(B, 1, 90);
	TestTrue(FString::Printf(TEXT("From a banked ship the roll ends at the same bank (%f, started %f)"), B.GetRollDeg(), Bank), FMath::Abs(B.GetRollDeg() - Bank) < 1.5f);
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
		Disp += M.GetVelocity() * Dt;
	}
	TestEqual(TEXT("Only the first press rolled"), M.GetBarrelRollCount(), 1);
	TestTrue(FString::Printf(TEXT("Direction stayed left (moved %f cm sideways in the first 0.6 s; a roll right on top would show here; T-085: the impulse, about 2800 cm)"), Disp.Y), Disp.Y < -1700.0);
	return true;
}

THR_TEST(FRollCooldown, "Test.Thruster.Model.BarrelRollCooldownIsPointSixSecondsAfterTheRollEnds")
bool FRollCooldown::RunTest(const FString&)
{
	// T-043: First roll starts at t = 0 and ends at 0.6 s, so the next one may start at 1.2 s (was 1.6 s). Second press at 0.95 s (0.35 s into the cooldown) and 1.4 s
	// (0.8 s after the roll ended: the old 1.0 s cooldown would still have blocked it).
	for (const int32 SecondDir : { -1, 1 })
	{
		FShipFlightModel M = Fresh();
		Tap(M, FVector2D(-1.f, 0.f));
		Idle(M, 0.95f - Dt);   // the first roll's slide is long over
		float MaxVel = 0.f;
		for (int32 i = 0; i < 10; ++i)   // early press, inside the cooldown
		{
			M.Step(Dt, Thr(i < 4, i == 0 ? FVector2D(SecondDir, 0.f) : FVector2D::ZeroVector));
			MaxVel = FMath::Max(MaxVel, static_cast<float>(M.GetManeuverVelocity().Size()));
		}
		TestEqual(FString::Printf(TEXT("Second dir %d: press 0.35 s into the cooldown does nothing"), SecondDir), M.GetBarrelRollCount(), 1);
		TestTrue(FString::Printf(TEXT("No slide and no thrust up from the early press (max velocity %f)"), MaxVel), MaxVel < 0.01f);
		// Late press: the cooldown is over.
		Idle(M, 1.4f - 0.95f - 10 * Dt);
		M.Step(Dt, Thr(true, FVector2D(SecondDir, 0.f)));
		TestEqual(FString::Printf(TEXT("Second dir %d: press 0.8 s after the roll ended (1.4 s) rolls again"), SecondDir), M.GetBarrelRollCount(), 2);
	}
	return true;
}

THR_TEST(FRollCooldownNoThrustUp, "Test.Thruster.Model.SidewaysPressDuringCooldownDoesNothingAndAStickUpPressThrustsUp")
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
	// T-081: a press with the stick up (no sideways) is thrust up, cooldown or not; a neutral press is nothing.
	float Peak = 0.f;
	for (int32 i = 0; i < 30; ++i) { M.Step(Dt, Thr(true, FVector2D(0.f, 1.f))); Peak = FMath::Max(Peak, static_cast<float>(M.GetManeuverVelocity().Size())); }
	TestTrue(FString::Printf(TEXT("A stick-up press during the cooldown thrusts up (peak %f)"), Peak), Peak > 3900.f);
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
		Idle(M, 1.8f);   // roll 0.6 + cooldown 0.6 + margin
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
		In.bBrake = Rng.FRand() < 0.4f;
		In.bSharpTurnLeft = Rng.FRand() < 0.3f;
		In.bSharpTurnRight = Rng.FRand() < 0.3f;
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
