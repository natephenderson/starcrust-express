#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TunnelDressing.generated.h"

class UInstancedStaticMeshComponent;
class UStaticMesh;
class UMaterialInterface;

/**
 * T-121: holds the instanced sign kit, billboards, kiosk and glass shell slices of one tunnel. The build scripts (m3_dress.py) fill it deterministically: one
 * instanced component per mesh (decoration only: no collision, no shadow, no custom depth, so the vehicle outline never touches it).
 */
UCLASS()
class TEST_API ATunnelDressing : public AActor
{
	GENERATED_BODY()

public:
	ATunnelDressing();

	/** Adds one instanced component for Mesh with the world transforms (replaces nothing: call ClearAll first when rebuilding). Optional material overrides per slot. */
	UFUNCTION(BlueprintCallable, Category = "Dressing")
	int32 AddMeshInstances(UStaticMesh* Mesh, const TArray<FTransform>& WorldTransforms, float CullEndCm, const TArray<UMaterialInterface*>& MaterialOverrides);

	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Dressing")
	void ClearAll();
};
