#include "EnforcerComponent.h"
#include "EnforcerEncounter.h"
#include "EnforcerShip.h"
#include "TunnelTrack.h"
#include "StarcrustAudio.h"
#include "CrustBucketPawn.h"
#include "TrafficObject.h"
#include "StyleDriveComponent.h"
#include "ShipFlightModel.h"
#include "Engine/World.h"
#include "EngineUtils.h"

UEnforcerComponent::UEnforcerComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UEnforcerComponent::BeginPlay()
{
	Super::BeginPlay();
	if (ACrustBucketPawn* Pawn = GetPawn())
	{
		if (!bBound)
		{
			bBound = true;
			Pawn->OnLaserKill.AddUObject(this, &UEnforcerComponent::OnLaserKill);
		}
	}
}

ACrustBucketPawn* UEnforcerComponent::GetPawn() const
{
	return Cast<ACrustBucketPawn>(GetOwner());
}

ATunnelTrack* UEnforcerComponent::GetTrack()
{
	if (!Track.IsValid())
	{
		if (UWorld* World = GetWorld())
		{
			for (TActorIterator<ATunnelTrack> It(World); It; ++It)
			{
				Track = *It;
				break;
			}
		}
	}
	return Track.Get();
}

bool UEnforcerComponent::IsRunOn()
{
	const ATunnelTrack* T = GetTrack();
	return T && T->IsRunOn();
}

void UEnforcerComponent::OnLaserKill(const FLaserKillEvent& Event)
{
	if (Event.Type == ETrafficType::Enforcer)
	{
		// An Enforcer shot down: it leaves the list at once.
		SinceEnforcerDown = 0.f;
		if (AEnforcerShip* Ship = Cast<AEnforcerShip>(Event.Object))
		{
			Enforcers.Remove(Ship);
		}
	}
}

void UEnforcerComponent::Purge()
{
	Enforcers.RemoveAll([](AEnforcerShip* E) { return !IsValid(E) || E->IsDestroyed(); });
}

void UEnforcerComponent::DestroyAllEnforcers()
{
	for (AEnforcerShip* E : Enforcers) { if (IsValid(E)) { E->Destroy(); } }
	Enforcers.Reset();
}

void UEnforcerComponent::ClearBeamState()
{
	for (AEnforcerShip* E : Enforcers)
	{
		if (E) { E->CancelBeamCharge(); E->SetTractorBeam(false); }
	}
}

void UEnforcerComponent::ClearWaves()
{
	Waves.Reset();
	PendingWaves.Reset();
}

AEnforcerShip* UEnforcerComponent::SpawnShip(EEnforcerKind Kind, float DistanceCm, int32 Slot)
{
	ATunnelTrack* T = GetTrack();
	ACrustBucketPawn* Pawn = GetPawn();
	UWorld* World = GetWorld();
	if (!T || !Pawn || !World || T->GetLengthCm() <= 0.f)
	{
		return nullptr;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AEnforcerShip* E = World->SpawnActor<AEnforcerShip>(AEnforcerShip::StaticClass(), FTransform::Identity, Params);
	if (!E)
	{
		return nullptr;
	}
	E->InitChaser(this, T, Pawn, Kind, FMath::Clamp(DistanceCm, 0.f, T->GetLengthCm()), Slot);
	Enforcers.Add(E);
	return E;
}

int32 UEnforcerComponent::FreeSlot() const
{
	for (int32 Slot = 0; Slot < 16; ++Slot)
	{
		bool bTaken = false;
		for (const AEnforcerShip* E : Enforcers) { bTaken = bTaken || (E && !E->IsLeaving() && E->GetSlot() == Slot); }
		if (!bTaken) { return Slot; }
	}
	return 0;
}

AEnforcerShip* UEnforcerComponent::SpawnEnforcer(EEnforcerKind Kind, float DistanceAlongTunnelCm)
{
	return SpawnShip(Kind, DistanceAlongTunnelCm, FreeSlot());
}

float UEnforcerComponent::GetBeamChargeRemainingSec() const
{
	const AEnforcerShip* E = GetChargingEnforcer();
	return E ? E->GetBeamChargeRemainingSec() : 0.f;
}

float UEnforcerComponent::GetBeamChargeFraction() const
{
	const AEnforcerShip* E = GetChargingEnforcer();
	return E ? E->GetBeamChargeFraction() : 0.f;
}

AEnforcerShip* UEnforcerComponent::GetChargingEnforcer() const
{
	AEnforcerShip* Best = nullptr;
	for (AEnforcerShip* E : Enforcers)
	{
		if (E && !E->IsDestroyed() && E->IsBeamCharging() && (!Best || E->GetBeamChargeRemainingSec() < Best->GetBeamChargeRemainingSec())) { Best = E; }
	}
	return Best;
}

AEnforcerShip* UEnforcerComponent::GetLockdownShip() const
{
	return bLocked ? LockShip.Get() : nullptr;
}

void UEnforcerComponent::ResetForRetry()
{
	++RunEpoch;
	SinceEnforcerDown = 1.0e6f;
	SinceBroken = 1.0e6f;
	SinceBeamFired = 1.0e6f;
	ImmunityLeft = 0.f;
	LockdownCount = 0;
	EndLockdownState();
	WavesStarted = 0;
	ClearWaves();
	DestroyAllEnforcers();
	LastChargeTickSec = -1;
	FStarcrustAudio::SetEnforcerActive(false);
	FStarcrustAudio::StopLoop(FName(TEXT("SFX_TRACTOR_HUM_LOOP")));
}

void UEnforcerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	FStarcrustAudio::SetEnforcerActive(false);
	FStarcrustAudio::StopLoop(FName(TEXT("SFX_TRACTOR_HUM_LOOP")));
	Super::EndPlay(EndPlayReason);
}

