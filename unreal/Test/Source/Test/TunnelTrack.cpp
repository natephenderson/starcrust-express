#include "TunnelTrack.h"
#include "ProfileStore.h"
#include "StarcrustAudio.h"
#include "StarcrustSaveGame.h"
#include "MetaRules.h"
#include "CrustBucketPawn.h"
#include "DeliveryOrder.h"
#include "StyleDriveComponent.h"
#include "PlorzodShop.h"
#include "TrafficObject.h"
#include "CargoCloud.h"
#include "ScrapChunk.h"
#include "EnforcerComponent.h"
#include "BoostGate.h"
#include "Components/DynamicMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "DynamicMesh/DynamicMesh3.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "EngineUtils.h"
#include "Algo/BinarySearch.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	constexpr int32 SubdivisionsPerSegment = 16;
	constexpr int32 RingSides = 24;
	constexpr float MeshStepCm = 1500.f;
	constexpr int32 RingSegmentCount = 16;
	constexpr float RingDesignRadius = 2000.f;

	UMaterialInterface* LoadQuiet(const TCHAR* Path)
	{
		return LoadObject<UMaterialInterface>(nullptr, Path, nullptr, LOAD_Quiet | LOAD_NoWarn);
	}

	/** Catmull-Rom position and derivative (per unit t) for the span P1..P2. */
	FVector CatmullPos(const FVector& P0, const FVector& P1, const FVector& P2, const FVector& P3, double T)
	{
		const double T2 = T * T, T3 = T2 * T;
		return 0.5 * ((2.0 * P1) + (-P0 + P2) * T + (2.0 * P0 - 5.0 * P1 + 4.0 * P2 - P3) * T2 + (-P0 + 3.0 * P1 - 3.0 * P2 + P3) * T3);
	}

	FVector CatmullTangent(const FVector& P0, const FVector& P1, const FVector& P2, const FVector& P3, double T)
	{
		const double T2 = T * T;
		return 0.5 * ((-P0 + P2) + 2.0 * (2.0 * P0 - 5.0 * P1 + 4.0 * P2 - P3) * T + 3.0 * (-P0 + 3.0 * P1 - 3.0 * P2 + P3) * T2);
	}
}

// ------------------------------------------------------------------------------------------------ drop ring

ATunnelDropRing::ATunnelDropRing()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostPhysics;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Blockout = CreateDefaultSubobject<USceneComponent>(TEXT("Blockout"));
	Blockout->SetupAttachment(RootComponent);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Mat(TEXT("/Game/Art/M1/MI_ShopLit.MI_ShopLit"));

	// A chunky hoop of boxes in the plane the ship flies through (YZ), like the Pepperoni Ring but yellow. No collision.
	const float Tangent = 2.f * PI * RingDesignRadius / RingSegmentCount * 1.15f;
	for (int32 i = 0; i < RingSegmentCount; ++i)
	{
		const float AngleDeg = 360.f * i / RingSegmentCount;
		const float A = FMath::DegreesToRadians(AngleDeg);
		UStaticMeshComponent* Seg = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Seg%02d"), i));
		Seg->SetupAttachment(Blockout);
		if (Cube.Succeeded()) { Seg->SetStaticMesh(Cube.Object); }
		if (Mat.Succeeded()) { Seg->SetMaterial(0, Mat.Object); }
		Seg->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Seg->SetCastShadow(false);
		Seg->SetRelativeLocation(FVector(0.f, RingDesignRadius * FMath::Cos(A), RingDesignRadius * FMath::Sin(A)));
		Seg->SetRelativeRotation(FRotator(0.f, 0.f, -AngleDeg - 90.f));
		Seg->SetRelativeScale3D(FVector(3.f, Tangent / 100.f, 3.f));
		Segments.Add(Seg);
	}
}

void ATunnelDropRing::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Blockout->SetRelativeScale3D(FVector(RadiusCm / RingDesignRadius));
}

void ATunnelDropRing::SetTrack(ATunnelTrack* InTrack)
{
	Track = InTrack;
}

void ATunnelDropRing::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	for (TActorIterator<ACrustBucketPawn> Pawn(World); Pawn; ++Pawn)
	{
		const FVector Now = Pawn->GetActorLocation();
		const FVector* Previous = LastPositions.Find(*Pawn);
		const bool bCrossing = Previous && FMath::Abs(FVector::DotProduct((Now - *Previous).GetSafeNormal(), GetActorForwardVector())) > 0.05;
		if (!bDelivered && bCrossing && Track && Track->GetActiveOrder() && !Track->GetActiveOrder()->IsComplete()
			&& FHatchRing::SegmentPassesThrough(GetActorLocation(), GetActorForwardVector(), RadiusCm, *Previous, Now))
		{
			bDelivered = true;
			Track->NotifyRingCrossed();
		}
		LastPositions.Add(*Pawn, Now);
	}
}

// ------------------------------------------------------------------------------------------------ track

ATunnelTrack::ATunnelTrack()
{
	PrimaryActorTick.bCanEverTick = true;
	// After the pawn (pre-physics): at the end of every world tick the ship is back inside the tube.
	PrimaryActorTick.TickGroup = TG_PostPhysics;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
	// Starting thresholds for 2 / 3 / 4 / 5 stars (T-060; final tuning is T-061). A clean run at cruise with no style scores about
	// 15 s x 10 + 100 hull = 250 and lands on 3 stars; 5 stars (750) needs a fast, stylish line (see work/T-060/handoff.md).
	StarThresholds = { 100.f, 300.f, 410.f, 435.f };   // round 7, calibrated with the autopilot (work/T-091/handoff.md)

	// The glass shell is a dynamic mesh built from the centre line (transient: rebuilt, never saved with the level).
	Shell = CreateDefaultSubobject<UDynamicMeshComponent>(TEXT("Shell"), true);
	Shell->SetupAttachment(Root);
	Shell->SetCollisionProfileName(TEXT("NoCollision"));
	Shell->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Shell->SetGenerateOverlapEvents(false);
	Shell->SetCastShadow(false);
	Shell->SetCanEverAffectNavigation(false);

	// T-119: the kit meshes, imported by Scripts/import_art.py. Without them (a project that has not imported yet) the components stay empty.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> RibAsset(TEXT("/Game/Art/M3/SM_Tunnel_Rib.SM_Tunnel_Rib"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> RibMajorAsset(TEXT("/Game/Art/M3/SM_Tunnel_RibMajor.SM_Tunnel_RibMajor"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> RailAsset(TEXT("/Game/Art/M3/SM_Tunnel_Rail.SM_Tunnel_Rail"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> DeckAsset(TEXT("/Game/Art/M3/SM_Tunnel_Deck.SM_Tunnel_Deck"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> DashAsset(TEXT("/Game/Art/M3/SM_Tunnel_LaneMarking.SM_Tunnel_LaneMarking"));
	auto MakeKit = [this](const TCHAR* Name, UStaticMesh* Mesh)
	{
		UHierarchicalInstancedStaticMeshComponent* C = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(Name, true);
		C->SetupAttachment(Root);
		if (Mesh) { C->SetStaticMesh(Mesh); }
		C->SetCollisionProfileName(TEXT("NoCollision"));
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetGenerateOverlapEvents(false);
		C->SetCastShadow(false);
		C->SetCanEverAffectNavigation(false);
		return C;
	};
	RibsMinor = MakeKit(TEXT("RibsMinor"), RibAsset.Object);
	RibsMajor = MakeKit(TEXT("RibsMajor"), RibMajorAsset.Object);
	Rails = MakeKit(TEXT("Rails"), RailAsset.Object);
	DeckPieces = MakeKit(TEXT("DeckPieces"), DeckAsset.Object);
	LaneDashes = MakeKit(TEXT("LaneDashes"), DashAsset.Object);
}

