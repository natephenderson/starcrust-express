// T-118: the folder is now /Game/Art/M3 (T-117 meshes re-imported there; same checks).
// T-018: Crust Bucket art import on the pawn (written before T-017). Tests named Test.ShipArt.*.
// The four meshes must exist under /Game/Art/CrustBucket/ and be wired into ACrustBucketPawn's mesh components:
//   SaucerMesh = SM_CrustBucket_Hull, DomeMesh = SM_CrustBucket_Dome, TopperMesh = SM_CrustBucket_Topper, PilotMesh = SM_Pip_Seated.
// No visual or feel assertions.

#include "Misc/AutomationTest.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SphereComponent.h"
#include "CrustBucketPawn.h"
#include "WorldTestHelpers.h"

#define ART_TEST_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define ART_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, ART_TEST_FLAGS)

namespace ShipArt
{
	const TCHAR* const Hull = TEXT("SM_CrustBucket_Hull");
	const TCHAR* const Dome = TEXT("SM_CrustBucket_Dome");
	const TCHAR* const Topper = TEXT("SM_CrustBucket_Topper");
	const TCHAR* const Pilot = TEXT("SM_Pip_Seated");

	inline FString AssetPath(const TCHAR* Name) { return FString::Printf(TEXT("/Game/Art/M3/%s.%s"), Name, Name); }

	// The expected full object path means an asset in the wrong folder fails here.
	inline void CheckMesh(FAutomationTestBase& T, const TCHAR* Label, UStaticMeshComponent* Comp, const TCHAR* ExpectedName)
	{
		if (!T.TestNotNull(FString::Printf(TEXT("%s component exists"), Label), Comp))
		{
			return;
		}
		UStaticMesh* Mesh = Comp->GetStaticMesh();
		if (T.TestNotNull(FString::Printf(TEXT("%s has a mesh"), Label), Mesh))
		{
			T.TestEqual(FString::Printf(TEXT("%s mesh path"), Label), Mesh->GetPathName(), AssetPath(ExpectedName));
		}
	}

	inline float HorizontalDiameter(const UStaticMeshComponent* Comp)
	{
		const FVector E = Comp->Bounds.BoxExtent;
		return 2.f * FMath::Max(E.X, E.Y);
	}
}
using namespace ShipArt;

ART_TEST(FShipArtAssetsExist, "Test.ShipArt.Assets.AllFourMeshesImported")
bool FShipArtAssetsExist::RunTest(const FString&)
{
	for (const TCHAR* Name : { Hull, Dome, Topper, Pilot })
	{
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *AssetPath(Name));
		TestNotNull(FString::Printf(TEXT("%s loads from /Game/Art/M3/"), Name), Mesh);
	}
	return true;
}

ART_TEST(FShipArtPawnMeshes, "Test.ShipArt.Pawn.FourMeshComponentsUseImportedMeshes")
bool FShipArtPawnMeshes::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("Test world began play"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>();
	if (!TestNotNull(TEXT("Pawn spawned"), P)) { return false; }

	CheckMesh(*this, TEXT("Hull"), P->SaucerMesh, Hull);
	CheckMesh(*this, TEXT("Dome"), P->DomeMesh, Dome);
	CheckMesh(*this, TEXT("Topper"), P->TopperMesh, Topper);
	CheckMesh(*this, TEXT("Pilot"), P->PilotMesh, Pilot);

	TSet<const UStaticMeshComponent*> Distinct = { P->SaucerMesh, P->DomeMesh, P->TopperMesh, P->PilotMesh };
	TestEqual(TEXT("Four distinct mesh components"), Distinct.Num(), 4);
	return true;
}

