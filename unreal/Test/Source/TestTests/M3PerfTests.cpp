// T-142 (code task T-143): performance pass rule tests. Contract and constants: M3PerfHelpers.h. Run: python tools/ci/run_tests.py Test.M3Perf
// Names: Test.M3Perf.<Config|Toon|Options|Graphics|Overlay|Traffic|Cull|T2|Sauce|Rings|Title>.<Behaviour>.

#include "M3PerfHelpers.h"

using namespace M3Perf;
using namespace M3;
using namespace M3Menu;

// ================================================================ 1. config

namespace
{
	bool IniInt(const TCHAR* Key, int32& Out) { return GConfig && GConfig->GetInt(TEXT("/Script/Engine.RendererSettings"), Key, Out, GEngineIni); }
	bool IniBool(const TCHAR* Key, bool& Out) { return GConfig && GConfig->GetBool(TEXT("/Script/Engine.RendererSettings"), Key, Out, GEngineIni); }
}

M3PERF_TEST(FPerfCfgLumen, "Test.M3Perf.Config.LumenIsOffForGlobalIlluminationAndReflections")
bool FPerfCfgLumen::RunTest(const FString&)
{
	// 1 = Lumen for both settings.
	for (const TCHAR* Key : { TEXT("r.DynamicGlobalIlluminationMethod"), TEXT("r.ReflectionMethod") })
	{
		int32 V = -1;
		if (TestTrue(*FString::Printf(TEXT("DefaultEngine.ini sets %s"), Key), IniInt(Key, V))) { TestTrue(*FString::Printf(TEXT("%s is not Lumen (1), it is %d"), Key, V), V != 1); }
		if (const IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(Key)) { TestTrue(*FString::Printf(TEXT("The running value of %s is not Lumen (%d)"), Key, C->GetInt()), C->GetInt() != 1); }
	}
	return true;
}

M3PERF_TEST(FPerfCfgRt, "Test.M3Perf.Config.RayTracingIsOff")
bool FPerfCfgRt::RunTest(const FString&)
{
	bool B = true;
	if (TestTrue(TEXT("DefaultEngine.ini sets r.RayTracing"), IniBool(TEXT("r.RayTracing"), B))) { TestFalse(TEXT("r.RayTracing is False"), B); }
	B = true;
	if (TestTrue(TEXT("DefaultEngine.ini sets r.RayTracing.RayTracingProxies.ProjectEnabled"), IniBool(TEXT("r.RayTracing.RayTracingProxies.ProjectEnabled"), B))) { TestFalse(TEXT("RayTracingProxies.ProjectEnabled is False"), B); }
	return true;
}

M3PERF_TEST(FPerfCfgSdf, "Test.M3Perf.Config.MeshDistanceFieldsAreOff")
bool FPerfCfgSdf::RunTest(const FString&)
{
	bool B = true;
	if (TestTrue(TEXT("DefaultEngine.ini sets r.GenerateMeshDistanceFields"), IniBool(TEXT("r.GenerateMeshDistanceFields"), B))) { TestFalse(TEXT("r.GenerateMeshDistanceFields is False"), B); }
	if (const IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(TEXT("r.GenerateMeshDistanceFields"))) { TestEqual(TEXT("The running r.GenerateMeshDistanceFields is 0"), C->GetInt(), 0); }
	return true;
}

// ================================================================ 2. lit toon materials, ramp in post, normal creases

M3PERF_TEST(FPerfToonLit, "Test.M3Perf.Toon.OpaqueToonMastersOfTheVehiclesAreLit")
bool FPerfToonLit::RunTest(const FString&)
{
	const TArray<const UMaterial*> Bases = VehicleOpaqueToonBases();
	if (!TestTrue(TEXT("The vehicle meshes use at least one opaque toon master"), Bases.Num() > 0)) { return false; }
	for (const UMaterial* B : Bases) { TestTrue(*FString::Printf(TEXT("%s has a lit shading model (the GBuffer needs a world normal)"), *B->GetName()), IsLitBase(B)); }
	const UMaterial* Cel = LoadObject<UMaterial>(nullptr, TEXT("/Game/Art/CrustBucket/Materials/M_Cel.M_Cel"), nullptr, LOAD_Quiet | LOAD_NoWarn);
	if (TestNotNull(TEXT("M_Cel loads"), Cel)) { TestTrue(TEXT("M_Cel is lit"), IsLitBase(Cel)); }
	return true;
}

namespace
{
	bool CheckKitLit(FAutomationTestBase& T, const TCHAR* Map)
	{
		UWorld* World = LoadMapWorld(T, Map);
		if (!World) { return false; }
		ATunnelTrack* Track = FirstTrack(World);
		if (!T.TestNotNull(TEXT("The map has a tunnel track"), Track)) { return false; }
		int32 Checked = 0;
		for (UHierarchicalInstancedStaticMeshComponent* C : KitComponents(Track))
		{
			if (C->GetInstanceCount() <= 0) { continue; }
			for (int32 i = 0; i < C->GetNumMaterials(); ++i)
			{
				UMaterialInterface* M = C->GetMaterial(i);
				const UMaterial* B = M ? M->GetBaseMaterial() : nullptr;
				if (!B || B->GetBlendMode() == BLEND_Translucent) { continue; }
				++Checked;
				T.TestTrue(*FString::Printf(TEXT("%s slot %d (%s, base %s) is lit"), *C->GetName(), i, *M->GetName(), *B->GetName()), IsLitBase(B));
			}
		}
		T.TestTrue(TEXT("The tunnel kit has opaque materials to check"), Checked > 0);
		return true;
	}

	bool CheckRamp(FAutomationTestBase& T, const TCHAR* Map)
	{
		UWorld* World = LoadMapWorld(T, Map);
		if (!World) { return false; }
		const TArray<UMaterialInterface*> Posts = PostMaterials(World);
		if (!T.TestTrue(TEXT("A volume blends at least one post-process material"), Posts.Num() > 0)) { return false; }
		bool bAny = false; FString Why;
		for (UMaterialInterface* MI : Posts)
		{
			FString W;
			if (IsRampMaterial(MI, W)) { bAny = true; } else { Why += MI->GetName() + TEXT(": ") + W + TEXT("; "); }
		}
		T.TestTrue(*FString::Printf(TEXT("A post-process material applies the toon ramp (ToonRampSteps 2..8 or a set ramp texture, reads the scene colour). Seen: %s"), *Why), bAny);
		return true;
	}