void ATunnelTrack::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Rebuild();
}

void ATunnelTrack::BeginPlay()
{
	Super::BeginPlay();
	EnsureDropRing();
	if (DropRing) { DropRing->SetTrack(this); }
	SpawnShellOccluder();
	if (SpawnedTraffic.Num() == 0 && SpawnedGates.Num() == 0 && (TrafficPlacements.Num() > 0 || GatePlacements.Num() > 0 || PatrolPlacements.Num() > 0))
	{
		StartTrafficStream(0.f);
	}
	if (bAutoStartRun && !ActiveOrder)
	{
		StartRun();
	}
}

void ATunnelTrack::SpawnShellOccluder()
{
	// T-149: the translucent shell writes no scene depth, so a vehicle behind the tunnel wall would still be outlined. A separate actor (the track itself never renders custom depth)
	// carries a copy of the shell mesh that is invisible in the main pass but writes custom depth with stencil 2; the ink pass outlines stencil 1 (vehicles) only,
	// so a vehicle hidden by the shell loses its outline.
	UWorld* World = GetWorld();
	if (!World || !World->IsGameWorld() || !Shell || !Shell->GetMesh() || Shell->GetMesh()->TriangleCount() == 0) { return; }
	FActorSpawnParameters Params;
	Params.ObjectFlags |= RF_Transient;
	AActor* Holder = World->SpawnActor<AActor>(AActor::StaticClass(), GetActorTransform(), Params);
	if (!Holder) { return; }
	UDynamicMeshComponent* Occ = NewObject<UDynamicMeshComponent>(Holder, TEXT("ShellOccluder"));
	Holder->SetRootComponent(Occ);
	Occ->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Occ->SetGenerateOverlapEvents(false);
	Occ->SetCastShadow(false);
	Occ->SetMesh(FDynamicMesh3(*Shell->GetMesh()));
	Occ->SetRenderInMainPass(false);
	Occ->SetRenderCustomDepth(true);
	Occ->SetCustomDepthStencilValue(2);
	Occ->RegisterComponent();
	Holder->SetActorTransform(GetActorTransform());
	Holder->AttachToActor(this, FAttachmentTransformRules::KeepWorldTransform);
}

void ATunnelTrack::BuildFromPoints(const TArray<FVector>& WorldPoints, float RadiusCm)
{
	TArray<FTunnelRadiusKey> Profile;
	Profile.Add(FTunnelRadiusKey{0.f, RadiusCm});
	BuildFromPoints(WorldPoints, Profile);
}

void ATunnelTrack::BuildFromPoints(const TArray<FVector>& WorldPoints, const TArray<FTunnelRadiusKey>& Profile)
{
	ControlPoints = WorldPoints;
	RadiusProfile = Profile;
	Rebuild();
	if (UWorld* World = GetWorld(); World && World->IsGameWorld())
	{
		EnsureDropRing();
	}
}

void ATunnelTrack::Rebuild()
{
	bSampled = false;
	Samples.Reset();
	EnsureSampled();
	RebuildMeshes();
	PlaceDropRing();
}

void ATunnelTrack::EnsureSampled() const
{
	if (!bSampled)
	{
		Resample();
	}
}

void ATunnelTrack::Resample() const
{
	bSampled = true;
	Samples.Reset();
	const int32 N = ControlPoints.Num();
	if (N < 2)
	{
		return;
	}

	// Phantom end points: a quadratic through the first (last) three points sets the end tangent, so a circle sampled evenly keeps its heading at the ends.
	auto Point = [&](int32 i) -> FVector
	{
		if (i >= 0 && i < N) { return ControlPoints[i]; }
		if (N == 2)
		{
			return i < 0 ? ControlPoints[0] - (ControlPoints[1] - ControlPoints[0]) : ControlPoints[1] + (ControlPoints[1] - ControlPoints[0]);
		}
		if (i < 0)
		{
			const FVector T0 = 2.0 * (ControlPoints[1] - ControlPoints[0]) - 0.5 * (ControlPoints[2] - ControlPoints[0]);
			return ControlPoints[1] - 2.0 * T0;
		}
		const FVector Tn = 2.0 * (ControlPoints[N - 1] - ControlPoints[N - 2]) - 0.5 * (ControlPoints[N - 1] - ControlPoints[N - 3]);
		return ControlPoints[N - 2] + 2.0 * Tn;
	};

	float Dist = 0.f;
	FVector Up = FVector::ZeroVector;
	for (int32 Seg = 0; Seg < N - 1; ++Seg)
	{
		const FVector P0 = Point(Seg - 1), P1 = Point(Seg), P2 = Point(Seg + 1), P3 = Point(Seg + 2);
		const int32 Count = (Seg == N - 2) ? SubdivisionsPerSegment + 1 : SubdivisionsPerSegment;
		for (int32 k = 0; k < Count; ++k)
		{
			const double T = static_cast<double>(k) / SubdivisionsPerSegment;
			FSample S;
			S.Pos = CatmullPos(P0, P1, P2, P3, T);
			FVector Tan = CatmullTangent(P0, P1, P2, P3, T);
			if (Tan.SizeSquared() < 1.0)
			{
				Tan = P2 - P1;
			}
			S.Fwd = Tan.GetSafeNormal();
			if (Samples.Num() > 0)
			{
				Dist += static_cast<float>(FVector::Dist(S.Pos, Samples.Last().Pos));
				// Parallel transport: carry Up along by the smallest rotation between the two headings.
				Up = FQuat::FindBetweenNormals(Samples.Last().Fwd, S.Fwd).RotateVector(Samples.Last().Up);
			}
			else
			{
				const FVector Ref = FMath::Abs(S.Fwd.Z) > 0.99 ? FVector::ForwardVector : FVector::UpVector;
				Up = Ref;
			}
			Up = (Up - S.Fwd * FVector::DotProduct(Up, S.Fwd)).GetSafeNormal();
			S.Up = Up;
			S.Dist = Dist;
			Samples.Add(S);
		}
	}
}

