// T-142 (code task T-143): performance pass, lit toon materials with a post-process ramp, normal-based ink creases, Graphics presets, frame cap / VSync and an in-game performance overlay.
// Shared helpers and the CONTRACT. Run: python tools/ci/run_tests.py Test.M3Perf
// Rule tests, no pixels, no frame times. Written before the code exists: M3PerfTests.cpp does not compile until the Programmer adds the API below.
// Names are QA's: match them, or tell QA in a task note (never weaken a check). Where a name is pinned there is a fuzzy fallback where stated.
// The numbers below are TUNABLE CONSTANTS of the tests (namespace M3Perf, top of this file); they are generous bands, not the Director's final tuning. Ask QA to widen one if you have a reason.
//
// ===================================================== 1. PROJECT CONFIG (unreal/Test/Config/DefaultEngine.ini, [/Script/Engine.RendererSettings])
//   Lumen off:           r.DynamicGlobalIlluminationMethod and r.ReflectionMethod are present and NOT 1 (1 = Lumen). The runtime console variables (when they exist) are not 1 either.
//   Ray tracing off:     r.RayTracing = False and r.RayTracing.RayTracingProxies.ProjectEnabled = False.
//   Distance fields off: r.GenerateMeshDistanceFields = False (and the runtime console variable, when it exists, is 0).
//   (Unchanged and still tested by Test.M3Look.Project: AO is not turned off.)
//
// ===================================================== 2. LIT TOON MATERIALS + TOON RAMP IN POST + NORMAL CREASES  (the three tunnel maps AND /Game/Maps/M3_Title)
//   LIT:   every OPAQUE toon master under /Game/Art (name M_Toon* or M_Cel*) used by the 11 vehicle meshes has a lit shading model (UMaterial::GetShadingModels().IsLit(): not Unlit), so the GBuffer holds a world
//          normal. Same for the OPAQUE materials of the tunnel kit on each map's ATunnelTrack (ribs, rails, deck, lane markings: its HISM components). Translucent glass stays as it is.
//          The M3Look parameters stay: M_Cel keeps ShadowBandSharpness / ShadowTint / BaseColor / EmissiveColor / EmissiveStrength (Test.M3Look.Cel.* and Test.M3Art are unchanged).
//   RAMP:  an enabled, unbound APostProcessVolume carries (blendable weight > 0) a PostProcess-domain material (the ink material itself may be that material) that applies the toon ramp. QA can only see parameters:
//            the base material has a scalar or texture parameter whose name contains "ramp" (pinned: scalar "ToonRampSteps", 2..8; or a texture "ToonRamp" that is set), and reads SceneTexture
//            PPI_SceneColor or PPI_PostProcessInput0 (it recolours the lit scene). A scalar ramp parameter must be > 0 and, when it is named like the pinned one, within kRampStepsMin..kRampStepsMax.
//   INK:   the ink material (InkMaterialOf, as in T-140: PostProcess domain, SceneTexture SceneDepth + WorldNormal) now really uses the normal and the colour:
//            reads SceneTexture PPI_SceneColor or PPI_PostProcessInput0 (colour edges);
//            scalar "CreaseAngleDeg"      fuzzy: name has "crease" and one of "angle", "thresh"   value in kCreaseMinDeg..kCreaseMaxDeg for the pinned name (fuzzy: > 0), the normal angle that starts a crease line;
//            scalar "ColorEdgeThreshold"  fuzzy: name has "col" and "edge"    or  "col" and "thresh"   value in (0, kColourEdgeMax], the colour difference that starts a colour-edge line;
//            if the material has a scalar "UseGBufferNormal" its value is >= 0.5 (T-141 left it 0: depth only).
//          EnvLineWeight <= VehicleLineWeight stays (Test.M3Look.<Map>.EnvironmentLineWeightIsNotThickerThanVehicleLineWeight): crease and colour-edge lines use the environment weight.
//
// ===================================================== 3. OPTIONS, GRAPHICS PRESETS, FRAME CAP, VSYNC  (headless, through FMenuFlow like the other options)
//   ProfileTypes.h:   UENUM(BlueprintType) enum class EGfxPreset : uint8 { Low, Medium, High, Ultra };
//                     FStarcrustSettings gets (all UPROPERTY SaveGame):  EGfxPreset GraphicsPreset = EGfxPreset::High;  bool bVSync = false;  int32 FrameCapFps = 0 (0 = no cap);  bool bShowPerfOverlay = false;
//   MenuFlow.h:       EMenuOption gets four NEW values AFTER ReduceBlur (the existing order is kept):  GraphicsPreset, VSync, FrameCap, PerfOverlay.
//                     GetOption: GraphicsPreset = 0..3 (the enum); VSync and PerfOverlay = 0 / 1; FrameCap = the fps (0 = off).
//                     SetOption (Options screen only, like the others; one autosave + toast per change; same value again changes nothing):
//                       GraphicsPreset: Value rounds to the nearest integer and clamps to 0..3.   VSync / PerfOverlay: Value >= 0.5 is on.
//                       FrameCap: rounds to an integer, then GraphicsRules::ClampFrameCap.
//                     A change of GraphicsPreset, VSync or FrameCap is applied at once (GraphicsRules::Apply(profile settings)), also with bCommit = false.
//   NEW Source/Test/GraphicsSettings.h/.cpp (TEST_API):
//       struct FGraphicsPresetSpec { int32 Quality; float ResolutionScalePct; float ViewDistanceScale; };
//       namespace GraphicsRules {
//           constexpr int32 MinFrameCap = 30, MaxFrameCap = 360;
//           FGraphicsPresetSpec Spec(EGfxPreset P);      // Quality = 0,1,2,3 for Low..Ultra (the sg.* scalability level). ResolutionScalePct is r.ScreenPercentage. ViewDistanceScale is r.ViewDistanceScale (it scales the cull distances).
//           int32 ClampFrameCap(int32 Fps);                   // <= 0 -> 0 (off). 1..MinFrameCap-1 -> MinFrameCap. above MaxFrameCap -> MaxFrameCap. Otherwise unchanged.
//           void  Apply(const FStarcrustSettings& S);         // writes these console variables:  t.MaxFPS = ClampFrameCap(FrameCapFps);  r.VSync = bVSync ? 1 : 0;  r.ScreenPercentage = Spec.ResolutionScalePct;
//                                                             //   r.ViewDistanceScale = Spec.ViewDistanceScale;  sg.ViewDistanceQuality, sg.ShadowQuality, sg.PostProcessQuality, sg.EffectsQuality = Spec.Quality.
//       }
//   Preset rules (Test.M3Perf.Graphics.*): Low < Medium < High <= Ultra in ResolutionScalePct and ViewDistanceScale (non-decreasing, Low strictly below Ultra in both); High is the shipped look
//       (ResolutionScalePct 100, ViewDistanceScale 1); ResolutionScalePct within kScaleMinPct..kScaleMaxPct; ViewDistanceScale within kViewScaleMin..kViewScaleMax.
//   The saved settings are applied at start: some Source/Test .cpp other than GraphicsSettings.cpp and MenuFlow.cpp calls GraphicsRules::Apply (MenuHost::ApplyOptions is the natural place).
//   Options screen (MenuWidgets.cpp): the Options widget lists the four: ui ids UI_OPT_GRAPHICS, UI_OPT_VSYNC, UI_OPT_FRAME_CAP, UI_OPT_PERF_OVERLAY (and the preset names UI_OPT_PRESET_LOW / _MEDIUM / _HIGH / _ULTRA)
//       appear in MenuWidgets.cpp and are rows of design/ui_text.csv (the Writer adds the rows; the existing menu string tests already fail on an id without a row).
//
// ===================================================== 4. PERFORMANCE OVERLAY  (off by default, saved)
//   NEW Source/Test/PerfOverlay.h/.cpp (TEST_API):
//       struct FPerfSample { float FrameMs = 0, GameMs = 0, RenderMs = 0, GpuMs = 0;  float Fps() const;   // 1000 / FrameMs, 0 when FrameMs <= 0
//                            static FPerfSample Capture(); };                                              // reads the engine's last frame stats; every value finite and >= 0
//       namespace PerfOverlay {
//           TArray<FString> Lines(const FPerfSample& S);          // 2..4 lines, each at most kOverlayMaxChars. Together they show: the FPS as a whole number ("60"), the frame time, and the game, render and GPU times, ms with ONE decimal ("4.2").
//                                                                 //   The words "FPS", "Game", "Render" and "GPU" appear (any case) so the numbers are labelled.
//           FBox2D  ComputeRect(const FVector2D& ViewSize);       // screen pixels, (0,0) top left: where the overlay's text block sits. Inside the screen, at most kOverlayMaxWidthFrac of its width and kOverlayMaxHeightFrac of its height,
//                                                                 //   and it does NOT overlap any rect of TechlineHud::ComputeLayout (every EHudElement) for any ship rect / reticle, at 16:9, 16:10 and 21:9.
//       }
//   ACrustBucketHUD draws it when the active profile's Settings.bShowPerfOverlay is true: CrustBucketHUD.cpp mentions both PerfOverlay and bShowPerfOverlay (source scan). It is off by default.
//
// ===================================================== 5. TRAFFIC / ENFORCER STREAMING WINDOW (ATunnelTrack)
//   New tunables (UPROPERTY EditAnywhere, Category = "Traffic"):  float TrafficSpawnAheadCm = 100000 (the default is within kAheadMin..kAheadMax; set per map if needed);
//                                                               float TrafficDespawnBehindCm = 10000 (default within kBehindMin..kBehindMax).
//   New public functions:
//       int32 StartTrafficStream(float PlayerDistanceCm = 0.f);   // clears the spawned traffic AND gates (as ClearSpawnedPlacements), spawns every boost gate (gates are NOT windowed), forgets which placements were used,
//                                                                 // turns the stream on, then does UpdateTrafficWindow(PlayerDistanceCm). Returns the traffic actors spawned (patrol Enforcers included).
//       int32 UpdateTrafficWindow(float PlayerDistanceCm);        // 1. Every placement (TrafficPlacements and PatrolPlacements) that was never used in this stream, with DistanceCm >= GetSafeStartLengthCm() and
//                                                                 //    PlayerDistanceCm - TrafficDespawnBehindCm <= DistanceCm <= PlayerDistanceCm + TrafficSpawnAheadCm, is spawned (InitOnTrack as SpawnPlacements does) and is now "used", even after it is destroyed
//                                                                 //    or despawned: it never spawns twice in one stream. 2. Every spawned traffic actor whose GetDistanceAlongTunnel() (its CURRENT distance: moving traffic moves) is below
//                                                                 //    PlayerDistanceCm - TrafficDespawnBehindCm is destroyed and removed from GetSpawnedTraffic(). Returns the number spawned by this call.
//                                                                 //    GetSpawnedTraffic() holds only live actors (destroyed ones are removed on the next update at the latest; the tests count IsValid entries).
//   ATunnelTrack::BeginPlay (when there is anything to spawn) and RestartRun call StartTrafficStream(0) instead of the old spawn-everything SpawnPlacements (RestartRun: after the ships went back to the start).
//   ATunnelTrack::Tick, while the stream is on and an ACrustBucketPawn exists, calls UpdateTrafficWindow(GetClosestDistanceAlongTunnel(its location)) (the ship furthest along when there are several).
//   SpawnPlacements() KEEPS its old meaning (spawn every placement past the safe start at once, return the clutter count) and turns the stream OFF, so Test.Traffic.*, Test.Hull.*, Test.Laser.* stay as they are.
//   Not streamed (untested): gates, drop ring, dressing. Enforcer ENCOUNTERS (AEnforcerEncounter) are separate and untouched.
//
// ===================================================== 6. CULL DISTANCES AND LODS
//   Effective cull of a primitive component = the smallest positive of LDMaxDrawDistance, CachedMaxDrawDistance and (instanced components) InstanceEndCullDistance; 0 = never culled.
//   TUNNEL KIT: on each tunnel map's ATunnelTrack every HISM component that has instances has an effective cull in kKitCullMinCm..kKitCullMaxCm (rails and deck must be split into segments to allow it).
//   SET PIECES: every static mesh component of the location art (junction, exit bay, police gantry / garage, stakeout, on-ramp tube, roadblock, kerb lights, pad; NOT the landmarks) in each tunnel map has an effective
//       cull in kSetCullMinCm..kSetCullMaxCm.
//   TRAFFIC: every static mesh component of an ATrafficObject (each of the 7 types, after InitOnTrack) has an effective cull in kTrafficCullMinCm..kTrafficCullMaxCm.
//   LODS: SM_ExitBay_Tower and the three SM_Landmark_* meshes (/Game/Art/M3) have at least 2 LODs.
//   Presets scale all of these through r.ViewDistanceScale (see section 3).
//
// NOT AUTOMATED (Director to playtest / measure): the look of the ramp and of the creases against the concept, whether ink lines are too busy, frame time and CPU/GPU numbers, the VSync / frame cap feel, how the overlay looks,
//   pop-in at the streaming edges, that nothing visibly pops at the cull distances, the packaged smoke check.