	bool CheckInkNormals(FAutomationTestBase& T, const TCHAR* Map)
	{
		UWorld* World = LoadMapWorld(T, Map);
		if (!World) { return false; }
		UMaterialInterface* Ink = InkMaterialOf(World);
		if (!T.TestNotNull(TEXT("The map has the ink-line material in a volume"), Ink)) { return false; }
		T.TestTrue(TEXT("The ink material reads the scene colour (colour-edge lines)"), ReadsSceneColour(Ink->GetBaseMaterial()));

		FName N; float V = 0.f; bool bPinned = false;
		if (T.TestTrue(TEXT("The ink material has a crease angle scalar (CreaseAngleDeg)"), FindScalarNamed(Ink, TEXT("CreaseAngleDeg"), { TEXT("crease") }, { TEXT("angle"), TEXT("thresh") }, N, V, bPinned)))
		{
			T.TestTrue(*FString::Printf(TEXT("%s=%.2f is above zero"), *N.ToString(), V), V > 0.f);
			if (bPinned) { T.TestTrue(*FString::Printf(TEXT("CreaseAngleDeg %.2f is within %.0f..%.0f degrees"), V, kCreaseMinDeg, kCreaseMaxDeg), V >= kCreaseMinDeg && V <= kCreaseMaxDeg); }
		}
		bPinned = false;
		if (T.TestTrue(TEXT("The ink material has a colour edge threshold scalar (ColorEdgeThreshold)"),
			FindScalar(Ink, [](const FString& S) { return S == TEXT("ColorEdgeThreshold") || (Has(S, TEXT("col")) && HasAny(S, { TEXT("edge"), TEXT("thresh") })); }, N, V)))
		{
			T.TestTrue(*FString::Printf(TEXT("%s=%.3f is in (0, %.1f]"), *N.ToString(), V, kColourEdgeMax), V > 0.f && V <= kColourEdgeMax);
		}
		for (const FMaterialParameterInfo& I : ScalarParams(Ink))
		{
			if (I.Name == TEXT("UseGBufferNormal"))
			{
				float U = 0.f; Ink->GetScalarParameterValue(FHashedMaterialParameterInfo(I), U);
				T.TestTrue(*FString::Printf(TEXT("UseGBufferNormal is on (%.2f): the creases come from the normal, not from depth alone"), U), U >= 0.5f);
			}
		}
		return true;
	}
}

