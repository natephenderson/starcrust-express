// T-148 (code task T-149): stable ink lines (no TSR jitter/blur), distance-limited and occluded vehicle outlines. Run: python tools/ci/run_tests.py Test.M3Ink
// Rule tests, no pixels. Reuses the M3Look contract (InkMaterialOf, EnvLineWeight, VehicleLineWeight). Names: Test.M3Ink.<T2|Sauce|Rings|Title|Project>.<Behaviour>.
//
// ===================================================== CONTRACT (the Programmer picks the method; names are QA's, a fuzzy fallback is stated)
//   STABILITY (each of the four maps, plus project config), EITHER:
//     (a) the ink material's base UMaterial::BlendableLocation is a stage BEFORE temporal AA resolves: BL_BeforeTranslucency or BL_SSRInput
//         (BL_AfterTonemapping / BL_BeforeTonemapping / BL_ReplacingTonemapper / after-DOF stages all run AFTER TSR, so they are NOT accepted: edges would still come from jittered depth), OR
//     (b) the project AA method is not temporal: DefaultEngine.ini [/Script/Engine.RendererSettings] r.AntiAliasingMethod is SET to 0 (None), 1 (FXAA) or 3 (MSAA). Unset means the engine default, TSR (4): rejected.
//         2 (TAA) and 4 (TSR) are rejected. The running console variable (when it exists) must agree. MSAA also needs r.ForwardShading=True in the ini.
//   ENVIRONMENT DISTANCE FADE: the ink material has scalar parameters, read from the instance in the volume:
//         fade start  pinned "FadeStart"  fuzzy: has "fade" and "start" (not "veh")      fade end  pinned "FadeEnd"  fuzzy: has "fade" and "end" (not "veh")
//         0 <= start < end <= kEnvFadeEndMaxCm (finite, 3 km) and end >= kEnvFadeEndMinCm (the lines do not vanish right in front of the ship). Tunable (they are parameters).
//   VEHICLE OUTLINE OCCLUSION: the ink base material reads SceneTexture CustomDepth AND SceneDepth (it compares them), and has a scalar
//         pinned "VehicleOcclusion"  fuzzy: has "occlu" or ("depth" and "test"), value >= 0.5 (1 = the outline is depth tested against the scene).
//         If a scalar with "bias" and ("veh" or "occlu") exists its value is within 0..kBiasMaxCm.
//   VEHICLE OUTLINE MAX DISTANCE: scalar pinned "VehicleMaxDistance" fuzzy: has ("veh" or "stencil" or "outline") and ("dist" or "range" or "max"), not weight/width/thick/fade.
//         Units cm (scene depth units). 0 < value <= kVehicleMaxDistCm (150 m). If a "vehicle fade start" ("veh"+"fade"+"start") exists it is >= 0 and < the max distance.
//   REGRESSIONS stay green: Test.M3Look.* and Test.M3Perf.* (no existing rule changed by this task).
//
// NOT AUTOMATED (Director to playtest): that lines no longer crawl/shimmer/blur at a standstill and at distance, that outlines are actually hidden behind walls, that the fade looks right, before/after captures.

#include "M3LookHelpers.h"
#include "Misc/ConfigCacheIni.h"

using namespace M3Look;

namespace
{
	constexpr float kEnvFadeEndMinCm = 20000.f;    // 200 m
	constexpr float kEnvFadeEndMaxCm = 300000.f;   // 3 km
	constexpr float kVehicleMaxDistCm = 15000.f;   // 150 m
	constexpr float kBiasMaxCm = 200.f;

	bool IniAa(int32& Out) { return GConfig && GConfig->GetInt(TEXT("/Script/Engine.RendererSettings"), TEXT("r.AntiAliasingMethod"), Out, GEngineIni); }

	bool IsPreTsr(EBlendableLocation L) { return L == BL_BeforeTranslucency || L == BL_SSRInput; }

	/** True when the project AA is non temporal; fills why. */
	bool AaIsNonTemporal(FString& Why)
	{
		int32 M = 4; // engine default: TSR
		if (!IniAa(M)) { Why = TEXT("r.AntiAliasingMethod is not set in DefaultEngine.ini (engine default is TSR)"); return false; }
		if (M != 0 && M != 1 && M != 3) { Why = FString::Printf(TEXT("r.AntiAliasingMethod=%d is temporal (TAA/TSR)"), M); return false; }
		if (const IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(TEXT("r.AntiAliasingMethod")))
		{
			if (C->GetInt() != M) { Why = FString::Printf(TEXT("running r.AntiAliasingMethod=%d differs from the ini (%d)"), C->GetInt(), M); return false; }
		}
		if (M == 3)
		{
			bool bFwd = false;
			if (!(GConfig && GConfig->GetBool(TEXT("/Script/Engine.RendererSettings"), TEXT("r.ForwardShading"), bFwd, GEngineIni)) || !bFwd) { Why = TEXT("MSAA needs r.ForwardShading=True"); return false; }
		}
		Why = FString::Printf(TEXT("r.AntiAliasingMethod=%d"), M);
		return true;
	}

