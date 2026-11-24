#include "HeatComponent.h"
#include "EnforcerShip.h"
#include "TunnelTrack.h"
#include "CrustBucketPawn.h"
#include "TrafficObject.h"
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
	if (Event.Target && Event.Target->GetTrafficType() == ETrafficType::Enforcer)
	{
		AddHeat(OffenceHeat);
		if (AEnforcerShip* Ship = Cast<AEnforcerShip>(Event.Target))
		{
			Ship->Stagger(StaggerSec);
		}
	}
}

void UHeatComponent::OnLaserKill(const FLaserKillEvent& Event)
{
	if (Event.bRaisesHeat)
	{
		AddHeat(OffenceHeat);
	}
}

void UHeatComponent::Purge()
{
	Enforcers.RemoveAll([](AEnforcerShip* E) { return !IsValid(E); });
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

AEnforcerShip* UHeatComponent::SpawnEnforcer(EEnforcerKind Kind, float DistanceAlongTunnelCm)
{
	return SpawnChaser(Kind, DistanceAlongTunnelCm, CountLive());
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
		const int32 Slot = CountLive();
		const EEnforcerKind Kind = (GetHeatStars() >= 3 && !bHasCruiser) ? EEnforcerKind::Cruiser : EEnforcerKind::Patrol;
		bHasCruiser = bHasCruiser || Kind == EEnforcerKind::Cruiser;
		// They come in from behind and close up to their slot.
		if (!SpawnChaser(Kind, ShipDist - AEnforcerShip::SlotGapCm(Kind, Slot) - 4000.f, Slot))
		{
			break;
		}
	}
}

bool UHeatComponent::IsBeamOnPip() const
{
	for (const AEnforcerShip* E : Enforcers)
	{
		if (E && E->IsTractorBeamOn()) { return true; }
	}
	return false;
}

void UHeatComponent::BreakTractorBeams()
{
	for (AEnforcerShip* E : Enforcers)
	{
		if (E) { E->SetTractorBeam(false); }
	}
	ReacquireLeft = BeamReacquireDelaySec;
}

void UHeatComponent::ResetForRetry()
{
	Heat = 0.f;
	Peak = 0.f;
	SinceOffence = 1.0e6f;
	Progress = 0.f;
	ReacquireLeft = 0.f;
	bArriving = false;
	ArrivalLeft = 0.f;
	DestroyAllEnforcers();
}

void UHeatComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	Purge();
	SinceOffence += DeltaTime;

	ATunnelTrack* T = GetTrack();
	if (T && T->GetRunOutcome().bFinished)
	{
		// The run is over (fail or delivery): the Enforcers go and none come back. The heat and peak stay readable.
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
			if (CountLive() == 0)
			{
				bArriving = true;
				ArrivalLeft = ArrivalDelaySec;
			}
			else
			{
				SpawnArrivals();
			}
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
					SpawnChaser(EEnforcerKind::Cruiser, ShipDist - AEnforcerShip::SlotGapCm(EEnforcerKind::Cruiser, CountLive()) - 4000.f, CountLive());
				}
			}
		}
	}

	// Chasers that finished dropping back are gone.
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
	ReacquireLeft = FMath::Max(0.f, ReacquireLeft - DeltaTime);
	const bool bCanBeam = GetHeatStars() >= 3 && ReacquireLeft <= 0.f;
	for (AEnforcerShip* E : Enforcers)
	{
		if (!E) { continue; }
		const bool bOn = bCanBeam && E->GetKind() == EEnforcerKind::Cruiser && E->IsChasing()
			&& FVector::Dist(E->GetActorLocation(), Pawn->GetActorLocation()) <= TractorRangeCm;
		E->SetTractorBeam(bOn);
	}
	if (IsBeamOnPip())
	{
		Progress = FMath::Min(1.f, Progress + DeltaTime / FMath::Max(CaptureSec, KINDA_SMALL_NUMBER));
	}
	else
	{
		Progress = FMath::Max(0.f, Progress - DeltaTime / FMath::Max(CaptureDrainSec, KINDA_SMALL_NUMBER));
	}
	if (Progress >= 1.f)
	{
		for (AEnforcerShip* E : Enforcers) { if (E) { E->SetTractorBeam(false); } }
		if (T) { T->FailRun(ERunFailReason::Captured); }
	}
}
