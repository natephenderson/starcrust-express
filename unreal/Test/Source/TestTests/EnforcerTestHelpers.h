// T-075 / T-078 / T-092: the Enforcer test rig. HISTORY: the round 2 / round 3 API contract (station, beam charge, evade window, heat) that used to be written here is SUPERSEDED. In round 7 (T-092, code task
// T-093) heat, the capture game over and the evade window are gone; the Enforcers belong to UEnforcerComponent (EnforcerComponent.h, pawn member EnforcerComp), and the CURRENT contract (encounters,
// lockdown, parry, what stays unchanged from round 2) is in Round7BHelpers.h. Where an older comment contradicts that file, THAT FILE WINS.
// Kept unchanged from round 2: stations 60-90 m ahead, matching speed, bolts (AEnforcerBolt) with travel time, destructible (Patrol 6 hits / Cruiser 12), lock-on, no ramming, the traffic collision rules,
// the warp breaking station-keeping, the telegraphed 3 s beam charge, the HUD charge ring.

#pragma once

#include "Misc/AutomationTest.h"
#include "EngineUtils.h"
#include "TunnelTrack.h"
#include "TrafficTypes.h"
#include "TrafficObject.h"
#include "RunTypes.h"
#include "CrustBucketPawn.h"
#include "CrustBucketHUD.h"
#include "EnforcerComponent.h"
#include "EnforcerShip.h"
#include "StyleDriveComponent.h"
#include "WorldTestHelpers.h"
#include "FlightTestHelpers.h"
#include <type_traits>

#define ENF_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define ENF_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, ENF_FLAGS)

namespace EnfTest
{
	constexpr float Frame = 1.f / 60.f;

	inline FString Ui(const TCHAR* Id) { return ACrustBucketHUD::GetUIText(Id); }
	inline bool RowExists(const FString& Text, const TCHAR* Id) { return !Text.IsEmpty() && Text != Id; }

	/**
	 * A straight 12 km tunnel (along +X, so the tunnel Right is +Y and Up is +Z) with the ship at its start, flying hands off at cruise, a run started.
	 * Harmless (ShootDamage 0) and beamless (BeamChargeSec huge) unless asked, so a test only gets the Enforcer behaviour it is about. No Enforcer exists until a test spawns one (SpawnEnforcer / Station / an encounter).
	 */
	struct FEnfRig
	{
		FQaTestWorld W;
		ATunnelTrack* T = nullptr;
		ACrustBucketPawn* P = nullptr;
		UEnforcerComponent* H = nullptr;
		UStyleDriveComponent* S = nullptr;
		TArray<FLaserBoltEvent> Bolts;
		TArray<FLaserKillEvent> Kills;
		int32 FailCount = 0;
		FTunnelRunOutcome LastOutcome;
		float Speed = 0.f;
		bool bBoost = false;
		bool bFire = false;

		explicit FEnfRig(bool bHarmless = true, bool bBeamless = true)
		{
			if (!W.IsReady()) { return; }
			T = W.Spawn<ATunnelTrack>();
			if (!T) { return; }
			TArray<FVector> Pts;
			for (int32 i = 0; i <= 40; ++i) { Pts.Add(FVector(30000.f * i, 0, 0)); }
			T->BuildFromPoints(Pts, 6000.f);
			const FTransform Start = T->GetStartTransform();
			P = W.Spawn<ACrustBucketPawn>(Start.GetLocation(), Start.Rotator());
			if (!P) { return; }
			H = P->EnforcerComp;
			S = P->StyleDrive;
			if (!H || !S) { return; }
			FlightTest::Fly(P);
			if (bHarmless) { H->ShootDamage = 0.f; }
			if (bBeamless) { H->BeamChargeSec = 1.0e6f; }
			T->StartRun(100);
			T->OnRunFailed.AddLambda([this](const FTunnelRunOutcome& O) { ++FailCount; LastOutcome = O; });
			P->OnLaserBolt.AddLambda([this](const FLaserBoltEvent& E) { Bolts.Add(E); });
			P->OnLaserKill.AddLambda([this](const FLaserKillEvent& E) { Kills.Add(E); });
			W.Tick(1.f);
			Speed = P->GetFlightModel().GetSpeed();
		}

