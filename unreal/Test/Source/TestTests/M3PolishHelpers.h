// T-108 + T-112 (code tasks T-108 menu polish, T-112 hazard marking): shared helpers and the API CONTRACT for the M3 polish tests. One branch: task/T-108.
// Spec: design/design_doc.md "Traffic and obstacles" (avoid-only objects, Director decision T-111) and the Options screen. Written before the code exists:
// M3PolishMenuTests.cpp does not compile until the Programmer adds the small C++ things below. Names are QA's: match them, or tell QA in a task note (never weaken a check).
// Every test is headless and data driven. NO pixel tests.
//
// ===================================================== T-108 NEW C++ API (module Test)
//   1. Defaults (ProfileTypes.h):  FStarcrustSettings::bReticleNudge = true and ::bBulletTime = true (were false). The other three switches stay false, both volumes stay 1.
//        They match the pawn's own defaults (ACrustBucketPawn::bReticleNudgeEnabled = true, ::bSlowMoEnabled = true). A NEW game (ResetToNewGame, FMenuFlow::SubmitName) has them on.
//        A save file keeps whatever the player chose: a file saved with them OFF still loads OFF.
//
//   2. Applying them to the pawn:  static void FMenuFlow::ApplySettingsToPawn(ACrustBucketPawn& Pawn, const FStarcrustSettings& S);
//        bReticleNudge -> Pawn.bReticleNudgeEnabled,  bBulletTime -> Pawn.bSlowMoEnabled,  bInvertY -> Pawn.bReticleInvertY. Sets all three every call (on AND off). Pure: no world needed beyond the pawn.
//        The menu host calls it with the active profile's Settings when it binds the run's pawn (run start) and whenever the options change. (The host call itself is NOT automated: see below.)
//
//   3. Sliders save once, on release:
//        bool FMenuFlow::SetOption(EMenuOption O, float Value, bool bCommit = true);   // existing function, NEW third parameter. Default true = today's behaviour (one autosave + the Saved toast per change).
//             bCommit = false: the value is applied at once (GetOption returns it, the profile settings in memory change, the audio volumes follow, volumes clamp 0..1) but NOTHING is written:
//             FProfileStore::GetSaveCount() does not change, no UI_SAVE_SAVED toast, the file on disk keeps the old value. Same Options-screen-only rule as before (false elsewhere).
//        bool FMenuFlow::CommitOption(EMenuOption O);   // Options screen only (false elsewhere). Writes the profile ONCE (one save, one UI_SAVE_SAVED toast) when any value was changed with bCommit=false
//             since the last save; with nothing pending it returns true and saves nothing (no toast). O names the option that was released (the pending change is saved whichever options it covers).
//        UMenuSlider (MenuWidgets.h):  TFunction<void()> OnCommit;   UFUNCTION() void Released();   // Released() calls OnCommit if bound. Bind it to the slider's OnMouseCaptureEnd AND OnControllerCaptureEnd.
//             UMenuSlider::Changed(float) still calls OnChanged for every tick. FMenuNode gets  TFunction<void()> OnCommit  which the base copies to UMenuSlider::OnCommit; the Options screen's slider nodes call
//             SetOption(O, V, false) from OnValue and CommitOption(O) from OnCommit. Toggle buttons keep SetOption(O, V) (one save per click).
//
// ===================================================== T-112 (no new C++ API; the tests read the actors' materials)
//   Avoid-only = FTrafficSpec::For(Type).bAvoidOnly (today: LargeAsteroid and StarCruiser). Looked at: every VISIBLE UStaticMeshComponent of a spawned ATrafficObject, every material slot, and for each material
//   the whole parent chain (a MID -> its MI -> its master) by asset NAME.
//   - NO RED/WHITE STRIPE: no material in a chain has a name containing "Stripe" (today the large asteroid uses /Game/Art/T2/M_TrafficStripe).
//   - HAZARD MARKING: at least one of (a) a material in a chain with a name containing "Chevron" or "Hazard" (a striped chevron pattern, e.g. a new M_TrafficChevron / MI_Hazard_Chevron), or
//     (b) the actor carries BOTH a yellow and a black solid material: parameter BaseColor (M_Cel family) or Color (M_TrafficColour), yellow = r > 0.5, g > 0.3, b < 0.2 (linear); black = every channel < 0.08.
//     The star cruiser (MI_Star_Yellow + MI_Star_Black from the T-117 mesh) must pass by (b) or (a); the large asteroid needs its own marking, e.g. a yellow/black chevron band part.
//   - BEACON: a (component, slot) is a beacon when its slot name, its component name or a material in its chain contains "Beacon" (the star cruiser's M_Star_Beacon slot / MI_Star_Beacon; give the asteroid a
//     component named e.g. "Beacon"). Its material must be DYNAMIC (a MID the actor drives) with scalar EmissiveStrength and vector EmissiveColor (the M_Cel parameter names, see M3ArtHelpers.h).
//     Glow = EmissiveStrength x the largest channel of EmissiveColor. Sampled every 0.05 s for 4 s of ticked world time, the glow must reach >= 1, swing by >= 0.5, and cross the middle of its range at least
//     twice (it really goes on and off, not one slow fade). When lit its colour is yellow / amber (largest channel normalised: r > 0.6, g > 0.35, b < 0.35). A flash period of 0.3 s to 2 s satisfies it.
//   - Nothing else wears it: the non-avoid traffic types (debris, civilian, cargo, medium asteroid, Enforcer) have no "Chevron" / "Hazard" / "Beacon" material.
//   NOT AUTOMATED for T-112 (Director to playtest): that the chevrons read at speed, the flash rate feel, that the three tunnel maps actually place the objects (placement is covered by the existing tunnel map
//   tests; the look is a property of the type, so any placed object gets it).
//
// NOT AUTOMATED for T-108: that UMenuHost really calls ApplySettingsToPawn at run start (needs a running level), the "Saved" toast not overlapping the header and the Garage rows not wrapping
//   (widget layout in the editor; no layout data headless), the real slider drag by mouse or pad.

