// T-081 (code task T-082): shared helpers and the API contract for M2 round 4 (Nate's T-069 build 3 playtest). Spec: work/T-069/m2_round4_spec.md sections 1-5 (Design Doc updated by T-083).
// Written before the code exists: the new and changed tests do not compile until the Programmer adds the API below. Names are QA's: match them, or tell QA in a task note (never weaken a check).
// Every number is a tunable, read live by the tests. R3 (Round3Helpers.h) is still included; where this file contradicts it, THIS FILE WINS.
//
// ===================================================== API (module Test)
// FShipInput
//   REMOVED  bool bThrusterDown (X / Left Alt are unbound; nothing in the tests names it any more).
//   bThruster (A / Space) keeps its meaning but the STICK ON THE PRESS FRAME (false -> true) picks the maneuver, by the dominant axis:
//       |x| > ThrusterDirectionThreshold (0.5) AND |x| > |y|  -> barrel roll, left or right by the sign of x (unchanged)
//       |y| > |x| AND |y| >= 0.5                              -> held thrust, UP when y > 0, DOWN when y < 0
//       anything else (neutral stick, a weak push)            -> NOTHING: no roll, no thrust, no cooldown, no refusal count
//     (ties |x| == |y| and pushes weaker than 0.5 are not specified and not tested. The tests use (0,0), (+-1,0), (0,+-1), (0.3,0.9), (0.9,0.3), (0.8,0.7), (0.6,0.7), (0.51,0), (0.3,0).)
//   While a thrust runs (chosen on the press, A still held): the thrust direction follows the SIGN OF THE STICK'S Y EVERY FRAME (+1 up, -1 down; 0 = neutral). Y is NOT pitch while thrusting
//     (the ship does not pitch at all), X still yaws as usual. Flipping the stick flips the thrust: the speed eases through zero (the existing ramp), never jumps. Stick back to neutral (|y| below
//     0.5) or A released ends the thrust (eases out over ThrustEaseOutSec). A press that rolled, was refused, or did nothing never thrusts later in the same hold, whatever the stick does.
//     A press during the spinning roll is ignored; a thrust press during the roll COOLDOWN works. Drain (0.2/s), the meter, the run-dry lockout, the 0.15 / 0.2 s ramps: unchanged.
//     A thrust chosen on a press while the meter is empty or recharging is still LATCHED (as in round 3): it starts by itself once the meter is back at BoostReuseThreshold, if A and the stick
//     are still held (Test.Thrust.Model.ThrustWorksAgainOnceTheMeterRefillsToTheReuseThreshold).
//   GetThrustSpeed(), IsThrusterHeld(): unchanged meaning (signed cm/s along the ship's up; "thrust latched").
// FShipFlightModel
//   CHANGED  BarrelRollDistance = 2500 (was 3000), over BarrelRollSec 0.6. Cooldown 0.6, hitbox 0.7, cost 0.10, spin 360 degrees: unchanged.
//   NEW      float BarrelRollForwardAngleDeg = 20;   // the slide runs along the SIDE vector (ship right, at roll start) rotated this many degrees toward the NOSE (ship forward at roll start)
//            float RollCarryFraction = 0.35;          // fraction of the PEAK slide speed handed into the main velocity when the roll ends
//   Roll slide rules (QA-defined where the spec is silent):
//       * Direction D = Side * cos(angle) + Forward * sin(angle) for a right roll; a left roll is the mirror (Side negated, Forward kept). Level ship: D has no vertical part.
//       * The total displacement of the slide over the roll (frames from the press frame to the frame in which IsBarrelRolling() turns false) is BarrelRollDistance along D (+-4 percent).
//       * The slide speed profile eases in and then HOLDS its peak to the end of the roll: it never falls during the roll (+-1 percent), the first frame is far below the peak and the last
//         quarter of the roll is within 10 percent of it. (The length of the ease-in is the Programmer's choice.)
//       * Carry: when the roll ends the ship's velocity (GetVelocity()) still holds RollCarryFraction * peak slide velocity (the vector along D), as an addition to its normal velocity. It decays
//         toward the nose with the normal velocity lag, exponentially with VelocityLagSec (0.3 s): about 37 percent of it is left after one VelocityLagSec. GetManeuverVelocity() is EXACTLY ZERO
//         once the roll has ended and no thrust runs (the carry lives in the main velocity, GetVelocity(), not in the maneuver velocity). GetSpeed() (the scalar forward speed) is untouched by the
//         slide and the carry (boost, Extra Crispy and the HUD speed do not change).
//       * Measuring: the tests compare GetVelocity() of a model that rolled with a control model given the same stick and no button (the difference is the slide plus the carry).
//   NEW      float GateRampSecMin = 0.5; float GateRampSecMax = 0.9;   // REPLACE GateSpeedRampSec (removed: no test names it)
//   Gate ramp (OnPepperoniRingHit when no hold is running and Speed < BoostSpeed):
//       * Speed(t) = From + (BoostSpeed - From) * smoothstep(t / Duration), smoothstep(s) = s*s*(3-2s). Starts gently, steepest at the middle, ends gently. Extra Crispy, the +RingMeterBonus and the
//         hold still start on the hit frame, and the hold still counts from the hit (not from the end of the ramp).
//       * Duration = lerp(GateRampSecMin, GateRampSecMax, alpha), alpha = clamp((Gap - GapCruise) / (GapDrift - GapCruise), 0, 1), Gap = BoostSpeed - From, GapCruise = BoostSpeed - TopSpeed
//         (5500), GapDrift = BoostSpeed - BrakeDriftSpeed (14900). So from cruise (or faster) 0.5 s, from drift (or slower) 0.9 s, linear in between. A Duration <= 0 (both tunables 0) = the old snap.
//   NEW      float FOVSmoothSec = 0.35;   // GetCameraFOV() is a SMOOTHED value advanced in Step(): critically damped toward the speed target, FOVSmoothSec the smoothing time
//   CHANGED  GetCameraFOV(): no Extra Crispy snap. Target(Speed) = CameraFOVCruise at and below TopSpeed rising linearly to CameraFOVBoost at BoostSpeed (as before). The returned value starts at
//            the target for the model's own starting speed (75 at cruise) and follows the target critically damped: no overshoot, no undershoot, no jump. The same expression as before for the end
//            values, but only after the smoothing has settled. A fresh model (or ResetForRetry) is already at its target.
// ACrustBucketPawn
//   NEW tunables, copied into the flight model at BeginPlay like the others: BarrelRollForwardAngleDeg, RollCarryFraction, GateRampSecMin, GateRampSecMax, FOVSmoothSec. (GateSpeedRampSec: removed.)
//   NEW tunable: float CameraSpeedSmoothSec = 0.3;   // low-pass time of the speed that drives the camera lag
//   NEW:   float GetCameraTrailSpeed() const;       // the filtered speed (cm/s) that drives the camera lag: first order (or critically damped) low-pass of the ship's real speed
//                                                    // |Flight.GetVelocity()|, time constant CameraSpeedSmoothSec. After a settle it equals the ship's speed. SpringArm->CameraLagSpeed is
//                                                    // clamp(GetCameraTrailSpeed() / CameraLagMaxCm, CameraLagSpeedBase, 200) every frame (it used the raw frame speed before).
//   CHANGED EvadeWindowSec = 0.3 (was 0.5). Unchanged otherwise (opens on a roll start or a style ability; read live).
//   RestartRun (ResetForRetry): trail speed = the new ship speed (no smoothing history), FOV back at its target, the roll carry and slide gone, the perfect-dodge prediction state cleared.
// ATrafficObject: nothing new is tested directly. The prediction reads each object's own velocity (a lane speed along the tunnel, signed: negative = oncoming).
// UStyleDriveComponent (perfect dodge by prediction; all tunables read live)
//   REMOVED  PerfectDodgeGapCm and PerfectDodgeGraceSec (the 150 cm gap rule and the 0.2 s grace rule). The tests do not name them.
//   NEW tunable  float PerfectDodgeLookaheadSec = 0.3;
//   NEW queries (evaluated on the last tick; they say what the NEXT frame would be judged on)
//       bool IsThreatPredicted(const ATrafficObject* O) const;   // O is predicted to touch the ship within PerfectDodgeLookaheadSec
//       bool HasPredictedThreat() const;                          // any object is
//       ATrafficObject* GetPredictedThreat() const;               // the soonest predicted contact, nullptr when none
//       float GetPredictedContactSec() const;                     // seconds to that contact (0 < t <= lookahead); a negative number when there is none
//   Prediction (every tick, every live ATrafficObject that is not destroyed, Enforcers included): with r = object position - ship position, v = object velocity - ship real velocity (the ship's
//       GetVelocity(): forward flight, thrust, roll slide and carry), find the closest approach |r + v t| for t in [0, PerfectDodgeLookaheadSec]. O is a predicted threat when that distance is
//       <= ship radius (GetShipRadius(), which is 0.7 of the normal one while rolling) + O->GetCollisionRadius(). Objects the ship is already inside, and objects behind it, are not threats.
//   Perfect dodge: a barrel roll START or a thrust START (the press frame that picks a roll / a thrust) on a frame AFTER the frame the object was first predicted, and BEFORE its predicted contact,
//       then the ship passes O without touching it (judged when O is behind the ship; the gap at the pass does not matter, a pass over 300 cm is still a perfect dodge). It is ONE event: the
//       +40 chain event (PerfectDodge) replaces the near miss and the roll gap charge for that object. Reward, burst, bullet time, cooldown, bSlowMoEnabled, HUD pop: unchanged.
//       NOT a perfect dodge: no roll or thrust started after the prediction (the ship steered clear, or was always clear); a roll or thrust started with nothing predicted; the object was touched
//       (a collision happens anyway); the input came after the predicted contact time (nothing was predicted any more by then, or the ship already touched it); a thrust or roll that started
//       BEFORE the object was first predicted; an A press with a neutral stick (no maneuver at all). Cooldown: a pass that qualifies inside it is not a perfect dodge (no bullet time, no +40).
//   Plain near miss (not predicted, within NearMissDistanceCm 300, passed without touching): +10 as before; a roll in progress at a close pass: the old roll gap charge (RollGapCharge 20).
//   RestartRun clears the prediction state (no threat, no "armed" latch): a threat predicted before a restart can never produce a perfect dodge after it.
//
// ===================================================== NOT AUTOMATED (Director to playtest)
//   How the new slide feels (ease-in length, the 20 degree angle, the carry drift), whether the camera "pop" is gone at a boost ring from drift (the tests pin the numbers: no per-frame jump in FOV,
//   trail speed or lag speed, not the picture), whether the 0.9 s ramp from drift feels like a surge, how A + stick feels on a real pad (stick Y while thrusting, dead zone), whether 0.3 s is a fair
//   evade window for the beam, how the prediction feels on real traffic (Enforcers: nothing deterministic to fly past, same as round 3), thrust together with boost, the HUD hint for the prediction
//   (the API exists, no HUD text is specified).

