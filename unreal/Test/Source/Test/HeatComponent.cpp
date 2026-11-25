#include "HeatComponent.h"
#include "EnforcerShip.h"
#include "TunnelTrack.h"
#include "CrustBucketPawn.h"
#include "TrafficObject.h"
#include "StyleDriveComponent.h"
#include "ShipFlightModel.h"
#include "Engine/World.h"
#include "EngineUtils.h"

UHeatComponent::UHeatComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UHeatComponent::BeginPlay()
{
	Super::BeginPlay();
	if (ACrustBucketPawn* Pawn = GetPawn())
	{
		if (!bBound)
		{
			bBound = true;
			Pawn->OnLaserBolt.AddUObject(this, &UHeatComponent::OnLaserBolt);
			Pawn->OnLaserKill.AddUObject(this, &UHeatComponent::OnLaserKill);
		}
	}
}

ACrustBucketPawn* UHeatComponent::GetPawn() const
{
	return Cast<ACrustBucketPawn>(GetOwner());
}

ATunnelTrack* UHeatComponent::GetTrack()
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

int32 UHeatComponent::GetHeatStars() const
{
	return FMath::Clamp(FMath::FloorToInt(Heat + 0.0001f), 0, FMath::FloorToInt(MaxHeat + 0.0001f));
}

void UHeatComponent::AddHeat(float Amount)
{
	if (!(Amount > 0.f))
	{
		return;
	}
	Heat = FMath::Clamp(Heat + Amount, 0.f, MaxHeat);
	Peak = FMath::Max(Peak, Heat);
	SinceOffence = 0.f;
}

void UHeatComponent::SetHeat(float Value)
{
	const float Target = FMath::Clamp(Value, 0.f, MaxHeat);
	if (Target > Heat)
	{
		AddHeat(Target - Heat);
	}
	else
	{
		Heat = Target;
		SinceOffence = 0.f;
	}
}

void UHeatComponent::OnLaserBolt(const FLaserBoltEvent& Event)
{
	// Every bolt that hits an Enforcer is a small offence (the killing bolt too; the kill adds EnforcerKillHeat on top).
	if (Event.Target && Event.Target->GetTrafficType() == ETrafficType::Enforcer)
	{
		AddHeat(EnforcerHitHeat);
	}
}

void UHeatComponent::OnLaserKill(const FLaserKillEvent& Event)
{
	if (Event.Type == ETrafficType::Enforcer)
	{
		// An Enforcer shot down: EnforcerKillHeat instead of the civilian OffenceHeat (no double count). It leaves the list at once.
		AddHeat(EnforcerKillHeat);
		SinceEnforcerDown = 0.f;
		if (AEnforcerShip* Ship = Cast<AEnforcerShip>(Event.Object))
		{
			Enforcers.Remove(Ship);
		}
	}
	else if (Event.bRaisesHeat)
	{
		AddHeat(OffenceHeat);
	}
}

void UHeatComponent::Purge()
{
	Enforcers.RemoveAll([](AEnforcerShip* E) { return !IsValid(E) || E->IsDestroyed(); });
}

void UHeatComponent::DestroyAllEnforcers()
{
	for (AEnforcerShip* E : Enforcers) { if (IsValid(E)) { E->Destroy(); } }
	Enforcers.Reset();
}

void UHeatComponent::SendChasersAway()
{
	for (AEnforcerShip* E : Enforcers)
	{
		if (IsValid(E) && !E->IsLeaving())
		{
			E->BeginLeaving();
		}
	}
}

int32 UHeatComponent::CountLive() const
{
	int32 N = 0;
	for (const AEnforcerShip* E : Enforcers) { if (E && !E->IsLeaving()) { ++N; } }
	return N;
}

bool UHeatComponent::HasLiveCruiser() const
{
	for (const AEnforcerShip* E : Enforcers) { if (E && !E->IsLeaving() && E->GetKind() == EEnforcerKind::Cruiser) { return true; } }
	return false;
}

AEnforcerShip* UHeatComponent::SpawnChaser(EEnforcerKind Kind, float DistanceCm, int32 Slot)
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

