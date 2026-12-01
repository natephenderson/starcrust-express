#pragma once

#include "CoreMinimal.h"

/** One reading of the engine's last frame times (T-143). */
struct TEST_API FPerfSample
{
	float FrameMs = 0.f, GameMs = 0.f, RenderMs = 0.f, GpuMs = 0.f;

	/** 1000 / FrameMs; 0 when there is no frame time. */
	float Fps() const { return FrameMs > 0.f ? 1000.f / FrameMs : 0.f; }
	/** The engine's last frame stats (smoothed frame time). Every value is finite and not negative. */
	static FPerfSample Capture();
};

namespace PerfOverlay
{
	/** The text block: 2 to 4 short lines (FPS and frame time; Game, Render and GPU times). */
	TEST_API TArray<FString> Lines(const FPerfSample& S);
	/** Where the block sits on a view of this size (pixels, top left origin): the top-left corner, clear of every HUD panel. */
	TEST_API FBox2D ComputeRect(const FVector2D& ViewSize);
}
