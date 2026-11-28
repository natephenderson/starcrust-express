// T-085 (code task T-086): shared helpers and the API contract for M2 round 5 (Nate's T-069 build 4 playtest). Spec: work/T-069/m2_round5_spec.md sections 1-4.
// Written before the code exists: the new and changed tests do not compile until the Programmer adds the API below. Names are QA's: match them, or tell QA in a task note (never weaken a check).
// Every number is a tunable, read live by the tests. Round3Helpers.h and Round4Helpers.h are still included; where they contradict this file, THIS FILE WINS.
//
// ===================================================== API (module Test)
// FShipFlightModel (and the same names on ACrustBucketPawn, copied into the model at BeginPlay like the other tunables)
//   NEW      float RollImpulse = 7000;        // cm/s added to the ship's velocity on the roll start frame, along the roll direction. TUNE: the Programmer tunes it so the distance rules below hold
//                                             // (the tests do NOT pin 7000, they pin the resulting distances; a plausible value is 3000..12000).
//            float RollGripSec = 0.55;        // time constant of the sideways velocity bleeding toward the nose while the roll spins and for RollLooseSec after it ends
//            float RollLooseSec = 0.35;       // seconds after the roll ends (IsBarrelRolling() false) that the loose grip goes on
//            float ThrustConeDeg = 20;        // A + stick thrusts only inside this many degrees of straight up / straight down; any other stick past the dead zone is a roll
//            float RollVerticalScale = 1.0;   // scales the vertical (ship up) part of the roll direction
//   UNCHANGED (read by the tests): BarrelRollForwardAngleDeg = 20 (the impulse direction is tilted this far toward the nose), VelocityLagSec = 0.3 (normal grip), BarrelRollSec 0.6, BarrelRollCooldownSec 0.6,
//            BarrelRollHitboxScale 0.7, BarrelRollBoostCost 0.10, ThrusterDirectionThreshold 0.5 (the stick dead zone of the press: magnitude below it = nothing; the tests use 0 and 0.3 as "nothing").
//   REMOVED  RollCarryFraction (a compile-time probe in RollImpulseTests.cpp fails while it exists, on the model AND on the pawn) and the roll carry. Also gone with the scripted slide, none is named by a test:
//            BarrelRollDistance, RollSlideEaseInSec, the slide profile. (HighOctaneTests / WeightyHandlingTests no longer name BarrelRollDistance.)
//   Roll model (ONE momentum vector; QA-defined where the spec is silent):
//     * GetVelocity() is the ship's real world-space velocity. On the roll START frame (the press frame that picks a roll and is not refused) the model adds an instant velocity change of
//       RollImpulse * D to it, D the unit direction below. After that frame NOTHING is scripted: no slide curve, no second push. The roll does NOT write into GetManeuverVelocity(): that is
//       now ONLY the thrust (UpAxis * GetThrustSpeed()), exactly zero when no thrust runs, during a roll and after it.
//     * Direction D (section 2): take the stick (Steer.X, Steer.Y) at the press frame, X = along the ship's RIGHT, Y = along the ship's UP (stick physically up = ship up, Steer.Y > 0, whatever the pitch
//       setting is: the model reads FShipInput::Steer as it is). Scale the up part by RollVerticalScale, normalise to P, then D = normalize(P * cos(a) + Forward * sin(a)), a = BarrelRollForwardAngleDeg,
//       Right / Up / Forward taken from the ship's orientation AT THE PRESS (a banked or pitched ship rolls along its own right / up). With scale 1: 3 o'clock = right, 10 o'clock = left and up.
//     * Grip: the part of the velocity that is sideways relative to the NOSE bleeds toward the nose exponentially. While IsBarrelRolling() and for RollLooseSec after it ends the time constant is RollGripSec
//       (0.55 s); otherwise VelocityLagSec (0.3 s). (With VelocityLagSec <= 0 the old "no lag" mode: the roll then has no lasting effect; not specified, not tested.)
//     * Forward part: the impulse's part along the nose (RollImpulse * sin(a), about 2400 cm/s) adds to the forward speed and then returns to the target speed (TopSpeed, boost...) at the normal
//       Accel / BrakeDecel rate: not clamped in one frame. GetSpeed() (the scalar speed that boost, Extra Crispy and the HUD use) is NOT specified during that time: no test reads it for the roll.
//       The tests read the forward part from GetVelocity() . GetForward().
//     * Distance (measured against a control model that gets the same stick and no button, level straight cruise, the model's default tunables): the difference of the two ships' positions along the
//       roll's right axis is, 0.6 s after the press, 1500 to 2500 cm, and, once settled (4 s), 2500 cm +-15 percent (2125..2875). Both sides, mirrored.
//     * Unchanged and still tested: spin 0.6 s (IsBarrelRolling), cooldown 0.6 s after the roll ends, 10 percent cost at the start, refusal below it, hitbox 0.7 while rolling, evade window and perfect dodge
//       on the roll start (EvadeTests / PerfectDodge*Tests), RestartRun clears the roll's velocity and grip state at once.
//     * Press rules (the thrust cone): the stick on the press frame (false -> true of bThruster) with magnitude >= ThrusterDirectionThreshold (0.5): within ThrustConeDeg of straight UP or straight DOWN
//       (angle between the stick and the up / down axis <= the cone) = held thrust up / down as in round 4 (all thrust rules unchanged); ANY other direction = barrel roll along the direction above;
//       a stick below the threshold (neutral included) = NOTHING (no roll, no thrust, no cooldown, no refusal count, no drain). The tests keep 3 degrees away from the exact cone angle.
//       The spin direction (GetBarrelRollDirection(), -1 left, +1 right) is the sign of the stick's X; a stick inside the cone never rolls, so X == 0 never happens for a roll.
//   GATE RAMP (OnPepperoniRingHit when no hold is running and Speed < BoostSpeed): GateRampSecMin = 0.3 (was 0.5), GateRampSecMax = 0.45 (was 0.9). Duration = lerp(Min, Max, alpha) with alpha as in
//       Round4Helpers.h (ExpectedGateRampSec). SHAPE (QA-defined from the spec's "ease-in for the first 0.05 s, then ease-out"; the tests pin properties, not a formula): with A[i] the acceleration of the
//       i-th ramp frame (A[0] = the hit frame's step), the first frame is gentle (A[0] < 0.4 * peak), the peak acceleration is on frame 2..7 (0.03 to 0.12 s), the acceleration then only falls (+-3 percent of
//       the peak) to a small value at the end (< 0.35 * peak on the last ramp frame), the peak is between 1.5 and 3.3 times Gap / Duration, the speed never falls or passes BoostSpeed, the progress is 1..35 percent
//       at 0.05 s and at least 60 percent at half the duration, and BoostSpeed - 1 is reached at Duration +-0.05 s. Extra Crispy, the meter bonus and the hold start on the hit frame as before.
//   FOVSmoothSec = 0.12 (was 0.35); GetCameraFOV() otherwise as in Round4Helpers.h.
//   Every Round 4 test that named the old numbers was changed (see the T-085 handoff).
// ACrustBucketPawn
//   NEW tunables (copied into the model): RollImpulse, RollGripSec, RollLooseSec, ThrustConeDeg, RollVerticalScale. GateRampSecMin 0.3, GateRampSecMax 0.45, FOVSmoothSec 0.12 as above.
//   CHANGED: float CameraSpeedSmoothSec = 0.1 (was 0.3); GetCameraTrailSpeed() otherwise as in Round4Helpers.h (first order or critically damped low pass of |GetVelocity()|).
//   NEW camera kick ("pushed back in your seat"). Tunables (EditAnywhere, read live):
//       float CamKickRiseSec = 0.06; float CamKickFallSec = 0.45; float CamKickCmPer10k = 250; float CamKickMaxCm = 400; float CamKickFOVPer10k = 3; float CamKickFOVMaxDeg = 5;
//     Queries:
//       float GetCameraKickCm() const;    // extra camera trail distance in cm: > 0 pulls the camera back while the ship accelerates, < 0 pushes it toward the ship while it brakes
//       float GetCameraKickFOV() const;   // extra FOV in degrees, same sign
//     Rules (QA-defined where the spec is silent):
//       * The forward acceleration is the change of the ship's forward speed per second (the model's speed changes from boost, a gate ramp, cruise accel, the brake: A = dSpeed / dt per frame), smoothed
//         with a first-order low pass whose time constant is CamKickRiseSec when the target is above the current value and CamKickFallSec when it is below. (Whether the one-frame forward velocity
//         change of a barrel roll's impulse counts is NOT specified and NOT tested.)
//       * Kick cm = min(smoothed * CamKickCmPer10k / 10000, CamKickMaxCm) for positive acceleration; braking (negative smoothed value) uses 0.5 x the gain with its own cap (the tests only use
//         unsaturated braking); GetCameraKickFOV() = the same with CamKickFOVPer10k and CamKickFOVMaxDeg. Positive values never exceed the caps. Zero gain = zero kick.
//       * Applied on top of the speed-based trail: SpringArm->TargetArmLength == CameraArmLength + GetCameraKickCm() (+-0.5) and Camera->FieldOfView == Flight.GetCameraFOV() + GetCameraKickFOV() (+-0.05)
//         on every frame that is not a Warp jump (the camera lag speed rule of round 4 is unchanged).
//       * While IsWarping() the kick is NONE: both queries return 0 (+-0.01) on every frame of the jump (the Warp has its own camera; whatever else the camera does there is unchanged).
//       * RestartRun (ResetForRetry) clears the kick (both queries 0 at once, no history).
//   RETICLE Y (section 4): the right stick's Y is flipped by default where the pad enters the game, in OnReticleInput (IA_Reticle on Gamepad_Right2D): FShipInput::Reticle holds the CORRECTED stick
//       (Y positive = the reticle goes UP on screen) and UpdateReticle does NOT invert any more. So the debug input path (SetDebugInput with In.Reticle, used by all the aim tests) is unchanged: Y up
//       = reticle up, whatever bReticleInvertY says. Injecting the pad's right stick Y axis at +1 through the real input path (Gamepad_RightY, as ControlsTestHelpers.h does) now moves the reticle DOWN
//       (offset Y < 0), X is unchanged. bReticleInvertY stays as the user option that flips it back: setting it to the opposite of its default (the property or CbReticleInvertY(1 or 0)) makes the
//       injected +1 move the reticle up again, as it did before this round. The tests read the default from the CDO and do not care which value it has. Keep the console command and the log line.
//       The mouse (RMB held) is unchanged: mouse up = reticle up. HUD ReticleOffsetDeg and the bolt aim follow the offset as before.
//
// ===================================================== NOT AUTOMATED (Director to playtest)
//   How the roll feels (impulse size, grip, looseness: "like Rocket League"), whether 2500 cm is right, how a roll against a turn feels, how the camera kick looks and whether it is "a quick but not
//   instant move backwards" (the tests pin per-frame limits and the 0.2 s / 70 percent rule, not the picture), whether the 0.3 / 0.45 s gate ramp punches, how the real right stick feels after the flip
//   (the flip itself is pinned through the real input path with simulated axis events; Nate's hardware is the ground truth), keyboard diagonals on a real keyboard, whether a barrel roll's forward
//   impulse should kick the camera.