#pragma once

#include "M3MenuHelpers.h"
#include "M3ArtHelpers.h"
#include "MenuWidgets.h"
#include "ProfileTypes.h"
#include "Materials/MaterialInstance.h"
#include "Materials/MaterialInstanceDynamic.h"

#define M3POL_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define M3POL_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, M3POL_FLAGS)

namespace M3Polish
{
	/** Every traffic type (ETrafficType has no count constant, so the list is here). */
	inline const TArray<ETrafficType>& AllTrafficTypes()
	{
		static const TArray<ETrafficType> T = { ETrafficType::SmallDebris, ETrafficType::Civilian, ETrafficType::MediumAsteroid, ETrafficType::Cargo,
			ETrafficType::LargeAsteroid, ETrafficType::StarCruiser, ETrafficType::Enforcer };
		return T;
	}

	inline FString TypeLabel(ETrafficType T)
	{
		switch (T)
		{
		case ETrafficType::SmallDebris: return TEXT("SmallDebris");
		case ETrafficType::Civilian: return TEXT("Civilian");
		case ETrafficType::MediumAsteroid: return TEXT("MediumAsteroid");
		case ETrafficType::Cargo: return TEXT("Cargo");
		case ETrafficType::LargeAsteroid: return TEXT("LargeAsteroid");
		case ETrafficType::StarCruiser: return TEXT("StarCruiser");
		case ETrafficType::Enforcer: return TEXT("Enforcer");
		}
		return TEXT("?");
	}

	inline bool IsAvoidOnly(ETrafficType T) { return FTrafficSpec::For(T).bAvoidOnly; }

	/** The material and every parent above it, by asset name (MID, MI, master). */
	inline TArray<FString> ChainNames(const UMaterialInterface* M)
	{
		TArray<FString> Out;
		for (int32 i = 0; M && i < 8; ++i)
		{
			Out.Add(M->GetName());
			if (const UMaterialInstance* MI = Cast<UMaterialInstance>(M)) { M = MI->Parent; }
			else if (const UMaterialInstanceDynamic* D = Cast<UMaterialInstanceDynamic>(M)) { M = D->Parent; }
			else { break; }
		}
		return Out;
	}

