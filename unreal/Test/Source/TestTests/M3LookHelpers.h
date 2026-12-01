// T-140 (code task T-141): the look-dev rendering pass. Shared helpers and the CONTRACT. Run: python tools/ci/run_tests.py Test.M3Look
// Rule tests, no pixels. Written to tolerate how the Programmer builds it; where a name is pinned there is also a fuzzy fallback (stated below).
//
// ===================================================== CONTRACT (all assets /Game; tests load the maps and read the saved data)
//   MAPS: the three tunnels (/Game/Maps/T2_TunnelGreybox, M3_SauceNebulaBypass, M3_PepperoniRingsLoop) AND /Game/Maps/M3_Title ("all four").
//   "THE VOLUME" = an enabled, unbound APostProcessVolume with BlendWeight > 0 (any number of them; the checks look at all of them together).
//
//   INK LINES: a blendable of such a volume (weight > 0, a material or an instance of one) whose BASE material is MaterialDomain PostProcess and has SceneTexture nodes for BOTH
//        PPI_SceneDepth and PPI_WorldNormal (depth + normal edge detection; a Custom HLSL node may consume them, HLSL-only lookups are not visible to the test).
//        It may be the reworked M_PP_Outline or a new material. It is the "ink material". It exposes two SCALAR parameters, found on the instance in the volume, with the value the map really uses:
//          environment line weight  pinned name "EnvLineWeight"      fuzzy: name contains "env" (any case) and one of "line", "weight", "width", "thick"
//          vehicle line weight      pinned name "VehicleLineWeight"  fuzzy: name contains "veh" or "stencil" or "char", and one of "line", "weight", "width", "thick"
//        Both > 0 and EnvLineWeight <= VehicleLineWeight (environment lines are thinner than or as thick as vehicle lines).
//        The stencil outline is untouched: the existing Test.M3Art.Outline.* / Test.M3Dress.* custom depth rules stay in force (the environment is edge detected, not stencilled).
//
//        T-142 (code task T-143) CHANGED RULE: the ink pass is no longer depth-only and the toon masters are no longer unlit. The pass now draws creases from the world normal angle and edges from the colour,
//        the toon masters are lit (the GBuffer holds normals) and the toon ramp is applied in post. Those rules live in Test.M3Perf (M3PerfHelpers.h, section 2). The checks below are unchanged: the SceneTexture
//        SceneDepth + WorldNormal nodes, the two weights (EnvLineWeight <= VehicleLineWeight), and the ShadowBandSharpness / ShadowTint parameters on the opaque masters (keep them even if the ramp moves to post).
//   TOON SHADOW: every OPAQUE toon master (base material under /Game/Art/ named M_Toon* or M_Cel*, not translucent) that a vehicle mesh uses exposes
//          scalar  pinned "ShadowBandSharpness"  fuzzy: name contains "sharp" or "crisp", and "band" or "shadow"
//          vector  pinned "ShadowTint"           fuzzy: name contains "shadow" and one of "tint", "color", "colour"
//        The tint is TINTED, not neutral: its default value has (max channel - min channel) >= 0.05 and is not black (max channel > 0.05).
//        Vehicle meshes are the 11 of M3Art::VehicleMeshNames(). Glass (translucent) masters are exempt.
//
//   AO: (a) a volume overrides ambient occlusion (bOverride_AmbientOcclusionIntensity) with intensity > 0 (radius > 0 when overridden) on all four maps;
//       (b) the project does not turn AO off: console variable r.AmbientOcclusionLevels is not 0 (when it exists) and r.DefaultFeature.AmbientOcclusion is not 0.
//
//   COLOUR GRADE: on all four maps a volume sets a colour grade that is not the default: EITHER a ColorGradingLUT texture is set (override bit on, LUT not null, ColorGradingIntensity overridden and > 0),
//       OR any of ColorSaturation / ColorContrast / ColorGamma / ColorGain (overridden, a channel off 1.0 by >= 0.02) or ColorOffset (overridden, a channel off 0.0 by >= 0.005) is changed.
//
//   FOG: each of the THREE TUNNEL maps contains an AExponentialHeightFog (or any actor with a UExponentialHeightFogComponent) that is visible with FogDensity > 0.
//       (The title map is not required to have fog.)
//
// NOT AUTOMATED (Director to playtest): line look and thickness in pixels, shadow band feel, the grade against concept frame 1, haze strength, frame time.