		bool Valid() const { return W.IsReady() && T && P && H && S; }
		float Dist() const { return T->GetClosestDistanceAlongTunnel(P->GetActorLocation()); }
		float DistOf(const AActor* A) const { return T->GetClosestDistanceAlongTunnel(A->GetActorLocation()); }
		float AheadOf(const AActor* A) const { return DistOf(A) - Dist(); }
		/** The ship's offset from the centre line at its own distance: X = tunnel Right, Y = tunnel Up. */
		FVector2D Lateral(const AActor* A) const
		{
			const float D = DistOf(A);
			const FTunnelFrame F = T->GetTunnelFrameAt(D);
			const FVector Rel = A->GetActorLocation() - F.Center;
			return FVector2D(FVector::DotProduct(Rel, F.Right), FVector::DotProduct(Rel, F.Up));
		}

		void Apply() const
		{
			FShipInput In = FlightTest::MakeInput(bBoost);
			In.bLaser = bFire;
			P->SetDebugInput(In);
		}
		void Run(float Seconds) { Apply(); W.Tick(Seconds); }
		void Hands() { bBoost = false; bFire = false; Apply(); }

		/** Holds fire frame by frame until exactly N more bolts were fired, then lets go. False if it took more than 10 s. */
		bool FireBolts(int32 N)
		{
			const int32 Target = Bolts.Num() + N;
			bFire = true;
			Apply();
			for (int32 i = 0; i < 600 && Bolts.Num() < Target; ++i) { W.Tick(Frame); }
			bFire = false;
			Apply();
			return Bolts.Num() == Target;
		}

		/**
		 * An Enforcer pinned to a station (default: dead ahead on the centre line, 50 m, nearer than any default station so the laser reaches it first), spawned directly (no encounter) and
		 * settled for 0.3 s. Nothing else is spawned: the pinned ships are the only ones.
		 */
		AEnforcerShip* Station(EEnforcerKind Kind, float AheadCm = 5000.f, float Right = 0.f, float Up = 0.f)
		{
			AEnforcerShip* E = H->SpawnEnforcer(Kind, Dist() + AheadCm);
			if (E) { E->SetStationOverride(AheadCm, Right, Up); }
			Apply();
			W.Tick(0.3f);
			return E;
		}

		/** T-092: a squad spawned DIRECTLY (no encounter): Cruisers then Saucers, 350 m and further ahead, no station override, so they fly in and take the default staggered stations. */
		void SpawnSquad(int32 Saucers, int32 Cruisers)
		{
			float Ahead = 35000.f;
			for (int32 i = 0; i < Cruisers; ++i, Ahead += 3000.f) { H->SpawnEnforcer(EEnforcerKind::Cruiser, Dist() + Ahead); }
			for (int32 i = 0; i < Saucers; ++i, Ahead += 3000.f) { H->SpawnEnforcer(EEnforcerKind::Patrol, Dist() + Ahead); }
		}

		int32 CountKind(EEnforcerKind Kind) const
		{
			int32 N = 0;
			for (const AEnforcerShip* E : H->GetEnforcers()) { if (E && E->GetKind() == Kind) { ++N; } }
			return N;
		}
		AEnforcerShip* FirstOf(EEnforcerKind Kind) const
		{
			for (AEnforcerShip* E : H->GetEnforcers()) { if (E && E->GetKind() == Kind) { return E; } }
			return nullptr;
		}

		bool WaitForEnforcers(int32 N, float Max = 3.f)
		{
			for (int32 i = 0; i < FMath::RoundToInt(Max / Frame) && H->GetEnforcers().Num() < N; ++i) { W.Tick(Frame); }
			return H->GetEnforcers().Num() >= N;
		}
		/** Ticks until every Enforcer (at least N of them) is on station. */
		bool WaitOnStation(int32 N = 1, float Max = 15.f)
		{
			for (int32 i = 0; i < FMath::RoundToInt(Max / Frame); ++i)
			{
				if (H->GetEnforcers().Num() >= N)
				{
					bool bAll = true;
					for (const AEnforcerShip* E : H->GetEnforcers()) { bAll = bAll && E && E->IsOnStation(); }
					if (bAll) { return true; }
				}
				W.Tick(Frame);
			}
			return false;
		}