#define M3PERF_MAP_TESTS(Id, MapPath) \
M3PERF_TEST(FPerfRamp##Id, "Test.M3Perf." #Id ".ASceneVolumeAppliesTheToonRampInPostProcess") \
bool FPerfRamp##Id::RunTest(const FString&) { return CheckRamp(*this, MapPath); } \
M3PERF_TEST(FPerfInk##Id, "Test.M3Perf." #Id ".InkPassDrawsCreasesFromTheNormalAndColourEdges") \
bool FPerfInk##Id::RunTest(const FString&) { return CheckInkNormals(*this, MapPath); }

#define M3PERF_TUNNEL_TESTS(Id, MapPath) \
M3PERF_MAP_TESTS(Id, MapPath) \
M3PERF_TEST(FPerfKitLit##Id, "Test.M3Perf." #Id ".TunnelKitMaterialsAreLit") \
bool FPerfKitLit##Id::RunTest(const FString&) { return CheckKitLit(*this, MapPath); }

M3PERF_TUNNEL_TESTS(T2, TEXT("/Game/Maps/T2_TunnelGreybox"))
M3PERF_TUNNEL_TESTS(Sauce, TEXT("/Game/Maps/M3_SauceNebulaBypass"))
M3PERF_TUNNEL_TESTS(Rings, TEXT("/Game/Maps/M3_PepperoniRingsLoop"))
M3PERF_MAP_TESTS(Title, TEXT("/Game/Maps/M3_Title"))

// ================================================================ 3. options, presets, frame cap, vsync

M3PERF_TEST(FPerfOptDefaults, "Test.M3Perf.Options.NewSettingsDefaultToHighPresetNoCapVsyncOffOverlayOff")
bool FPerfOptDefaults::RunTest(const FString&)
{
	const FStarcrustSettings S;
	TestTrue(TEXT("Default preset is High"), S.GraphicsPreset == EGfxPreset::High);
	TestFalse(TEXT("VSync off"), S.bVSync);
	TestEqual(TEXT("No frame cap"), S.FrameCapFps, 0);
	TestFalse(TEXT("Performance overlay is OFF by default"), S.bShowPerfOverlay);
	FSlotScope Slot;
	FMenuFlow F;
	ToRoute(F);
	F.OpenOptions();
	TestNearlyEqual(TEXT("GetOption overlay reads 0"), F.GetOption(EMenuOption::PerfOverlay), 0.f, 0.0001f);
	TestNearlyEqual(TEXT("GetOption preset reads High (2)"), F.GetOption(EMenuOption::GraphicsPreset), 2.f, 0.0001f);
	TestNearlyEqual(TEXT("GetOption frame cap reads 0"), F.GetOption(EMenuOption::FrameCap), 0.f, 0.0001f);
	TestNearlyEqual(TEXT("GetOption vsync reads 0"), F.GetOption(EMenuOption::VSync), 0.f, 0.0001f);
	return true;
}

M3PERF_TEST(FPerfOptStored, "Test.M3Perf.Options.EveryNewOptionIsStoredInTheProfileSettings")
bool FPerfOptStored::RunTest(const FString&)
{
	FSlotScope Slot; FCVarScope CV;
	FMenuFlow F;
	ToRoute(F);
	F.OpenOptions();
	TestTrue(TEXT("Preset Low"), F.SetOption(EMenuOption::GraphicsPreset, 0.f));
	TestTrue(TEXT("VSync on"), F.SetOption(EMenuOption::VSync, 1.f));
	TestTrue(TEXT("Frame cap 60"), F.SetOption(EMenuOption::FrameCap, 60.f));
	TestTrue(TEXT("Overlay on"), F.SetOption(EMenuOption::PerfOverlay, 1.f));
	const FStarcrustSettings& S = FProfileStore::Get().Settings;
	TestTrue(TEXT("Preset stored"), S.GraphicsPreset == EGfxPreset::Low);
	TestTrue(TEXT("VSync stored"), S.bVSync);
	TestEqual(TEXT("Cap stored"), S.FrameCapFps, 60);
	TestTrue(TEXT("Overlay stored"), S.bShowPerfOverlay);
	TestNearlyEqual(TEXT("GetOption preset"), F.GetOption(EMenuOption::GraphicsPreset), 0.f, 0.0001f);
	TestNearlyEqual(TEXT("GetOption vsync"), F.GetOption(EMenuOption::VSync), 1.f, 0.0001f);
	TestNearlyEqual(TEXT("GetOption cap"), F.GetOption(EMenuOption::FrameCap), 60.f, 0.0001f);
	TestNearlyEqual(TEXT("GetOption overlay"), F.GetOption(EMenuOption::PerfOverlay), 1.f, 0.0001f);
	TestTrue(TEXT("Overlay turns off again"), F.SetOption(EMenuOption::PerfOverlay, 0.f));
	TestFalse(TEXT("... in the profile"), FProfileStore::Get().Settings.bShowPerfOverlay);
	TestTrue(TEXT("The old options kept their numbers (ReduceBlur is still 6)"), static_cast<int32>(EMenuOption::ReduceBlur) == 6 && static_cast<int32>(EMenuOption::GraphicsPreset) > 6);
	return true;
}

M3PERF_TEST(FPerfOptClamp, "Test.M3Perf.Options.PresetRoundsAndClampsAndFrameCapClamps")
bool FPerfOptClamp::RunTest(const FString&)
{
	FSlotScope Slot; FCVarScope CV;
	FMenuFlow F;
	ToRoute(F);
	F.OpenOptions();
	auto Preset = [&](float In) { F.SetOption(EMenuOption::GraphicsPreset, In); return F.GetOption(EMenuOption::GraphicsPreset); };
	TestNearlyEqual(TEXT("9 clamps to Ultra (3)"), Preset(9.f), 3.f, 0.0001f);
	TestNearlyEqual(TEXT("-4 clamps to Low (0)"), Preset(-4.f), 0.f, 0.0001f);
	TestNearlyEqual(TEXT("1.4 rounds to Medium (1)"), Preset(1.4f), 1.f, 0.0001f);
	TestNearlyEqual(TEXT("1.6 rounds to High (2)"), Preset(1.6f), 2.f, 0.0001f);
	auto Cap = [&](float In) { F.SetOption(EMenuOption::FrameCap, In); return F.GetOption(EMenuOption::FrameCap); };
	TestNearlyEqual(TEXT("60 stays"), Cap(60.f), 60.f, 0.0001f);
	TestNearlyEqual(TEXT("1000 clamps to the max"), Cap(1000.f), static_cast<float>(GraphicsRules::MaxFrameCap), 0.0001f);
	TestNearlyEqual(TEXT("10 clamps up to the min"), Cap(10.f), static_cast<float>(GraphicsRules::MinFrameCap), 0.0001f);
	TestNearlyEqual(TEXT("-5 is off (0)"), Cap(-5.f), 0.f, 0.0001f);
	TestNearlyEqual(TEXT("59.6 rounds to 60"), Cap(59.6f), 60.f, 0.0001f);
	TestNearlyEqual(TEXT("0 is off"), Cap(0.f), 0.f, 0.0001f);
	return true;
}

M3PERF_TEST(FPerfOptSaved, "Test.M3Perf.Options.AChangeIsAutosavedAndSurvivesAReload")
bool FPerfOptSaved::RunTest(const FString&)
{
	FSlotScope Slot; FCVarScope CV;
	FMenuFlow F;
	ToRoute(F);
	F.OpenOptions();
	F.ClearToasts();
	int32 Saves = FProfileStore::GetSaveCount();
	F.SetOption(EMenuOption::GraphicsPreset, 3.f);
	TestEqual(TEXT("One save for the preset"), FProfileStore::GetSaveCount(), ++Saves);
	TestTrue(TEXT("Toast: saved"), HasToast(F, TEXT("UI_SAVE_SAVED")));
	F.SetOption(EMenuOption::VSync, 1.f);
	TestEqual(TEXT("One save for VSync"), FProfileStore::GetSaveCount(), ++Saves);
	F.SetOption(EMenuOption::FrameCap, 144.f);
	TestEqual(TEXT("One save for the cap"), FProfileStore::GetSaveCount(), ++Saves);
	F.SetOption(EMenuOption::PerfOverlay, 1.f);
	TestEqual(TEXT("One save for the overlay"), FProfileStore::GetSaveCount(), ++Saves);
	F.SetOption(EMenuOption::PerfOverlay, 1.f);
	TestEqual(TEXT("The same value again saves nothing"), FProfileStore::GetSaveCount(), Saves);
	FProfileStore::FlushSaves();
	FProfileStore::ResetActive();
	TestTrue(TEXT("Set-up: a new game is back on High"), FProfileStore::Get().Settings.GraphicsPreset == EGfxPreset::High);
	FMenuFlow Fresh;
	TestTrue(TEXT("Continue loads the file"), Fresh.Continue());
	Fresh.OpenOptions();
	TestNearlyEqual(TEXT("Preset is back (Ultra)"), Fresh.GetOption(EMenuOption::GraphicsPreset), 3.f, 0.0001f);
	TestNearlyEqual(TEXT("VSync is back"), Fresh.GetOption(EMenuOption::VSync), 1.f, 0.0001f);
	TestNearlyEqual(TEXT("Cap is back"), Fresh.GetOption(EMenuOption::FrameCap), 144.f, 0.0001f);
	TestNearlyEqual(TEXT("Overlay is back"), Fresh.GetOption(EMenuOption::PerfOverlay), 1.f, 0.0001f);
	return true;
}

M3PERF_TEST(FPerfOptScreen, "Test.M3Perf.Options.TheNewOptionsOnlyChangeOnTheOptionsScreen")
bool FPerfOptScreen::RunTest(const FString&)
{
	FSlotScope Slot; FCVarScope CV;
	FMenuFlow F;
	TestFalse(TEXT("Preset off the Options screen"), F.SetOption(EMenuOption::GraphicsPreset, 0.f));
	TestFalse(TEXT("VSync off the Options screen"), F.SetOption(EMenuOption::VSync, 1.f));
	TestFalse(TEXT("Cap off the Options screen"), F.SetOption(EMenuOption::FrameCap, 60.f));
	TestFalse(TEXT("Overlay off the Options screen"), F.SetOption(EMenuOption::PerfOverlay, 1.f));
	const FStarcrustSettings& S = FProfileStore::Get().Settings;
	TestTrue(TEXT("Nothing changed"), S.GraphicsPreset == EGfxPreset::High && !S.bVSync && S.FrameCapFps == 0 && !S.bShowPerfOverlay);
	return true;
}

M3PERF_TEST(FPerfOptWidgets, "Test.M3Perf.Options.TheOptionsScreenListsGraphicsVsyncFrameCapAndTheOverlay")
bool FPerfOptWidgets::RunTest(const FString&)
{
	const FString Widgets = ReadSource(TEXT("MenuWidgets.cpp"));
	FString Csv;
	FFileHelper::LoadFileToString(Csv, *FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), TEXT("../../design/ui_text.csv"))));
	if (!TestTrue(TEXT("MenuWidgets.cpp and design/ui_text.csv load"), !Widgets.IsEmpty() && !Csv.IsEmpty())) { return false; }
	for (const TCHAR* Id : { TEXT("UI_OPT_GRAPHICS"), TEXT("UI_OPT_VSYNC"), TEXT("UI_OPT_FRAME_CAP"), TEXT("UI_OPT_PERF_OVERLAY"),
		TEXT("UI_OPT_PRESET_LOW"), TEXT("UI_OPT_PRESET_MEDIUM"), TEXT("UI_OPT_PRESET_HIGH"), TEXT("UI_OPT_PRESET_ULTRA") })
	{
		TestTrue(*FString::Printf(TEXT("MenuWidgets.cpp uses %s"), Id), Widgets.Contains(Id));
		TestTrue(*FString::Printf(TEXT("%s is a row of ui_text.csv"), Id), Csv.Contains(FString(Id) + TEXT(",")));
	}
	return true;
}

// ---------------------------------------------------------------- graphics rules

