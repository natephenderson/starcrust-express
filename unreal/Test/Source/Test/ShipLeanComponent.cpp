#include "ShipLeanComponent.h"
#include "Components/SceneComponent.h"

void UShipLeanComponent::SetTargets(const TArray<USceneComponent*>& Meshes)
{
	Targets.Reset();
	for (USceneComponent* Mesh : Meshes)
	{
		if (Mesh)
		{
			FTarget T;
			T.Mesh = Mesh;
			T.BaseRotation = Mesh->GetRelativeRotation().Quaternion();
			T.BaseLocation = Mesh->GetRelativeLocation();
			Targets.Add(T);
		}
	}
	LeanDeg = 0.f;
}

void UShipLeanComponent::Advance(float Dt, float YawInput)
{
	if (!(Dt > 0.f))
	{
		return;
	}
	const float Target = FMath::Clamp(YawInput, -1.f, 1.f) * MaxLeanDeg;
	const float Alpha = 1.f - FMath::Exp(-Dt / FMath::Max(SmoothingSec, UE_KINDA_SMALL_NUMBER));
	LeanDeg += (Target - LeanDeg) * Alpha;
	if (FMath::IsNearlyZero(LeanDeg, 0.001f) && FMath::IsNearlyZero(Target))
	{
		LeanDeg = 0.f;
	}
	LeanDeg = FMath::Clamp(LeanDeg, -MaxLeanDeg, MaxLeanDeg);

	// A positive quaternion angle about the ship's forward axis lowers the left side (same sense as Q), so right lean is negative.
	const FQuat Lean(FVector::ForwardVector, FMath::DegreesToRadians(-static_cast<double>(LeanDeg)));
	for (const FTarget& T : Targets)
	{
		if (USceneComponent* Mesh = T.Mesh.Get())
		{
			Mesh->SetRelativeLocationAndRotation(Lean.RotateVector(T.BaseLocation), Lean * T.BaseRotation);
		}
	}
}
