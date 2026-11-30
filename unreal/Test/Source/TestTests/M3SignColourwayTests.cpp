// T-131 (code task T-132): sign colourway wiring. The T-130 material variants (work/T-130/handoff.md) are applied to the sign kit in all three tunnels by the build scripts (m3_dress.py).
// Run: python tools/ci/run_tests.py Test.M3SignColour     Names: Test.M3SignColour.<T2|Sauce|Rings>.<Behaviour>, Test.M3SignColour.Assets.<Behaviour>.
//
// Contract (Rules, not placements):
//   * Carrier mesh /Game/Art/M3/SM_Sign_Variants exists after import and is NEVER placed in any map (it only exists so the importer makes the MI_Sign_* instances).
//   * Instances /Game/Art/M3/Materials/MI_Sign_<Teal|DarkTeal|Purple>_<Role>, Role in the 8 below (24 in all), each an instance of a toon master (M3Art::IsToonBase).
//   * Roles: Red, RedDark, Orange, OrangeDark, Yellow, YellowDark, Body, BodyDark. A sign mesh slot named M_Sign_<Role> is overridden with MI_Sign_<C>_<Role> (same Role, one colourway C per placement).
//     Every other slot (Cream, Khaki, Olive, Teal, TealDark, Dirt, Grime ...) is left as the mesh asset has it.
//   * A "non-billboard sign" is a SignKit() placement that is not an SM_Billboard_*. Its colourway is Warm (no override at all) or the colourway of its overrides.
//     Each of Warm / Teal / DarkTeal / Purple is between kMinColourwayShare and kMaxColourwayShare of the non-billboard signs of the tunnel (tunable constants below; a tunable change needs a task note to QA).
//     (An ISM carries one material set, so the programmer may use one instanced component per colourway: each instance counts with its component's colourway.)
//   * SM_Billboard_Plorzod_* placements keep the mesh asset's own materials in every slot.
// NOT AUTOMATED: that the mix looks even along the tunnel (art/reference/signs/frameB_even_mix.jpg): Director looks at the screenshots.

#include "M3DressHelpers.h"
#include "Materials/MaterialInstance.h"

using namespace M3Dress;

namespace
{
	constexpr double kMinColourwayShare = 0.15;
	constexpr double kMaxColourwayShare = 0.40;
	const TCHAR* const kVariantMesh = TEXT("SM_Sign_Variants");
	const TCHAR* const kMatDir = TEXT("/Game/Art/M3/Materials");

	const TArray<FString>& Roles()
	{
		static const TArray<FString> R = { TEXT("Red"), TEXT("RedDark"), TEXT("Orange"), TEXT("OrangeDark"), TEXT("Yellow"), TEXT("YellowDark"), TEXT("Body"), TEXT("BodyDark") };
		return R;
	}
	const TArray<FString>& Colourways()
	{
		static const TArray<FString> C = { TEXT("Teal"), TEXT("DarkTeal"), TEXT("Purple") };
		return C;
	}

	/** The role of a slot named M_Sign_<Role> when Role is one of the eight; empty otherwise. */
	FString SlotRole(const FName& Slot)
	{
		const FString S = Slot.ToString();
		if (!S.StartsWith(TEXT("M_Sign_"))) { return FString(); }
		const FString R = S.RightChop(7);
		return Roles().Contains(R) ? R : FString();
	}

	/** Splits MI_Sign_<C>_<Role>; false when the name is not one of the 24. */
	bool ParseVariant(const FString& Name, FString& OutColourway, FString& OutRole)
	{
		if (!Name.StartsWith(TEXT("MI_Sign_"))) { return false; }
		const FString Rest = Name.RightChop(8);
		for (const FString& C : Colourways())
		{
			if (Rest.StartsWith(C + TEXT("_")))
			{
				const FString R = Rest.RightChop(C.Len() + 1);
				if (Roles().Contains(R)) { OutColourway = C; OutRole = R; return true; }
			}
		}
		return false;
	}