#pragma once

#include "Round4Helpers.h"
#include <type_traits>

namespace R5
{
	using namespace R4;

	inline float Along(const FVector& V, const FVector& Axis) { return static_cast<float>(FVector::DotProduct(V, Axis)); }
	inline float HeadingDeg(const FVector& V) { return FMath::RadiansToDegrees(FMath::Atan2(static_cast<float>(V.Y), static_cast<float>(V.X))); }

	/** Full stick at a clock position as seen by the pilot: 12 = straight up (0, 1), 3 = right (1, 0), 6 = down, 9 = left, 10 = (-0.866, 0.5), 4 = (0.866, -0.5). */
	inline FVector2D Clock(float Hour)
	{
		const float A = FMath::DegreesToRadians(Hour * 30.f);
		return FVector2D(FMath::Sin(A), FMath::Cos(A));
	}

	/** Full stick Deg degrees away from straight up (bUp) or straight down (!bUp), toward the right (bRight) or the left. */
	inline FVector2D OffVertical(float Deg, bool bUp, bool bRight)
	{
		const float A = FMath::DegreesToRadians(Deg);
		return FVector2D((bRight ? 1.f : -1.f) * FMath::Sin(A), (bUp ? 1.f : -1.f) * FMath::Cos(A));
	}

	// ------------------------------------------------------------ compile-time probes for removed members
	template <class T, class = void> struct THasRollCarryFraction : std::false_type {};
	template <class T> struct THasRollCarryFraction<T, std::void_t<decltype(std::declval<T&>().RollCarryFraction)>> : std::true_type {};

