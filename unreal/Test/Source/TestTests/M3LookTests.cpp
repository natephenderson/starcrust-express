// T-140 (code task T-141): look-dev rendering pass rule tests. Contract and constants: M3LookHelpers.h. Run: python tools/ci/run_tests.py Test.M3Look
// Names: Test.M3Look.<T2|Sauce|Rings|Title>.<Behaviour>, Test.M3Look.Cel.<Behaviour>, Test.M3Look.Project.<Behaviour>.

#include "M3LookHelpers.h"

using namespace M3Look;

namespace
{
	bool CheckInkPresent(FAutomationTestBase& T, const TCHAR* Map)
	{
		UWorld* World = LoadMapWorld(T, Map);
		if (!World) { return false; }
		T.TestTrue(TEXT("An enabled unbound post-process volume exists"), ActiveVolumes(World).Num() > 0);
		T.TestNotNull(TEXT("A volume blends an ink-line post-process material (PostProcess domain, SceneTexture SceneDepth + WorldNormal)"), InkMaterialOf(World));
		return true;
	}

	bool CheckInkWeights(FAutomationTestBase& T, const TCHAR* Map)
	{
		UWorld* World = LoadMapWorld(T, Map);
		if (!World) { return false; }
		UMaterialInterface* Ink = InkMaterialOf(World);
		if (!T.TestNotNull(TEXT("The map has the ink-line material in a volume"), Ink)) { return false; }
		FName EnvName, VehName; float Env = 0.f, Veh = 0.f;
		const bool bEnv = FindScalar(Ink, [](const FString& N) { return IsEnvLineName(N); }, EnvName, Env);
		const bool bVeh = FindScalar(Ink, [](const FString& N) { return IsVehicleLineName(N); }, VehName, Veh);
		T.TestTrue(TEXT("The ink material has an environment line weight scalar (EnvLineWeight)"), bEnv);
		T.TestTrue(TEXT("The ink material has a vehicle line weight scalar (VehicleLineWeight)"), bVeh);
		if (bEnv && bVeh)
		{
			T.TestTrue(TEXT("The two weights are different parameters"), EnvName != VehName);
			T.TestTrue(*FString::Printf(TEXT("Environment line weight %s=%.3f is above zero"), *EnvName.ToString(), Env), Env > 0.f);
			T.TestTrue(*FString::Printf(TEXT("Vehicle line weight %s=%.3f is above zero"), *VehName.ToString(), Veh), Veh > 0.f);
			T.TestTrue(*FString::Printf(TEXT("Environment lines are not thicker than vehicle lines (%.3f <= %.3f)"), Env, Veh), Env <= Veh);
		}
		return true;
	}

	bool CheckGrade(FAutomationTestBase& T, const TCHAR* Map)
	{
		UWorld* World = LoadMapWorld(T, Map);
		if (!World) { return false; }
		bool bAny = false; FString Why;
		for (const APostProcessVolume* V : ActiveVolumes(World)) { bAny = bAny || GradeIsSet(V->Settings, Why); }
		T.TestTrue(TEXT("A volume sets a colour grade: a LUT with intensity > 0, or saturation / contrast / gamma / gain / offset moved off the defaults"), bAny);
		return true;
	}

	bool CheckAo(FAutomationTestBase& T, const TCHAR* Map)
	{
		UWorld* World = LoadMapWorld(T, Map);
		if (!World) { return false; }
		bool bAny = false;
		for (const APostProcessVolume* V : ActiveVolumes(World))
		{
			const FPostProcessSettings& S = V->Settings;
			if (S.bOverride_AmbientOcclusionIntensity && S.AmbientOcclusionIntensity > 0.f && (!S.bOverride_AmbientOcclusionRadius || S.AmbientOcclusionRadius > 0.f)) { bAny = true; }
		}
		T.TestTrue(TEXT("A volume overrides ambient occlusion with intensity > 0 (and radius > 0 when set)"), bAny);
		return true;
	}

	bool CheckFog(FAutomationTestBase& T, const TCHAR* Map)
	{
		UWorld* World = LoadMapWorld(T, Map);
		if (!World) { return false; }
		T.TestTrue(TEXT("The map has a visible exponential height fog with density > 0"), CountHeightFogs(World) >= 1);
		return true;
	}
}

#define M3LOOK_MAP_TESTS(Id, MapPath) \
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLookInk##Id, "Test.M3Look." #Id ".VolumeCarriesTheInkLineMaterialWithDepthAndNormalEdges", M3LOOK_FLAGS) \
bool FLookInk##Id::RunTest(const FString&) { return CheckInkPresent(*this, MapPath); } \
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLookWeights##Id, "Test.M3Look." #Id ".EnvironmentLineWeightIsNotThickerThanVehicleLineWeight", M3LOOK_FLAGS) \
bool FLookWeights##Id::RunTest(const FString&) { return CheckInkWeights(*this, MapPath); } \
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLookGrade##Id, "Test.M3Look." #Id ".ColourGradeIsSetAndNotDefault", M3LOOK_FLAGS) \
bool FLookGrade##Id::RunTest(const FString&) { return CheckGrade(*this, MapPath); } \
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLookAo##Id, "Test.M3Look." #Id ".AmbientOcclusionIsEnabledInTheVolume", M3LOOK_FLAGS) \
bool FLookAo##Id::RunTest(const FString&) { return CheckAo(*this, MapPath); }

