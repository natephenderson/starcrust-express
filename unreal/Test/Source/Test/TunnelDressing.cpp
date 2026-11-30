#include "TunnelDressing.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"

ATunnelDressing::ATunnelDressing()
{
	PrimaryActorTick.bCanEverTick = false;
	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
}

int32 ATunnelDressing::AddMeshInstances(UStaticMesh* Mesh, const TArray<FTransform>& WorldTransforms, float CullEndCm, const TArray<UMaterialInterface*>& MaterialOverrides)
{
	if (!Mesh || WorldTransforms.Num() == 0) { return 0; }
	UInstancedStaticMeshComponent* C = NewObject<UInstancedStaticMeshComponent>(this, UInstancedStaticMeshComponent::StaticClass(), NAME_None, RF_Transactional);
	C->SetStaticMesh(Mesh);
	C->SetMobility(EComponentMobility::Movable);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCollisionProfileName(TEXT("NoCollision"));
	C->SetGenerateOverlapEvents(false);
	C->SetCastShadow(false);
	C->SetRenderCustomDepth(false);
	C->SetCanEverAffectNavigation(false);
	C->bDisableCollision = true;
	if (CullEndCm > 0.f) { C->SetCullDistances(0, (int32)CullEndCm); }
	for (int32 i = 0; i < MaterialOverrides.Num(); ++i)
	{
		if (MaterialOverrides[i]) { C->SetMaterial(i, MaterialOverrides[i]); }
	}
	C->AttachToComponent(GetRootComponent(), FAttachmentTransformRules::KeepRelativeTransform);
	AddInstanceComponent(C);
	C->RegisterComponent();
	C->AddInstances(WorldTransforms, false, true);
	return C->GetInstanceCount();
}

void ATunnelDressing::ClearAll()
{
	TArray<UInstancedStaticMeshComponent*> Comps;
	GetComponents<UInstancedStaticMeshComponent>(Comps);
	for (UInstancedStaticMeshComponent* C : Comps) { C->DestroyComponent(); }
}