	bool CheckStable(FAutomationTestBase& T, const TCHAR* Map)
	{
		UWorld* World = LoadMapWorld(T, Map);
		if (!World) { return false; }
		UMaterialInterface* Ink = InkMaterialOf(World);
		if (!T.TestNotNull(TEXT("The map has the ink-line material in a volume"), Ink)) { return false; }
		const UMaterial* B = Ink->GetBaseMaterial();
		const bool bPre = B && IsPreTsr(B->BlendableLocation.GetValue());
		FString Why;
		const bool bAa = AaIsNonTemporal(Why);
		T.TestTrue(*FString::Printf(TEXT("Ink lines are stable: the ink material is applied before TSR (blendable location %d; wanted BeforeTranslucency or SSRInput) OR the project AA is not temporal (%s)"),
			B ? (int32)B->BlendableLocation.GetValue() : -1, *Why), bPre || bAa);
		return true;
	}

	bool CheckEnvFade(FAutomationTestBase& T, const TCHAR* Map)
	{
		UWorld* World = LoadMapWorld(T, Map);
		if (!World) { return false; }
		UMaterialInterface* Ink = InkMaterialOf(World);
		if (!T.TestNotNull(TEXT("The map has the ink-line material in a volume"), Ink)) { return false; }
		FName SN, EN; float S = 0.f, E = 0.f;
		const bool bS = FindScalar(Ink, [](const FString& N) { return !Has(N, TEXT("veh")) && (N == TEXT("FadeStart") || (Has(N, TEXT("fade")) && Has(N, TEXT("start")))); }, SN, S);
		const bool bE = FindScalar(Ink, [](const FString& N) { return !Has(N, TEXT("veh")) && (N == TEXT("FadeEnd") || (Has(N, TEXT("fade")) && Has(N, TEXT("end")))); }, EN, E);
		T.TestTrue(TEXT("The ink material has an environment fade start parameter (FadeStart)"), bS);
		T.TestTrue(TEXT("The ink material has an environment fade end parameter (FadeEnd)"), bE);
		if (bS && bE)
		{
			T.TestTrue(*FString::Printf(TEXT("%s=%.0f is not negative and below %s=%.0f"), *SN.ToString(), S, *EN.ToString(), E), S >= 0.f && S < E);
			T.TestTrue(*FString::Printf(TEXT("%s=%.0f is finite and within %.0f..%.0f cm"), *EN.ToString(), E, kEnvFadeEndMinCm, kEnvFadeEndMaxCm), FMath::IsFinite(E) && E >= kEnvFadeEndMinCm && E <= kEnvFadeEndMaxCm);
		}
		return true;
	}

	bool IsVehicleDistName(const FString& N)
	{
		if (N == TEXT("VehicleMaxDistance")) { return true; }
		return HasAny(N, { TEXT("veh"), TEXT("stencil"), TEXT("outline") }) && HasAny(N, { TEXT("dist"), TEXT("range"), TEXT("max") })
			&& !HasAny(N, { TEXT("weight"), TEXT("width"), TEXT("thick") }) && !Has(N, TEXT("fade"));
	}