	/** Warm, or the colourway of the placement; "Invalid" with a message when the overrides break the rules. */
	FString Classify(const FPlacement& P, FString& OutProblem)
	{
		OutProblem.Empty();
		const UStaticMesh* Mesh = P.Comp->GetStaticMesh();
		const TArray<FStaticMaterial>& Slots = Mesh->GetStaticMaterials();
		FString Colourway;   // empty = warm
		int32 RoleSlots = 0, Overridden = 0;
		for (int32 i = 0; i < Slots.Num(); ++i)
		{
			const UMaterialInterface* Own = Slots[i].MaterialInterface;
			const UMaterialInterface* Used = P.Comp->GetMaterial(i);
			const FString Role = SlotRole(Slots[i].MaterialSlotName);
			if (!Role.IsEmpty()) { ++RoleSlots; }
			if (Used == Own) { continue; }
			++Overridden;
			const FString Slot = Slots[i].MaterialSlotName.ToString();
			if (Role.IsEmpty()) { OutProblem = FString::Printf(TEXT("%s: slot %s is not one of the 8 role slots but is overridden with %s"), *Mesh->GetName(), *Slot, Used ? *Used->GetName() : TEXT("none")); return TEXT("Invalid"); }
			FString C, R;
			if (!Used || !ParseVariant(Used->GetName(), C, R)) { OutProblem = FString::Printf(TEXT("%s: slot %s is overridden with %s, not a MI_Sign_<Colourway>_<Role>"), *Mesh->GetName(), *Slot, Used ? *Used->GetName() : TEXT("none")); return TEXT("Invalid"); }
			if (R != Role) { OutProblem = FString::Printf(TEXT("%s: slot %s got the %s role material %s"), *Mesh->GetName(), *Slot, *R, *Used->GetName()); return TEXT("Invalid"); }
			if (!Colourway.IsEmpty() && Colourway != C) { OutProblem = FString::Printf(TEXT("%s: one placement mixes colourways %s and %s"), *Mesh->GetName(), *Colourway, *C); return TEXT("Invalid"); }
			Colourway = C;
		}
		if (!Colourway.IsEmpty() && Overridden != RoleSlots)
		{
			OutProblem = FString::Printf(TEXT("%s: a %s sign overrides %d of its %d role slots (all role slots must follow the colourway)"), *Mesh->GetName(), *Colourway, Overridden, RoleSlots);
			return TEXT("Invalid");
		}
		return Colourway.IsEmpty() ? FString(TEXT("Warm")) : Colourway;
	}

	bool IsPlainSign(const FString& Mesh) { return IsKitSign(Mesh) && !IsBillboard(Mesh); }

	UWorld* OpenMap(FAutomationTestBase& T, int32 Idx) { return LoadMapWorld(T, Tunnels()[Idx].Map); }

	bool CheckMix(FAutomationTestBase& T, int32 Idx)
	{
		UWorld* World = OpenMap(T, Idx);
		if (!World) { return false; }
		const TArray<FPlacement> Signs = Placements(World, [](const FString& N) { return IsPlainSign(N); });
		if (!T.TestTrue(TEXT("The tunnel has non-billboard signs"), Signs.Num() > 0)) { return false; }
		TMap<FString, int32> Count;
		for (const FString& K : { FString(TEXT("Warm")), FString(TEXT("Teal")), FString(TEXT("DarkTeal")), FString(TEXT("Purple")) }) { Count.Add(K, 0); }
		for (const FPlacement& P : Signs)
		{
			FString Problem;
			const FString K = Classify(P, Problem);
			if (K == TEXT("Invalid")) { continue; }   // reported by the overrides test
			++Count[K];
		}
		for (const TPair<FString, int32>& KV : Count)
		{
			const double Share = (double)KV.Value / Signs.Num();
			T.TestTrue(*FString::Printf(TEXT("%s is %d of %d signs = %.0f%% (need %.0f%%..%.0f%%)"), *KV.Key, KV.Value, Signs.Num(), Share * 100.0, kMinColourwayShare * 100.0, kMaxColourwayShare * 100.0),
				Share >= kMinColourwayShare && Share <= kMaxColourwayShare);
		}
		return true;
	}

	bool CheckOnlyRoleSlots(FAutomationTestBase& T, int32 Idx)
	{
		UWorld* World = OpenMap(T, Idx);
		if (!World) { return false; }
		int32 Bad = 0;
		for (const FPlacement& P : Placements(World, [](const FString& N) { return IsPlainSign(N); }))
		{
			FString Problem;
			if (Classify(P, Problem) == TEXT("Invalid"))
			{
				if (Bad++ < 10) { T.AddError(Problem); }
			}
		}
		T.TestEqual(TEXT("Placements with overrides outside the 8 role slots, with a wrong role or mixed colourways"), Bad, 0);
		return true;
	}

