#pragma once

#include "CoreMinimal.h"
#include "ProfileTypes.h"

/** What a Graphics preset writes (T-143). Quality is the sg.* scalability level (0..3). */
struct TEST_API FGraphicsPresetSpec
{
	int32 Quality = 2;
	/** r.ScreenPercentage. */
	float ResolutionScalePct = 100.f;
	/** r.ViewDistanceScale (scales the per-component cull distances). */
	float ViewDistanceScale = 1.f;
};

namespace GraphicsRules
{
	constexpr int32 MinFrameCap = 30;
	constexpr int32 MaxFrameCap = 360;

	TEST_API FGraphicsPresetSpec Spec(EGfxPreset P);
	/** <= 0 is off (0); 1..MinFrameCap-1 goes up to MinFrameCap; above MaxFrameCap goes down to it. */
	TEST_API int32 ClampFrameCap(int32 Fps);
	/** Writes t.MaxFPS, r.VSync, r.ScreenPercentage, r.ViewDistanceScale and the sg.* levels of the settings. */
	TEST_API void Apply(const FStarcrustSettings& S);
}