M3PERF_TEST(FPerfGfxSpec, "Test.M3Perf.Graphics.PresetsGoFromLowToUltraAndHighIsTheShippedLook")
bool FPerfGfxSpec::RunTest(const FString&)
{
	const EGfxPreset All[4] = { EGfxPreset::Low, EGfxPreset::Medium, EGfxPreset::High, EGfxPreset::Ultra };
	FGraphicsPresetSpec S[4];
	for (int32 i = 0; i < 4; ++i)
	{
		S[i] = GraphicsRules::Spec(All[i]);
		TestEqual(*FString::Printf(TEXT("Preset %d quality level"), i), S[i].Quality, i);
		TestTrue(*FString::Printf(TEXT("Preset %d resolution %.0f%% is within %.0f..%.0f"), i, S[i].ResolutionScalePct, kScaleMinPct, kScaleMaxPct), S[i].ResolutionScalePct >= kScaleMinPct && S[i].ResolutionScalePct <= kScaleMaxPct);
		TestTrue(*FString::Printf(TEXT("Preset %d view distance scale %.2f is within %.1f..%.1f"), i, S[i].ViewDistanceScale, kViewScaleMin, kViewScaleMax), S[i].ViewDistanceScale >= kViewScaleMin && S[i].ViewDistanceScale <= kViewScaleMax);
		if (i > 0)
		{
			TestTrue(*FString::Printf(TEXT("Resolution never drops going up (%d)"), i), S[i].ResolutionScalePct >= S[i - 1].ResolutionScalePct);
			TestTrue(*FString::Printf(TEXT("View distance never drops going up (%d)"), i), S[i].ViewDistanceScale >= S[i - 1].ViewDistanceScale);
		}
	}
	TestTrue(TEXT("Low resolution is below Ultra"), S[0].ResolutionScalePct < S[3].ResolutionScalePct);
	TestTrue(TEXT("Low view distance is below Ultra"), S[0].ViewDistanceScale < S[3].ViewDistanceScale);
	TestTrue(TEXT("Low is below High in resolution"), S[0].ResolutionScalePct < S[2].ResolutionScalePct);
	TestNearlyEqual(TEXT("High is 100% resolution"), S[2].ResolutionScalePct, 100.f, 0.01f);
	TestNearlyEqual(TEXT("High is view distance scale 1"), S[2].ViewDistanceScale, 1.f, 0.001f);
	return true;
}

M3PERF_TEST(FPerfGfxClamp, "Test.M3Perf.Graphics.FrameCapClampsToOffOrMinToMax")
bool FPerfGfxClamp::RunTest(const FString&)
{
	TestEqual(TEXT("0 is off"), GraphicsRules::ClampFrameCap(0), 0);
	TestEqual(TEXT("negative is off"), GraphicsRules::ClampFrameCap(-30), 0);
	TestEqual(TEXT("1 goes up to the minimum"), GraphicsRules::ClampFrameCap(1), GraphicsRules::MinFrameCap);
	TestEqual(TEXT("29 goes up to the minimum"), GraphicsRules::ClampFrameCap(GraphicsRules::MinFrameCap - 1), GraphicsRules::MinFrameCap);
	TestEqual(TEXT("The minimum stays"), GraphicsRules::ClampFrameCap(GraphicsRules::MinFrameCap), GraphicsRules::MinFrameCap);
	TestEqual(TEXT("60 stays"), GraphicsRules::ClampFrameCap(60), 60);
	TestEqual(TEXT("The maximum stays"), GraphicsRules::ClampFrameCap(GraphicsRules::MaxFrameCap), GraphicsRules::MaxFrameCap);
	TestEqual(TEXT("Above the maximum clamps"), GraphicsRules::ClampFrameCap(100000), GraphicsRules::MaxFrameCap);
	TestTrue(TEXT("The band is 30..360 or wider-sane"), GraphicsRules::MinFrameCap >= 15 && GraphicsRules::MinFrameCap <= 60 && GraphicsRules::MaxFrameCap >= 240);
	return true;
}

M3PERF_TEST(FPerfGfxApplyCap, "Test.M3Perf.Graphics.ApplyWritesTheFrameCapAndVSync")
bool FPerfGfxApplyCap::RunTest(const FString&)
{
	FCVarScope CV;
	FStarcrustSettings S;
	S.FrameCapFps = 60; S.bVSync = true;
	GraphicsRules::Apply(S);
	float V = -1.f;
	if (CVarFloat(*this, TEXT("t.MaxFPS"), V)) { TestNearlyEqual(TEXT("t.MaxFPS is the cap"), V, 60.f, 0.01f); }
	if (CVarFloat(*this, TEXT("r.VSync"), V)) { TestNearlyEqual(TEXT("r.VSync is on"), V, 1.f, 0.01f); }
	S.FrameCapFps = 0; S.bVSync = false;
	GraphicsRules::Apply(S);
	if (CVarFloat(*this, TEXT("t.MaxFPS"), V)) { TestNearlyEqual(TEXT("No cap writes 0"), V, 0.f, 0.01f); }
	if (CVarFloat(*this, TEXT("r.VSync"), V)) { TestNearlyEqual(TEXT("r.VSync is off"), V, 0.f, 0.01f); }
	S.FrameCapFps = 5;
	GraphicsRules::Apply(S);
	if (CVarFloat(*this, TEXT("t.MaxFPS"), V)) { TestNearlyEqual(TEXT("A tiny cap is raised to the minimum"), V, static_cast<float>(GraphicsRules::MinFrameCap), 0.01f); }
	return true;
}

M3PERF_TEST(FPerfGfxApplyPreset, "Test.M3Perf.Graphics.ApplyWritesTheResolutionViewDistanceAndQualityOfEveryPreset")
bool FPerfGfxApplyPreset::RunTest(const FString&)
{
	FCVarScope CV;
	for (int32 i = 0; i < 4; ++i)
	{
		FStarcrustSettings S;
		S.GraphicsPreset = static_cast<EGfxPreset>(i);
		GraphicsRules::Apply(S);
		const FGraphicsPresetSpec Spec = GraphicsRules::Spec(S.GraphicsPreset);
		float V = -1.f;
		if (CVarFloat(*this, TEXT("r.ScreenPercentage"), V)) { TestNearlyEqual(*FString::Printf(TEXT("Preset %d r.ScreenPercentage"), i), V, Spec.ResolutionScalePct, 0.01f); }
		if (CVarFloat(*this, TEXT("r.ViewDistanceScale"), V)) { TestNearlyEqual(*FString::Printf(TEXT("Preset %d r.ViewDistanceScale"), i), V, Spec.ViewDistanceScale, 0.001f); }
		for (const TCHAR* G : { TEXT("sg.ViewDistanceQuality"), TEXT("sg.ShadowQuality"), TEXT("sg.PostProcessQuality"), TEXT("sg.EffectsQuality") })
		{
			if (CVarFloat(*this, G, V)) { TestNearlyEqual(*FString::Printf(TEXT("Preset %d %s"), i, G), V, static_cast<float>(Spec.Quality), 0.01f); }
		}
	}
	return true;
}