float ATunnelTrack::GetLengthCm() const
{
	EnsureSampled();
	return Samples.Num() > 0 ? Samples.Last().Dist : 0.f;
}

void ATunnelTrack::GetFrameVectorsAt(float DistanceCm, FVector& Center, FVector& Forward, FVector& Right, FVector& Up) const
{
	const FTunnelFrame F = GetTunnelFrameAt(DistanceCm);
	Center = F.Center; Forward = F.Forward; Right = F.Right; Up = F.Up;
}

FTunnelFrame ATunnelTrack::GetTunnelFrameAt(float DistanceCm) const
{
	EnsureSampled();
	FTunnelFrame F;
	if (Samples.Num() == 0)
	{
		return F;
	}
	const float D = FMath::Clamp(DistanceCm, 0.f, Samples.Last().Dist);
	int32 Hi = Algo::UpperBoundBy(Samples, D, &FSample::Dist);
	Hi = FMath::Clamp(Hi, 1, Samples.Num() - 1);
	const FSample& A = Samples[Hi - 1];
	const FSample& B = Samples[Hi];
	const float Span = B.Dist - A.Dist;
	const double Alpha = Span > KINDA_SMALL_NUMBER ? FMath::Clamp((D - A.Dist) / Span, 0.f, 1.f) : 0.0;
	F.Center = FMath::Lerp(A.Pos, B.Pos, Alpha);
	F.Forward = FMath::Lerp(A.Fwd, B.Fwd, Alpha).GetSafeNormal();
	const FVector Up = FMath::Lerp(A.Up, B.Up, Alpha);
	F.Up = (Up - F.Forward * FVector::DotProduct(Up, F.Forward)).GetSafeNormal();
	F.Right = FVector::CrossProduct(F.Up, F.Forward).GetSafeNormal();
	return F;
}

float ATunnelTrack::GetRadiusAt(float DistanceCm) const
{
	if (RadiusProfile.Num() == 0)
	{
		return DefaultRadiusCm;
	}
	if (DistanceCm <= RadiusProfile[0].DistanceCm)
	{
		return RadiusProfile[0].RadiusCm;
	}
	for (int32 i = 1; i < RadiusProfile.Num(); ++i)
	{
		const FTunnelRadiusKey& B = RadiusProfile[i];
		if (DistanceCm <= B.DistanceCm)
		{
			const FTunnelRadiusKey& A = RadiusProfile[i - 1];
			const float Span = B.DistanceCm - A.DistanceCm;
			return Span > KINDA_SMALL_NUMBER ? FMath::Lerp(A.RadiusCm, B.RadiusCm, (DistanceCm - A.DistanceCm) / Span) : B.RadiusCm;
		}
	}
	return RadiusProfile.Last().RadiusCm;
}

bool ATunnelTrack::FindNearest(const FVector& Location, FNearest& Out) const
{
	EnsureSampled();
	const int32 Count = Samples.Num();
	if (Count < 2)
	{
		return false;
	}
	double BestSq = TNumericLimits<double>::Max();
	Out.bBeyondEnds = false;
	for (int32 i = 0; i < Count - 1; ++i)
	{
		const FVector A = Samples[i].Pos;
		const FVector AB = Samples[i + 1].Pos - A;
		const double LenSq = AB.SizeSquared();
		if (LenSq < KINDA_SMALL_NUMBER)
		{
			continue;
		}
		double T = FVector::DotProduct(Location - A, AB) / LenSq;
		// The tube continues straight past both ends.
		const double Lo = (i == 0) ? -TNumericLimits<double>::Max() : 0.0;
		const double Hi = (i == Count - 2) ? TNumericLimits<double>::Max() : 1.0;
		const bool bBeyond = (i == 0 && T < 0.0) || (i == Count - 2 && T > 1.0);
		T = FMath::Clamp(T, Lo, Hi);
		const FVector P = A + AB * T;
		const double Sq = FVector::DistSquared(Location, P);
		if (Sq < BestSq)
		{
			BestSq = Sq;
			Out.bBeyondEnds = bBeyond;
			Out.Closest = P;
			Out.Radial = Location - P;
			Out.Dist = Samples[i].Dist + static_cast<float>(FMath::Clamp(T, 0.0, 1.0) * FMath::Sqrt(LenSq));
		}
	}
	Out.Dist = FMath::Clamp(Out.Dist, 0.f, Samples.Last().Dist);
	return BestSq < TNumericLimits<double>::Max();
}

float ATunnelTrack::GetClosestDistanceAlongTunnel(const FVector& Location) const
{
	FNearest N;
	return FindNearest(Location, N) ? N.Dist : 0.f;
}

bool ATunnelTrack::IsInside(const FVector& Location, float MarginCm) const
{
	FNearest N;
	if (!FindNearest(Location, N))
	{
		return false;
	}
	return N.Radial.Size() < GetRadiusAt(N.Dist) - MarginCm;
}

FVector ATunnelTrack::ClampInside(const FVector& Location, float MarginCm) const
{
	FNearest N;
	if (!FindNearest(Location, N)) { return Location; }
	const double Limit = FMath::Max(0.0, GetRadiusAt(N.Dist) - MarginCm);
	const double R = N.Radial.Size();
	if (R <= Limit || R < UE_KINDA_SMALL_NUMBER) { return Location; }
	return N.Closest + N.Radial * (Limit / R);
}

FTransform ATunnelTrack::GetStartTransform() const
{
	const FTunnelFrame F = GetTunnelFrameAt(0.f);
	return FTransform(FRotationMatrix::MakeFromXZ(F.Forward, F.Up).ToQuat(), F.Center);
}

float ATunnelTrack::GetParSeconds() const
{
	return CruiseSpeedCmPerSec > KINDA_SMALL_NUMBER ? GetLengthCm() / CruiseSpeedCmPerSec : 0.f;
}

