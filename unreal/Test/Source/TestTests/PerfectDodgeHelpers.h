// T-081 (code task T-082): helpers for the perfect dodge tests (M2 round 4: the dodge is judged by COLLISION PREDICTION, see Round4Helpers.h). Shared by PerfectDodgeTests.cpp and PerfectDodgePredictionTests.cpp.
//
// How a dodge is built (deterministic, no dry run): a static object is spawned DodgeAheadCm (3300) ahead of the ship on the centre lane, the ship is on the centre line, so the ship's straight flight at
// 11000 cm/s touches it about 0.27 s later (ship radius 160 + debris radius 150): a predicted threat from the first tick (the lookahead is 0.3 s). Two frames later the player rolls (stick right + A on
// one frame) or thrusts (A + stick up or down held). The roll's impulse (T-085: RollImpulse along the side vector, 20 degrees toward the nose, the ship moves about 300 cm sideways within 0.05 s) or the thrust takes the ship clear of the object long before contact (hundreds
// of cm in the 0.25 s that are left), and the ship passes it without touching it. The gap at the pass is NOT specified (it may be over the 300 cm of a near miss), so no test relies on it.

#pragma once

#include "StyleTestHelpers.h"
#include "Round4Helpers.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace PD
{
	using namespace StyleTest;
	using namespace R3;

	constexpr float DodgeAheadCm = 3300.f;

	/** The thruster pressed with the stick right on one frame, then let go: the roll starts on the next tick. */
	inline bool RollNow(FStyleRig& R)
	{
		FShipInput In = FlightTest::MakeInput();
		In.Steer = FVector2D(1.0, 0.0);
		In.bThruster = true;
		R.P->SetDebugInput(In);
		R.W.Tick(Frame);
		In.bThruster = false;
		In.Steer = FVector2D::ZeroVector;
		R.P->SetDebugInput(In);
		return R.P->GetFlightModel().IsBarrelRolling();
	}

	inline void Frames(FStyleRig& R, int32 N) { for (int32 i = 0; i < N; ++i) { R.W.Tick(Frame); } }

	/** An object 300 cm ahead, the ship stepped sideways onto its plane so the SURFACE gap is GapCm (negative: the ship overlaps its line, a collision course). Static, centre lane. */
	inline ATrafficObject* PlaceBeside(FStyleRig& R, float GapCm, ETrafficType Type = ETrafficType::SmallDebris, float AheadCm = 300.f)
	{
		ATrafficObject* O = R.Obj(Type, AheadCm);
		if (!O) { return nullptr; }
		FVector L = R.P->GetActorLocation();
		L.Y = O->GetActorLocation().Y + R.OffsetForGap(O, GapCm);
		L.Z = O->GetActorLocation().Z;
		R.P->SetActorLocation(L);
		return O;
	}

	/** Moves the ship onto the object's line (same Y and Z): a collision course for a ship flying along the tunnel. */
	inline void AlignOnCourse(FStyleRig& R, const ATrafficObject* O)
	{
		FVector L = R.P->GetActorLocation();
		L.Y = O->GetActorLocation().Y;
		L.Z = O->GetActorLocation().Z;
		R.P->SetActorLocation(L);
	}

	/** Moves the ship clear of the object's line so the surface gap is GapCm, keeping its distance along the tunnel (the player steered away). */
	inline void SteerClear(FStyleRig& R, const ATrafficObject* O, float GapCm)
	{
		FVector L = R.P->GetActorLocation();
		L.Y = O->GetActorLocation().Y + R.OffsetForGap(O, GapCm);
		L.Z = O->GetActorLocation().Z;
		R.P->SetActorLocation(L);
	}

	/** A static object ahead on the ship's course, the ship aligned on it, two ticks so the threat has been predicted. */
	inline ATrafficObject* ThreatAhead(FStyleRig& R, ETrafficType Type = ETrafficType::SmallDebris, float AheadCm = DodgeAheadCm, float LaneSpeed = 0.f)
	{
		ATrafficObject* O = R.Obj(Type, AheadCm, LaneSpeed);
		if (!O) { return nullptr; }
		AlignOnCourse(R, O);
		Frames(R, 2);
		return O;
	}

	/** Ticks until the pass was judged (any style event) or Max frames pass. Returns the frames it took (Max if nothing happened). */
	inline int32 TickUntilJudged(FStyleRig& R, int32 Max = 60)
	{
		const float Style0 = R.S->GetStyleEarned();
		const int32 Count0 = R.S->GetPerfectDodgeCount();
		for (int32 i = 1; i <= Max; ++i)
		{
			R.W.Tick(Frame);
			if (R.S->GetPerfectDodgeCount() != Count0 || R.S->GetStyleEarned() != Style0) { return i; }
		}
		return Max;
	}

	/** A threat predicted, then a roll (right), then until the pass is judged. Returns the object. */
	inline ATrafficObject* DodgeByRoll(FStyleRig& R, ETrafficType Type = ETrafficType::SmallDebris)
	{
		ATrafficObject* O = ThreatAhead(R, Type);
		if (!O) { return nullptr; }
		RollNow(R);
		TickUntilJudged(R);
		return O;
	}

	/** A threat predicted, then a held thrust (up or down: A + the stick up or down), then until the pass is judged. Leaves the input released. */
	inline ATrafficObject* DodgeByThrust(FStyleRig& R, bool bDown, ETrafficType Type = ETrafficType::SmallDebris)
	{
		ATrafficObject* O = ThreatAhead(R, Type);
		if (!O) { return nullptr; }
		R.P->SetDebugInput(ThrDir(bDown));
		TickUntilJudged(R);
		R.P->SetDebugInput(FlightTest::MakeInput());
		return O;
	}
}