M3PERF_TEST(FPerfGfxMenuApplies, "Test.M3Perf.Graphics.ChangingTheOptionsAppliesAtOnce")
bool FPerfGfxMenuApplies::RunTest(const FString&)
{
	FSlotScope Slot; FCVarScope CV;
	FMenuFlow F;
	ToRoute(F);
	F.OpenOptions();
	float V = -1.f;
	F.SetOption(EMenuOption::GraphicsPreset, 0.f);
	if (CVarFloat(*this, TEXT("r.ScreenPercentage"), V)) { TestNearlyEqual(TEXT("Low applied: r.ScreenPercentage"), V, GraphicsRules::Spec(EGfxPreset::Low).ResolutionScalePct, 0.01f); }
	if (CVarFloat(*this, TEXT("sg.ShadowQuality"), V)) { TestNearlyEqual(TEXT("Low applied: sg.ShadowQuality"), V, 0.f, 0.01f); }
	F.SetOption(EMenuOption::GraphicsPreset, 3.f);
	if (CVarFloat(*this, TEXT("sg.ShadowQuality"), V)) { TestNearlyEqual(TEXT("Ultra applied: sg.ShadowQuality"), V, 3.f, 0.01f); }
	F.SetOption(EMenuOption::FrameCap, 90.f);
	if (CVarFloat(*this, TEXT("t.MaxFPS"), V)) { TestNearlyEqual(TEXT("Cap applied: t.MaxFPS"), V, 90.f, 0.01f); }
	F.SetOption(EMenuOption::VSync, 1.f);
	if (CVarFloat(*this, TEXT("r.VSync"), V)) { TestNearlyEqual(TEXT("VSync applied"), V, 1.f, 0.01f); }
	F.SetOption(EMenuOption::FrameCap, 0.f, false);   // a drag: in memory and applied, nothing written
	if (CVarFloat(*this, TEXT("t.MaxFPS"), V)) { TestNearlyEqual(TEXT("A staged cap change is applied too"), V, 0.f, 0.01f); }
	return true;
}

M3PERF_TEST(FPerfGfxStartup, "Test.M3Perf.Graphics.TheSavedSettingsAreAppliedAtStart")
bool FPerfGfxStartup::RunTest(const FString&)
{
	TArray<FString> Files;
	const FString Dir = FPaths::Combine(FPaths::ProjectDir(), TEXT("Source/Test"));
	IFileManager::Get().FindFiles(Files, *(Dir / TEXT("*.cpp")), true, false);
	int32 Callers = 0;
	for (const FString& F : Files)
	{
		if (F == TEXT("GraphicsSettings.cpp") || F == TEXT("MenuFlow.cpp")) { continue; }
		FString Text;
		if (FFileHelper::LoadFileToString(Text, *(Dir / F)) && Text.Contains(TEXT("GraphicsRules::Apply("))) { ++Callers; }
	}
	TestTrue(TEXT("A start-up path (MenuHost::ApplyOptions) calls GraphicsRules::Apply with the saved settings"), Callers >= 1);
	return true;
}

// ================================================================ 4. performance overlay

M3PERF_TEST(FPerfOvText, "Test.M3Perf.Overlay.TheTextShowsFpsFrameMsAndGameRenderAndGpuMs")
bool FPerfOvText::RunTest(const FString&)
{
	FPerfSample S;
	S.FrameMs = 16.7f; S.GameMs = 4.2f; S.RenderMs = 6.1f; S.GpuMs = 9.8f;
	const TArray<FString> Lines = PerfOverlay::Lines(S);
	TestTrue(*FString::Printf(TEXT("2 to 4 lines (%d)"), Lines.Num()), Lines.Num() >= 2 && Lines.Num() <= 4);
	FString All;
	for (const FString& L : Lines) { All += L + TEXT("\n"); TestTrue(*FString::Printf(TEXT("Line '%s' is at most %d characters"), *L, kOverlayMaxChars), L.Len() <= kOverlayMaxChars); }
	for (const TCHAR* W : { TEXT("FPS"), TEXT("Game"), TEXT("Render"), TEXT("GPU") }) { TestTrue(*FString::Printf(TEXT("The text names '%s'"), W), All.Contains(W, ESearchCase::IgnoreCase)); }
	for (const TCHAR* N : { TEXT("60"), TEXT("16.7"), TEXT("4.2"), TEXT("6.1"), TEXT("9.8") }) { TestTrue(*FString::Printf(TEXT("The text shows %s"), N), All.Contains(N)); }
	return true;
}

M3PERF_TEST(FPerfOvFps, "Test.M3Perf.Overlay.FpsIsOneThousandOverTheFrameTimeAndZeroForNoFrame")
bool FPerfOvFps::RunTest(const FString&)
{
	FPerfSample S;
	S.FrameMs = 16.6667f;
	TestNearlyEqual(TEXT("16.67 ms is 60 fps"), S.Fps(), 60.f, 0.05f);
	S.FrameMs = 8.f;
	TestNearlyEqual(TEXT("8 ms is 125 fps"), S.Fps(), 125.f, 0.05f);
	S.FrameMs = 0.f;
	TestNearlyEqual(TEXT("0 ms is 0 fps, not infinity"), S.Fps(), 0.f, 0.0001f);
	S.FrameMs = -3.f;
	TestNearlyEqual(TEXT("A negative time is 0 fps"), S.Fps(), 0.f, 0.0001f);
	FPerfSample Zero;
	const TArray<FString> Lines = PerfOverlay::Lines(Zero);
	TestTrue(TEXT("An all-zero sample still has text"), Lines.Num() >= 2);
	const FPerfSample Now = FPerfSample::Capture();
	for (const float V : { Now.FrameMs, Now.GameMs, Now.RenderMs, Now.GpuMs }) { TestTrue(TEXT("A captured time is finite and not negative"), FMath::IsFinite(V) && V >= 0.f); }
	return true;
}

M3PERF_TEST(FPerfOvLayout, "Test.M3Perf.Overlay.TheBlockIsSmallOnScreenAndNeverOverlapsAHudPanel")
bool FPerfOvLayout::RunTest(const FString&)
{
	const FVector2D Views[] = { FVector2D(1920, 1080), FVector2D(1280, 800), FVector2D(2560, 1080), FVector2D(1280, 720), FVector2D(3840, 2160) };
	for (const FVector2D& V : Views)
	{
		const FBox2D R = PerfOverlay::ComputeRect(V);
		const FString L = FString::Printf(TEXT("%.0fx%.0f"), V.X, V.Y);
		if (!TestTrue(*(L + TEXT(": the rect is valid and has an area")), R.bIsValid && R.GetSize().X > 0.0 && R.GetSize().Y > 0.0)) { continue; }
		TestTrue(*(L + TEXT(": inside the screen")), R.Min.X >= 0.0 && R.Min.Y >= 0.0 && R.Max.X <= V.X && R.Max.Y <= V.Y);
		TestTrue(*(L + TEXT(": not wider than the width fraction")), R.GetSize().X <= V.X * kOverlayMaxWidthFrac);
		TestTrue(*(L + TEXT(": not taller than the height fraction")), R.GetSize().Y <= V.Y * kOverlayMaxHeightFrac);
		const FVector2D Centres[] = { V * 0.5, FVector2D(V.X * 0.35, V.Y * 0.55), FVector2D(V.X * 0.65, V.Y * 0.45) };
		for (const FVector2D& C : Centres)
		{
			const FBox2D Ship(C - FVector2D(V.Y * 0.12, V.Y * 0.06), C + FVector2D(V.Y * 0.12, V.Y * 0.06));
			const FHudLayout Layout = TechlineHud::ComputeLayout(V, Ship, C);
			for (const TPair<EHudElement, FBox2D>& E : Layout.Rects)
			{
				if (!E.Value.bIsValid) { continue; }
				const bool bOverlap = R.Min.X < E.Value.Max.X && R.Max.X > E.Value.Min.X && R.Min.Y < E.Value.Max.Y && R.Max.Y > E.Value.Min.Y;
				TestFalse(*FString::Printf(TEXT("%s: the overlay does not overlap HUD element %d"), *L, static_cast<int32>(E.Key)), bOverlap);
			}
		}
	}
	return true;
}

