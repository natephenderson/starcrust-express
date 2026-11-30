// T-112 (code task T-112): avoid-only objects (large asteroids, star cruisers) wear yellow/black hazard chevrons and a flashing yellow beacon, not red/white stripes.
// Spec: design/design_doc.md "Traffic and obstacles" (Director decision T-111). API/rules: M3PolishHelpers.h. No new C++ API: these read the spawned actors' materials.

#include "M3PolishHelpers.h"
using namespace M3Art;
using namespace M3Polish;

namespace
{
	ATrafficObject* SpawnType(FQaTestWorld& W, ETrafficType Type)
	{
		ATunnelTrack* T = StraightTrack(W);
		return T ? SpawnTraffic(W, T, Type) : nullptr;
	}
}

M3POL_TEST(FHazSet, "Test.M3Polish.Hazard.TheAvoidOnlyTypesAreTheLargeAsteroidAndTheStarCruiser")
bool FHazSet::RunTest(const FString&)
{
	for (ETrafficType T : AllTrafficTypes())
	{
		const bool bExpected = T == ETrafficType::LargeAsteroid || T == ETrafficType::StarCruiser;
		TestEqual(*FString::Printf(TEXT("%s avoid-only"), *TypeLabel(T)), IsAvoidOnly(T), bExpected);
	}
	return true;
}

M3POL_TEST(FHazNoStripe, "Test.M3Polish.Hazard.NoAvoidOnlyObjectUsesARedAndWhiteStripeMaterial")
bool FHazNoStripe::RunTest(const FString&)
{
	for (ETrafficType Type : AllTrafficTypes())
	{
		if (!IsAvoidOnly(Type)) { continue; }
		FQaTestWorld W;
		if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
		ATrafficObject* O = SpawnType(W, Type);
		if (!TestNotNull(*FString::Printf(TEXT("%s spawns"), *TypeLabel(Type)), O)) { continue; }
		TestTrue(*FString::Printf(TEXT("%s has visible mesh parts"), *TypeLabel(Type)), VisibleComps(O).Num() > 0);
		for (UStaticMeshComponent* C : VisibleComps(O))
		{
			for (int32 i = 0; i < C->GetNumMaterials(); ++i)
			{
				UMaterialInterface* M = C->GetMaterial(i);
				if (!M) { continue; }
				TestFalse(*FString::Printf(TEXT("%s part %s slot %d (%s) is not a stripe material"), *TypeLabel(Type), *C->GetName(), i, *FString::Join(ChainNames(M), TEXT(" < "))), ChainHas(M, TEXT("Stripe")));
			}
		}
	}
	return true;
}

M3POL_TEST(FHazMarked, "Test.M3Polish.Hazard.EveryAvoidOnlyObjectHasAYellowAndBlackHazardMarking")
bool FHazMarked::RunTest(const FString&)
{
	int32 Checked = 0;
	for (ETrafficType Type : AllTrafficTypes())
	{
		if (!IsAvoidOnly(Type)) { continue; }
		FQaTestWorld W;
		if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
		ATrafficObject* O = SpawnType(W, Type);
		if (!TestNotNull(*FString::Printf(TEXT("%s spawns"), *TypeLabel(Type)), O)) { continue; }
		TestTrue(*FString::Printf(TEXT("%s has a chevron/hazard material or a yellow and a black solid material"), *TypeLabel(Type)), HasHazardMarking(O));
		++Checked;
	}
	TestEqual(TEXT("Both avoid-only types were checked"), Checked, 2);
	return true;
}

M3POL_TEST(FHazBeaconExists, "Test.M3Polish.Hazard.EveryAvoidOnlyObjectHasABeaconWithAnEmissiveMaterialItDrives")
bool FHazBeaconExists::RunTest(const FString&)
{
	for (ETrafficType Type : AllTrafficTypes())
	{
		if (!IsAvoidOnly(Type)) { continue; }
		FQaTestWorld W;
		if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
		ATrafficObject* O = SpawnType(W, Type);
		if (!TestNotNull(*FString::Printf(TEXT("%s spawns"), *TypeLabel(Type)), O)) { continue; }
		const TArray<FBeaconSlot> B = FindBeacons(O);
		if (!TestTrue(*FString::Printf(TEXT("%s has a beacon (slot, component or material named Beacon)"), *TypeLabel(Type)), B.Num() > 0)) { continue; }
		for (const FBeaconSlot& S : B)
		{
			float Glow = 0.f;
			FLinearColor Col;
			bool bDyn = false;
			TestTrue(*FString::Printf(TEXT("%s beacon %s slot %d has EmissiveStrength and EmissiveColor"), *TypeLabel(Type), *S.Comp->GetName(), S.Slot), BeaconGlow(S, Glow, Col, &bDyn));
			TestTrue(*FString::Printf(TEXT("%s beacon %s slot %d is a dynamic material instance the actor drives"), *TypeLabel(Type), *S.Comp->GetName(), S.Slot), bDyn);
		}
	}
	return true;
}

