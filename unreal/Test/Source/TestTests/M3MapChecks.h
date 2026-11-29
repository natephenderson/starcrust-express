// T-101 (code task T-102): data checks for the two new M3 tunnel maps (Sauce Nebula Bypass, Pepperoni Rings Loop), read straight from the saved level (not played),
// the same way the T2 tests read T2_TunnelGreybox. Uses ONLY API that exists today (ATunnelTrack, traffic and gate placements, AEnforcerEncounter), so the map tests compile before
// the code task starts and simply fail until the maps exist. The new code API (registry, customer pick) is in M3TunnelHelpers.h.
// Spec: design/design_doc.md "Tunnel briefs (M3)" and "Level design rules". Every range below is the brief's number with a tolerance, so tuning inside the brief never breaks a test.

#pragma once

#include "Misc/AutomationTest.h"
#include "TunnelTrack.h"
#include "TrafficTypes.h"
#include "TrafficObject.h"
#include "BoostGate.h"
#include "EnforcerEncounter.h"
#include "EnforcerComponent.h"
#include "RunScoring.h"
#include "CrustBucketPawn.h"
#include "FlightTestHelpers.h"
#include "Misc/PackageName.h"
#include "Editor.h"
#include "FileHelpers.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"

namespace M3Map
{
	struct FEncRow { float Frac; EEncounterEntry Entry; int32 Saucers; int32 Cruisers; const TCHAR* Name; };
	struct FChainRow { float Frac; int32 Gates; };

	struct FSpec
	{
		const TCHAR* Label;
		const TCHAR* MapPath;
		ETunnelDifficulty Difficulty;
		int32 Fare;
		float ParMinSec, ParMaxSec;                 // par = length / 11000, the brief's par with about 6 percent either way
		float AvgMin, AvgMax;                       // traffic placements per 100 m, whole tunnel
		float OpenMin, OpenMax, MidMin, MidMax, FinMin, FinMax;   // per 100 m in 0-20, 20-80, 80-100 percent
		int32 DestructibleMin, DestructibleMax;
		int32 CruiserMin, CruiserMax;
		int32 LargeMin, LargeMax;
		float MinWaveSpacingFrac;                   // between two encounter triggers, as a fraction of the length
		int32 MaxLooseGates;                        // gates that are not in a chain of 4 or more (Sauce: floating finale gates)
		TArray<FEncRow> Encounters;
		TArray<FChainRow> Chains;
	};

	constexpr float Cruise = 11000.f;
	constexpr float ChainFracTol = 0.04f;
	constexpr float EncFracTol = 0.03f;

	inline const FSpec& Sauce()
	{
		static const FSpec S = {
			TEXT("Sauce Nebula Bypass"), TEXT("/Game/Maps/M3_SauceNebulaBypass"), ETunnelDifficulty::Medium, 70,
			64.f, 72.f,
			2.5f, 3.5f,
			0.8f, 2.5f, 2.7f, 4.3f, 2.3f, 3.7f,
			170, 230, 8, 12, 4, 6,
			0.25f, 6,
			{ { 0.22f, EEncounterEntry::Stakeout, 2, 0, TEXT("22% stakeout") },
			  { 0.50f, EEncounterEntry::OnRamp,   3, 0, TEXT("50% on-ramp merge") },
			  { 0.78f, EEncounterEntry::Station,  2, 1, TEXT("78% police station") } },
			{ { 0.12f, 5 }, { 0.40f, 5 }, { 0.68f, 6 } } };
		return S;
	}

	inline const FSpec& Rings()
	{
		static const FSpec S = {
			TEXT("Pepperoni Rings Loop"), TEXT("/Game/Maps/M3_PepperoniRingsLoop"), ETunnelDifficulty::Hard, 110,
			78.f, 88.f,
			3.8f, 5.2f,
			1.8f, 3.4f, 4.2f, 5.8f, 3.3f, 4.8f,
			330, 430, 5, 7, 10, 12,
			0.20f, 0,
			{ { 0.15f, EEncounterEntry::Stakeout,  3, 0, TEXT("15% stakeout") },
			  { 0.37f, EEncounterEntry::Station,   4, 1, TEXT("37% police station") },
			  { 0.59f, EEncounterEntry::Roadblock, 3, 2, TEXT("59% roadblock") },
			  { 0.81f, EEncounterEntry::OnRamp,    3, 1, TEXT("81% on-ramp merge") } },
			{ { 0.10f, 5 }, { 0.28f, 6 }, { 0.50f, 6 }, { 0.68f, 5 }, { 0.88f, 4 } } };
		return S;
	}