	// ------------------------------------------------------------ a roll traced against a control

	/** One roll, traced against a control model that gets the same stick on every frame and never the button. */
	struct FRollRun
	{
		FVector Right0 = FVector::RightVector;   // the rolled ship's axes at the press
		FVector Up0 = FVector::UpVector;
		FVector Fwd0 = FVector::ForwardVector;
		TArray<FVector> Diff;                    // GetVelocity() of the rolled ship minus the control's, after each frame (index 0 = the press frame)
		TArray<FVector> Disp;                    // running sum of Diff * Dt (cm)
		TArray<float> FwdDiff;                   // (rolled velocity . rolled forward) - (control velocity . control forward), after each frame
		TArray<float> Heading;                   // yaw of the rolled velocity minus yaw of the control velocity (degrees), after each frame
		TArray<bool> bRolling;                   // IsBarrelRolling() after each frame
		float MaxManeuver = 0.f;                 // largest |GetManeuverVelocity()| of the rolled ship (no thrust runs: must stay 0)
		int32 EndIndex = -1;                     // the first frame after the press with IsBarrelRolling() false

		FVector ImpulseDir() const { return Diff[0].GetSafeNormal(); }
		float Side(int32 I, int32 Dir) const { return Along(Diff[I], Right0 * static_cast<double>(Dir)); }
		float DispSide(int32 I, int32 Dir) const { return Along(Disp[I], Right0 * static_cast<double>(Dir)); }
		float DispRight(int32 I) const { return Along(Disp[I], Right0); }
		float DispUp(int32 I) const { return Along(Disp[I], Up0); }
	};