	bool CheckBillboards(FAutomationTestBase& T, int32 Idx)
	{
		UWorld* World = OpenMap(T, Idx);
		if (!World) { return false; }
		const TArray<FPlacement> Boards = Placements(World, [](const FString& N) { return IsBillboard(N); });
		T.TestTrue(TEXT("The tunnel has billboards"), Boards.Num() > 0);
		int32 Changed = 0;
		for (const FPlacement& P : Boards)
		{
			const TArray<FStaticMaterial>& Slots = P.Comp->GetStaticMesh()->GetStaticMaterials();
			for (int32 i = 0; i < Slots.Num(); ++i)
			{
				if (P.Comp->GetMaterial(i) != Slots[i].MaterialInterface)
				{
					if (Changed++ < 10) { T.AddError(FString::Printf(TEXT("%s slot %s is overridden with %s: Plorzod billboards keep their original materials"), *P.Mesh, *Slots[i].MaterialSlotName.ToString(), P.Comp->GetMaterial(i) ? *P.Comp->GetMaterial(i)->GetName() : TEXT("none"))); }
				}
			}
		}
		T.TestEqual(TEXT("Overridden billboard slots"), Changed, 0);
		return true;
	}

	bool CheckCarrierNotPlaced(FAutomationTestBase& T, int32 Idx)
	{
		UWorld* World = OpenMap(T, Idx);
		if (!World) { return false; }
		T.TestEqual(TEXT("SM_Sign_Variants placements (the carrier mesh only exists for the importer)"), MeshPlacements(World, kVariantMesh).Num(), 0);
		return true;
	}
}

#define M3SIGNCOL_PER_TUNNEL(Idx, Id) \
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSignMix##Id, "Test.M3SignColour." #Id ".WarmTealDarkTealAndPurpleSignsEachMakeUpAShareOfTheNonBillboardSigns", M3DRESS_FLAGS) \
	bool FSignMix##Id::RunTest(const FString&) { return CheckMix(*this, Idx); } \
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSignSlots##Id, "Test.M3SignColour." #Id ".OnlyTheEightRoleSlotsAreOverriddenWithTheMatchingRoleOfOneColourway", M3DRESS_FLAGS) \
	bool FSignSlots##Id::RunTest(const FString&) { return CheckOnlyRoleSlots(*this, Idx); } \
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSignBoards##Id, "Test.M3SignColour." #Id ".PlorzodBillboardsKeepTheirOriginalMaterials", M3DRESS_FLAGS) \
	bool FSignBoards##Id::RunTest(const FString&) { return CheckBillboards(*this, Idx); } \
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSignCarrier##Id, "Test.M3SignColour." #Id ".TheCarrierMeshSMSignVariantsIsNeverPlaced", M3DRESS_FLAGS) \
	bool FSignCarrier##Id::RunTest(const FString&) { return CheckCarrierNotPlaced(*this, Idx); }

M3SIGNCOL_PER_TUNNEL(0, T2)
M3SIGNCOL_PER_TUNNEL(1, Sauce)
M3SIGNCOL_PER_TUNNEL(2, Rings)

// ---------------------------------------------------------------- the imported assets

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSignVariantAssets, "Test.M3SignColour.Assets.TheCarrierMeshAndAll24VariantInstancesAreImportedOnToonMasters", M3DRESS_FLAGS)
bool FSignVariantAssets::RunTest(const FString&)
{
	const FString Mesh = FString(TEXT("/Game/Art/M3")) / kVariantMesh;
	TestTrue(*FString::Printf(TEXT("%s exists"), *Mesh), FPackageName::DoesPackageExist(Mesh));
	for (const FString& C : Colourways())
	{
		for (const FString& R : Roles())
		{
			const FString Name = FString::Printf(TEXT("MI_Sign_%s_%s"), *C, *R);
			const FString Pkg = FString(kMatDir) / Name;
			if (!TestTrue(*FString::Printf(TEXT("%s exists"), *Pkg), FPackageName::DoesPackageExist(Pkg))) { continue; }
			UMaterialInstance* MI = LoadObject<UMaterialInstance>(nullptr, *(Pkg + TEXT(".") + Name));
			if (TestNotNull(*FString::Printf(TEXT("%s loads as a material instance"), *Name), MI))
			{
				TestTrue(*FString::Printf(TEXT("%s is an instance of a toon master"), *Name), IsToonBase(MI->GetBaseMaterial()));
			}
		}
	}
	return true;
}