	inline UWorld* LoadMapWorld(FAutomationTestBase& T, const TCHAR* MapPath)
	{
		if (!T.TestTrue(FString::Printf(TEXT("Map %s exists"), MapPath), FPackageName::DoesPackageExist(MapPath))) { return nullptr; }
		if (!T.TestTrue(TEXT("Map loads"), FEditorFileUtils::LoadMap(MapPath, false, false))) { return nullptr; }
		UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
		T.TestNotNull(TEXT("Editor world"), World);
		return World;
	}

	/** Loads the map and returns its one tunnel track (null, with an error, when the map or the track is missing). */
	inline ATunnelTrack* LoadTrack(FAutomationTestBase& T, const TCHAR* MapPath, UWorld** OutWorld = nullptr)
	{
		UWorld* World = LoadMapWorld(T, MapPath);
		if (OutWorld) { *OutWorld = World; }
		if (!World) { return nullptr; }
		ATunnelTrack* Found = nullptr;
		int32 N = 0;
		for (TActorIterator<ATunnelTrack> It(World); It; ++It) { Found = *It; ++N; }
		if (!T.TestEqual(TEXT("Exactly one ATunnelTrack in the map"), N, 1)) { return nullptr; }
		return Found;
	}

	/** Where the player (flying cruise from the start) meets a placed object. A ship that drives along is placed earlier than where the player catches it (see Scripts/t2_layout.py). */
	inline float MeetingCm(const FTunnelTrafficPlacement& P)
	{
		const float V = P.SpeedCmPerSec;
		if (V > 0.f && V < Cruise) { return P.DistanceCm * Cruise / (Cruise - V); }
		if (V < 0.f) { return P.DistanceCm * Cruise / (Cruise + FMath::Abs(V)); }
		return P.DistanceCm;
	}

	inline bool IsAvoid(ETrafficType Type) { return FTrafficSpec::For(Type).bAvoidOnly; }

	inline int32 CountType(const ATunnelTrack* T, ETrafficType Type)
	{
		int32 N = 0;
		for (const FTunnelTrafficPlacement& P : T->TrafficPlacements) { if (P.Type == Type) { ++N; } }
		return N;
	}

	inline int32 CountDestructible(const ATunnelTrack* T)
	{
		int32 N = 0;
		for (const FTunnelTrafficPlacement& P : T->TrafficPlacements) { if (!IsAvoid(P.Type)) { ++N; } }
		return N;
	}

	/** Gates sorted by distance. */
	inline TArray<FTunnelGatePlacement> SortedGates(const ATunnelTrack* T)
	{
		TArray<FTunnelGatePlacement> G = T->GatePlacements;
		G.Sort([](const FTunnelGatePlacement& A, const FTunnelGatePlacement& B) { return A.DistanceCm < B.DistanceCm; });
		return G;
	}

	/** (Right, Up) position of a gate in the tunnel frame, lane plus its extra offset. */
	inline FVector2D GateLateral(const ATunnelTrack* T, const FTunnelGatePlacement& G)
	{
		return T->GetLaneOffsetCm(G.Lane, G.DistanceCm) + G.OffsetCm;
	}

	/** A chain is a run of gates whose neighbours are at most 600 m apart. Runs of 4 or more are chains; shorter runs are loose gates. */
	inline void SplitChains(const ATunnelTrack* T, TArray<TArray<FTunnelGatePlacement>>& OutChains, int32& OutLoose)
	{
		OutChains.Reset();
		OutLoose = 0;
		const TArray<FTunnelGatePlacement> G = SortedGates(T);
		TArray<FTunnelGatePlacement> Run;
		auto Flush = [&]()
		{
			if (Run.Num() >= 4) { OutChains.Add(Run); } else { OutLoose += Run.Num(); }
			Run.Reset();
		};
		for (const FTunnelGatePlacement& Gate : G)
		{
			if (Run.Num() > 0 && Gate.DistanceCm - Run.Last().DistanceCm > 60000.f) { Flush(); }
			Run.Add(Gate);
		}
		Flush();
	}

	inline int32 PerHundredMetresBucket(const ATunnelTrack* T, float FromFrac, float ToFrac, float& OutDensity)
	{
		const float Len = T->GetLengthCm();
		int32 N = 0;
		for (const FTunnelTrafficPlacement& P : T->TrafficPlacements)
		{
			if (P.DistanceCm >= FromFrac * Len && P.DistanceCm < ToFrac * Len + (ToFrac >= 1.f ? 1.f : 0.f)) { ++N; }
		}
		const float Hundreds = FMath::Max(1.f, (ToFrac - FromFrac) * Len / 10000.f);
		OutDensity = N / Hundreds;
		return N;
	}

	// ------------------------------------------------------------ the checks (one per behaviour; the test files call them with Sauce() or Rings())