float ATunnelTrack::GetTimerSeconds() const
{
	return FDeliveryRules::ComputeTimer(GetLengthCm(), CruiseSpeedCmPerSec, TimerGraceSec);
}

FTunnelWallContact ATunnelTrack::ResolveWall(const FVector& Location, const FVector& Velocity, float ShipRadiusCm) const
{
	FTunnelWallContact C;
	C.Location = Location;
	C.Velocity = Velocity;
	FNearest N;
	if (!FindNearest(Location, N))
	{
		return C;
	}
	const double Radius = GetRadiusAt(N.Dist);
	const double Radial = N.Radial.Size();
	if (Radial + ShipRadiusCm <= Radius)
	{
		return C;
	}
	C.bHit = true;
	// Outward direction. On the centre line itself (only possible in a tube thinner than the ship) any perpendicular will do.
	FVector Out = N.Radial;
	if (Radial > 1.0e-3)
	{
		Out /= Radial;
	}
	else
	{
		Out = GetTunnelFrameAt(N.Dist).Up;
	}
	const double MaxRadial = FMath::Max(0.0, Radius - ShipRadiusCm);
	C.Location = Location - Out * (Radial - MaxRadial);
	const double Into = FVector::DotProduct(Velocity, Out);
	if (Into > 0.0)
	{
		C.ImpactSpeed = static_cast<float>(Into);
		C.Velocity = Velocity - Out * (Into * (1.0 + WallBounce));
	}
	return C;
}

// ------------------------------------------------------------------------------------------------ lanes, traffic and gates

FVector2D ATunnelTrack::GetLaneOffsetCm(ETunnelLane Lane, float DistanceCm) const
{
	switch (Lane)
	{
	case ETunnelLane::Left:   return FVector2D(-LaneOffsetCm, 0.0);
	case ETunnelLane::Right:  return FVector2D(LaneOffsetCm, 0.0);
	case ETunnelLane::Top:    return FVector2D(0.0, LaneOffsetCm);
	case ETunnelLane::Bottom: return FVector2D(0.0, -LaneOffsetCm);
	default:                  return FVector2D::ZeroVector;
	}
}

FVector ATunnelTrack::GetLanePosition(ETunnelLane Lane, float DistanceCm) const
{
	const FTunnelFrame F = GetTunnelFrameAt(DistanceCm);
	const FVector2D O = GetLaneOffsetCm(Lane, DistanceCm);
	return F.Center + F.Right * O.X + F.Up * O.Y;
}

void ATunnelTrack::ClearSpawnedPlacements()
{
	for (ATrafficObject* O : SpawnedTraffic) { if (IsValid(O)) { O->Destroy(); } }
	for (ABoostGate* G : SpawnedGates) { if (IsValid(G)) { G->Destroy(); } }
	SpawnedTraffic.Reset();
	SpawnedGates.Reset();
}

int32 ATunnelTrack::SpawnPlacements()
{
	bTrafficStream = false;
	ClearSpawnedPlacements();
	UWorld* World = GetWorld();
	if (!World)
	{
		return 0;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Params.ObjectFlags |= RF_Transient;   // built at play time from the placements, never saved into the level
	const float Safe = GetSafeStartLengthCm();
	for (const FTunnelTrafficPlacement& P : TrafficPlacements)
	{
		if (P.DistanceCm < Safe)
		{
			continue;
		}
		if (ATrafficObject* O = World->SpawnActor<ATrafficObject>(ATrafficObject::StaticClass(), FTransform::Identity, Params))
		{
			O->InitOnTrack(this, P.Type, P.Lane, P.DistanceCm, P.SpeedCmPerSec, P.DriftAmplitudeCm, P.DriftPeriodSec, P.DriftDir);
			SpawnedTraffic.Add(O);
		}
	}
	const int32 ClutterCount = SpawnedTraffic.Num();
	for (const FTunnelTrafficPlacement& P : PatrolPlacements)
	{
		if (P.DistanceCm < Safe)
		{
			continue;
		}
		if (ATrafficObject* O = World->SpawnActor<ATrafficObject>(ATrafficObject::StaticClass(), FTransform::Identity, Params))
		{
			O->InitOnTrack(this, ETrafficType::Enforcer, P.Lane, P.DistanceCm, P.SpeedCmPerSec, P.DriftAmplitudeCm, P.DriftPeriodSec, P.DriftDir);
			SpawnedTraffic.Add(O);
		}
	}
	for (const FTunnelGatePlacement& P : GatePlacements)
	{
		if (ABoostGate* G = World->SpawnActor<ABoostGate>(ABoostGate::StaticClass(), FTransform::Identity, Params))
		{
			G->InitOnTrack(this, P.Lane, P.DistanceCm, P.OffsetCm);
			SpawnedGates.Add(G);
		}
	}
	return ClutterCount;
}

int32 ATunnelTrack::StartTrafficStream(float PlayerDistanceCm)
{
	ClearSpawnedPlacements();
	UsedPlacements.Reset();
	UWorld* World = GetWorld();
	if (!World) { return 0; }
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Params.ObjectFlags |= RF_Transient;
	for (const FTunnelGatePlacement& P : GatePlacements)
	{
		if (ABoostGate* G = World->SpawnActor<ABoostGate>(ABoostGate::StaticClass(), FTransform::Identity, Params))
		{
			G->InitOnTrack(this, P.Lane, P.DistanceCm, P.OffsetCm);
			SpawnedGates.Add(G);
		}
	}
	bTrafficStream = true;
	return UpdateTrafficWindow(PlayerDistanceCm);
}

int32 ATunnelTrack::UpdateTrafficWindow(float PlayerDistanceCm)
{
	UWorld* World = GetWorld();
	if (!World) { return 0; }
	// 2. Despawn what fell behind (a moving object by where it is now); forget destroyed ones.
	const float Behind = PlayerDistanceCm - TrafficDespawnBehindCm;
	for (int32 i = SpawnedTraffic.Num() - 1; i >= 0; --i)
	{
		ATrafficObject* O = SpawnedTraffic[i];
		if (!IsValid(O)) { SpawnedTraffic.RemoveAtSwap(i); continue; }
		if (O->GetDistanceAlongTunnel() < Behind) { O->Destroy(); SpawnedTraffic.RemoveAtSwap(i); }
	}
	// 1. Spawn the never-used placements inside the window.
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Params.ObjectFlags |= RF_Transient;
	const float Safe = GetSafeStartLengthCm();
	const float Ahead = PlayerDistanceCm + TrafficSpawnAheadCm;
	int32 Spawned = 0;
	auto Visit = [&](const TArray<FTunnelTrafficPlacement>& List, int32 Base, bool bPatrol)
	{
		for (int32 i = 0; i < List.Num(); ++i)
		{
			const FTunnelTrafficPlacement& P = List[i];
			if (P.DistanceCm < Safe || P.DistanceCm < Behind || P.DistanceCm > Ahead || UsedPlacements.Contains(Base + i)) { continue; }
			UsedPlacements.Add(Base + i);
			if (ATrafficObject* O = World->SpawnActor<ATrafficObject>(ATrafficObject::StaticClass(), FTransform::Identity, Params))
			{
				O->InitOnTrack(this, bPatrol ? ETrafficType::Enforcer : P.Type, P.Lane, P.DistanceCm, P.SpeedCmPerSec, P.DriftAmplitudeCm, P.DriftPeriodSec, P.DriftDir);
				SpawnedTraffic.Add(O);
				++Spawned;
			}
		}
	};
	Visit(TrafficPlacements, 0, false);
	Visit(PatrolPlacements, TrafficPlacements.Num(), true);
	return Spawned;
}

// ------------------------------------------------------------------------------------------------ ships and the run

void ATunnelTrack::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	WallCooldownLeft = FMath::Max(0.f, WallCooldownLeft - DeltaSeconds);
	if (ActiveOrder && !ActiveOrder->IsComplete() && !RunOutcome.bFinished && !bRunAbandoned && !bRunPaused)
	{
		ActiveOrder->Tick(DeltaSeconds);
		// The last 10 seconds tick once per second (never while paused: this block does not run then).
		const float Left = ActiveOrder->GetRemaining();
		if (Left > 0.f && Left <= 10.f)
		{
			const int32 WholeSec = FMath::CeilToInt(Left);
			if (WholeSec != LastTimerTickSec)
			{
				LastTimerTickSec = WholeSec;
				FStarcrustAudio::PlaySfx(FName(TEXT("SFX_TIMER_TICK_LAST10")));
			}
		}
		if (ActiveOrder->GetRemaining() <= 0.f)
		{
			FailRun(ERunFailReason::OutOfTime);
		}
	}
	UpdateRunWalls(DeltaSeconds);
	if (bTrafficStream)
	{
		if (UWorld* World = GetWorld())
		{
			float Furthest = -1.f;
			for (TActorIterator<ACrustBucketPawn> It(World); It; ++It) { Furthest = FMath::Max(Furthest, GetClosestDistanceAlongTunnel(It->GetActorLocation())); }
			if (Furthest >= 0.f) { UpdateTrafficWindow(Furthest); }
		}
	}
}