	/** Presses A with the stick at Stick on frame 0 (the stick goes back to neutral after it) on M, the control C gets the same sticks without the button. Both models are stepped Frames frames. */
	inline FRollRun TraceRollDir(FShipFlightModel& M, FShipFlightModel& C, FVector2D Stick, int32 Frames)
	{
		FRollRun R;
		R.Right0 = M.GetOrientation().GetRightVector();
		R.Up0 = M.GetOrientation().GetUpVector();
		R.Fwd0 = M.GetOrientation().GetForwardVector();
		FVector Sum = FVector::ZeroVector;
		for (int32 i = 0; i < Frames; ++i)
		{
			const FVector2D S = (i == 0) ? Stick : FVector2D::ZeroVector;
			M.Step(FlightTest::Dt, Thr(i == 0, S));
			C.Step(FlightTest::Dt, Thr(false, S));
			const FVector Diff = M.GetVelocity() - C.GetVelocity();
			Sum += Diff * static_cast<double>(FlightTest::Dt);
			R.Diff.Add(Diff);
			R.Disp.Add(Sum);
			R.FwdDiff.Add(Along(M.GetVelocity(), M.GetForward()) - Along(C.GetVelocity(), C.GetForward()));
			R.Heading.Add(FMath::UnwindDegrees(HeadingDeg(M.GetVelocity()) - HeadingDeg(C.GetVelocity())));
			R.bRolling.Add(M.IsBarrelRolling());
			R.MaxManeuver = FMath::Max(R.MaxManeuver, static_cast<float>(M.GetManeuverVelocity().Size()));
			if (R.EndIndex < 0 && i > 0 && !M.IsBarrelRolling()) { R.EndIndex = i; }
		}
		return R;
	}

	/** Two fresh settled models (rolled, control), Setup(Model&) applied to both, then TraceRollDir. */
	template <class TSetup>
	inline FRollRun TraceRollWith(FVector2D Stick, int32 Frames, TSetup Setup)
	{
		FShipFlightModel M = Fresh();
		FShipFlightModel C = Fresh();
		Setup(M);
		Setup(C);
		return TraceRollDir(M, C, Stick, Frames);
	}

	inline FRollRun TraceRollDefault(FVector2D Stick, int32 Frames = 240)
	{
		return TraceRollWith(Stick, Frames, [](FShipFlightModel&) {});
	}

	// ------------------------------------------------------------ what a press does

	enum class EPick : uint8 { Roll, ThrustUp, ThrustDown, Nothing };

	inline const TCHAR* PickName(EPick P)
	{
		switch (P) { case EPick::Roll: return TEXT("a roll"); case EPick::ThrustUp: return TEXT("thrust up"); case EPick::ThrustDown: return TEXT("thrust down"); default: return TEXT("nothing"); }
	}

	/** A fresh settled model (Tweak applied), A pressed with the stick at (X, Y) and both held for 40 frames. Reports what happened; Out is the model afterwards. */
	template <class TTweak>
	inline EPick PickFor(float X, float Y, TTweak Tweak, FShipFlightModel& Out)
	{
		FShipFlightModel M = Fresh();
		Tweak(M);
		float MaxUp = 0.f, MaxDown = 0.f;
		for (int32 i = 0; i < 40; ++i)
		{
			M.Step(FlightTest::Dt, Thr(true, FVector2D(X, Y)));
			MaxUp = FMath::Max(MaxUp, M.GetThrustSpeed());
			MaxDown = FMath::Min(MaxDown, M.GetThrustSpeed());
		}
		Out = M;
		if (M.GetBarrelRollCount() == 1) { return (MaxUp < 0.5f && MaxDown > -0.5f) ? EPick::Roll : EPick::Nothing; }
		if (MaxUp > 3900.f && MaxDown > -0.5f) { return EPick::ThrustUp; }
		if (MaxDown < -3900.f && MaxUp < 0.5f) { return EPick::ThrustDown; }
		return EPick::Nothing;
	}

	inline EPick PickFor(float X, float Y, FShipFlightModel& Out)
	{
		return PickFor(X, Y, [](FShipFlightModel&) {}, Out);
	}
}