M3PERF_TEST(FPerfOvHud, "Test.M3Perf.Overlay.TheHudDrawsItOnlyWhenTheSettingIsOn")
bool FPerfOvHud::RunTest(const FString&)
{
	const FString Hud = ReadSource(TEXT("CrustBucketHUD.cpp"));
	if (!TestFalse(TEXT("CrustBucketHUD.cpp loads"), Hud.IsEmpty())) { return false; }
	TestTrue(TEXT("The HUD uses PerfOverlay"), Hud.Contains(TEXT("PerfOverlay")));
	TestTrue(TEXT("The HUD reads the bShowPerfOverlay setting"), Hud.Contains(TEXT("bShowPerfOverlay")));
	return true;
}

// ================================================================ 5. traffic and Enforcer streaming window

M3PERF_TEST(FPerfTrDefaults, "Test.M3Perf.Traffic.WindowDefaultsAreAKilometreAheadAndALittleBehind")
bool FPerfTrDefaults::RunTest(const FString&)
{
	const ATunnelTrack* D = GetDefault<ATunnelTrack>();
	TestTrue(*FString::Printf(TEXT("TrafficSpawnAheadCm %.0f is within %.0f..%.0f"), D->TrafficSpawnAheadCm, kAheadMin, kAheadMax), D->TrafficSpawnAheadCm >= kAheadMin && D->TrafficSpawnAheadCm <= kAheadMax);
	TestTrue(*FString::Printf(TEXT("TrafficDespawnBehindCm %.0f is within %.0f..%.0f"), D->TrafficDespawnBehindCm, kBehindMin, kBehindMax), D->TrafficDespawnBehindCm >= kBehindMin && D->TrafficDespawnBehindCm <= kBehindMax);
	return true;
}

M3PERF_TEST(FPerfTrStart, "Test.M3Perf.Traffic.StartSpawnsOnlyThePlacementsInTheWindowAhead")
bool FPerfTrStart::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = StreamTrack(W);
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	const int32 Want = ExpectedInWindow(T, 0.f);
	if (!TestTrue(*FString::Printf(TEXT("Set-up: some but not all placements are in the first window (%d of %d)"), Want, kNumPlacements), Want > 0 && Want < kNumPlacements)) { return false; }
	TestEqual(TEXT("StartTrafficStream returns the number spawned"), T->StartTrafficStream(0.f), Want);
	TestEqual(TEXT("The track lists exactly those"), Live(T).Num(), Want);
	TestEqual(TEXT("The world holds exactly those (nothing else spawned)"), WorldTrafficCount(W.World), Want);
	for (const ATrafficObject* O : Live(T)) { TestTrue(TEXT("Each is inside the window ahead"), O->GetDistanceAlongTunnel() <= kTestAhead + 1.f); }
	return true;
}

M3PERF_TEST(FPerfTrWalk, "Test.M3Perf.Traffic.TheWindowFollowsThePlayerSpawningAheadAndDespawningBehind")
bool FPerfTrWalk::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = StreamTrack(W);
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	T->StartTrafficStream(0.f);
	int32 Spawned = ExpectedInWindow(T, 0.f), Peak = 0;
	for (float P = 1234.f; P <= kTestLength + kTestBehind + 5000.f; P += 3333.f)
	{
		Spawned += T->UpdateTrafficWindow(P);
		const int32 Live_ = Live(T).Num();
		Peak = FMath::Max(Peak, Live_);
		const int32 Lo = ExpectedInWindow(T, P, 1.f), Hi = ExpectedInWindow(T, P, -1.f);
		if (Live_ < Lo || Live_ > Hi)
		{
			AddError(FString::Printf(TEXT("At player distance %.0f the track has %d live, the window holds %d..%d placements"), P, Live_, Lo, Hi));
			return false;
		}
		for (const ATrafficObject* O : Live(T))
		{
			if (O->GetDistanceAlongTunnel() < P - kTestBehind - 1.f || O->GetDistanceAlongTunnel() > P + kTestAhead + 1.f) { AddError(FString::Printf(TEXT("A live object at %.0f is outside the window around %.0f"), O->GetDistanceAlongTunnel(), P)); return false; }
		}
	}
	TestEqual(TEXT("After the walk everything has been despawned"), Live(T).Num(), 0);
	TestEqual(TEXT("Every placement spawned exactly once over the walk"), Spawned, kNumPlacements);
	const int32 MaxInWindow = FMath::CeilToInt((kTestAhead + kTestBehind) / kSpacing) + 1;
	TestTrue(*FString::Printf(TEXT("The live count never passed %d (peak %d of %d placements)"), MaxInWindow, Peak, kNumPlacements), Peak <= MaxInWindow && Peak < kNumPlacements);
	TestEqual(TEXT("No traffic actors are left in the world"), WorldTrafficCount(W.World), 0);
	return true;
}

M3PERF_TEST(FPerfTrPatrol, "Test.M3Perf.Traffic.PatrolEnforcersAreWindowedLikeTraffic")
bool FPerfTrPatrol::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = Straight(W, kTestLength);
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	T->TrafficSpawnAheadCm = kTestAhead; T->TrafficDespawnBehindCm = kTestBehind;
	T->PatrolPlacements.Add(Placement(ETrafficType::Enforcer, 300000.f));
	T->StartTrafficStream(0.f);
	TestEqual(TEXT("A far patrol is not spawned at the start"), Live(T).Num(), 0);
	TestEqual(TEXT("It spawns once the window reaches it"), T->UpdateTrafficWindow(250000.f), 1);
	if (TestEqual(TEXT("... as one live actor"), Live(T).Num(), 1)) { TestTrue(TEXT("... of type Enforcer"), Live(T)[0]->GetTrafficType() == ETrafficType::Enforcer); }
	TestEqual(TEXT("Not again on the next update"), T->UpdateTrafficWindow(251000.f), 0);
	T->UpdateTrafficWindow(330000.f);
	TestEqual(TEXT("It despawns once the player is past it by the behind distance"), Live(T).Num(), 0);
	return true;
}