void UEnforcerComponent::SyncAudio(float DeltaTime)
{
	// The stem layer follows the waves; the tractor hum runs from the start of a charge to the end of the lockdown; the charge ticks once per whole second left.
	FStarcrustAudio::SetEnforcerActive(IsWaveActive());
	const FName Hum(TEXT("SFX_TRACTOR_HUM_LOOP"));
	const bool bCharging = IsBeamCharging();
	if (bCharging || bLocked) { FStarcrustAudio::StartLoop(Hum); }
	else { FStarcrustAudio::StopLoop(Hum); }
	if (bCharging)
	{
		const int32 WholeSec = FMath::CeilToInt(GetBeamChargeRemainingSec());
		if (WholeSec > 0 && WholeSec != LastChargeTickSec) { FStarcrustAudio::PlaySfx(FName(TEXT("SFX_TRACTOR_TICK"))); }
		LastChargeTickSec = WholeSec;
	}
	else
	{
		LastChargeTickSec = -1;
	}
	FStarcrustAudio::Advance(DeltaTime);
}

// ------------------------------------------------------------------------------------------------ waves

float UEnforcerComponent::GetWaveElapsedSec() const
{
	return Waves.Num() > 0 ? Waves.Last().Elapsed : 0.f;
}

int32 UEnforcerComponent::CountLive(const FWaveRun& Run)
{
	int32 N = 0;
	for (const TWeakObjectPtr<AEnforcerShip>& S : Run.Ships)
	{
		const AEnforcerShip* E = S.Get();
		if (E && !E->IsDestroyed()) { ++N; }
	}
	return N;
}

int32 UEnforcerComponent::GetWaveShipsLive() const
{
	int32 N = 0;
	for (const FWaveRun& Run : Waves) { N += CountLive(Run); }
	return N;
}

void UEnforcerComponent::RequestWave(const FEnforcerWave& Wave)
{
	ACrustBucketPawn* Pawn = GetPawn();
	if (!Pawn || !IsRunOn() || Pawn->IsBlownUp())
	{
		return;
	}
	FPendingWave W;
	W.Cruisers = FMath::Max(0, Wave.Cruisers);
	W.Saucers = FMath::Max(0, Wave.Saucers);
	W.DelaySec = FMath::Max(0.f, Wave.SpawnDelaySec);
	W.Entry = static_cast<uint8>(Wave.Entry);
	W.Side = static_cast<uint8>(Wave.Side);
	// Speed: a ship going fast when it triggers a wave meets more saucers (more targets, more scrap).
	if (Pawn->GetFlightModel().GetSpeed() >= EncounterSpeedBonusFactor * Pawn->TopSpeed)
	{
		W.Saucers += FMath::Max(0, EncounterSpeedBonusSaucers);
	}
	if (W.Cruisers + W.Saucers <= 0)
	{
		return;
	}
	W.WaitLeft = EncounterWaitMaxSec;
	if (Waves.Num() == 0 && PendingWaves.Num() == 0)
	{
		StartWave(W);
	}
	else
	{
		PendingWaves.Add(W);
	}
}