#pragma once

#include "M3LookHelpers.h"
#include "M3MenuHelpers.h"
#include "GraphicsSettings.h"
#include "PerfOverlay.h"
#include "TechlineHud.h"
#include "CrustBucketHUD.h"
#include "ProfileStore.h"
#include "FlightTestHelpers.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"

#define M3PERF_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define M3PERF_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, M3PERF_FLAGS)

namespace M3Perf
{
	using namespace M3Look;

	// ---- tunable constants of the tests
	constexpr int32 kRampStepsMin = 2, kRampStepsMax = 8;
	constexpr float kCreaseMinDeg = 5.f, kCreaseMaxDeg = 80.f;
	constexpr float kColourEdgeMax = 2.f;
	constexpr float kScaleMinPct = 40.f, kScaleMaxPct = 200.f;
	constexpr float kViewScaleMin = 0.3f, kViewScaleMax = 3.f;
	constexpr int32 kOverlayMaxChars = 48;
	constexpr double kOverlayMaxWidthFrac = 0.30, kOverlayMaxHeightFrac = 0.22;
	constexpr float kAheadMin = 100000.f, kAheadMax = 400000.f;      // 1 km .. 4 km ahead of the ship
	constexpr float kBehindMin = 3000.f, kBehindMax = 20000.f;       // 30 .. 200 m behind it
	constexpr int32 kMaxLiveInAnyWindow = 80;                        // the authored placements: at most this many in any window of (ahead + behind). Director: the M2-tuned density is kept (densest 1.1 km window: T2 53, Sauce 43, Rings 67); the point is a bounded live set, not all 391 placements
	constexpr float kKitCullMinCm = 60000.f, kKitCullMaxCm = 400000.f;
	constexpr float kSetCullMinCm = 60000.f, kSetCullMaxCm = 500000.f;
	constexpr float kTrafficCullMinCm = 20000.f, kTrafficCullMaxCm = 400000.f;