void ATunnelTrack::UpdateRunWalls(float DeltaSeconds)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	for (TActorIterator<ACrustBucketPawn> It(World); It; ++It)
	{
		ACrustBucketPawn* Pawn = *It;
		if (!ShipIsInTubeVolume(Pawn)) { continue; }
		const FShipFlightModel& Flight = Pawn->GetFlightModel();
		const FVector Velocity = Flight.GetVelocity();
		const FTunnelWallContact C = ResolveWall(Pawn->GetActorLocation(), Velocity, Pawn->GetShipRadius());
		if (!C.bHit)
		{
			continue;
		}
		Pawn->ApplyTunnelWallResponse(C.Location, C.Velocity - Velocity);
		if (C.ImpactSpeed > 0.f)
		{
			// A scrape that keeps touching is one hit: the cooldown restarts on every contact frame.
			if (WallCooldownLeft <= 0.f && C.ImpactSpeed >= MinCountedImpactSpeed)
			{
				++WallHitCount;
				OnWallHit.Broadcast(C.ImpactSpeed);
				Pawn->ApplyHullDamage(WallHullDamage);
			}
			WallCooldownLeft = WallHitCooldown;
		}
	}
}

bool ATunnelTrack::ShipIsInTubeVolume(const ACrustBucketPawn* Pawn)
{
	if (!bClampOnlyInsideVolume) { return true; }
	const TWeakObjectPtr<const ACrustBucketPawn> Key(Pawn);
	FNearest N;
	if (!FindNearest(Pawn->GetActorLocation(), N))
	{
		ShipsInVolume.Remove(Key);
		return false;
	}
	const double Radius = GetRadiusAt(N.Dist);
	const double Radial = N.Radial.Size();
	if (ShipsInVolume.Contains(Key))
	{
		// Latched: the clamp keeps a ship inside the radius, so it can only leave through an end (or be moved away, e.g. a teleport).
		if (N.bBeyondEnds || Radial > Radius + 3.0 * Pawn->GetShipRadius()) { ShipsInVolume.Remove(Key); return false; }
		return true;
	}
	// Enters only between the end planes and fully inside the wall: a ship over the tube's roof in the open city never gets latched.
	if (!N.bBeyondEnds && Radial + Pawn->GetShipRadius() < Radius) { ShipsInVolume.Add(Key); return true; }
	return false;
}

bool ATunnelTrack::IsRunOn() const
{
	return ActiveOrder && !ActiveOrder->IsComplete() && !RunOutcome.bFinished && !bRunAbandoned;
}

UDeliveryOrder* ATunnelTrack::StartRun(int32 Fare)
{
	if (bPickCustomerFromRoster && FTunnelRegistry::GetRoster(FMetaRules::TunnelFor(Difficulty)).Num() > 0)
	{
		// A fresh launch uses the order card's pick (or rolls one); Retry keeps the run's customer.
		if (!bKeepRunCustomer) { RunCustomer = bHasPendingCustomer ? PendingCustomer : RollCustomer(); }
	}
	else
	{
		RunCustomer = CustomerType;
	}
	bHasPendingCustomer = false;
	const float Extra = RunCustomer == ECustomerType::SleepyHermit ? ScoreTuning.HermitExtraSeconds : 0.f;
	ActiveOrder = NewObject<UDeliveryOrder>(this);
	ActiveOrder->Start(Fare, GetTimerSeconds() + Extra);
	RunFare = Fare;
	RunOutcome = FTunnelRunOutcome();
	bRunAbandoned = false;
	SetRunPaused(false);
	LastTimerTickSec = INT32_MAX;
	// The flight loop of this tunnel (a retry keeps the one already playing), the Enforcer layer off, no pause duck.
	FStarcrustAudio::SetMusicPaused(false);
	FStarcrustAudio::SetMusic(FStarcrustAudio::FlightLoopFor(FMetaRules::TunnelFor(Difficulty)));
	FStarcrustAudio::SetEnforcerActive(false);
	LastPayout = FDeliveryPayout();
	if (DropRing) { DropRing->ResetDelivered(); }
	// The saved Garage levels reach the ship here, with a full hull (retry included). Changes to the profile mid-run wait for the next start.
	if (UWorld* World = GetWorld())
	{
		const TArray<int32>& Levels = FProfileStore::Get().UpgradeLevels;
		for (TActorIterator<ACrustBucketPawn> It(World); It; ++It)
		{
			It->ApplyUpgradeLevels(Levels);
			It->RestoreFullHull();
		}
	}
	return ActiveOrder;
}