M3PERF_TEST(FPerfTrMoving, "Test.M3Perf.Traffic.MovingTrafficDespawnsOnceItsCurrentDistanceIsBehindThePlayer")
bool FPerfTrMoving::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = Straight(W, kTestLength);
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	T->TrafficSpawnAheadCm = kTestAhead; T->TrafficDespawnBehindCm = kTestBehind;
	T->TrafficPlacements.Add(Placement(ETrafficType::Civilian, 80000.f, -11000.f));   // oncoming
	T->StartTrafficStream(60000.f);
	if (!TestEqual(TEXT("It is spawned when the player is at 60000"), Live(T).Num(), 1)) { return false; }
	W.Tick(3.f);   // about 33000 cm toward the player: now near 47000, behind the player by more than 10000
	T->UpdateTrafficWindow(60000.f);
	TestEqual(TEXT("It is gone once it is past the player"), Live(T).Num(), 0);
	TestEqual(TEXT("... from the world too"), WorldTrafficCount(W.World), 0);
	return true;
}

M3PERF_TEST(FPerfTrNoReturn, "Test.M3Perf.Traffic.ADestroyedObjectDoesNotComeBackInTheSameRun")
bool FPerfTrNoReturn::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = StreamTrack(W);
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	T->StartTrafficStream(0.f);
	const TArray<ATrafficObject*> Before = Live(T);
	if (!TestTrue(TEXT("Set-up: something is live"), Before.Num() > 0)) { return false; }
	const float Dist = Before[0]->GetDistanceAlongTunnel();
	Before[0]->Destroy();
	T->UpdateTrafficWindow(1000.f);
	T->UpdateTrafficWindow(5000.f);
	for (const ATrafficObject* O : Live(T)) { TestTrue(*FString::Printf(TEXT("Nothing respawned at %.0f"), Dist), FMath::Abs(O->GetDistanceAlongTunnel() - Dist) > 1.f); }
	return true;
}

M3PERF_TEST(FPerfTrTick, "Test.M3Perf.Traffic.TheTrackMovesTheWindowWithTheShipEachTick")
bool FPerfTrTick::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = StreamTrack(W);
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	T->StartTrafficStream(0.f);
	const FTransform Start = T->GetStartTransform();
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>(Start.GetLocation(), Start.Rotator());
	if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
	FlightTest::Fly(P);
	W.Tick(10.f);   // cruising: well past the first window
	const float D = T->GetClosestDistanceAlongTunnel(P->GetActorLocation());
	if (!TestTrue(*FString::Printf(TEXT("Set-up: the ship flew on (%.0f cm)"), D), D > 60000.f)) { return false; }
	constexpr float Slack = 3000.f;
	TestTrue(*FString::Printf(TEXT("At least the placements well inside the window around %.0f are live"), D), Live(T).Num() >= ExpectedInWindow(T, D, Slack));
	for (const ATrafficObject* O : Live(T))
	{
		TestTrue(*FString::Printf(TEXT("A live object at %.0f is inside the window around %.0f"), O->GetDistanceAlongTunnel(), D), O->GetDistanceAlongTunnel() >= D - kTestBehind - Slack && O->GetDistanceAlongTunnel() <= D + kTestAhead + Slack);
	}
	TestTrue(*FString::Printf(TEXT("The first placements (60000, 80000) are gone: live %d"), Live(T).Num()), Live(T).Num() < kNumPlacements);
	return true;
}

M3PERF_TEST(FPerfTrRestart, "Test.M3Perf.Traffic.RestartRunStartsTheWindowAgainAtTheStart")
bool FPerfTrRestart::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = StreamTrack(W);
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	T->StartTrafficStream(0.f);
	T->UpdateTrafficWindow(300000.f);
	const int32 Want = ExpectedInWindow(T, 0.f);
	T->RestartRun();
	TestEqual(TEXT("The first window is back, no duplicates"), Live(T).Num(), Want);
	TestEqual(TEXT("... in the world too"), WorldTrafficCount(W.World), Want);
	for (const ATrafficObject* O : Live(T)) { TestTrue(TEXT("Each is inside the first window"), O->GetDistanceAlongTunnel() <= kTestAhead + 1.f); }
	return true;
}

M3PERF_TEST(FPerfTrBeginPlay, "Test.M3Perf.Traffic.ATrackThatBeginsPlayWithPlacementsSpawnsOnlyTheFirstWindow")
bool FPerfTrBeginPlay::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = W.SpawnWith<ATunnelTrack>([](ATunnelTrack* Tr)
	{
		TArray<FVector> P;
		for (int32 i = 0; i <= 10; ++i) { P.Add(FVector(kTestLength / 10.f * i, 0, 0)); }
		Tr->BuildFromPoints(P, 6000.f);
		Tr->TrafficSpawnAheadCm = kTestAhead; Tr->TrafficDespawnBehindCm = kTestBehind;
		for (int32 i = 0; i < kNumPlacements; ++i) { Tr->TrafficPlacements.Add(Placement(ETrafficType::SmallDebris, kFirstPlacement + kSpacing * i)); }
	});
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	const int32 Want = ExpectedInWindow(T, 0.f);
	TestTrue(*FString::Printf(TEXT("Set-up: a partial window (%d of %d)"), Want, kNumPlacements), Want > 0 && Want < kNumPlacements);
	TestEqual(TEXT("BeginPlay spawned only the first window"), Live(T).Num(), Want);
	return true;
}

M3PERF_TEST(FPerfTrLegacy, "Test.M3Perf.Traffic.SpawnPlacementsStillSpawnsEverythingAndTheShipDoesNotStreamItAway")
bool FPerfTrLegacy::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = StreamTrack(W);
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	TestEqual(TEXT("SpawnPlacements spawns every placement past the safe start"), T->SpawnPlacements(), kNumPlacements);
	const FTransform Start = T->GetStartTransform();
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>(Start.GetLocation(), Start.Rotator());
	if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
	FlightTest::Fly(P);
	W.Tick(8.f);
	TestEqual(TEXT("Explicitly spawned traffic is not streamed away behind the ship"), Live(T).Num(), kNumPlacements);
	return true;
}

namespace
{
	bool CheckPlacementsBounded(FAutomationTestBase& T, const TCHAR* Map)
	{
		UWorld* World = LoadMapWorld(T, Map);
		if (!World) { return false; }
		ATunnelTrack* Track = FirstTrack(World);
		if (!T.TestNotNull(TEXT("The map has a tunnel track"), Track)) { return false; }
		T.TestTrue(*FString::Printf(TEXT("The map's TrafficSpawnAheadCm %.0f is within %.0f..%.0f"), Track->TrafficSpawnAheadCm, kAheadMin, kAheadMax), Track->TrafficSpawnAheadCm >= kAheadMin && Track->TrafficSpawnAheadCm <= kAheadMax);
		T.TestTrue(*FString::Printf(TEXT("The map's TrafficDespawnBehindCm %.0f is within %.0f..%.0f"), Track->TrafficDespawnBehindCm, kBehindMin, kBehindMax), Track->TrafficDespawnBehindCm >= kBehindMin && Track->TrafficDespawnBehindCm <= kBehindMax);
		TArray<float> D;
		for (const FTunnelTrafficPlacement& P : Track->TrafficPlacements) { if (P.DistanceCm >= Track->GetSafeStartLengthCm()) { D.Add(P.DistanceCm); } }
		for (const FTunnelTrafficPlacement& P : Track->PatrolPlacements) { if (P.DistanceCm >= Track->GetSafeStartLengthCm()) { D.Add(P.DistanceCm); } }
		D.Sort();
		const float Window = Track->TrafficSpawnAheadCm + Track->TrafficDespawnBehindCm;
		int32 Max = 0;
		for (int32 i = 0; i < D.Num(); ++i)
		{
			int32 N = 0;
			for (int32 j = i; j < D.Num() && D[j] <= D[i] + Window; ++j) { ++N; }
			Max = FMath::Max(Max, N);
		}
		T.TestTrue(*FString::Printf(TEXT("At most %d placements fall in any window of %.0f cm (the most is %d of %d)"), kMaxLiveInAnyWindow, Window, Max, D.Num()), Max <= kMaxLiveInAnyWindow);
		return true;
	}
}