void UEnforcerComponent::StartWave(const FPendingWave& W)
{
	++WavesStarted;
	FWaveRun Run;
	Run.Cruisers = W.Cruisers;
	Run.Saucers = W.Saucers;
	Run.DelaySec = W.DelaySec;
	Run.Entry = W.Entry;
	Run.Side = W.Side;
	Run.NextSpawnIn = 0.f;
	// Roadblocks are anchored to where the ship was when the wave started, whatever the delays between the ships.
	if (const ATunnelTrack* T = GetTrack())
	{
		if (const ACrustBucketPawn* Pawn = GetPawn())
		{
			Run.Anchor = T->GetClosestDistanceAlongTunnel(Pawn->GetActorLocation());
		}
	}
	Waves.Add(Run);
	FStarcrustAudio::PlaySfx(FName(TEXT("SFX_ENFORCER_SIREN")));
	// The first ship appears on this frame, the rest one SpawnDelaySec apart.
	TickWaves(0.f);
}

void UEnforcerComponent::SpawnWaveShip(FWaveRun& Run, int32 Index)
{
	ATunnelTrack* T = GetTrack();
	ACrustBucketPawn* Pawn = GetPawn();
	if (!T || !Pawn) { return; }
	const bool bCruiser = Index < Run.Cruisers;
	const EEnforcerKind Kind = bCruiser ? EEnforcerKind::Cruiser : EEnforcerKind::Patrol;
	const int32 Sub = bCruiser ? Index : Index - Run.Cruisers;   // the number among its own kind
	const float Sign = Run.Side == static_cast<uint8>(EEncounterSide::Right) ? 1.f : -1.f;
	const float ShipDist = T->GetClosestDistanceAlongTunnel(Pawn->GetActorLocation());
	const EEncounterEntry Entry = static_cast<EEncounterEntry>(Run.Entry);

	float Dist = ShipDist;
	float Right = 0.f, Up = 0.f;
	float TellSec = 0.f;
	bool bPark = false, bBlock = false;
	// Angles around the tunnel, measured from the Right axis, spread so ships of one wave do not sit on top of each other.
	auto OnWall = [&](float Radial, float AngleDeg, float& OutRight, float& OutUp)
	{
		OutRight = Sign * Radial * FMath::Cos(FMath::DegreesToRadians(AngleDeg));
		OutUp = Radial * FMath::Sin(FMath::DegreesToRadians(AngleDeg));
	};
	switch (Entry)
	{
	case EEncounterEntry::Stakeout:
	{
		// Parked on the wall just ahead of the ship, standing still along the tunnel; the lights are on for StakeoutTellSec, then they launch.
		Dist = ShipDist + 3000.f + 1500.f * (Index % 5);
		OnWall(0.75f * T->GetRadiusAt(Dist), -40.f + 40.f * (Index % 3), Right, Up);
		bPark = true;
		TellSec = FMath::Max(StakeoutTellSec, 0.01f);
		break;
	}
	case EEncounterEntry::Station:
	{
		// The police station: the squad pulls out of the wall well ahead on the side, the Cruiser first.
		Dist = ShipDist + 16000.f + 1200.f * Index;
		OnWall(0.8f * T->GetRadiusAt(Dist), -30.f + 30.f * (Index % 3), Right, Up);
		break;
	}
	case EEncounterEntry::OnRamp:
	{
		// The side tube joins beside the ship: near the wall, level with the ship, then the patrol merges ahead.
		const float Ahead = ((Index % 2) == 0 ? 1.f : -1.f) * (1500.f + 800.f * (Index / 2));
		Dist = ShipDist + Ahead;
		OnWall(0.8f * T->GetRadiusAt(Dist), -20.f + 20.f * (Index % 3), Right, Up);
		break;
	}
	case EEncounterEntry::Roadblock:
	default:
	{
		// Cruisers across the lanes with a gap between them, saucers in front of the block; all stand still until the ship comes up to them.
		bPark = true;
		bBlock = true;
		if (bCruiser)
		{
			Dist = Run.Anchor + RoadblockAheadCm;
			const float R = T->GetRadiusAt(Dist);
			const float Slot = (Sub % 2 == 0 ? -1.f : 1.f) * (1.f + (Sub / 2));
			Right = Sign * Slot * 0.35f * R * (Run.Cruisers == 1 ? -1.f : 1.f);
			Up = 0.f;
		}
		else
		{
			Dist = Run.Anchor + RoadblockAheadCm - 3000.f - 1500.f * (Sub / 2);
			const float R = T->GetRadiusAt(Dist);
			Right = 0.f;
			Up = (Sub % 2 == 0 ? 1.f : -1.f) * 0.45f * R;
		}
		break;
	}
	}

	AEnforcerShip* E = SpawnShip(Kind, Dist, FreeSlot());
	if (!E) { return; }
	if (bPark)
	{
		E->ParkAt(Dist, Right, Up, TellSec, bBlock);
	}
	else
	{
		E->StartAt(Dist, Right, Up);
	}
	Run.Ships.Add(E);
}