int32 UHeatComponent::FreeSlot() const
{
	for (int32 Slot = 0; Slot < 16; ++Slot)
	{
		bool bTaken = false;
		for (const AEnforcerShip* E : Enforcers) { bTaken = bTaken || (E && !E->IsLeaving() && E->GetSlot() == Slot); }
		if (!bTaken) { return Slot; }
	}
	return 0;
}

AEnforcerShip* UHeatComponent::SpawnEnforcer(EEnforcerKind Kind, float DistanceAlongTunnelCm)
{
	return SpawnChaser(Kind, DistanceAlongTunnelCm, FreeSlot());
}

void UHeatComponent::SpawnArrivals()
{
	ATunnelTrack* T = GetTrack();
	ACrustBucketPawn* Pawn = GetPawn();
	if (!T || !Pawn)
	{
		return;
	}
	const float ShipDist = T->GetClosestDistanceAlongTunnel(Pawn->GetActorLocation());
	bool bHasCruiser = HasLiveCruiser();
	while (CountLive() < ChaserCount)
	{
		const int32 Slot = FreeSlot();
		const EEnforcerKind Kind = (GetHeatStars() >= 3 && !bHasCruiser) ? EEnforcerKind::Cruiser : EEnforcerKind::Patrol;
		bHasCruiser = bHasCruiser || Kind == EEnforcerKind::Cruiser;
		// They come in from AHEAD: they appear beyond their station and slow down onto it.
		const float Ahead = AEnforcerShip::StationAheadFor(Slot, StationAheadMinCm, StationAheadMaxCm) + 12000.f;
		if (!SpawnChaser(Kind, ShipDist + Ahead, Slot))
		{
			break;
		}
	}
}

float UHeatComponent::GetBeamChargeRemainingSec() const
{
	const AEnforcerShip* E = GetChargingEnforcer();
	return E ? E->GetBeamChargeRemainingSec() : 0.f;
}

float UHeatComponent::GetBeamChargeFraction() const
{
	const AEnforcerShip* E = GetChargingEnforcer();
	return E ? E->GetBeamChargeFraction() : 0.f;
}

AEnforcerShip* UHeatComponent::GetChargingEnforcer() const
{
	AEnforcerShip* Best = nullptr;
	for (AEnforcerShip* E : Enforcers)
	{
		if (E && !E->IsDestroyed() && E->IsBeamCharging() && (!Best || E->GetBeamChargeRemainingSec() < Best->GetBeamChargeRemainingSec())) { Best = E; }
	}
	return Best;
}

void UHeatComponent::ClearBeamState()
{
	bWindowOpen = false;
	WindowLeft = 0.f;
	for (AEnforcerShip* E : Enforcers)
	{
		if (E) { E->CancelBeamCharge(); E->SetTractorBeam(false); }
	}
}

void UHeatComponent::EscapeBeam()
{
	// Free: the window closes, every beam goes off and the Cruisers that fired wait before charging again.
	bWindowOpen = false;
	WindowLeft = 0.f;
	SinceDodged = 0.f;
	for (AEnforcerShip* E : Enforcers)
	{
		if (E && E->IsTractorBeamOn()) { E->BeginRecharge(BeamRechargeSec); }
		if (E) { E->SetTractorBeam(false); }
	}
}

void UHeatComponent::BreakTractorBeams()
{
	if (bWindowOpen) { EscapeBeam(); }
}

void UHeatComponent::FireBeam(AEnforcerShip* Cruiser)
{
	Cruiser->CancelBeamCharge();
	const ACrustBucketPawn* Pawn = GetPawn();
	// A barrel roll or style ability that is already running when the beam fires slips out of it at once.
	const bool bBusy = Pawn && (Pawn->GetFlightModel().IsBarrelRolling() || (Pawn->StyleDrive && Pawn->StyleDrive->IsAbilityActive()));
	Cruiser->SetTractorBeam(true);
	if (bBusy && !bWindowOpen)
	{
		EscapeBeam();
		return;
	}
	if (!bWindowOpen)
	{
		bWindowOpen = true;
		WindowLeft = BeamEscapeWindowSec;
	}
}

void UHeatComponent::ResetForRetry()
{
	Heat = 0.f;
	Peak = 0.f;
	SinceOffence = 1.0e6f;
	SinceDodged = 1.0e6f;
	SinceEnforcerDown = 1.0e6f;
	bWindowOpen = false;
	WindowLeft = 0.f;
	bArriving = false;
	ArrivalLeft = 0.f;
	DestroyAllEnforcers();
}

void UHeatComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	Purge();
	SinceOffence += DeltaTime;
	SinceDodged += DeltaTime;
	SinceEnforcerDown += DeltaTime;

	ATunnelTrack* T = GetTrack();
	if (T && T->GetRunOutcome().bFinished)
	{
		// The run is over (fail or delivery): the Enforcers go and none come back. The heat and peak stay readable.
		ClearBeamState();
		if (Enforcers.Num() > 0) { DestroyAllEnforcers(); }
		bArriving = false;
		return;
	}

	// Decay: nothing for DecayDelaySec after the last offence, then continuously one star per DecaySecPerStar.
	if (Heat > 0.f && SinceOffence > DecayDelaySec)
	{
		const float DecayDt = FMath::Min(DeltaTime, SinceOffence - DecayDelaySec);
		Heat = FMath::Max(0.f, Heat - DecayDt / FMath::Max(DecaySecPerStar, KINDA_SMALL_NUMBER));
	}

	const int32 Stars = GetHeatStars();
	if (T && GetPawn())
	{
		if (Stars < 1)
		{
			SendChasersAway();
		}
		if (Stars >= 1 && CountLive() < ChaserCount && !bArriving)
		{
			// The first arrivals, and the replacements for a ship that was shot down, come after the arrival delay.
			bArriving = true;
			ArrivalLeft = ArrivalDelaySec;
		}
		if (bArriving)
		{
			ArrivalLeft -= DeltaTime;
			if (ArrivalLeft <= 0.f)
			{
				bArriving = false;
				SpawnArrivals();
			}
		}
		if (Stars >= 3 && CountLive() > 0)
		{
			if (!HasLiveCruiser())
			{
				if (ACrustBucketPawn* Pawn = GetPawn())
				{
					const float ShipDist = T->GetClosestDistanceAlongTunnel(Pawn->GetActorLocation());
					const int32 Slot = FreeSlot();
					SpawnChaser(EEnforcerKind::Cruiser, ShipDist + AEnforcerShip::StationAheadFor(Slot, StationAheadMinCm, StationAheadMaxCm) + 12000.f, Slot);
				}
			}
		}
	}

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

	TickBeams(DeltaTime);
}

void UHeatComponent::TickBeams(float DeltaTime)
{
	ACrustBucketPawn* Pawn = GetPawn();
	ATunnelTrack* T = GetTrack();
	if (!Pawn)
	{
		return;
	}
	const bool bThree = GetHeatStars() >= 3;

	// The window: it runs out without an escape and the ship is captured.
	if (bWindowOpen)
	{
		bool bAnyBeam = false;
		for (const AEnforcerShip* E : Enforcers) { bAnyBeam = bAnyBeam || (E && E->IsTractorBeamOn()); }
		if (!bAnyBeam)
		{
			// The Cruiser that fired was destroyed: the beam is gone with it.
			bWindowOpen = false;
			WindowLeft = 0.f;
		}
		else
		{
			WindowLeft -= DeltaTime;
			if (WindowLeft <= 0.f)
			{
				ClearBeamState();
				if (T) { T->FailRun(ERunFailReason::Captured); }
				return;
			}
		}
	}

	for (AEnforcerShip* E : Enforcers)
	{
		if (!E || E->IsDestroyed()) { continue; }
		E->TickBeamTimers(DeltaTime);
		if (E->GetKind() != EEnforcerKind::Cruiser) { continue; }
		if (E->IsBeamCharging())
		{
			if (!bThree || !E->IsOnStation() || E->IsLeaving())
			{
				E->CancelBeamCharge();
			}
			else if (E->GetBeamChargeRemainingSec() <= 0.f)
			{
				FireBeam(E);
			}
		}
		else if (bThree && !bWindowOpen && !E->IsTractorBeamOn() && E->IsOnStation() && E->GetBeamRechargeRemainingSec() <= 0.f
			&& FVector::Dist(E->GetActorLocation(), Pawn->GetActorLocation()) <= TractorRangeCm)
		{
			E->BeginBeamCharge(BeamChargeSec);
		}
	}
}
