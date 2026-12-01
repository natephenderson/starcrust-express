#include "GraphicsSettings.h"
#include "HAL/IConsoleManager.h"

namespace
{
	void SetVar(const TCHAR* Name, float Value)
	{
		if (IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(Name)) { V->Set(Value, ECVF_SetByConsole); }
	}
}

FGraphicsPresetSpec GraphicsRules::Spec(EGfxPreset P)
{
	FGraphicsPresetSpec S;
	switch (P)
	{
	case EGfxPreset::Low: S.Quality = 0; S.ResolutionScalePct = 75.f; S.ViewDistanceScale = 0.6f; break;
	case EGfxPreset::Medium: S.Quality = 1; S.ResolutionScalePct = 90.f; S.ViewDistanceScale = 0.8f; break;
	case EGfxPreset::High: S.Quality = 2; S.ResolutionScalePct = 100.f; S.ViewDistanceScale = 1.f; break;
	case EGfxPreset::Ultra: S.Quality = 3; S.ResolutionScalePct = 100.f; S.ViewDistanceScale = 1.5f; break;
	}
	return S;
}

int32 GraphicsRules::ClampFrameCap(int32 Fps)
{
	if (Fps <= 0) { return 0; }
	return FMath::Clamp(Fps, MinFrameCap, MaxFrameCap);
}

void GraphicsRules::Apply(const FStarcrustSettings& S)
{
	const FGraphicsPresetSpec Spec = GraphicsRules::Spec(S.GraphicsPreset);
	SetVar(TEXT("t.MaxFPS"), static_cast<float>(ClampFrameCap(S.FrameCapFps)));
	SetVar(TEXT("r.VSync"), S.bVSync ? 1.f : 0.f);
	SetVar(TEXT("r.ScreenPercentage"), Spec.ResolutionScalePct);
	SetVar(TEXT("r.ViewDistanceScale"), Spec.ViewDistanceScale);
	for (const TCHAR* G : { TEXT("sg.ViewDistanceQuality"), TEXT("sg.ShadowQuality"), TEXT("sg.PostProcessQuality"), TEXT("sg.EffectsQuality") })
	{
		SetVar(G, static_cast<float>(Spec.Quality));
	}
}