void UEnforcerComponent::TickWaves(float DeltaTime)
{
	// Pending waves wait for the running one (at most EncounterWaitMaxSec from their trigger).
	for (FPendingWave& P : PendingWaves) { P.WaitLeft -= DeltaTime; }

	for (int32 w = Waves.Num() - 1; w >= 0; --w)
	{
		FWaveRun& Run = Waves[w];
		Run.Elapsed += DeltaTime;
		Run.NextSpawnIn -= DeltaTime;
		while (Run.Spawned < Run.Total() && Run.NextSpawnIn <= 0.f)
		{
			SpawnWaveShip(Run, Run.Spawned);
			++Run.Spawned;
			Run.NextSpawnIn += Run.DelaySec;
			if (Run.DelaySec <= 0.f) { Run.NextSpawnIn = 0.f; }
		}
		const bool bAllOut = Run.Spawned >= Run.Total();
		if (Run.Elapsed >= EncounterMaxSec)
		{
			// Time is up: the survivors peel away.
			for (TWeakObjectPtr<AEnforcerShip>& S : Run.Ships)
			{
				if (AEnforcerShip* E = S.Get())
				{
					if (!E->IsDestroyed()) { E->CancelBeamCharge(); E->BeginLeaving(); }
				}
			}
			Waves.RemoveAt(w);
		}
		else if (bAllOut && CountLive(Run) == 0)
		{
			Waves.RemoveAt(w);
		}
	}

	while (PendingWaves.Num() > 0 && (Waves.Num() == 0 || PendingWaves[0].WaitLeft <= 0.f))
	{
		const FPendingWave Next = PendingWaves[0];
		PendingWaves.RemoveAt(0);
		StartWave(Next);
	}
}

// ------------------------------------------------------------------------------------------------ the beam

void UEnforcerComponent::FireBeam(AEnforcerShip* Cruiser)
{
	SinceBeamFired = 0.f;
	Cruiser->CancelBeamCharge();
	ACrustBucketPawn* Pawn = GetPawn();
	if (Pawn && Pawn->IsParryUp())
	{
		// The shield is up when the beam connects: a perfect parry.
		PerfectParry(Cruiser);
		return;
	}
	if (!Pawn || Pawn->IsBlownUp() || IsBeamImmune() || bLocked)
	{
		// The ship is immune (or already held): the beam has no effect, and that Cruiser waits its cooldown.
		Cruiser->SetTractorBeam(false);
		Cruiser->BeginCooldown(BeamCooldownSec);
		return;
	}
	StartLockdown(Cruiser);
}

void UEnforcerComponent::PerfectParry(AEnforcerShip* Cruiser)
{
	Cruiser->SetTractorBeam(false);
	Cruiser->DestroyNow();
	Enforcers.Remove(Cruiser);
	SinceEnforcerDown = 0.f;
	if (ACrustBucketPawn* Pawn = GetPawn())
	{
		Pawn->NotifyPerfectParry();
	}
}

void UEnforcerComponent::StartLockdown(AEnforcerShip* Cruiser)
{
	ACrustBucketPawn* Pawn = GetPawn();
	bLocked = true;
	LockShip = Cruiser;
	BreakProgress = 0.f;
	LockSeconds = 0.f;
	++LockdownCount;
	FStarcrustAudio::PlaySfx(FName(TEXT("SFX_LOCKDOWN_STRAIN")));
	LockStartSpeed = Pawn ? Pawn->GetFlightModel().GetSpeed() : 0.f;
	Cruiser->Release();
	Cruiser->SetTractorBeam(true);
}

void UEnforcerComponent::EndLockdownState()
{
	if (AEnforcerShip* S = LockShip.Get()) { S->SetTractorBeam(false); }
	LockShip.Reset();
	bLocked = false;
	BreakProgress = 0.f;
	LockSeconds = 0.f;
}