#define M3PERF_BOUND_TEST(Id, MapPath) \
M3PERF_TEST(FPerfBound##Id, "Test.M3Perf." #Id ".TheLiveTrafficInAnyWindowIsBounded") \
bool FPerfBound##Id::RunTest(const FString&) { return CheckPlacementsBounded(*this, MapPath); }
M3PERF_BOUND_TEST(T2, TEXT("/Game/Maps/T2_TunnelGreybox"))
M3PERF_BOUND_TEST(Sauce, TEXT("/Game/Maps/M3_SauceNebulaBypass"))
M3PERF_BOUND_TEST(Rings, TEXT("/Game/Maps/M3_PepperoniRingsLoop"))

// ================================================================ 6. cull distances and LODs

namespace
{
	bool CheckKitCull(FAutomationTestBase& T, const TCHAR* Map)
	{
		UWorld* World = LoadMapWorld(T, Map);
		if (!World) { return false; }
		ATunnelTrack* Track = FirstTrack(World);
		if (!T.TestNotNull(TEXT("The map has a tunnel track"), Track)) { return false; }
		int32 N = 0;
		for (UHierarchicalInstancedStaticMeshComponent* C : KitComponents(Track))
		{
			if (C->GetInstanceCount() <= 0) { continue; }
			++N;
			const float Cull = EffectiveCull(C);
			T.TestTrue(*FString::Printf(TEXT("%s has a cull distance within %.0f..%.0f (it is %.0f)"), *C->GetName(), kKitCullMinCm, kKitCullMaxCm, Cull), Cull >= kKitCullMinCm && Cull <= kKitCullMaxCm);
		}
		T.TestTrue(TEXT("The kit has instanced components"), N > 0);
		return true;
	}

	bool CheckSetPieceCull(FAutomationTestBase& T, const TCHAR* Map)
	{
		UWorld* World = LoadMapWorld(T, Map);
		if (!World) { return false; }
		int32 N = 0;
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			TArray<UStaticMeshComponent*> Comps;
			(*It)->GetComponents<UStaticMeshComponent>(Comps);
			for (const UStaticMeshComponent* C : Comps)
			{
				if (!C->GetStaticMesh() || !IsSetPieceMesh(C->GetStaticMesh()->GetName())) { continue; }
				++N;
				const float Cull = EffectiveCull(C);
				T.TestTrue(*FString::Printf(TEXT("%s (%s) has a cull distance within %.0f..%.0f (it is %.0f)"), *(*It)->GetName(), *C->GetStaticMesh()->GetName(), kSetCullMinCm, kSetCullMaxCm, Cull), Cull >= kSetCullMinCm && Cull <= kSetCullMaxCm);
			}
		}
		T.TestTrue(TEXT("The map has set piece meshes"), N > 0);
		return true;
	}
}

#define M3PERF_CULL_TESTS(Id, MapPath) \
M3PERF_TEST(FPerfKitCull##Id, "Test.M3Perf." #Id ".TunnelKitInstancesHaveACullDistance") \
bool FPerfKitCull##Id::RunTest(const FString&) { return CheckKitCull(*this, MapPath); } \
M3PERF_TEST(FPerfSetCull##Id, "Test.M3Perf." #Id ".SetPiecesHaveACullDistance") \
bool FPerfSetCull##Id::RunTest(const FString&) { return CheckSetPieceCull(*this, MapPath); }
M3PERF_CULL_TESTS(T2, TEXT("/Game/Maps/T2_TunnelGreybox"))
M3PERF_CULL_TESTS(Sauce, TEXT("/Game/Maps/M3_SauceNebulaBypass"))
M3PERF_CULL_TESTS(Rings, TEXT("/Game/Maps/M3_PepperoniRingsLoop"))

M3PERF_TEST(FPerfTrafficCull, "Test.M3Perf.Cull.EveryTrafficTypeHasACullDistanceOnItsMeshes")
bool FPerfTrafficCull::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = Straight(W, 120000.f);
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	const ETrafficType Types[7] = { ETrafficType::SmallDebris, ETrafficType::Civilian, ETrafficType::MediumAsteroid, ETrafficType::Cargo, ETrafficType::LargeAsteroid, ETrafficType::StarCruiser, ETrafficType::Enforcer };
	for (const ETrafficType Type : Types)
	{
		ATrafficObject* O = W.Spawn<ATrafficObject>();
		if (!TestNotNull(TEXT("Traffic object"), O)) { continue; }
		O->InitOnTrack(T, Type, ETunnelLane::Left, 70000.f, 0.f);
		TArray<UStaticMeshComponent*> Comps;
		O->GetComponents<UStaticMeshComponent>(Comps);
		int32 N = 0;
		for (const UStaticMeshComponent* C : Comps)
		{
			if (!C->GetStaticMesh() || !C->IsVisible()) { continue; }
			++N;
			const float Cull = EffectiveCull(C);
			TestTrue(*FString::Printf(TEXT("Type %d %s has a cull distance within %.0f..%.0f (it is %.0f)"), static_cast<int32>(Type), *C->GetName(), kTrafficCullMinCm, kTrafficCullMaxCm, Cull), Cull >= kTrafficCullMinCm && Cull <= kTrafficCullMaxCm);
		}
		TestTrue(*FString::Printf(TEXT("Type %d has visible meshes"), static_cast<int32>(Type)), N > 0);
	}
	return true;
}

M3PERF_TEST(FPerfLods, "Test.M3Perf.Cull.TheExitTowerAndTheLandmarksHaveLods")
bool FPerfLods::RunTest(const FString&)
{
	for (const TCHAR* Name : { TEXT("SM_ExitBay_Tower"), TEXT("SM_Landmark_Plorzod"), TEXT("SM_Landmark_RedGas"), TEXT("SM_Landmark_RingedGiant") })
	{
		const UStaticMesh* M = LoadMesh(Name);
		if (TestNotNull(*FString::Printf(TEXT("%s loads"), Name), M)) { TestTrue(*FString::Printf(TEXT("%s has at least 2 LODs (it has %d)"), Name, M->GetNumLODs()), M->GetNumLODs() >= 2); }
	}
	return true;
}