M3POL_TEST(FHazBeaconFlashes, "Test.M3Polish.Hazard.TheBeaconFlashesYellowEmissiveChangesOverTime")
bool FHazBeaconFlashes::RunTest(const FString&)
{
	for (ETrafficType Type : AllTrafficTypes())
	{
		if (!IsAvoidOnly(Type)) { continue; }
		FQaTestWorld W;
		if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
		ATrafficObject* O = SpawnType(W, Type);
		if (!TestNotNull(*FString::Printf(TEXT("%s spawns"), *TypeLabel(Type)), O)) { continue; }
		const TArray<FBeaconSlot> Beacons = FindBeacons(O);
		if (!TestTrue(*FString::Printf(TEXT("%s has a beacon"), *TypeLabel(Type)), Beacons.Num() > 0)) { continue; }
		const FBeaconSlot B = Beacons[0];

		TArray<float> Glow;
		FLinearColor LitColour = FLinearColor::Black;
		float Peak = -1.f;
		for (int32 Step = 0; Step <= 80; ++Step)
		{
			float G = 0.f;
			FLinearColor C;
			if (!BeaconGlow(B, G, C)) { AddError(FString::Printf(TEXT("%s beacon lost its emissive parameters"), *TypeLabel(Type))); break; }
			Glow.Add(G);
			if (G > Peak) { Peak = G; LitColour = C; }
			W.Tick(0.05f);
		}
		if (Glow.Num() < 81) { continue; }
		const float Lo = FMath::Min(Glow), Hi = FMath::Max(Glow), Mid = 0.5f * (Lo + Hi);
		TestTrue(*FString::Printf(TEXT("%s beacon glows when lit (peak %.2f >= 1)"), *TypeLabel(Type), Hi), Hi >= 1.f);
		TestTrue(*FString::Printf(TEXT("%s beacon swings (%.2f .. %.2f, at least 0.5)"), *TypeLabel(Type), Lo, Hi), Hi - Lo >= 0.5f);
		int32 Crossings = 0;
		for (int32 i = 1; i < Glow.Num(); ++i) { if ((Glow[i - 1] < Mid) != (Glow[i] < Mid)) { ++Crossings; } }
		TestTrue(*FString::Printf(TEXT("%s beacon goes on and off (%d crossings of the middle in 4 s, at least 2)"), *TypeLabel(Type), Crossings), Crossings >= 2);
		const float Max = FMath::Max3(LitColour.R, LitColour.G, LitColour.B);
		if (Max > KINDA_SMALL_NUMBER)
		{
			TestTrue(*FString::Printf(TEXT("%s beacon is yellow when lit (%.2f, %.2f, %.2f)"), *TypeLabel(Type), LitColour.R / Max, LitColour.G / Max, LitColour.B / Max),
				LitColour.R / Max > 0.6f && LitColour.G / Max > 0.35f && LitColour.B / Max < 0.35f);
		}
		else { AddError(FString::Printf(TEXT("%s beacon colour is black when lit"), *TypeLabel(Type))); }
	}
	return true;
}

M3POL_TEST(FHazOthersPlain, "Test.M3Polish.Hazard.NothingElseOnTheRoadWearsChevronsHazardMaterialsOrABeacon")
bool FHazOthersPlain::RunTest(const FString&)
{
	for (ETrafficType Type : AllTrafficTypes())
	{
		if (IsAvoidOnly(Type)) { continue; }
		FQaTestWorld W;
		if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
		ATrafficObject* O = SpawnType(W, Type);
		if (!TestNotNull(*FString::Printf(TEXT("%s spawns"), *TypeLabel(Type)), O)) { continue; }
		for (UMaterialInterface* M : ActorMaterials(O))
		{
			const FString Chain = FString::Join(ChainNames(M), TEXT(" < "));
			TestFalse(*FString::Printf(TEXT("%s material %s is not a chevron/hazard material"), *TypeLabel(Type), *Chain), ChainHas(M, TEXT("Chevron")) || ChainHas(M, TEXT("Hazard")));
		}
		TestEqual(*FString::Printf(TEXT("%s has no hazard beacon"), *TypeLabel(Type)), FindBeacons(O).Num(), 0);
	}
	return true;
}