#pragma once

#include "M3ArtHelpers.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Materials/MaterialInstance.h"

#define M3LOOK_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

namespace M3Look
{
	using namespace M3Art;

	inline const TCHAR* PinnedEnvLine() { return TEXT("EnvLineWeight"); }
	inline const TCHAR* PinnedVehicleLine() { return TEXT("VehicleLineWeight"); }
	inline const TCHAR* PinnedSharpness() { return TEXT("ShadowBandSharpness"); }
	inline const TCHAR* PinnedShadowTint() { return TEXT("ShadowTint"); }
	constexpr float MinTintChroma = 0.05f;

	inline bool Has(const FString& S, const TCHAR* Sub) { return S.Contains(Sub, ESearchCase::IgnoreCase); }
	inline bool HasAny(const FString& S, std::initializer_list<const TCHAR*> Subs) { for (const TCHAR* X : Subs) { if (Has(S, X)) { return true; } } return false; }

	inline bool IsEnvLineName(const FString& N) { return N == PinnedEnvLine() || (Has(N, TEXT("env")) && HasAny(N, { TEXT("line"), TEXT("weight"), TEXT("width"), TEXT("thick") })); }
	inline bool IsVehicleLineName(const FString& N) { return N == PinnedVehicleLine() || (HasAny(N, { TEXT("veh"), TEXT("stencil"), TEXT("char") }) && HasAny(N, { TEXT("line"), TEXT("weight"), TEXT("width"), TEXT("thick") })); }
	inline bool IsSharpnessName(const FString& N) { return N == PinnedSharpness() || (HasAny(N, { TEXT("sharp"), TEXT("crisp") }) && HasAny(N, { TEXT("band"), TEXT("shadow") })); }
	inline bool IsShadowTintName(const FString& N) { return N == PinnedShadowTint() || (Has(N, TEXT("shadow")) && HasAny(N, { TEXT("tint"), TEXT("color"), TEXT("colour") })); }

	inline TArray<FMaterialParameterInfo> ScalarParams(const UMaterialInterface* M)
	{
		TArray<FMaterialParameterInfo> Out; TArray<FGuid> Ids;
		if (M) { M->GetAllScalarParameterInfo(Out, Ids); }
		return Out;
	}
	inline TArray<FMaterialParameterInfo> VectorParams(const UMaterialInterface* M)
	{
		TArray<FMaterialParameterInfo> Out; TArray<FGuid> Ids;
		if (M) { M->GetAllVectorParameterInfo(Out, Ids); }
		return Out;
	}

	/** First scalar parameter of M whose name satisfies Pred; returns its name and the effective value. */
	template <typename P>
	bool FindScalar(const UMaterialInterface* M, P Pred, FName& OutName, float& OutValue)
	{
		for (const FMaterialParameterInfo& I : ScalarParams(M))
		{
			if (Pred(I.Name.ToString()))
			{
				OutName = I.Name;
				OutValue = 0.f;
				M->GetScalarParameterValue(FHashedMaterialParameterInfo(I), OutValue);
				return true;
			}
		}
		return false;
	}
	template <typename P>
	bool FindVector(const UMaterialInterface* M, P Pred, FName& OutName, FLinearColor& OutValue)
	{
		for (const FMaterialParameterInfo& I : VectorParams(M))
		{
			if (Pred(I.Name.ToString()))
			{
				OutName = I.Name;
				OutValue = FLinearColor::Black;
				M->GetVectorParameterValue(FHashedMaterialParameterInfo(I), OutValue);
				return true;
			}
		}
		return false;
	}

	inline bool ReadsSceneTexture(const UMaterial* M, ESceneTextureId Id)
	{
		if (!M) { return false; }
		for (const UMaterialExpression* E : M->GetExpressions())
		{
			if (const UMaterialExpressionSceneTexture* S = Cast<UMaterialExpressionSceneTexture>(E)) { if (S->SceneTextureId == Id) { return true; } }
		}
		return false;
	}

