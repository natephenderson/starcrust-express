#include "EnforcerEncounter.h"
#include "EnforcerComponent.h"
#include "TunnelTrack.h"
#include "CrustBucketPawn.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "UObject/ConstructorHelpers.h"

AEnforcerEncounter::AEnforcerEncounter()
{
	PrimaryActorTick.bCanEverTick = true;
	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
	// A greybox marker for the editor (hidden in game): a flat blue-ish slab across the tunnel where the trigger sits.
	Marker = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Marker"));
	Marker->SetupAttachment(Root);
	Marker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Marker->SetCastShadow(false);
	Marker->SetHiddenInGame(true);
	Marker->SetRelativeScale3D(FVector(0.5f, 20.f, 20.f));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		Marker->SetStaticMesh(CubeMesh.Object);
	}
}

void AEnforcerEncounter::BeginPlay()
{
	Super::BeginPlay();
	GetTrack();
}

ATunnelTrack* AEnforcerEncounter::GetTrack()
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

ACrustBucketPawn* AEnforcerEncounter::GetPawn()
{
	if (!Pawn.IsValid())
	{
		if (UWorld* World = GetWorld())
		{
			for (TActorIterator<ACrustBucketPawn> It(World); It; ++It)
			{
				Pawn = *It;
				break;
			}
		}
	}
	return Pawn.Get();
}

void AEnforcerEncounter::InitOnTrack(ATunnelTrack* InTrack, float InDistanceCm, const FEnforcerWave& InWave)
{
	Track = InTrack;
	DistanceCm = InDistanceCm;
	Wave = InWave;
	bTriggered = false;
	TriggeredEpoch = -1;
	SnapToTrack();
}

void AEnforcerEncounter::SnapToTrack()
{
	if (ATunnelTrack* T = GetTrack())
	{
		const FTunnelFrame F = T->GetTunnelFrameAt(FMath::Clamp(DistanceCm, 0.f, T->GetLengthCm()));
		SetActorLocationAndRotation(F.Center, FRotationMatrix::MakeFromXZ(F.Forward, F.Up).Rotator());
	}
}

bool AEnforcerEncounter::HasTriggered() const
{
	if (!bTriggered) { return false; }
	const ACrustBucketPawn* P = Pawn.Get();
	return !P || !P->EnforcerComp || P->EnforcerComp->GetRunEpoch() == TriggeredEpoch;
}

void AEnforcerEncounter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	ATunnelTrack* T = GetTrack();
	ACrustBucketPawn* P = GetPawn();
	if (!T || !P || !P->EnforcerComp) { return; }
	UEnforcerComponent* C = P->EnforcerComp;
	if (bTriggered && TriggeredEpoch != C->GetRunEpoch())
	{
		// A retry: armed again.
		bTriggered = false;
	}
	if (bTriggered || !T->IsRunOn()) { return; }
	if (T->GetClosestDistanceAlongTunnel(P->GetActorLocation()) >= DistanceCm)
	{
		bTriggered = true;
		TriggeredEpoch = C->GetRunEpoch();
		C->RequestWave(Wave);
	}
}