	inline const TCHAR* TitleMapPath() { return TEXT("/Game/Maps/M3_Title"); }

	// ---- console variables: save and restore (the tests set t.MaxFPS, r.VSync ... on the editor process)
	struct FCVarScope
	{
		TArray<TPair<IConsoleVariable*, FString>> Saved;
		FCVarScope()
		{
			for (const TCHAR* N : { TEXT("t.MaxFPS"), TEXT("r.VSync"), TEXT("r.ScreenPercentage"), TEXT("r.ViewDistanceScale"),
				TEXT("sg.ViewDistanceQuality"), TEXT("sg.ShadowQuality"), TEXT("sg.PostProcessQuality"), TEXT("sg.EffectsQuality") })
			{
				if (IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(N)) { Saved.Emplace(V, V->GetString()); }
			}
		}
		~FCVarScope() { for (auto& P : Saved) { P.Key->SetWithCurrentPriority(*P.Value); } }
		FCVarScope(const FCVarScope&) = delete;
		FCVarScope& operator=(const FCVarScope&) = delete;
	};

	inline bool CVarFloat(FAutomationTestBase& T, const TCHAR* Name, float& Out)
	{
		const IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(Name);
		if (!T.TestNotNull(*FString::Printf(TEXT("Console variable %s exists"), Name), V)) { return false; }
		Out = V->GetFloat();
		return true;
	}