#pragma once

#include "Round3Helpers.h"
#include "Math/UnrealMathUtility.h"

namespace R4
{
	using namespace R3;

	/** Everything the slide tests need from one roll, traced against a control that gets the same stick and no button. */
	struct FSlideTrace
	{
		FVector Right0 = FVector::RightVector;     // ship right and forward at the press
		FVector Fwd0 = FVector::ForwardVector;
		int32 Dir = 1;
		FVector Disp = FVector::ZeroVector;        // integral of (rolled velocity - control velocity) over the roll frames (press frame to the frame the roll ends, inclusive)
		float DispRight = 0.f;                     // component along Right0 * Dir
		float DispFwd = 0.f;                       // component along Fwd0
		float DispUp = 0.f;
		float DispTotal = 0.f;
		float Peak = 0.f;                          // largest |velocity difference| on a roll frame
		int32 RollFrames = 0;                      // frames counted as the roll
		TArray<float> Speed;                       // |difference| on every traced frame (roll and after)
		TArray<float> Side;                        // the difference along Right0 * Dir on every traced frame
		TArray<bool> bRolling;                     // IsBarrelRolling() after the step
		int32 EndIndex = -1;                       // index of the first frame with IsBarrelRolling() false after the roll began
		float MaxManeuverAfter = 0.f;              // largest |GetManeuverVelocity()| after the roll ended (the carry must not live there)
		float MaxSpeedDiff = 0.f;                  // largest |GetSpeed() difference| to the control
	};

