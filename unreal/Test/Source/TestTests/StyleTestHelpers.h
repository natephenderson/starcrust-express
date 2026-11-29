// T-057 (code task T-058), reworked in T-090 (code task T-091): the style rig. The style drive API and rules are now documented in Round7AHelpers.h (round 7: one Warp ability, a banked charge,
// near miss +4 / perfect dodge +20 / perfect parry +30, the chain, -15 for a collision). Blink, Crust Shield and the ability select are gone.

#pragma once

#include "Misc/AutomationTest.h"
#include "TunnelTrack.h"
#include "TrafficTypes.h"
#include "TrafficObject.h"
#include "BoostGate.h"
#include "RunTypes.h"
#include "CrustBucketPawn.h"
#include "CrustBucketHUD.h"
#include "HeatComponent.h"
#include "StyleDriveComponent.h"
#include "WorldTestHelpers.h"
#include "FlightTestHelpers.h"

#define STYLE_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define STYLE_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, STYLE_FLAGS)

namespace StyleTest
{
	constexpr float Frame = 1.f / 60.f;
	/** T-071: a distance written for the old 5500 cm/s cruise, scaled to the ship's cruise speed so the TIME between events (chain windows, gaps) is unchanged. */
	inline float D(float OldCm) { return OldCm * FlightTest::CruiseScale(); }
	/** Lateral clearance (surface to surface) used for a clear near miss: well inside 3 m. */
	constexpr float NearGap = 150.f;

	inline FString Ui(const TCHAR* Id) { return ACrustBucketHUD::GetUIText(Id); }

	/**
	 * A tunnel with the ship at its start, cruising hands off, harmless Enforcers (no shot damage, no heat decay), a run started.
	 * Straight: 9 km along +X (T-076: long enough for a beam charge and an 800 m Warp after it), so the tunnel Right is +Y and Up is +Z. Curved: a 400 m radius arc (2.5 rad, 1000 m long) turning towards +Y, then straight on.
	 */
	struct FStyleRig
	{
		FQaTestWorld W;
		ATunnelTrack* T = nullptr;
		ACrustBucketPawn* P = nullptr;
		UStyleDriveComponent* S = nullptr;
		UHeatComponent* H = nullptr;
		float Speed = 0.f;

		explicit FStyleRig(float Radius = 6000.f, bool bCurved = false)
		{
			if (!W.IsReady()) { return; }
			T = W.Spawn<ATunnelTrack>();
			if (!T) { return; }
			TArray<FVector> Pts;
			if (bCurved)
			{
				const float R = 40000.f;
				for (int32 i = 0; i <= 25; ++i)
				{
					const float A = 2.5f * i / 25.f;
					Pts.Add(FVector(R * FMath::Sin(A), R * (1.f - FMath::Cos(A)), 0.f));
				}
				// T-071: "then straight on" (as the comment says): 3 km of straight tunnel after the arc, so the 800 m Warp and the flight after it stay inside the tunnel.
				const FVector End = Pts.Last();
				const FVector Tangent(FMath::Cos(2.5f), FMath::Sin(2.5f), 0.f);
				for (int32 i = 1; i <= 10; ++i) { Pts.Add(End + Tangent * (30000.f * i)); }
			}
			else
			{
				for (int32 i = 0; i <= 30; ++i) { Pts.Add(FVector(30000.f * i, 0, 0)); }
			}
			T->BuildFromPoints(Pts, Radius);
			const FTransform Start = T->GetStartTransform();
			P = W.Spawn<ACrustBucketPawn>(Start.GetLocation(), Start.Rotator());
			if (!P) { return; }
			S = P->StyleDrive;
			H = P->HeatComp;
			if (!S || !H) { return; }
			FlightTest::Fly(P);
			H->DecayDelaySec = 1.0e6f;
			H->ShootDamage = 0.f;
			T->StartRun(100);
			W.Tick(0.5f);
			Speed = P->GetFlightModel().GetSpeed();
		}

		bool Valid() const { return W.IsReady() && T && P && S && H; }
		float Dist() const { return T->GetClosestDistanceAlongTunnel(P->GetActorLocation()); }