	// ---- materials
	inline bool IsLitBase(const UMaterial* B) { return B && B->GetShadingModels().IsLit(); }

	inline bool ReadsSceneColour(const UMaterial* M) { return ReadsSceneTexture(M, PPI_SceneColor) || ReadsSceneTexture(M, PPI_PostProcessInput0); }

	/** A scalar parameter with this exact name or (fuzzy) a name that has Must and one of Any. */
	inline bool FindScalarNamed(const UMaterialInterface* M, const TCHAR* Pinned, std::initializer_list<const TCHAR*> Must, std::initializer_list<const TCHAR*> Any, FName& OutName, float& OutValue, bool& bOutPinned)
	{
		const bool bFound = FindScalar(M, [&](const FString& N)
		{
			if (N == Pinned) { return true; }
			for (const TCHAR* X : Must) { if (!Has(N, X)) { return false; } }
			return Any.size() == 0 || HasAny(N, Any);
		}, OutName, OutValue);
		bOutPinned = bFound && OutName.ToString() == Pinned;
		return bFound;
	}

	/** The PostProcess-domain materials of all active volumes (weight > 0). */
	inline TArray<UMaterialInterface*> PostMaterials(UWorld* World)
	{
		TArray<UMaterialInterface*> Out;
		for (const APostProcessVolume* V : ActiveVolumes(World))
		{
			for (const FWeightedBlendable& B : V->Settings.WeightedBlendables.Array)
			{
				UMaterialInterface* MI = Cast<UMaterialInterface>(B.Object);
				const UMaterial* Base = MI ? MI->GetBaseMaterial() : nullptr;
				if (MI && B.Weight > 0.f && Base && Base->MaterialDomain == MD_PostProcess) { Out.AddUnique(MI); }
			}
		}
		return Out;
	}