	/** Post-process material doing depth + normal edge detection. */
	inline bool IsInkMaterial(UMaterialInterface* MI)
	{
		const UMaterial* B = MI ? MI->GetBaseMaterial() : nullptr;
		return B && B->MaterialDomain == MD_PostProcess && ReadsSceneTexture(B, PPI_SceneDepth) && ReadsSceneTexture(B, PPI_WorldNormal);
	}

	inline bool VolumeActive(const APostProcessVolume* V) { return V && V->bEnabled && V->bUnbound && V->BlendWeight > 0.f; }

	inline TArray<const APostProcessVolume*> ActiveVolumes(UWorld* World)
	{
		TArray<const APostProcessVolume*> Out;
		for (TActorIterator<APostProcessVolume> It(World); It; ++It) { if (VolumeActive(*It)) { Out.Add(*It); } }
		return Out;
	}

	/** The ink material (as placed in the volume: the instance if there is one) or null. */
	inline UMaterialInterface* InkMaterialOf(UWorld* World)
	{
		for (const APostProcessVolume* V : ActiveVolumes(World))
		{
			for (const FWeightedBlendable& B : V->Settings.WeightedBlendables.Array)
			{
				UMaterialInterface* MI = Cast<UMaterialInterface>(B.Object);
				if (MI && B.Weight > 0.f && IsInkMaterial(MI)) { return MI; }
			}
		}
		return nullptr;
	}

	inline bool GradeIsSet(const FPostProcessSettings& S, FString& OutWhy)
	{
		if (S.bOverride_ColorGradingLUT && S.ColorGradingLUT && S.bOverride_ColorGradingIntensity && S.ColorGradingIntensity > 0.f) { OutWhy = TEXT("LUT ") + S.ColorGradingLUT->GetName(); return true; }
		auto Off = [](const FVector4& V, double Neutral, double Tol) { return FMath::Abs(V.X - Neutral) >= Tol || FMath::Abs(V.Y - Neutral) >= Tol || FMath::Abs(V.Z - Neutral) >= Tol; };
		if (S.bOverride_ColorSaturation && Off(S.ColorSaturation, 1.0, 0.02)) { OutWhy = TEXT("saturation"); return true; }
		if (S.bOverride_ColorContrast && Off(S.ColorContrast, 1.0, 0.02)) { OutWhy = TEXT("contrast"); return true; }
		if (S.bOverride_ColorGamma && Off(S.ColorGamma, 1.0, 0.02)) { OutWhy = TEXT("gamma"); return true; }
		if (S.bOverride_ColorGain && Off(S.ColorGain, 1.0, 0.02)) { OutWhy = TEXT("gain"); return true; }
		if (S.bOverride_ColorOffset && Off(S.ColorOffset, 0.0, 0.005)) { OutWhy = TEXT("offset"); return true; }
		return false;
	}

	/** Number of visible exponential height fog components with density > 0. */
	inline int32 CountHeightFogs(UWorld* World)
	{
		int32 N = 0;
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			TArray<UExponentialHeightFogComponent*> Fogs;
			(*It)->GetComponents<UExponentialHeightFogComponent>(Fogs);
			for (const UExponentialHeightFogComponent* F : Fogs) { if (F->IsVisible() && F->FogDensity > 0.f) { ++N; } }
		}
		return N;
	}

	/** Opaque toon masters used by the vehicle meshes (deduplicated). */
	inline TArray<const UMaterial*> VehicleOpaqueToonBases()
	{
		TArray<const UMaterial*> Out;
		for (const FString& N : VehicleMeshNames())
		{
			const UStaticMesh* M = LoadMesh(N);
			if (!M) { continue; }
			for (const FStaticMaterial& S : M->GetStaticMaterials())
			{
				const UMaterial* B = S.MaterialInterface ? S.MaterialInterface->GetBaseMaterial() : nullptr;
				if (IsToonBase(B) && !IsTranslucentToon(B)) { Out.AddUnique(B); }
			}
		}
		return Out;
	}
}