	inline bool CheckActors(FAutomationTestBase& T, const FSpec& S)
	{
		UWorld* World = nullptr;
		ATunnelTrack* Track = LoadTrack(T, S.MapPath, &World);
		if (!Track) { return false; }
		T.TestTrue(TEXT("The track has a drop ring"), Track->GetDropRing() != nullptr);
		if (Track->GetDropRing())
		{
			T.TestTrue(TEXT("Ring at the end of the tunnel"), Track->GetDropRing()->GetActorLocation().Equals(Track->GetTunnelFrameAt(Track->GetLengthCm()).Center, 100.f));
			T.TestEqual(TEXT("Ring is 40 m across"), Track->GetDropRing()->RadiusCm, 2000.f);
		}
		int32 Starts = 0;
		for (TActorIterator<APlayerStart> It(World); It; ++It)
		{
			++Starts;
			const FTransform St = Track->GetStartTransform();
			T.TestTrue(TEXT("PlayerStart is at the tunnel start"), It->GetActorLocation().Equals(St.GetLocation(), 100.f));
			T.TestTrue(TEXT("PlayerStart faces down the tunnel"), FlightTest::AngleDeg(It->GetActorForwardVector(), St.GetRotation().GetForwardVector()) < 3.f);
		}
		T.TestEqual(TEXT("Exactly one PlayerStart"), Starts, 1);
		T.TestTrue(TEXT("The safe start is at least 5 s"), Track->SafeStartSeconds >= 5.f);
		return true;
	}

	inline bool CheckLength(FAutomationTestBase& T, const FSpec& S)
	{
		ATunnelTrack* Track = LoadTrack(T, S.MapPath);
		if (!Track) { return false; }
		const float Par = Track->GetLengthCm() / Cruise;
		T.TestTrue(FString::Printf(TEXT("%s: length %.0f m, par %.1f s at 11000 cm/s is in %.0f..%.0f s"), S.Label, Track->GetLengthCm() / 100.f, Par, S.ParMinSec, S.ParMaxSec), Par >= S.ParMinSec && Par <= S.ParMaxSec);
		T.TestNearlyEqual(TEXT("GetParSeconds is length / cruise"), Track->GetParSeconds(), Par, 0.05f);
		T.TestNearlyEqual(TEXT("Timer = par + 15 s"), Track->GetTimerSeconds(), Par + 15.f, 0.05f);
		T.TestNearlyEqual(TEXT("The grace stays 15 s"), Track->TimerGraceSec, 15.f, 0.001f);
		return true;
	}

	/** Width 100..150 m, no kinks, winding. Returns the per-step data to the shape checks through the out params. */
	inline bool CheckWidthAndKinks(FAutomationTestBase& T, const FSpec& S)
	{
		ATunnelTrack* Track = LoadTrack(T, S.MapPath);
		if (!Track) { return false; }
		float MinR = 1.0e9f, MaxR = 0.f, MaxStepDeg = 0.f;
		for (float D = 0.f; D <= Track->GetLengthCm(); D += 1000.f)
		{
			MinR = FMath::Min(MinR, Track->GetRadiusAt(D));
			MaxR = FMath::Max(MaxR, Track->GetRadiusAt(D));
		}
		FTunnelFrame Prev = Track->GetTunnelFrameAt(0.f);
		for (float D = 1000.f; D <= Track->GetLengthCm(); D += 1000.f)
		{
			const FTunnelFrame F = Track->GetTunnelFrameAt(D);
			MaxStepDeg = FMath::Max(MaxStepDeg, FlightTest::AngleDeg(Prev.Forward, F.Forward));
			Prev = F;
		}
		T.TestTrue(FString::Printf(TEXT("Width %.0f..%.0f m across stays within 100..150 m"), MinR * 2.f / 100.f, MaxR * 2.f / 100.f), MinR >= 5000.f - 1.f && MaxR <= 7500.f + 1.f);
		T.TestTrue(FString::Printf(TEXT("The narrowest point reaches the 100 m minimum (%.0f m)"), MinR * 2.f / 100.f), MinR <= 5200.f);
		T.TestTrue(FString::Printf(TEXT("The widest point reaches about 150 m (%.0f m)"), MaxR * 2.f / 100.f), MaxR >= 7000.f);
		T.TestTrue(FString::Printf(TEXT("No kinks: at most 10 degrees of heading change per 10 m (%.2f)"), MaxStepDeg), MaxStepDeg <= 10.f);
		return true;
	}

