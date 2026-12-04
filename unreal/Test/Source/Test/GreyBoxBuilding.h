#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GreyBoxBuilding.generated.h"

class UStaticMesh;
class UMaterialInterface;
class UStaticMeshComponent;

/**
 * T-161: a grey-box building made of box pieces (one actor, several cube components), built by Scripts/build_m4_city_block.py.
 * Each piece is a scaled engine cube with its simple box collision (WorldStatic, blocks everything), so a chamfered plot is a union of boxes
 * (two axis-aligned boxes plus one 45 degree box per chamfer) and a megatower is one actor with several boxes. The pieces are instance components, saved with the level.
 */
UCLASS()
class TEST_API AGreyBoxBuilding : public AActor
{
	GENERATED_BODY()

public:
	AGreyBoxBuilding();

	/** Adds a box piece: world centre, full size (cm), yaw (degrees). Collision on = blocks all; off = a pure visual. Returns the component. */
	UFUNCTION(BlueprintCallable, Category = "GreyBox")
	UStaticMeshComponent* AddBox(FVector Center, FVector Size, float YawDeg, UStaticMesh* Mesh, UMaterialInterface* Material, bool bCollide);
};