ART_TEST(FShipArtSharedOrigin, "Test.ShipArt.Pawn.AllFourShareTheRootTransform")
bool FShipArtSharedOrigin::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("Test world began play"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>(FVector(500.0, -200.0, 300.0));
	if (!TestNotNull(TEXT("Pawn spawned"), P)) { return false; }

	UStaticMeshComponent* Comps[4] = { P->SaucerMesh.Get(), P->DomeMesh.Get(), P->TopperMesh.Get(), P->PilotMesh.Get() };
	const TCHAR* Names[4] = { TEXT("Hull"), TEXT("Dome"), TEXT("Topper"), TEXT("Pilot") };
	for (int32 i = 0; i < 4; ++i)
	{
		if (!TestNotNull(Names[i], Comps[i])) { return false; }
		TestTrue(FString::Printf(TEXT("%s is attached to the pawn root"), Names[i]), Comps[i]->GetAttachParent() == P->GetRootComponent());
		TestTrue(FString::Printf(TEXT("%s relative location equals the hull (%s vs %s)"), Names[i],
			*Comps[i]->GetRelativeLocation().ToString(), *Comps[0]->GetRelativeLocation().ToString()),
			Comps[i]->GetRelativeLocation().Equals(Comps[0]->GetRelativeLocation(), 0.01));
		TestTrue(FString::Printf(TEXT("%s relative rotation equals the hull"), Names[i]),
			Comps[i]->GetRelativeRotation().Equals(Comps[0]->GetRelativeRotation(), 0.01));
	}
	return true;
}

ART_TEST(FShipArtTopperSwap, "Test.ShipArt.Topper.SwapKeepsOtherMeshesIntact")
bool FShipArtTopperSwap::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("Test world began play"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>();
	if (!TestNotNull(TEXT("Pawn spawned"), P)) { return false; }

	UStaticMesh* HullBefore = P->SaucerMesh->GetStaticMesh();
	UStaticMesh* DomeBefore = P->DomeMesh->GetStaticMesh();
	UStaticMesh* PilotBefore = P->PilotMesh->GetStaticMesh();
	const FVector TopperLocBefore = P->TopperMesh->GetRelativeLocation();

	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cone.Cone"));
	if (!TestNotNull(TEXT("Engine cone loads"), Cube)) { return false; }
	TestTrue(TEXT("Topper starts with a different mesh than the swap target"), P->TopperMesh->GetStaticMesh() != Cube);

	P->TopperMesh->SetStaticMesh(Cube);

	TestTrue(TEXT("Topper now shows the swapped mesh"), P->TopperMesh->GetStaticMesh() == Cube);
	TestTrue(TEXT("Hull mesh unchanged"), P->SaucerMesh->GetStaticMesh() == HullBefore);
	TestTrue(TEXT("Dome mesh unchanged"), P->DomeMesh->GetStaticMesh() == DomeBefore);
	TestTrue(TEXT("Pilot mesh unchanged"), P->PilotMesh->GetStaticMesh() == PilotBefore);
	TestNotNull(TEXT("Hull mesh still set"), HullBefore);
	TestTrue(TEXT("Topper stayed in place"), P->TopperMesh->GetRelativeLocation().Equals(TopperLocBefore, 0.01));
	TestTrue(TEXT("Topper is a separate component from the hull"), P->TopperMesh != P->SaucerMesh);
	return true;
}

ART_TEST(FShipArtCollisionBounds, "Test.ShipArt.Collision.MatchesHullDiameter")
bool FShipArtCollisionBounds::RunTest(const FString&)
{
	// ~3.2 m diameter = 320 cm, within 20% -> 256..384 cm.
	constexpr float Lo = 256.f, Hi = 384.f;
	FQaTestWorld W;
	if (!TestTrue(TEXT("Test world began play"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>();
	if (!TestNotNull(TEXT("Pawn spawned"), P)) { return false; }

	USphereComponent* Sphere = Cast<USphereComponent>(P->GetRootComponent());
	if (TestNotNull(TEXT("Root is the collision sphere"), Sphere))
	{
		const float CollisionDiameter = 2.f * Sphere->GetScaledSphereRadius();
		TestTrue(FString::Printf(TEXT("Collision diameter %.1f cm within 256..384"), CollisionDiameter), CollisionDiameter >= Lo && CollisionDiameter <= Hi);
	}
	if (TestNotNull(TEXT("Hull component"), P->SaucerMesh.Get()) && TestNotNull(TEXT("Hull mesh"), P->SaucerMesh->GetStaticMesh().Get()))
	{
		const float HullDiameter = HorizontalDiameter(P->SaucerMesh);
		TestTrue(FString::Printf(TEXT("Hull horizontal diameter %.1f cm within 256..384"), HullDiameter), HullDiameter >= Lo && HullDiameter <= Hi);
	}
	return true;
}