	bool CheckVehicle(FAutomationTestBase& T, const TCHAR* Map)
	{
		UWorld* World = LoadMapWorld(T, Map);
		if (!World) { return false; }
		UMaterialInterface* Ink = InkMaterialOf(World);
		if (!T.TestNotNull(TEXT("The map has the ink-line material in a volume"), Ink)) { return false; }
		const UMaterial* B = Ink->GetBaseMaterial();
		T.TestTrue(TEXT("The ink material reads SceneTexture CustomDepth (the vehicle silhouette)"), ReadsSceneTexture(B, PPI_CustomDepth));
		T.TestTrue(TEXT("The ink material reads SceneTexture SceneDepth (to compare against the scene)"), ReadsSceneTexture(B, PPI_SceneDepth));

		FName N; float V = 0.f;
		if (T.TestTrue(TEXT("The ink material has a vehicle occlusion parameter (VehicleOcclusion)"),
			FindScalar(Ink, [](const FString& S) { return S == TEXT("VehicleOcclusion") || Has(S, TEXT("occlu")) || (Has(S, TEXT("depth")) && Has(S, TEXT("test"))); }, N, V)))
		{
			T.TestTrue(*FString::Printf(TEXT("%s=%.2f is on (>= 0.5): outlines are depth tested against the scene"), *N.ToString(), V), V >= 0.5f);
		}
		FName BN; float BV = 0.f;
		if (FindScalar(Ink, [](const FString& S) { return Has(S, TEXT("bias")) && HasAny(S, { TEXT("veh"), TEXT("occlu") }); }, BN, BV))
		{
			T.TestTrue(*FString::Printf(TEXT("%s=%.1f is within 0..%.0f cm"), *BN.ToString(), BV, kBiasMaxCm), BV >= 0.f && BV <= kBiasMaxCm);
		}
		FName DN; float D = 0.f;
		if (T.TestTrue(TEXT("The ink material has a vehicle outline max distance parameter (VehicleMaxDistance, cm)"), FindScalar(Ink, [](const FString& S) { return IsVehicleDistName(S); }, DN, D)))
		{
			T.TestTrue(*FString::Printf(TEXT("%s=%.0f cm is above 0 and at most %.0f cm (150 m)"), *DN.ToString(), D, kVehicleMaxDistCm), D > 0.f && D <= kVehicleMaxDistCm);
			FName FN; float F = 0.f;
			if (FindScalar(Ink, [](const FString& S) { return Has(S, TEXT("veh")) && Has(S, TEXT("fade")) && Has(S, TEXT("start")); }, FN, F))
			{
				T.TestTrue(*FString::Printf(TEXT("%s=%.0f is not negative and below the max distance %.0f"), *FN.ToString(), F, D), F >= 0.f && F < D);
			}
		}
		return true;
	}
}

#define M3INK_MAP_TESTS(Id, MapPath) \
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInkStable##Id, "Test.M3Ink." #Id ".InkIsAppliedBeforeTsrOrAaIsNotTemporal", M3LOOK_FLAGS) \
bool FInkStable##Id::RunTest(const FString&) { return CheckStable(*this, MapPath); } \
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInkFade##Id, "Test.M3Ink." #Id ".EnvironmentLinesHaveAFiniteTunableDistanceFade", M3LOOK_FLAGS) \
bool FInkFade##Id::RunTest(const FString&) { return CheckEnvFade(*this, MapPath); } \
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInkVeh##Id, "Test.M3Ink." #Id ".VehicleOutlinesAreDepthTestedAndLimitedToAMaxDistance", M3LOOK_FLAGS) \
bool FInkVeh##Id::RunTest(const FString&) { return CheckVehicle(*this, MapPath); }

M3INK_MAP_TESTS(T2, TEXT("/Game/Maps/T2_TunnelGreybox"))
M3INK_MAP_TESTS(Sauce, TEXT("/Game/Maps/M3_SauceNebulaBypass"))
M3INK_MAP_TESTS(Rings, TEXT("/Game/Maps/M3_PepperoniRingsLoop"))
M3INK_MAP_TESTS(Title, TEXT("/Game/Maps/M3_Title"))

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInkProjectAa, "Test.M3Ink.Project.AntiAliasingIsStatedAndNotImplicitlyTemporal", M3LOOK_FLAGS)
bool FInkProjectAa::RunTest(const FString&)
{
	// A temporal method (or an unset one) is only acceptable when the ink material is pre-TSR; the project must say which in DefaultEngine.ini.
	int32 M = -1;
	const bool bSet = IniAa(M);
	FString Why;
	if (AaIsNonTemporal(Why)) { return true; }
	TestTrue(*FString::Printf(TEXT("r.AntiAliasingMethod is stated in DefaultEngine.ini (%s)"), *Why), bSet);
	UWorld* World = LoadMapWorld(*this, TEXT("/Game/Maps/T2_TunnelGreybox"));
	if (!World) { return false; }
	UMaterialInterface* Ink = InkMaterialOf(World);
	const UMaterial* B = Ink ? Ink->GetBaseMaterial() : nullptr;
	TestTrue(TEXT("With a temporal AA method the ink base material has a pre-TSR blendable location"), B && IsPreTsr(B->BlendableLocation.GetValue()));
	return true;
}