		/** A Cruiser pinned on station 70 m ahead on the centre line (spawned directly), then run until it starts charging its beam. The charge time is whatever BeamChargeSec is NOW. */
		bool GoToCharge(float Max = 25.f)
		{
			if (!Station(EEnforcerKind::Cruiser, 7000.f)) { return false; }
			return WaitForCharge(Max);
		}
		bool WaitForCharge(float Max = 25.f)
		{
			for (int32 i = 0; i < FMath::RoundToInt(Max / Frame) && !H->IsBeamCharging(); ++i) { W.Tick(Frame); }
			return H->IsBeamCharging();
		}
		/** Ticks until the beam has fired (the charge is over) or the run failed. False if neither happens within Max. After it, the outcome is already decided: lockdown, a perfect parry, or immunity. */
		bool WaitForFire(float Max = 8.f)
		{
			for (int32 i = 0; i < FMath::RoundToInt(Max / Frame) && H->IsBeamCharging() && !T->IsRunFailed(); ++i) { W.Tick(Frame); }
			return !H->IsBeamCharging() || T->IsRunFailed();
		}
		/** Ticks until the charge has Remaining seconds or less left (false if the charge ends first). */
		bool WaitForRemaining(float Remaining, float Max = 8.f)
		{
			for (int32 i = 0; i < FMath::RoundToInt(Max / Frame); ++i)
			{
				if (!H->IsBeamCharging()) { return false; }
				if (H->GetBeamChargeRemainingSec() <= Remaining) { return true; }
				W.Tick(Frame);
			}
			return false;
		}

		/** A barrel roll to the right through the debug input. True while rolling. */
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

		/** T-091: banks a Warp charge (a full meter) and fires the Warp, the only style ability left. */
		bool Style()
		{
			S->AddStyleCharge(S->MaxStyle);
			const bool bFired = S->FireWarp();
			P->SetDebugInput(FlightTest::MakeInput());
			return bFired;
		}

	};

	/** Live Enforcer bolts in the world. */
	inline TArray<AEnforcerBolt*> LiveBolts(UWorld* World)
	{
		TArray<AEnforcerBolt*> Out;
		for (TActorIterator<AEnforcerBolt> It(World); It; ++It) { if (IsValid(*It)) { Out.Add(*It); } }
		return Out;
	}

	// Compile-time probes: true if the type still has the removed API.
	template <class T, class = void> struct THasRamDamage : std::false_type {};
	template <class T> struct THasRamDamage<T, std::void_t<decltype(std::declval<T&>().RamDamage)>> : std::true_type {};
	template <class T, class = void> struct THasRamInterval : std::false_type {};
	template <class T> struct THasRamInterval<T, std::void_t<decltype(std::declval<T&>().RamIntervalSec)>> : std::true_type {};
	template <class T, class = void> struct THasCaptureSec : std::false_type {};
	template <class T> struct THasCaptureSec<T, std::void_t<decltype(std::declval<T&>().CaptureSec)>> : std::true_type {};
	template <class T, class = void> struct THasCaptureDrain : std::false_type {};
	template <class T> struct THasCaptureDrain<T, std::void_t<decltype(std::declval<T&>().CaptureDrainSec)>> : std::true_type {};
	template <class T, class = void> struct THasReacquire : std::false_type {};
	template <class T> struct THasReacquire<T, std::void_t<decltype(std::declval<T&>().BeamReacquireDelaySec)>> : std::true_type {};
	template <class T, class = void> struct THasStaggerSec : std::false_type {};
	template <class T> struct THasStaggerSec<T, std::void_t<decltype(std::declval<T&>().StaggerSec)>> : std::true_type {};
	template <class T, class = void> struct THasCaptureProgress : std::false_type {};
	template <class T> struct THasCaptureProgress<T, std::void_t<decltype(std::declval<T&>().GetCaptureProgress())>> : std::true_type {};
	template <class T, class = void> struct THasIsStaggered : std::false_type {};
	template <class T> struct THasIsStaggered<T, std::void_t<decltype(std::declval<T&>().IsStaggered())>> : std::true_type {};
	template <class T, class = void> struct THasCaptureRingFraction : std::false_type {};
	template <class T> struct THasCaptureRingFraction<T, std::void_t<decltype(std::declval<T&>().CaptureRingFraction)>> : std::true_type {};
	template <class T, class = void> struct THasCaptureActive : std::false_type {};
	template <class T> struct THasCaptureActive<T, std::void_t<decltype(std::declval<T&>().bCaptureActive)>> : std::true_type {};
	template <class T, class = void> struct THasCaptureLabel : std::false_type {};
	template <class T> struct THasCaptureLabel<T, std::void_t<decltype(std::declval<T&>().CaptureLabel)>> : std::true_type {};
	template <class T, class = void> struct THasCaptureWarning : std::false_type {};
	template <class T> struct THasCaptureWarning<T, std::void_t<decltype(std::declval<T&>().CaptureWarningText)>> : std::true_type {};
}