ECustomerType ATunnelTrack::RollCustomer()
{
	const ETunnelId Id = FMetaRules::TunnelFor(Difficulty);
	if (bPickCustomerFromRoster && FTunnelRegistry::GetRoster(Id).Num() > 0)
	{
		PendingCustomer = FTunnelRegistry::PickCustomer(Id, FMath::FRand());
		bHasPendingCustomer = true;
		return PendingCustomer;
	}
	bHasPendingCustomer = false;
	return CustomerType;
}

ECustomerType ATunnelTrack::GetOrderCustomer() const
{
	return bHasPendingCustomer ? PendingCustomer : CustomerType;
}

FOrderCardInfo ATunnelTrack::GetOrderCard() const
{
	FOrderCardInfo C;
	C.Tunnel = FMetaRules::TunnelFor(Difficulty);
	C.Customer = GetOrderCustomer();
	C.CustomerUiId = FName(FRunScoring::CustomerUiId(C.Customer));
	C.QuirkUiId = FTunnelRegistry::QuirkUiId(C.Customer);
	C.Fare = FRunScoring::FareFor(Difficulty);
	C.TimerSec = GetTimerSeconds() + (C.Customer == ECustomerType::SleepyHermit ? ScoreTuning.HermitExtraSeconds : 0.f);
	return C;
}

void ATunnelTrack::AbandonRun()
{
	if (!IsRunOn()) { return; }
	bRunAbandoned = true;
	SetRunPaused(false);
	FStarcrustAudio::SetMusicPaused(false);
	FStarcrustAudio::SetEnforcerActive(false);
	FStarcrustAudio::StopLoop(FName(TEXT("SFX_TRACTOR_HUM_LOOP")));
}

void ATunnelTrack::SetRunPaused(bool bPaused)
{
	if (bPaused && !IsRunOn()) { return; }
	if (bRunPaused == bPaused) { return; }
	bRunPaused = bPaused;
	FStarcrustAudio::SetMusicPaused(bPaused);
	if (UWorld* World = GetWorld())
	{
		if (World->IsGameWorld()) { UGameplayStatics::SetGamePaused(World, bPaused); }
	}
}

UDeliveryOrder* ATunnelTrack::StartRun()
{
	return StartRun(FRunScoring::FareFor(Difficulty));
}

void ATunnelTrack::NotifyRingCrossed()
{
	if (ActiveOrder && !ActiveOrder->IsComplete() && !bRunAbandoned)
	{
		LastPayout = ActiveOrder->Complete();
		if (!RunOutcome.bFinished)
		{
			FinishRun(true, ERunFailReason::None);
		}
		OnDelivered.Broadcast(ActiveOrder->GetRemaining());
	}
}

void ATunnelTrack::FinishRun(bool bDelivered, ERunFailReason Reason)
{
	FTunnelRunOutcome O;
	O.bFinished = true;
	O.bDelivered = bDelivered;
	O.bFailed = !bDelivered;
	O.FailReason = bDelivered ? ERunFailReason::None : Reason;
	O.CustomerType = RunCustomer;
	O.SecondsRemaining = ActiveOrder ? ActiveOrder->GetRemaining() : 0.f;
	float MaxHull = 100.f;
	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<ACrustBucketPawn> It(World); It; ++It)
		{
			O.HullLeft = It->GetHull();
			MaxHull = It->GetMaxHull();
			O.HullDamageTaken = It->GetHullDamageTaken();
			O.PizzaCondition = It->GetPizzaCondition();
			O.ScrapCollected = It->GetScrap();
			break;
		}
	}
	O.ScrapCheddar = FRunScoring::ScrapToCheddar(O.ScrapCollected, ScoreTuning);

	UStarcrustSaveGame& Profile = FProfileStore::Get();
	O.RatingBefore = Profile.GetDriverRating();
	if (bDelivered)
	{
		FRunScoreInput In;
		In.SecondsLeft = FMath::Max(0.f, O.SecondsRemaining);
		In.PizzaCondition = O.PizzaCondition;
		In.Customer = RunCustomer;
		const FRunScoreTerms T = FRunScoring::ComputeScore(In, ScoreTuning);
		O.ScoreTime = T.Time; O.ScoreCondition = T.Condition; O.Score = T.Total;
		O.Stars = FRunScoring::ComputeStars(T.Total, StarThresholds, RunCustomer, ScoreTuning);
		// The pay uses the rating from before this review: the tip already rewards this run's stars, the multiplier rewards the history.
		const FRunPay Pay = FRunScoring::ComputePay(RunFare, O.Stars, O.RatingBefore, RunCustomer);
		O.Fare = Pay.Fare; O.Tip = Pay.Tip; O.PayMultiplier = Pay.Multiplier; O.Payout = Pay.Total;
			O.ElapsedSec = FMath::Max(0.f, (ActiveOrder ? ActiveOrder->GetTimerSec() : 0.f) - O.SecondsRemaining);
	}
	else
	{
		// Not delivered: 0 stars on the card. The customer's 1-star review still reaches the driver rating (below).
		O.Stars = 0;
	}

	const float TimerSec = ActiveOrder ? ActiveOrder->GetTimerSec() : 0.f;
	TArray<FName> Pool;
	if (!bDelivered || RunCustomer != ECustomerType::None)
	{
		Pool = FRunScoring::GetCommentPool(RunCustomer, O.Stars, O.FailReason);
	}
	else
	{
		// An untyped delivery: one line from the time pool and the pizza condition pool, by the run's bands (time and condition only).
		Pool = FRunScoring::GetTimePool(FRunScoring::TimeBand(O.SecondsRemaining, TimerSec, ScoreTuning));
		Pool.Append(FRunScoring::GetConditionPool(FRunScoring::ConditionBand(O.PizzaCondition, ScoreTuning)));
	}
	O.CommentId = Pool.Num() > 0 ? Pool[FMath::RandRange(0, Pool.Num() - 1)] : FName();
	O.CommentText = FRunScoring::GetCommentText(O.CommentId);
	// One log line per finished run: shows in packaged builds too, so a missing dialogue.csv (empty comment) is easy to spot.
	UE_LOG(LogTemp, Display, TEXT("Run finished: delivered=%d stars=%d score=%.1f time=%.1f condition=%.2f scrap=%d (%d Cheddar when sold) comment=%s '%s'"),
		bDelivered ? 1 : 0, O.Stars, O.Score, O.SecondsRemaining, O.PizzaCondition, O.ScrapCollected, O.ScrapCheddar, *O.CommentId.ToString(), *O.CommentText);
	FRunTagInput TagIn;
	TagIn.FailReason = O.FailReason;
	TagIn.bDelivered = bDelivered;
	TagIn.SecondsLeft = O.SecondsRemaining;
	TagIn.TimerSec = TimerSec;
	TagIn.PizzaCondition = O.PizzaCondition;
	O.Tags = FRunScoring::PickTags(TagIn, ScoreTuning);

	// One call puts the run into the profile: pay, banked scrap, the review (a fail counts 1 star), the tunnel record and unlocks. Then it autosaves.
	O.bNewBest = Profile.ApplyRunOutcome(FMetaRules::TunnelFor(Difficulty), O).bNewBest;
	O.RatingAfter = Profile.GetDriverRating();
	RunOutcome = O;
	FProfileStore::SaveActive();

	// Exactly one sting per run end (the review card and the fail screen play none): the drop cue and the win sting by stars, or the fail sting. The Enforcer layer goes off.
	FStarcrustAudio::SetEnforcerActive(false);
	if (bDelivered)
	{
		FStarcrustAudio::PlaySfx(FName(TEXT("SFX_DELIVERY_DROP_SUCCESS")));
		FStarcrustAudio::PlaySting(FStarcrustAudio::WinStingForStars(O.Stars));
	}
	else
	{
		FStarcrustAudio::PlaySting(FName(TEXT("MX_FAIL_FUNK")));
	}
}

