#include "GreyBoxBuilding.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Engine/CollisionProfile.h"

AGreyBoxBuilding::AGreyBoxBuilding()
{
	PrimaryActorTick.bCanEverTick = false;
	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Static);
	SetRootComponent(Root);
}

UStaticMeshComponent* AGreyBoxBuilding::AddBox(FVector Center, FVector Size, float YawDeg, UStaticMesh* Mesh, UMaterialInterface* Material, bool bCollide)
{
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this, NAME_None, RF_Transactional);
	C->SetMobility(EComponentMobility::Static);
	C->SetStaticMesh(Mesh);
	if (Material) { C->SetMaterial(0, Material); }
	C->SetupAttachment(GetRootComponent());
	AddInstanceComponent(C);
	C->RegisterComponent();
	C->SetWorldLocationAndRotation(Center, FRotator(0.0, YawDeg, 0.0));
	C->SetWorldScale3D(Size / 100.0);
	if (bCollide)
	{
		C->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	}
	else
	{
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	return C;
}