	/** Rolls Dir (-1 left, +1 right) on a fresh model (the stick at (Dir, 0) on the press frame only), traces Frames frames. The control gets the same stick and no button. */
	inline FSlideTrace TraceSlide(FShipFlightModel& M, FShipFlightModel& C, int32 Dir, int32 Frames)
	{
		FSlideTrace T;
		T.Dir = Dir;
		T.Right0 = M.GetOrientation().GetRightVector();
		T.Fwd0 = M.GetOrientation().GetForwardVector();
		bool bWasRolling = false;
		for (int32 i = 0; i < Frames; ++i)
		{
			const FVector2D S = (i == 0) ? FVector2D(static_cast<double>(Dir), 0.0) : FVector2D::ZeroVector;
			const bool bCount = (i == 0) || M.IsBarrelRolling();
			M.Step(FlightTest::Dt, Thr(i == 0, S));
			C.Step(FlightTest::Dt, Thr(false, S));
			const FVector Diff = M.GetVelocity() - C.GetVelocity();
			const float Sp = static_cast<float>(Diff.Size());
			T.Speed.Add(Sp);
			T.Side.Add(static_cast<float>(FVector::DotProduct(Diff, T.Right0 * static_cast<double>(Dir))));
			T.bRolling.Add(M.IsBarrelRolling());
			T.MaxSpeedDiff = FMath::Max(T.MaxSpeedDiff, FMath::Abs(M.GetSpeed() - C.GetSpeed()));
			if (bCount)
			{
				T.Disp += Diff * static_cast<double>(FlightTest::Dt);
				// The peak is read on frames where the roll is still spinning after the step: the frame the roll ends may show the last slide step and the hand-over together.
				if (M.IsBarrelRolling()) { T.Peak = FMath::Max(T.Peak, Sp); }
				++T.RollFrames;
			}
			if (M.IsBarrelRolling()) { bWasRolling = true; }
			else if (bWasRolling && T.EndIndex < 0) { T.EndIndex = i; }
			if (T.EndIndex >= 0 && i > T.EndIndex) { T.MaxManeuverAfter = FMath::Max(T.MaxManeuverAfter, static_cast<float>(M.GetManeuverVelocity().Size())); }
		}
		T.DispRight = static_cast<float>(FVector::DotProduct(T.Disp, T.Right0 * static_cast<double>(Dir)));
		T.DispFwd = static_cast<float>(FVector::DotProduct(T.Disp, T.Fwd0));
		T.DispUp = static_cast<float>(FVector::DotProduct(T.Disp, FVector::UpVector));
		T.DispTotal = static_cast<float>(T.Disp.Size());
		return T;
	}