void UEnforcerComponent::MashBoostTap()
{
	if (!bLocked) { return; }
	BreakProgress = FMath::Min(1.f, BreakProgress + BreakPerTap);
	if (BreakProgress >= 1.f - 1.0e-4f)
	{
		BreakLockdown();
	}
}

void UEnforcerComponent::BreakLockdown()
{
	if (!bLocked) { return; }
	AEnforcerShip* Ship = LockShip.Get();
	EndLockdownState();
	ImmunityLeft = BeamImmunitySec;
	SinceBroken = 0.f;
	if (Ship) { Ship->BeginCooldown(BeamCooldownSec); }
}

void UEnforcerComponent::TickLockdown(float DeltaTime)
{
	ImmunityLeft = FMath::Max(0.f, ImmunityLeft - DeltaTime);
	if (!bLocked) { return; }
	ACrustBucketPawn* Pawn = GetPawn();
	AEnforcerShip* Ship = LockShip.Get();
	if (!Pawn || Pawn->IsBlownUp()) { EndLockdownState(); return; }
	if (!Ship || Ship->IsDestroyed())
	{
		// The Cruiser is gone: the beam snaps.
		BreakLockdown();
		return;
	}
	LockSeconds += DeltaTime;
	BreakProgress = FMath::Max(0.f, BreakProgress - BreakDecayPerSec * DeltaTime);
	// Hull drains continuously and ignores the post-hit invulnerability.
	Pawn->ApplyLockdownDamage(LockdownDamagePerSec * Pawn->GetMaxHull() * DeltaTime);
	if (Pawn->IsBlownUp()) { EndLockdownState(); }
}

void UEnforcerComponent::TickBeams(float DeltaTime)
{
	ACrustBucketPawn* Pawn = GetPawn();
	if (!Pawn)
	{
		return;
	}
	const TArray<AEnforcerShip*> Snapshot = Enforcers;   // a perfect parry removes a ship from the list while we walk it
	for (AEnforcerShip* E : Snapshot)
	{
		if (!IsValid(E) || E->IsDestroyed()) { continue; }
		E->TickBeamTimers(DeltaTime);
		if (E->GetKind() != EEnforcerKind::Cruiser) { continue; }
		if (E->IsBeamCharging())
		{
			if (E->IsLeaving() || !E->CanHoldCharge() || Pawn->IsBlownUp())
			{
				E->CancelBeamCharge();
			}
			else if (E->GetBeamChargeRemainingSec() <= 0.f)
			{
				FireBeam(E);
			}
		}
		else if (!bLocked && !Pawn->IsBlownUp() && !E->IsLeaving() && !E->IsTractorBeamOn() && E->GetBeamCooldownRemainingSec() <= 0.f)
		{
			const float Dist = static_cast<float>(FVector::Dist(E->GetActorLocation(), Pawn->GetActorLocation()));
			// Station Cruisers take turns: only one beam counts down at a time (the ring and the cue show one). Roadblock Cruisers charge together.
			const bool bStation = E->IsOnStation() && Dist <= TractorRangeCm && !IsBeamCharging() && SinceBeamFired >= BeamGapSec;
			// A roadblock Cruiser charges from where it is parked once the ship is close enough (and has not passed it).
			const bool bBlock = E->IsRoadblock() && E->IsParked() && E->GetAheadCm() > 0.f && Dist <= RoadblockChargeRangeCm;
			if (bStation || bBlock)
			{
				E->BeginBeamCharge(BeamChargeSec);
			}
		}
	}
}

void UEnforcerComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	Purge();
	SinceEnforcerDown += DeltaTime;
	SinceBroken += DeltaTime;
	SinceBeamFired += DeltaTime;

	ATunnelTrack* T = GetTrack();
	if (T && T->GetRunOutcome().bFinished)
	{
		// The run is over (fail or delivery): the lockdown, the waves and the Enforcers go and none come back.
		ClearBeamState();
		EndLockdownState();
		ClearWaves();
		if (Enforcers.Num() > 0) { DestroyAllEnforcers(); }
		SyncAudio(DeltaTime);
		return;
	}

	TickWaves(DeltaTime);

	// Enforcers that finished flying off are gone.
	for (int32 i = Enforcers.Num() - 1; i >= 0; --i)
	{
		AEnforcerShip* E = Enforcers[i];
		if (!IsValid(E) || E->IsLeaveDone())
		{
			if (IsValid(E)) { E->Destroy(); }
			Enforcers.RemoveAt(i);
		}
	}

	TickLockdown(DeltaTime);
	TickBeams(DeltaTime);
	SyncAudio(DeltaTime);
}