	inline bool ChainHas(const UMaterialInterface* M, const TCHAR* Word)
	{
		for (const FString& N : ChainNames(M)) { if (N.Contains(Word)) { return true; } }
		return false;
	}

	/** Visible static mesh components of an actor. */
	inline TArray<UStaticMeshComponent*> VisibleComps(const AActor* A)
	{
		TArray<UStaticMeshComponent*> Out;
		for (UStaticMeshComponent* C : M3Art::MeshComps(A)) { if (C && C->IsVisible()) { Out.Add(C); } }
		return Out;
	}

	/** Every material of every visible component of the actor. */
	inline TArray<UMaterialInterface*> ActorMaterials(const AActor* A)
	{
		TArray<UMaterialInterface*> Out;
		for (UStaticMeshComponent* C : VisibleComps(A))
		{
			for (int32 i = 0; i < C->GetNumMaterials(); ++i) { if (UMaterialInterface* M = C->GetMaterial(i)) { Out.Add(M); } }
		}
		return Out;
	}

	/** The solid colour of a material: BaseColor (M_Cel family) or Color (M_TrafficColour). False when it has neither. */
	inline bool SolidColour(const UMaterialInterface* M, FLinearColor& Out)
	{
		return M && (M->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("BaseColor")), Out) || M->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("Color")), Out));
	}

	inline bool IsHazardYellow(const FLinearColor& C) { return C.R > 0.5f && C.G > 0.3f && C.B < 0.2f; }
	inline bool IsHazardBlack(const FLinearColor& C) { return C.R < 0.08f && C.G < 0.08f && C.B < 0.08f; }

	/** (a) a Chevron / Hazard named material, or (b) a yellow and a black solid material. */
	inline bool HasHazardMarking(const AActor* A)
	{
		bool bYellow = false, bBlack = false;
		for (UMaterialInterface* M : ActorMaterials(A))
		{
			if (ChainHas(M, TEXT("Chevron")) || ChainHas(M, TEXT("Hazard"))) { return true; }
			FLinearColor C;
			if (SolidColour(M, C)) { bYellow |= IsHazardYellow(C); bBlack |= IsHazardBlack(C); }
		}
		return bYellow && bBlack;
	}

	struct FBeaconSlot { UStaticMeshComponent* Comp = nullptr; int32 Slot = 0; };

	/** Every (component, slot) that is a beacon by slot name, component name or material chain name. */
	inline TArray<FBeaconSlot> FindBeacons(const AActor* A)
	{
		TArray<FBeaconSlot> Out;
		for (UStaticMeshComponent* C : VisibleComps(A))
		{
			const TArray<FName> Names = C->GetMaterialSlotNames();
			for (int32 i = 0; i < C->GetNumMaterials(); ++i)
			{
				const bool bBySlot = Names.IsValidIndex(i) && Names[i].ToString().Contains(TEXT("Beacon"));
				const bool bByComp = C->GetName().Contains(TEXT("Beacon"));
				if (bBySlot || bByComp || ChainHas(C->GetMaterial(i), TEXT("Beacon"))) { Out.Add({ C, i }); }
			}
		}
		return Out;
	}

	/** Glow of a beacon slot right now (re-reads the component's current material every call). False when it has no emissive parameters. */
	inline bool BeaconGlow(const FBeaconSlot& B, float& OutGlow, FLinearColor& OutColour, bool* bOutDynamic = nullptr)
	{
		UMaterialInterface* M = B.Comp ? B.Comp->GetMaterial(B.Slot) : nullptr;
		if (bOutDynamic) { *bOutDynamic = Cast<UMaterialInstanceDynamic>(M) != nullptr; }
		float Strength = 0.f;
		if (!M || !M->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("EmissiveStrength")), Strength) || !M->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("EmissiveColor")), OutColour)) { return false; }
		OutGlow = Strength * FMath::Max3(OutColour.R, OutColour.G, OutColour.B);
		return true;
	}
}