	/** True when this post material applies a toon ramp (see contract 2). Fills why-not. */
	inline bool IsRampMaterial(UMaterialInterface* MI, FString& OutWhy)
	{
		const UMaterial* Base = MI ? MI->GetBaseMaterial() : nullptr;
		if (!Base) { OutWhy = TEXT("no base"); return false; }
		if (!ReadsSceneColour(Base)) { OutWhy = TEXT("does not read SceneColor / PostProcessInput0"); return false; }
		bool bAny = false;
		for (const FMaterialParameterInfo& I : ScalarParams(MI))
		{
			if (!Has(I.Name.ToString(), TEXT("ramp"))) { continue; }
			float V = 0.f; MI->GetScalarParameterValue(FHashedMaterialParameterInfo(I), V);
			const bool bPinned = I.Name.ToString() == TEXT("ToonRampSteps");
			if (V > 0.f && (!bPinned || (V >= kRampStepsMin && V <= kRampStepsMax))) { bAny = true; }
		}
		TArray<FMaterialParameterInfo> Tex; TArray<FGuid> Ids;
		MI->GetAllTextureParameterInfo(Tex, Ids);
		for (const FMaterialParameterInfo& I : Tex)
		{
			UTexture* Out = nullptr;
			if (Has(I.Name.ToString(), TEXT("ramp")) && MI->GetTextureParameterValue(FHashedMaterialParameterInfo(I), Out) && Out) { bAny = true; }
		}
		if (!bAny) { OutWhy = TEXT("no scalar (>0) or set texture parameter with 'ramp' in its name"); }
		return bAny;
	}

	// ---- cull distance
	inline float EffectiveCull(const UPrimitiveComponent* C)
	{
		float Best = 0.f;
		auto Take = [&Best](float V) { if (V > 0.f) { Best = Best > 0.f ? FMath::Min(Best, V) : V; } };
		if (!C) { return 0.f; }
		Take(C->LDMaxDrawDistance);
		Take(C->CachedMaxDrawDistance);
		if (const UInstancedStaticMeshComponent* I = Cast<UInstancedStaticMeshComponent>(C)) { int32 S = 0, E = 0; I->GetCullDistances(S, E); Take(static_cast<float>(E)); }
		return Best;
	}