void ATunnelTrack::FailRun(ERunFailReason Reason)
{
	if (Reason == ERunFailReason::None || RunOutcome.bFinished || bRunAbandoned || !ActiveOrder || ActiveOrder->IsComplete())
	{
		return;
	}
	FinishRun(false, Reason);
	const FTunnelRunOutcome Final = RunOutcome;
	OnRunFailed.Broadcast(Final);
}

void ATunnelTrack::ContinueRun()
{
	if (RunOutcome.bFinished && RunOutcome.bDelivered)
	{
		RestartRun();
	}
}

void ATunnelTrack::RestartRun()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	const FTransform Start = GetStartTransform();
	for (TActorIterator<ACrustBucketPawn> It(World); It; ++It)
	{
		It->ResetForRetry(Start);
	}
	for (TActorIterator<ACargoCloud> It(World); It; ++It)
	{
		It->Destroy();
	}
	for (TActorIterator<AScrapChunk> It(World); It; ++It)
	{
		It->Destroy();
	}
	WallHitCount = 0;
	WallCooldownLeft = 0.f;
	bKeepRunCustomer = true;
	StartRun(RunFare > 0 ? RunFare : DefaultFare);   // clears the outcome and the drop ring
	bKeepRunCustomer = false;
	StartTrafficStream(0.f);
}

// ------------------------------------------------------------------------------------------------ ring and meshes

void ATunnelTrack::EnsureDropRing()
{
	UWorld* World = GetWorld();
	if (DropRing || !World || GetLengthCm() <= 0.f)
	{
		return;
	}
	const FTunnelFrame End = GetTunnelFrameAt(GetLengthCm());
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	DropRing = World->SpawnActor<ATunnelDropRing>(ATunnelDropRing::StaticClass(), End.Center, FRotationMatrix::MakeFromXZ(End.Forward, End.Up).Rotator(), Params);
	if (DropRing) { DropRing->SetTrack(this); }
}

void ATunnelTrack::PlaceDropRing()
{
	if (!DropRing || GetLengthCm() <= 0.f)
	{
		return;
	}
	const FTunnelFrame End = GetTunnelFrameAt(GetLengthCm());
	DropRing->SetActorLocationAndRotation(End.Center, FRotationMatrix::MakeFromXZ(End.Forward, End.Up).Rotator());
	DropRing->SetTrack(this);
}