	/** Heading runs: the signed yaw change per 50 m, grouped into runs of one sign (a bend), noise under 0.3 degrees per step ignored. */
	inline int32 CountBends(const ATunnelTrack* Track, float MinBendDeg, float& OutTotalDeg)
	{
		const float Len = Track->GetLengthCm();
		float PrevYaw = FMath::RadiansToDegrees(FMath::Atan2(Track->GetTunnelFrameAt(0.f).Forward.Y, Track->GetTunnelFrameAt(0.f).Forward.X));
		int32 Bends = 0, Sign = 0;
		float Run = 0.f;
		OutTotalDeg = 0.f;
		for (float D = 5000.f; D <= Len; D += 5000.f)
		{
			const FVector F = Track->GetTunnelFrameAt(D).Forward;
			const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(F.Y, F.X));
			const float Delta = FMath::FindDeltaAngleDegrees(PrevYaw, Yaw);
			PrevYaw = Yaw;
			OutTotalDeg += FMath::Abs(Delta);
			if (FMath::Abs(Delta) < 0.3f) { continue; }
			const int32 S = Delta > 0.f ? 1 : -1;
			if (S != Sign)
			{
				if (Sign != 0 && FMath::Abs(Run) >= MinBendDeg) { ++Bends; }
				Sign = S; Run = 0.f;
			}
			Run += Delta;
		}
		if (Sign != 0 && FMath::Abs(Run) >= MinBendDeg) { ++Bends; }
		return Bends;
	}

	/** Total heading change between consecutive 10 m frames, any direction, in degrees. */
	inline float TotalTurnDeg(const ATunnelTrack* Track)
	{
		float Total = 0.f;
		FTunnelFrame Prev = Track->GetTunnelFrameAt(0.f);
		for (float D = 1000.f; D <= Track->GetLengthCm(); D += 1000.f)
		{
			const FTunnelFrame F = Track->GetTunnelFrameAt(D);
			Total += FlightTest::AngleDeg(Prev.Forward, F.Forward);
			Prev = F;
		}
		return Total;
	}

	/** Runs of falling centre line (Z), 50 m steps, each with a total drop of at least MinDropCm. */
	inline int32 CountDips(const ATunnelTrack* Track, float MinDropCm, float& OutZRange)
	{
		float PrevZ = Track->GetTunnelFrameAt(0.f).Center.Z, MinZ = PrevZ, MaxZ = PrevZ, Drop = 0.f;
		int32 Dips = 0;
		bool bFalling = false;
		for (float D = 5000.f; D <= Track->GetLengthCm(); D += 5000.f)
		{
			const float Z = Track->GetTunnelFrameAt(D).Center.Z;
			MinZ = FMath::Min(MinZ, Z); MaxZ = FMath::Max(MaxZ, Z);
			const float Dz = Z - PrevZ;
			PrevZ = Z;
			if (Dz < -10.f) { bFalling = true; Drop += -Dz; }
			else if (bFalling && Dz > 10.f) { if (Drop >= MinDropCm) { ++Dips; } bFalling = false; Drop = 0.f; }
		}
		if (bFalling && Drop >= MinDropCm) { ++Dips; }
		OutZRange = MaxZ - MinZ;
		return Dips;
	}

	inline bool CheckLaneRules(FAutomationTestBase& T, const FSpec& S)
	{
		ATunnelTrack* Track = LoadTrack(T, S.MapPath);
		if (!Track) { return false; }
		bool bLaneUsed[5] = { false, false, false, false, false };
		bool bLaneAvoid[5] = { false, false, false, false, false };
		for (const FTunnelTrafficPlacement& P : Track->TrafficPlacements)
		{
			bLaneUsed[(int32)P.Lane] = true;
			if (IsAvoid(P.Type)) { bLaneAvoid[(int32)P.Lane] = true; }
		}
		int32 Used = 0, Clear = 0;
		for (int32 i = 0; i < 5; ++i) { if (bLaneUsed[i]) { ++Used; } if (!bLaneAvoid[i]) { ++Clear; } }
		T.TestEqual(TEXT("Traffic uses all 5 lanes"), Used, 5);
		T.TestTrue(FString::Printf(TEXT("At least one lane has no avoid-only object from end to end (%d clear)"), Clear), Clear >= 1);

		// Never block more than 3 of the 5 lanes at once: avoid-only objects within 100 m (by placement and by where the player meets them) cover at most 3 lanes.
		TArray<FTunnelTrafficPlacement> Avoid;
		for (const FTunnelTrafficPlacement& P : Track->TrafficPlacements) { if (IsAvoid(P.Type)) { Avoid.Add(P); } }
		T.TestTrue(FString::Printf(TEXT("There are avoid-only objects (%d)"), Avoid.Num()), Avoid.Num() > 0);
		int32 Bad = 0;
		for (const FTunnelTrafficPlacement& A : Avoid)
		{
			TSet<int32> ByPlacement, ByMeeting;
			for (const FTunnelTrafficPlacement& B : Avoid)
			{
				if (FMath::Abs(A.DistanceCm - B.DistanceCm) <= 10000.f) { ByPlacement.Add((int32)B.Lane); }
				if (FMath::Abs(MeetingCm(A) - MeetingCm(B)) <= 10000.f) { ByMeeting.Add((int32)B.Lane); }
			}
			if (ByPlacement.Num() > 3 || ByMeeting.Num() > 3)
			{
				if (++Bad <= 5) { T.AddError(FString::Printf(TEXT("At %.0f cm avoid-only objects within 100 m cover %d / %d lanes (max 3)"), A.DistanceCm, ByPlacement.Num(), ByMeeting.Num())); }
			}
		}
		T.TestEqual(TEXT("No spot blocks more than 3 lanes"), Bad, 0);
		return true;
	}

	inline bool CheckPlacementRules(FAutomationTestBase& T, const FSpec& S)
	{
		ATunnelTrack* Track = LoadTrack(T, S.MapPath);
		if (!Track) { return false; }
		const float Len = Track->GetLengthCm();
		const float Safe = Track->GetSafeStartLengthCm();
		int32 Bad = 0;
		auto Err = [&](const FString& M) { if (++Bad <= 12) { T.AddError(M); } };
		for (const FTunnelTrafficPlacement& P : Track->TrafficPlacements)
		{
			const FTrafficSpec Spec = FTrafficSpec::For(P.Type);
			const float Meet = MeetingCm(P);
			if (P.DistanceCm < Safe || Meet < Safe) { Err(FString::Printf(TEXT("Type %d at %.0f cm (meets at %.0f) is inside the first 5 s (%.0f)"), (int32)P.Type, P.DistanceCm, Meet, Safe)); }
			if (Spec.bAvoidOnly && (P.DistanceCm < 10.f * Cruise || Meet < 10.f * Cruise)) { Err(FString::Printf(TEXT("Avoid-only type %d at %.0f cm (meets at %.0f) is inside the first 10 s (110000)"), (int32)P.Type, P.DistanceCm, Meet)); }
			if (P.DistanceCm > Len - 15000.f || Meet > Len - 15000.f) { Err(FString::Printf(TEXT("Type %d at %.0f cm (meets at %.0f) is inside the last 150 m (tunnel %.0f)"), (int32)P.Type, P.DistanceCm, Meet, Len)); }
			const FTunnelFrame F = Track->GetTunnelFrameAt(P.DistanceCm);
			const FVector2D Dir = P.DriftDir.GetSafeNormal();
			for (float Sign : { -1.f, 0.f, 1.f })
			{
				const FVector At = Track->GetLanePosition(P.Lane, P.DistanceCm) + (F.Right * Dir.X + F.Up * Dir.Y) * (Sign * P.DriftAmplitudeCm);
				if (!Track->IsInside(At, Spec.RadiusCm)) { Err(FString::Printf(TEXT("Type %d at %.0f cm lane %d leaves the tube (drift %.0f)"), (int32)P.Type, P.DistanceCm, (int32)P.Lane, Sign * P.DriftAmplitudeCm)); break; }
			}
			const bool bShip = P.Type == ETrafficType::Civilian || P.Type == ETrafficType::Cargo || P.Type == ETrafficType::StarCruiser;
			if (bShip && (P.SpeedCmPerSec == 0.f || FMath::Abs(P.SpeedCmPerSec) >= Cruise)) { Err(FString::Printf(TEXT("Ship at %.0f cm has speed %.0f: must move, slower than cruise"), P.DistanceCm, P.SpeedCmPerSec)); }
			if (P.Type == ETrafficType::StarCruiser && FMath::Abs(P.SpeedCmPerSec) > 0.5f * Cruise) { Err(FString::Printf(TEXT("Star cruiser at %.0f cm is faster than half of cruise"), P.DistanceCm)); }
			if (P.Type == ETrafficType::LargeAsteroid && P.DriftAmplitudeCm != 0.f) { Err(TEXT("Large asteroids (ring boulders) are static")); }
		}
		T.TestEqual(TEXT("No placement rule broken"), Bad, 0);
		T.TestEqual(TEXT("No Enforcer traffic placements (Enforcers come only from encounters)"), CountType(Track, ETrafficType::Enforcer), 0);
		T.TestEqual(TEXT("No patrol Enforcer placements"), Track->PatrolPlacements.Num(), 0);
		return true;
	}

	inline bool CheckDensity(FAutomationTestBase& T, const FSpec& S)
	{
		ATunnelTrack* Track = LoadTrack(T, S.MapPath);
		if (!Track) { return false; }
		const float Len = Track->GetLengthCm();
		const float Avg = Track->TrafficPlacements.Num() / (Len / 10000.f);
		T.TestTrue(FString::Printf(TEXT("%s: %d placements over %.0f m is %.2f per 100 m, brief says %.1f..%.1f"), S.Label, Track->TrafficPlacements.Num(), Len / 100.f, Avg, S.AvgMin, S.AvgMax), Avg >= S.AvgMin && Avg <= S.AvgMax);
		float D = 0.f;
		PerHundredMetresBucket(Track, 0.f, 0.2f, D);
		T.TestTrue(FString::Printf(TEXT("Opening (0-20%%): %.2f per 100 m in %.1f..%.1f"), D, S.OpenMin, S.OpenMax), D >= S.OpenMin && D <= S.OpenMax);
		PerHundredMetresBucket(Track, 0.2f, 0.8f, D);
		T.TestTrue(FString::Printf(TEXT("Middle (20-80%%): %.2f per 100 m in %.1f..%.1f"), D, S.MidMin, S.MidMax), D >= S.MidMin && D <= S.MidMax);
		PerHundredMetresBucket(Track, 0.8f, 1.0f, D);
		T.TestTrue(FString::Printf(TEXT("Finale (80-100%%): %.2f per 100 m in %.1f..%.1f"), D, S.FinMin, S.FinMax), D >= S.FinMin && D <= S.FinMax);
		return true;
	}

	inline bool CheckMix(FAutomationTestBase& T, const FSpec& S)
	{
		ATunnelTrack* Track = LoadTrack(T, S.MapPath);
		if (!Track) { return false; }
		const int32 Destr = CountDestructible(Track), Cruisers = CountType(Track, ETrafficType::StarCruiser), Large = CountType(Track, ETrafficType::LargeAsteroid);
		T.TestTrue(FString::Printf(TEXT("Destructible traffic %d in %d..%d"), Destr, S.DestructibleMin, S.DestructibleMax), Destr >= S.DestructibleMin && Destr <= S.DestructibleMax);
		T.TestTrue(FString::Printf(TEXT("Star cruisers %d in %d..%d"), Cruisers, S.CruiserMin, S.CruiserMax), Cruisers >= S.CruiserMin && Cruisers <= S.CruiserMax);
		T.TestTrue(FString::Printf(TEXT("Large asteroids %d in %d..%d"), Large, S.LargeMin, S.LargeMax), Large >= S.LargeMin && Large <= S.LargeMax);
		T.TestTrue(FString::Printf(TEXT("Civilians (%d) and cargo (%d) and debris (%d) and medium asteroids (%d) are all present"), CountType(Track, ETrafficType::Civilian), CountType(Track, ETrafficType::Cargo), CountType(Track, ETrafficType::SmallDebris), CountType(Track, ETrafficType::MediumAsteroid)),
			CountType(Track, ETrafficType::Civilian) > 0 && CountType(Track, ETrafficType::Cargo) > 0 && CountType(Track, ETrafficType::SmallDebris) > 0 && CountType(Track, ETrafficType::MediumAsteroid) > 0);
		return true;
	}

	inline bool CheckGateChains(FAutomationTestBase& T, const FSpec& S)
	{
		ATunnelTrack* Track = LoadTrack(T, S.MapPath);
		if (!Track) { return false; }
		const float Len = Track->GetLengthCm();
		TArray<TArray<FTunnelGatePlacement>> Chains;
		int32 Loose = 0;
		SplitChains(Track, Chains, Loose);
		if (!T.TestEqual(TEXT("Number of gate chains (runs of 4 or more gates, neighbours within 600 m)"), Chains.Num(), S.Chains.Num())) { return false; }
		int32 InChains = 0, Expected = 0;
		for (int32 i = 0; i < Chains.Num(); ++i)
		{
			const float Frac = Chains[i][0].DistanceCm / Len;
			T.TestTrue(FString::Printf(TEXT("Chain %d starts at %.1f%% (brief: about %.0f%%)"), i + 1, Frac * 100.f, S.Chains[i].Frac * 100.f), FMath::Abs(Frac - S.Chains[i].Frac) <= ChainFracTol);
			T.TestEqual(FString::Printf(TEXT("Chain %d gate count"), i + 1), Chains[i].Num(), S.Chains[i].Gates);
			T.TestTrue(FString::Printf(TEXT("Chain %d has 4 to 6 gates"), i + 1), Chains[i].Num() >= 4 && Chains[i].Num() <= 6);
			InChains += Chains[i].Num();
			Expected += S.Chains[i].Gates;
		}
		T.TestEqual(TEXT("Gates in chains in total"), InChains, Expected);
		T.TestTrue(FString::Printf(TEXT("Loose (floating) gates %d, at most %d"), Loose, S.MaxLooseGates), Loose <= S.MaxLooseGates);
		T.TestEqual(TEXT("Total gate placements"), Track->GatePlacements.Num(), Expected + Loose);

		TSet<int32> Lanes;
		for (const FTunnelGatePlacement& G : Track->GatePlacements)
		{
			Lanes.Add((int32)G.Lane);
			const FTunnelFrame F = Track->GetTunnelFrameAt(G.DistanceCm);
			T.TestTrue(FString::Printf(TEXT("Gate at %.0f cm is inside the tube (hoop radius 900)"), G.DistanceCm),
				Track->IsInside(Track->GetLanePosition(G.Lane, G.DistanceCm) + F.Right * G.OffsetCm.X + F.Up * G.OffsetCm.Y, 900.f));
			T.TestTrue(TEXT("Gate inside the tunnel length"), G.DistanceCm > 0.f && G.DistanceCm < Len);
		}
		T.TestTrue(FString::Printf(TEXT("Gates sit in at least 4 of the 5 lanes (%d)"), Lanes.Num()), Lanes.Num() >= 4);
		return true;
	}

	inline bool CheckGateSpacing(FAutomationTestBase& T, const FSpec& S)
	{
		ATunnelTrack* Track = LoadTrack(T, S.MapPath);
		if (!Track) { return false; }
		TArray<TArray<FTunnelGatePlacement>> Chains;
		int32 Loose = 0;
		SplitChains(Track, Chains, Loose);
		int32 Bad = 0;
		for (int32 c = 0; c < Chains.Num(); ++c)
		{
			for (int32 i = 1; i < Chains[c].Num(); ++i)
			{
				const float Gap = Chains[c][i].DistanceCm - Chains[c][i - 1].DistanceCm;
				if (Gap < 30000.f || Gap > 55000.f) { if (++Bad <= 8) { T.AddError(FString::Printf(TEXT("Chain %d gate %d: spacing %.0f m, brief says about 330 to 500 m (2 to 3 s at boost)"), c + 1, i + 1, Gap / 100.f)); } }
				const FVector2D A = GateLateral(Track, Chains[c][i - 1]), B = GateLateral(Track, Chains[c][i]);
				const float Off = FVector2D::Distance(A, B);
				if (Off < 1200.f) { if (++Bad <= 8) { T.AddError(FString::Printf(TEXT("Chain %d gate %d: only %.0f cm from the previous gate across the tunnel (needs a lane or height offset, at least 1200)"), c + 1, i + 1, Off)); } }
			}
		}
		T.TestEqual(TEXT("Every chain gate is 330 to 500 m (with tolerance 300 to 550) after the last and offset by a lane or height"), Bad, 0);
		return true;
	}

	inline bool CheckChainCadence(FAutomationTestBase& T, const FSpec& S, float MaxStartToStartSec)
	{
		ATunnelTrack* Track = LoadTrack(T, S.MapPath);
		if (!Track) { return false; }
		const float Len = Track->GetLengthCm();
		TArray<TArray<FTunnelGatePlacement>> Chains;
		int32 Loose = 0;
		SplitChains(Track, Chains, Loose);
		if (!T.TestTrue(TEXT("Has chains"), Chains.Num() > 0)) { return false; }
		const float Window = 30.f * Cruise;
		float PrevEnd = 0.f;
		for (int32 c = 0; c < Chains.Num(); ++c)
		{
			const float Start = Chains[c][0].DistanceCm;
			T.TestTrue(FString::Printf(TEXT("A chain at least every 30 s: %.1f s of flying before chain %d"), (Start - PrevEnd) / Cruise, c + 1), Start - PrevEnd <= Window);
			if (c > 0) { T.TestTrue(FString::Printf(TEXT("Chain %d starts %.1f s after chain %d (max %.0f s)"), c + 1, (Start - Chains[c - 1][0].DistanceCm) / Cruise, c, MaxStartToStartSec), Start - Chains[c - 1][0].DistanceCm <= MaxStartToStartSec * Cruise); }
			PrevEnd = Chains[c].Last().DistanceCm;
		}
		T.TestTrue(FString::Printf(TEXT("%.1f s of flying after the last chain"), (Len - PrevEnd) / Cruise), Len - PrevEnd <= Window);
		return true;
	}

	inline bool CheckEncounters(FAutomationTestBase& T, const FSpec& S)
	{
		UWorld* World = nullptr;
		ATunnelTrack* Track = LoadTrack(T, S.MapPath, &World);
		if (!Track) { return false; }
		TArray<AEnforcerEncounter*> Es;
		for (TActorIterator<AEnforcerEncounter> It(World); It; ++It) { Es.Add(*It); }
		if (!T.TestEqual(TEXT("Exactly this many encounters"), Es.Num(), S.Encounters.Num())) { return false; }
		Es.Sort([](const AEnforcerEncounter& A, const AEnforcerEncounter& B) { return A.DistanceCm < B.DistanceCm; });
		const float Len = Track->GetLengthCm();
		for (int32 i = 0; i < Es.Num(); ++i)
		{
			const FEncRow& R = S.Encounters[i];
			const AEnforcerEncounter* E = Es[i];
			const float Frac = E->DistanceCm / Len;
			T.TestTrue(FString::Printf(TEXT("%s: at %.1f%% of the tunnel"), R.Name, Frac * 100.f), FMath::Abs(Frac - R.Frac) <= EncFracTol);
			T.TestTrue(FString::Printf(TEXT("%s: the entry style"), R.Name), E->Wave.Entry == R.Entry);
			T.TestEqual(FString::Printf(TEXT("%s: saucers"), R.Name), E->Wave.Saucers, R.Saucers);
			T.TestEqual(FString::Printf(TEXT("%s: cruisers"), R.Name), E->Wave.Cruisers, R.Cruisers);
			if (i > 0)
			{
				T.TestTrue(FString::Printf(TEXT("%s: %.1f%% after the previous trigger (min %.0f%%) so a wave can end first"), R.Name, (E->DistanceCm - Es[i - 1]->DistanceCm) / Len * 100.f, S.MinWaveSpacingFrac * 100.f),
					E->DistanceCm - Es[i - 1]->DistanceCm >= S.MinWaveSpacingFrac * Len);
			}
		}
		return true;
	}

	inline bool CheckEncounterClearance(FAutomationTestBase& T, const FSpec& S)
	{
		UWorld* World = nullptr;
		ATunnelTrack* Track = LoadTrack(T, S.MapPath, &World);
		if (!Track) { return false; }
		const float Len = Track->GetLengthCm();
		const UEnforcerComponent* C = GetDefault<UEnforcerComponent>();
		int32 N = 0;
		for (TActorIterator<AEnforcerEncounter> It(World); It; ++It)
		{
			++N;
			T.TestTrue(FString::Printf(TEXT("Encounter at %.0f cm: not in the first 10 s (110000 cm)"), It->DistanceCm), It->DistanceCm >= 10.f * Cruise);
			T.TestTrue(FString::Printf(TEXT("Encounter at %.0f cm: the last 150 m stay clear (tunnel %.0f)"), It->DistanceCm, Len), It->DistanceCm <= Len - 15000.f);
			if (It->Wave.Entry == EEncounterEntry::Roadblock)
			{
				T.TestTrue(TEXT("The roadblock's ships also lie before the last 150 m"), It->DistanceCm + C->RoadblockAheadCm <= Len - 15000.f);
			}
		}
		T.TestTrue(TEXT("There are encounters"), N > 0);
		return true;
	}

	inline bool CheckStarThresholds(FAutomationTestBase& T, const FSpec& S)
	{
		ATunnelTrack* Track = LoadTrack(T, S.MapPath);
		if (!Track) { return false; }
		if (!T.TestEqual(TEXT("Four thresholds (2, 3, 4 and 5 stars)"), Track->StarThresholds.Num(), 4)) { return false; }
		T.TestTrue(TEXT("The first threshold is above zero"), Track->StarThresholds[0] > 0.f);
		for (int32 i = 1; i < 4; ++i)
		{
			T.TestTrue(FString::Printf(TEXT("Threshold %d (%.0f) is above threshold %d (%.0f)"), i + 1, Track->StarThresholds[i], i, Track->StarThresholds[i - 1]), Track->StarThresholds[i] > Track->StarThresholds[i - 1]);
		}
		// The doc's best-line score is about 435 to 475 for a tunnel with a 68 s timer (score = time x 6 + pizza condition x 300), so a 5-star bar far above ~1000 or far below 100 was not calibrated.
		T.TestTrue(FString::Printf(TEXT("The 5-star bar (%.0f) is a calibrated number, not a placeholder (200 to 1000)"), Track->StarThresholds[3]), Track->StarThresholds[3] >= 200.f && Track->StarThresholds[3] <= 1000.f);
		// Cheapskate rule through the map's own bars: 10 percent harder.
		const float Top = Track->StarThresholds[3];
		T.TestEqual(TEXT("Cheapskate: just under 5 x1.1 earns 4 stars"), FRunScoring::ComputeStars(Top * 1.1f - 1.f, Track->StarThresholds, ECustomerType::Cheapskate, Track->ScoreTuning), 4);
		T.TestEqual(TEXT("Cheapskate: just over 5 x1.1 earns 5 stars"), FRunScoring::ComputeStars(Top * 1.1f + 1.f, Track->StarThresholds, ECustomerType::Cheapskate, Track->ScoreTuning), 5);
		T.TestEqual(TEXT("Everyone else: the 5-star bar itself earns 5 stars"), FRunScoring::ComputeStars(Top + 1.f, Track->StarThresholds, ECustomerType::Critic, Track->ScoreTuning), 5);
		T.TestNearlyEqual(TEXT("The map keeps the Cheapskate scale at 1.1 (no override)"), Track->ScoreTuning.CheapskateThresholdScale, 1.1f, 0.0001f);
		return true;
	}

	inline bool CheckFare(FAutomationTestBase& T, const FSpec& S)
	{
		ATunnelTrack* Track = LoadTrack(T, S.MapPath);
		if (!Track) { return false; }
		T.TestTrue(TEXT("Difficulty"), Track->Difficulty == S.Difficulty);
		T.TestEqual(TEXT("Fare of that difficulty"), FRunScoring::FareFor(Track->Difficulty), S.Fare);
		return true;
	}
}
