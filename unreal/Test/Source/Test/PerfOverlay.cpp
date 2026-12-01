#include "PerfOverlay.h"
#include "HAL/PlatformTime.h"
#include "Misc/App.h"
#include "RenderTimer.h"
#include "RHI.h"

FPerfSample FPerfSample::Capture()
{
	auto Ms = [](uint32 Cycles) { return FMath::Max(0.f, static_cast<float>(FPlatformTime::ToMilliseconds(Cycles))); };
	FPerfSample S;
	static float Smoothed = 0.f;
	const float Now = FMath::Max(0.f, static_cast<float>(FApp::GetDeltaTime()) * 1000.f);
	Smoothed = Smoothed <= 0.f ? Now : FMath::Lerp(Smoothed, Now, 0.1f);
	S.FrameMs = FMath::IsFinite(Smoothed) ? Smoothed : 0.f;
	S.GameMs = Ms(GGameThreadTime);
	S.RenderMs = Ms(GRenderThreadTime);
	S.GpuMs = Ms(RHIGetGPUFrameCycles(0));
	return S;
}

TArray<FString> PerfOverlay::Lines(const FPerfSample& S)
{
	TArray<FString> Out;
	Out.Add(FString::Printf(TEXT("%d FPS  %.1f ms"), FMath::RoundToInt(S.Fps()), S.FrameMs));
	Out.Add(FString::Printf(TEXT("Game %.1f ms"), S.GameMs));
	Out.Add(FString::Printf(TEXT("Render %.1f ms"), S.RenderMs));
	Out.Add(FString::Printf(TEXT("GPU %.1f ms"), S.GpuMs));
	return Out;
}

FBox2D PerfOverlay::ComputeRect(const FVector2D& V)
{
	// Top-left corner: the timer is top centre, the toast starts at 22% of the height, the scrap ring is top right.
	const double S = V.Y / 1080.0;
	const FVector2D Min(12.0 * S, 12.0 * S);
	const FVector2D Size(FMath::Min(220.0 * S, V.X * 0.18), FMath::Min(110.0 * S, V.Y * 0.12));
	return FBox2D(Min, Min + Size);
}