#define M3LOOK_FOG_TEST(Id, MapPath) \
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLookFog##Id, "Test.M3Look." #Id ".HasAnExponentialHeightFog", M3LOOK_FLAGS) \
bool FLookFog##Id::RunTest(const FString&) { return CheckFog(*this, MapPath); }

M3LOOK_MAP_TESTS(T2, TEXT("/Game/Maps/T2_TunnelGreybox"))
M3LOOK_MAP_TESTS(Sauce, TEXT("/Game/Maps/M3_SauceNebulaBypass"))
M3LOOK_MAP_TESTS(Rings, TEXT("/Game/Maps/M3_PepperoniRingsLoop"))
M3LOOK_MAP_TESTS(Title, TEXT("/Game/Maps/M3_Title"))
M3LOOK_FOG_TEST(T2, TEXT("/Game/Maps/T2_TunnelGreybox"))
M3LOOK_FOG_TEST(Sauce, TEXT("/Game/Maps/M3_SauceNebulaBypass"))
M3LOOK_FOG_TEST(Rings, TEXT("/Game/Maps/M3_PepperoniRingsLoop"))

// ================================================================ toon master

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLookCelParams, "Test.M3Look.Cel.OpaqueToonMastersExposeShadowBandSharpnessAndShadowTint", M3LOOK_FLAGS)
bool FLookCelParams::RunTest(const FString&)
{
	const TArray<const UMaterial*> Bases = VehicleOpaqueToonBases();
	if (!TestTrue(TEXT("The vehicle meshes use at least one opaque toon master"), Bases.Num() > 0)) { return false; }
	for (const UMaterial* B : Bases)
	{
		FName SN, TN; float Sharp = 0.f; FLinearColor Tint;
		TestTrue(*FString::Printf(TEXT("%s exposes a shadow-band sharpness scalar (ShadowBandSharpness)"), *B->GetName()), FindScalar(B, [](const FString& N) { return IsSharpnessName(N); }, SN, Sharp));
		TestTrue(*FString::Printf(TEXT("%s exposes a shadow tint vector (ShadowTint)"), *B->GetName()), FindVector(B, [](const FString& N) { return IsShadowTintName(N); }, TN, Tint));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLookCelTint, "Test.M3Look.Cel.TheShadowTintIsTintedNotNeutralOrBlack", M3LOOK_FLAGS)
bool FLookCelTint::RunTest(const FString&)
{
	const TArray<const UMaterial*> Bases = VehicleOpaqueToonBases();
	if (!TestTrue(TEXT("The vehicle meshes use at least one opaque toon master"), Bases.Num() > 0)) { return false; }
	for (const UMaterial* B : Bases)
	{
		FName TN; FLinearColor C;
		if (!FindVector(B, [](const FString& N) { return IsShadowTintName(N); }, TN, C)) { AddError(FString::Printf(TEXT("%s has no shadow tint vector"), *B->GetName())); continue; }
		const float Mx = FMath::Max3(C.R, C.G, C.B), Mn = FMath::Min3(C.R, C.G, C.B);
		TestTrue(*FString::Printf(TEXT("%s %s default (%.2f %.2f %.2f) has chroma >= %.2f"), *B->GetName(), *TN.ToString(), C.R, C.G, C.B, MinTintChroma), Mx - Mn >= MinTintChroma);
		TestTrue(*FString::Printf(TEXT("%s %s default is not black"), *B->GetName(), *TN.ToString()), Mx > 0.05f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLookCelKeeps, "Test.M3Look.Cel.TheOpaqueMasterKeepsItsEmissiveAndBaseColourParameters", M3LOOK_FLAGS)
bool FLookCelKeeps::RunTest(const FString&)
{
	// The beacon checks (Test.M3Art) read these; the new look must not rename them.
	const UMaterial* Cel = LoadObject<UMaterial>(nullptr, TEXT("/Game/Art/CrustBucket/Materials/M_Cel.M_Cel"), nullptr, LOAD_Quiet | LOAD_NoWarn);
	if (!TestNotNull(TEXT("M_Cel loads"), Cel)) { return false; }
	TSet<FName> V, S;
	for (const FMaterialParameterInfo& I : VectorParams(Cel)) { V.Add(I.Name); }
	for (const FMaterialParameterInfo& I : ScalarParams(Cel)) { S.Add(I.Name); }
	TestTrue(TEXT("vector BaseColor"), V.Contains(TEXT("BaseColor")));
	TestTrue(TEXT("vector EmissiveColor"), V.Contains(TEXT("EmissiveColor")));
	TestTrue(TEXT("scalar EmissiveStrength"), S.Contains(TEXT("EmissiveStrength")));
	return true;
}

// ================================================================ project

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLookProjectAo, "Test.M3Look.Project.AmbientOcclusionIsNotTurnedOff", M3LOOK_FLAGS)
bool FLookProjectAo::RunTest(const FString&)
{
	if (const IConsoleVariable* L = IConsoleManager::Get().FindConsoleVariable(TEXT("r.AmbientOcclusionLevels"))) { TestTrue(*FString::Printf(TEXT("r.AmbientOcclusionLevels is not 0 (%d)"), L->GetInt()), L->GetInt() != 0); }
	const IConsoleVariable* D = IConsoleManager::Get().FindConsoleVariable(TEXT("r.DefaultFeature.AmbientOcclusion"));
	if (TestNotNull(TEXT("r.DefaultFeature.AmbientOcclusion exists"), D)) { TestTrue(TEXT("The default AO feature is on"), D->GetInt() != 0); }
	return true;
}