void ATunnelTrack::RebuildMeshes()
{
	using namespace UE::Geometry;
	const float Length = GetLengthCm();
	const int32 Steps = Length > 0.f ? FMath::Max(1, FMath::CeilToInt(Length / MeshStepCm)) : 0;

	// The shell: a tube seen from inside, one vertex ring per step.
	Shell->EditMesh([&](FDynamicMesh3& Mesh)
	{
		Mesh.Clear();
		if (Steps == 0) { return; }
		Mesh.EnableVertexNormals(FVector3f::UpVector);
		for (int32 s = 0; s <= Steps; ++s)
		{
			const float D = Length * s / Steps;
			const FTunnelFrame F = GetTunnelFrameAt(D);
			const float R = GetRadiusAt(D);
			for (int32 k = 0; k < RingSides; ++k)
			{
				const float A = 2.f * PI * k / RingSides;
				const FVector Dir = F.Right * FMath::Cos(A) + F.Up * FMath::Sin(A);
				Mesh.AppendVertex(FVertexInfo(F.Center + Dir * R, FVector3f(-Dir)));
			}
		}
		for (int32 s = 0; s < Steps; ++s)
		{
			for (int32 k = 0; k < RingSides; ++k)
			{
				const int32 A0 = s * RingSides + k, A1 = s * RingSides + (k + 1) % RingSides;
				const int32 B0 = A0 + RingSides, B1 = A1 + RingSides;
				Mesh.AppendTriangle(A0, B0, A1);
				Mesh.AppendTriangle(A1, B0, B1);
			}
		}
	});

	// ---- The kit (T-119). Visual only. All the meshes are authored at R = 60 m, the mesh's -Y runs along the tunnel and +Z is up: a piece is turned to the local frame and scaled by R / 6000. ----
	auto Turn = [](const FVector& Forward, const FVector& Up) { return FRotationMatrix::MakeFromYZ(-Forward, Up).ToQuat(); };
	TArray<FTransform> Minor, Major, RailPieces, DeckList, DashList;

	// Ribs: a ring every RibSpacingR radii, every MajorRibEvery-th a major one, centred on the centre line.
	{
		int32 Index = 0;
		for (float D = 0.f; D <= Length; ++Index)
		{
			const FTunnelFrame F = GetTunnelFrameAt(D);
			const float R = GetRadiusAt(D);
			const bool bMajor = (Index % MajorRibEvery) == 0;
			(bMajor ? Major : Minor).Add(FTransform(Turn(F.Forward, F.Up), F.Center, FVector(R / 6000.f)));
			D += FMath::Max(1.f, RibSpacingR * R);
		}
	}
	// Rails, deck and lane dashes: 30 m pieces at R = 60 m (half a radius long), one per rib spacing, each aimed along the centre line to the piece's far end so bends are followed in steps.
	{
		for (float D = 0.f; D < Length;)
		{
			const float R = GetRadiusAt(D);
			const float PieceLen = FMath::Max(1.f, 0.5f * R);
			const FTunnelFrame F0 = GetTunnelFrameAt(D);
			const FTunnelFrame F1 = GetTunnelFrameAt(FMath::Min(D + PieceLen, Length));
			FVector Dir = (F1.Center - F0.Center).GetSafeNormal();
			if (Dir.IsNearlyZero()) { Dir = F0.Forward; }
			FVector Up = (F0.Up + F1.Up).GetSafeNormal();
			Up = (Up - Dir * FVector::DotProduct(Up, Dir)).GetSafeNormal();
			const FVector Right = FVector::CrossProduct(Up, Dir).GetSafeNormal();
			const FVector Scale(R / 6000.f);
			for (int32 Rail = 0; Rail < RailCount; ++Rail)
			{
				const float A = 2.f * PI * Rail / RailCount;
				RailPieces.Add(FTransform(Turn(Dir, Up * FMath::Cos(A) + Right * FMath::Sin(A)), F0.Center, Scale));
			}
			if (bShowDeck)
			{
				DeckList.Add(FTransform(Turn(Dir, Up), F0.Center, Scale));
				DashList.Add(FTransform(Turn(Dir, Up), F0.Center, Scale));
			}
			D += PieceLen;
		}
	}
	auto Set = [](UHierarchicalInstancedStaticMeshComponent* C, const TArray<FTransform>& T)
	{
		C->ClearInstances();
		if (T.Num() > 0 && C->GetStaticMesh()) { C->AddInstances(T, false, true); }
	};
	Set(RibsMinor, Minor);
	Set(RibsMajor, Major);
	Set(Rails, RailPieces);
	Set(DeckPieces, DeckList);
	Set(LaneDashes, DashList);
	// T-143: cull distances (the ribs are the most numerous instances, so they go first).
	const int32 Cull = FMath::RoundToInt(FMath::Clamp(KitCullCm, 60000.f, 400000.f));
	RibsMinor->SetCullDistances(0, Cull * 6 / 10);
	RibsMajor->SetCullDistances(0, Cull * 12 / 10);
	Rails->SetCullDistances(0, Cull);
	DeckPieces->SetCullDistances(0, Cull);
	LaneDashes->SetCullDistances(0, Cull / 2);

	// Materials are made by Scripts/build_t2_tunnel_greybox.py (M_TunnelShell) and Scripts/import_art.py (the kit's slot instances of M_TunnelLit); without them the meshes show the default material.
	static const TCHAR* ShellMat = TEXT("/Game/Art/T2/M_TunnelShell.M_TunnelShell");
	float MeanR = DefaultRadiusCm;
	if (RadiusProfile.Num() > 0)
	{
		MeanR = 0.f;
		for (const FTunnelRadiusKey& K : RadiusProfile) { MeanR += K.RadiusCm; }
		MeanR /= RadiusProfile.Num();
	}
	const float HazeDistCm = FMath::Max(1.f, HazeDistanceR * MeanR);
	if (UMaterialInterface* M = LoadQuiet(ShellMat))
	{
		if (UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(M, this))
		{
			MID->SetVectorParameterValue(TEXT("Color"), ShellTint);
			MID->SetScalarParameterValue(TEXT("Glow"), ShellGlow);
			MID->SetVectorParameterValue(TEXT("HazeColor"), HazeColor);
			MID->SetScalarParameterValue(TEXT("HazeStrength"), HazeStrength);
			MID->SetScalarParameterValue(TEXT("HazeDistance"), HazeDistCm);
			MID->SetScalarParameterValue(TEXT("Opacity"), FMath::Clamp(ShellOpacity, 0.f, 1.f));
			MID->SetScalarParameterValue(TEXT("FresnelBoost"), ShellFresnelBoost);
			Shell->SetMaterial(0, MID);
		}
	}
	// Each slot of a kit mesh gets its own dynamic instance of the slot's instance (colour and glow from the track's look properties, plus the distance haze).
	auto Slot = [&](UStaticMeshComponent* Comp, const TCHAR* SlotName, const FLinearColor& Colour, float Glow)
	{
		const UStaticMesh* Mesh = Comp ? Comp->GetStaticMesh() : nullptr;
		const int32 Index = Mesh ? Mesh->GetMaterialIndex(FName(SlotName)) : INDEX_NONE;
		UMaterialInterface* Base = Index != INDEX_NONE ? Mesh->GetMaterial(Index) : nullptr;
		if (!Base) { return; }
		if (UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Base, this))
		{
			MID->SetVectorParameterValue(TEXT("Color"), Colour);
			MID->SetScalarParameterValue(TEXT("Glow"), Glow);
			MID->SetVectorParameterValue(TEXT("HazeColor"), HazeColor);
			MID->SetScalarParameterValue(TEXT("HazeStrength"), HazeStrength);
			MID->SetScalarParameterValue(TEXT("HazeDistance"), HazeDistCm);
			Comp->SetMaterial(Index, MID);
		}
	};
	Slot(RibsMinor, TEXT("M_Tun_RibPink"), MinorRibColor, RibGlow);
	Slot(RibsMinor, TEXT("M_Tun_Core"), RibCoreColor, RibGlow * 1.6f);
	Slot(RibsMajor, TEXT("M_Tun_RibOrange"), MajorRibColor, RibGlow);
	Slot(RibsMajor, TEXT("M_Tun_Core"), RibCoreColor, RibGlow * 1.6f);
	Slot(Rails, TEXT("M_Tun_Rail"), ShellTint, RailGlow);
	Slot(Rails, TEXT("M_Tun_Core"), RibCoreColor, RailGlow * 1.6f);
	Slot(DeckPieces, TEXT("M_Tun_Deck"), DeckColor, 1.f);
	Slot(DeckPieces, TEXT("M_Tun_DeckAlt"), DeckAltColor, 1.f);
	Slot(DeckPieces, TEXT("M_Tun_DeckEdge"), DeckEdgeColor, 1.4f);
	Slot(LaneDashes, TEXT("M_Tun_Dash"), DeckDividerColor, 1.4f);
}