	/** Mesh names of the location art that is NOT a landmark. */
	inline bool IsSetPieceMesh(const FString& N)
	{
		static const TArray<FString> Names = {
			TEXT("SM_Junction_Shop"), TEXT("SM_Junction_LaunchRamp"), TEXT("SM_Junction_KerbLight"), TEXT("SM_ExitBay_DropRing"), TEXT("SM_ExitBay_Pad"), TEXT("SM_ExitBay_Tower"),
			TEXT("SM_ExitBay_CustomerCapsule"), TEXT("SM_Police_Gantry"), TEXT("SM_Police_Garage"), TEXT("SM_Stakeout_Alcove"), TEXT("SM_Stakeout_Billboard"), TEXT("SM_OnRamp_SideTube"),
			TEXT("SM_Roadblock_Barrier"), TEXT("SM_Roadblock_Cone"), TEXT("SM_Roadblock_Slots") };
		return Names.Contains(N);
	}

	// ---- worlds and traffic
	inline ATunnelTrack* Straight(FQaTestWorld& W, float Length)
	{
		ATunnelTrack* T = W.Spawn<ATunnelTrack>();
		if (!T) { return nullptr; }
		TArray<FVector> P;
		for (int32 i = 0; i <= 10; ++i) { P.Add(FVector(Length / 10.f * i, 0, 0)); }
		T->BuildFromPoints(P, 6000.f);
		return T;
	}

	inline FTunnelTrafficPlacement Placement(ETrafficType Type, float Dist, float Speed = 0.f, ETunnelLane Lane = ETunnelLane::Left)
	{
		FTunnelTrafficPlacement P;
		P.Type = Type; P.DistanceCm = Dist; P.Lane = Lane; P.SpeedCmPerSec = Speed;
		return P;
	}

	/** A 400 m ... 4 km test tunnel with a debris placement every 20000 cm from 60000 to 380000 (17 of them) in the Left lane, still. Window: 80000 ahead, 10000 behind. */
	constexpr float kTestLength = 400000.f, kFirstPlacement = 60000.f, kSpacing = 20000.f;
	constexpr int32 kNumPlacements = 17;
	constexpr float kTestAhead = 80000.f, kTestBehind = 10000.f;

	inline ATunnelTrack* StreamTrack(FQaTestWorld& W)
	{
		ATunnelTrack* T = Straight(W, kTestLength);
		if (!T) { return nullptr; }
		T->TrafficSpawnAheadCm = kTestAhead;
		T->TrafficDespawnBehindCm = kTestBehind;
		for (int32 i = 0; i < kNumPlacements; ++i) { T->TrafficPlacements.Add(Placement(ETrafficType::SmallDebris, kFirstPlacement + kSpacing * i)); }
		return T;
	}

	inline TArray<ATrafficObject*> Live(const ATunnelTrack* T)
	{
		TArray<ATrafficObject*> Out;
		for (ATrafficObject* O : T->GetSpawnedTraffic()) { if (IsValid(O)) { Out.Add(O); } }
		return Out;
	}

	inline int32 WorldTrafficCount(UWorld* World)
	{
		int32 N = 0;
		for (TActorIterator<ATrafficObject> It(World); It; ++It) { if (IsValid(*It)) { ++N; } }
		return N;
	}

	/** Placements of the stream test track that lie in [P - behind, P + ahead] and past the safe start. */
	inline int32 ExpectedInWindow(const ATunnelTrack* T, float P, float Margin = 0.f)
	{
		int32 N = 0;
		for (const FTunnelTrafficPlacement& Pl : T->TrafficPlacements)
		{
			if (Pl.DistanceCm >= T->GetSafeStartLengthCm() && Pl.DistanceCm >= P - T->TrafficDespawnBehindCm + Margin && Pl.DistanceCm <= P + T->TrafficSpawnAheadCm - Margin) { ++N; }
		}
		return N;
	}

	/** The track a map has, with its kit components. */
	inline TArray<UHierarchicalInstancedStaticMeshComponent*> KitComponents(ATunnelTrack* Track)
	{
		TArray<UHierarchicalInstancedStaticMeshComponent*> Out;
		if (Track) { Track->GetComponents<UHierarchicalInstancedStaticMeshComponent>(Out); }
		return Out;
	}

	inline FString ReadSource(const TCHAR* RelPathUnderSourceTest)
	{
		FString Text;
		FFileHelper::LoadFileToString(Text, *FPaths::Combine(FPaths::ProjectDir(), TEXT("Source/Test"), RelPathUnderSourceTest));
		return Text;
	}
}