	/** Two fresh settled models (rolled, control) with the same tunables applied by Setup. */
	template <class TSetup>
	inline FSlideTrace TraceSlideWith(int32 Dir, int32 Frames, TSetup Setup, FShipFlightModel* OutM = nullptr)
	{
		FShipFlightModel M = Fresh();
		FShipFlightModel C = Fresh();
		Setup(M);
		Setup(C);
		return TraceSlide(M, C, Dir, Frames);
	}

	inline FSlideTrace TraceSlideDefault(int32 Dir, int32 Frames = 150)
	{
		return TraceSlideWith(Dir, Frames, [](FShipFlightModel&) {});
	}

	/** Smoothstep as the spec defines it. */
	inline float Smooth(float S) { S = FMath::Clamp(S, 0.f, 1.f); return S * S * (3.f - 2.f * S); }

	/** The FOV target for a speed, the spec's linear rule (the end values are CameraFOVCruise at TopSpeed and CameraFOVBoost at BoostSpeed). */
	inline float FovTarget(const FShipFlightModel& M, float Speed)
	{
		const float Range = M.BoostSpeed - M.TopSpeed;
		const float Alpha = Range > UE_KINDA_SMALL_NUMBER ? FMath::Clamp((Speed - M.TopSpeed) / Range, 0.f, 1.f) : (Speed >= M.BoostSpeed ? 1.f : 0.f);
		return FMath::Lerp(M.CameraFOVCruise, M.CameraFOVBoost, Alpha);
	}

	/** The gate ramp length the spec defines, for a ship hit at From. */
	inline float ExpectedGateRampSec(const FShipFlightModel& M, float From)
	{
		const float Gap = M.BoostSpeed - From;
		const float GapCruise = M.BoostSpeed - M.TopSpeed;
		const float GapDrift = M.BoostSpeed - M.BrakeDriftSpeed;
		const float Alpha = FMath::Clamp((Gap - GapCruise) / FMath::Max(GapDrift - GapCruise, 1.f), 0.f, 1.f);
		return FMath::Lerp(M.GateRampSecMin, M.GateRampSecMax, Alpha);
	}

	/** Ramps from a hit at From (a model whose speed is already From): the speed after each of N frames. */
	inline TArray<float> RampSpeeds(FShipFlightModel& M, int32 Frames)
	{
		TArray<float> V;
		M.OnPepperoniRingHit();
		for (int32 i = 0; i < Frames; ++i) { M.Step(FlightTest::Dt, FlightTest::MakeInput()); V.Add(M.GetSpeed()); }
		return V;
	}

	/** The time (s) after the hit at which the ramp first reaches BoostSpeed - 1 (the frame count * Dt), or -1. */
	inline float RampEndSec(const TArray<float>& V, const FShipFlightModel& M)
	{
		for (int32 i = 0; i < V.Num(); ++i) { if (V[i] >= M.BoostSpeed - 1.f) { return (i + 1) * FlightTest::Dt; } }
		return -1.f;
	}

	/** A model drifting at the brake drift speed (1600), the brake let go. */
	inline FShipFlightModel AtDrift()
	{
		FShipFlightModel M;
		FlightTest::Settle(M);
		FlightTest::SlowToDrift(M);
		return M;
	}
}