		/** A traffic object AheadCm in front of the ship on the lane. Speed 0 = it sits still (the ship flies past it). */
		ATrafficObject* Obj(ETrafficType Type, float AheadCm, float LaneSpeed = 0.f, ETunnelLane Lane = ETunnelLane::Centre)
		{
			ATrafficObject* O = W.Spawn<ATrafficObject>();
			if (O) { O->InitOnTrack(T, Type, Lane, Dist() + AheadCm, LaneSpeed); }
			return O;
		}

		ABoostGate* Gate(float AheadCm)
		{
			ABoostGate* G = W.Spawn<ABoostGate>();
			if (G) { G->InitOnTrack(T, ETunnelLane::Centre, Dist() + AheadCm); }
			return G;
		}

		/** Straight tunnel only: moves the ship sideways onto Y (world), keeping everything else. */
		void SetLateral(float Y)
		{
			FVector L = P->GetActorLocation();
			L.Y = Y;
			P->SetActorLocation(L);
		}

		/** Lateral distance from a centre-lane object at which the SURFACE gap is GapCm. */
		float OffsetForGap(const ATrafficObject* O, float GapCm) const { return P->GetShipRadius() + O->GetCollisionRadius() + GapCm; }

		void Steer(FVector2D Stick)
		{
			FShipInput In = FlightTest::MakeInput();
			In.Steer = Stick;
			P->SetDebugInput(In);
		}

		void Hands() { P->SetDebugInput(FlightTest::MakeInput()); }

		/** Banks a Warp charge (a full meter) if there is none, then fires the Warp. Returns what FireWarp returned. */
		bool FireWarp()
		{
			if (!S->HasWarpCharge()) { S->AddStyleCharge(S->MaxStyle); }
			return S->FireWarp();
		}

		/** Ticks until the ability stops (bounded, 5 s). Returns true if it stopped. */
		bool WaitForAbilityEnd()
		{
			for (int32 i = 0; i < 300 && S->IsWarpActive(); ++i) { W.Tick(Frame); }
			return !S->IsWarpActive();
		}

		/** A barrel roll to the right through the debug input (a press of the thruster with the stick right), as the heat tests do. True while rolling. */
		bool BarrelRoll()
		{
			FShipInput In = FlightTest::MakeInput();
			In.Steer = FVector2D(1.0, 0.0);
			P->SetDebugInput(In);
			W.Tick(0.05f);
			In.bThruster = true;
			P->SetDebugInput(In);
			W.Tick(Frame * 2.f);
			In.bThruster = false;
			In.Steer = FVector2D::ZeroVector;
			P->SetDebugInput(In);
			return P->GetFlightModel().IsBarrelRolling();
		}

		/** T-078: heat 3, run until a Cruiser has started charging its telegraphed beam (the beam tests are in EnforcerBeamTests.cpp now; this is what the old GoToBeam became). */
		bool GoToCharge(float Max = 30.f)
		{
			H->AddHeat(3.f);
			for (int32 i = 0; i < FMath::RoundToInt(Max / Frame) && !H->IsBeamCharging() && !T->IsRunFailed(); ++i) { W.Tick(Frame); }
			return H->IsBeamCharging();
		}

		/** The ship's forward angle to the tunnel's forward at the ship's distance, in degrees. */
		float HeadingOffTunnelDeg() const
		{
			const FTunnelFrame F = T->GetTunnelFrameAt(Dist());
			return FlightTest::AngleDeg(P->GetFlightModel().GetForward(), F.Forward);
		}
	};

	/** One static object dead ahead; the ship is moved sideways so it flies past with GapCm between the surfaces. Returns the meter after the pass. */
	inline float FlyPastStatic(FStyleRig& R, ETrafficType Type, float GapCm, float RunSec = 3.5f)
	{
		ATrafficObject* O = R.Obj(Type, 12000.f);
		if (!O) { return -1.f; }
		R.SetLateral(R.OffsetForGap(O, GapCm));
		R.W.Tick(RunSec);   // 120 m at 55 m/s: passed after about 2.2 s
		return R.S->GetStyle();
	}
}
