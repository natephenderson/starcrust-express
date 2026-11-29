#include "ScrapChunk.h"
#include "CrustBucketPawn.h"
#include "TunnelTrack.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"

AScrapChunk::AScrapChunk()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(RootComponent);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCastShadow(false);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (Cube.Succeeded()) { Mesh->SetStaticMesh(Cube.Object); }
	Mesh->SetRelativeScale3D(FVector(0.9f));
}

void AScrapChunk::InitChunk(int32 InValue, const FVector& Origin, const FVector& Direction, float PopRadiusCm)
{
	Value = FMath::Max(1, InValue);
	PopStart = Origin;
	PopOffset = Direction.GetSafeNormal() * PopRadiusCm;
	SetActorLocation(Origin);
	Age = 0.f;
	Spin = 200.f + 300.f * FMath::Frac(PopRadiusCm * 0.0137f);
	// A glowing gold chunk (HDR, so it blooms); a bigger one for a bigger value.
	const float Size = FMath::Clamp(0.7f + 0.12f * static_cast<float>(Value), 0.7f, 1.8f);
	Mesh->SetRelativeScale3D(FVector(Size));
	if (UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/T2/M_EnforcerBeam.M_EnforcerBeam"), nullptr, LOAD_Quiet | LOAD_NoWarn))
	{
		if (UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Base, this))
		{
			MID->SetVectorParameterValue(TEXT("Color"), FLinearColor(3.f, 2.2f, 0.4f));
			MID->SetScalarParameterValue(TEXT("Opacity"), 0.95f);
			Mesh->SetMaterial(0, MID);
		}
	}
}

void AScrapChunk::Spill(UWorld* World, const FVector& Where, int32 Total)
{
	if (!World || Total <= 0) { return; }
	// About one chunk per 5 scrap, at least 1: debris 1, civilian 1, cargo 3, saucer 5, cruiser 12.
	const int32 Count = FMath::Clamp(FMath::DivideAndRoundUp(Total, 5), 1, Total);
	FRandomStream Rng(static_cast<int32>(Where.X) * 31 + static_cast<int32>(Where.Y) * 17 + Total);
	int32 Left = Total;
	for (int32 i = 0; i < Count; ++i)
	{
		const int32 V = (i == Count - 1) ? Left : Left / (Count - i);
		Left -= V;
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (AScrapChunk* C = World->SpawnActor<AScrapChunk>(AScrapChunk::StaticClass(), Where, FRotator::ZeroRotator, Params))
		{
			C->InitChunk(V, Where, Rng.VRand(), Rng.FRandRange(250.f, 700.f));
		}
	}
}

ACrustBucketPawn* AScrapChunk::FindPawn()
{
	if (!PawnPtr.IsValid())
	{
		if (UWorld* World = GetWorld())
		{
			for (TActorIterator<ACrustBucketPawn> It(World); It; ++It) { PawnPtr = *It; break; }
		}
	}
	return PawnPtr.Get();
}

void AScrapChunk::Collect(ACrustBucketPawn* Pawn)
{
	bCollected = true;
	if (Pawn) { Pawn->NotifyScrapCollected(Value); }
	Destroy();
}

void AScrapChunk::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bCollected || bLost) { return; }
	Age += DeltaSeconds;
	Mesh->AddLocalRotation(FRotator(Spin, Spin * 0.6f, 0.f) * DeltaSeconds);
	ACrustBucketPawn* Pawn = FindPawn();
	if (!Pawn) { return; }

	const FVector ShipLoc = Pawn->GetActorLocation();
	const float PawnMove = bHaveLastPawnLoc && DeltaSeconds > UE_KINDA_SMALL_NUMBER ? static_cast<float>(FVector::Dist(ShipLoc, LastPawnLoc)) / DeltaSeconds : 0.f;
	LastPawnLoc = ShipLoc;
	bHaveLastPawnLoc = true;

	if (!bHoming)
	{
		// The pop: eases out to PopOffset, then the chunk sits where it is.
		const float T = PopSec > UE_KINDA_SMALL_NUMBER ? FMath::Clamp(Age / PopSec, 0.f, 1.f) : 1.f;
		SetActorLocation(PopStart + PopOffset * (1.f - FMath::Square(1.f - T)));
		if (FVector::Dist(GetActorLocation(), ShipLoc) <= Pawn->ScrapMagnetRadiusCm)
		{
			bHoming = true;
		}
	}
	if (bHoming)
	{
		const FVector Here = GetActorLocation();
		const FVector To = ShipLoc - Here;
		const double Dist = To.Size();
		const float Speed = HomingSpeedCmPerSec + PawnMove;
		const double Step = static_cast<double>(Speed) * DeltaSeconds;
		const double CollectRadius = FMath::Max(150.0, static_cast<double>(Pawn->GetShipRadius()));
		if (Dist <= CollectRadius || Dist <= Step)
		{
			Collect(Pawn);
			return;
		}
		SetActorLocation(Here + To / Dist * Step);
		return;
	}

	// Lost: more than ScrapMissBehindCm behind the ship along the tunnel.
	float Behind = 0.f;
	if (!TrackPtr.IsValid())
	{
		if (UWorld* World = GetWorld())
		{
			for (TActorIterator<ATunnelTrack> It(World); It; ++It) { TrackPtr = *It; break; }
		}
	}
	if (const ATunnelTrack* Track = TrackPtr.Get())
	{
		Behind = Track->GetClosestDistanceAlongTunnel(ShipLoc) - Track->GetClosestDistanceAlongTunnel(GetActorLocation());
	}
	else
	{
		Behind = static_cast<float>(FVector::DotProduct(ShipLoc - GetActorLocation(), Pawn->GetFlightModel().GetForward()));
	}
	if (Behind > Pawn->ScrapMissBehindCm)
	{
		bLost = true;
		Destroy();
	}
}
