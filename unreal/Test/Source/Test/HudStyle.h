#pragma once

#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"

/** The techline HUD's style tokens (art/reference/hud/r2_B_techline.jpg). Every HUD colour comes from here. */
namespace HudStyle
{
	/** Teal #00D1D1: outlines, brackets, lit segments. */
	TEST_API FLinearColor Primary();
	/** Navy glass behind the panels. */
	TEST_API FLinearColor Panel();
	/** The one purple: laser heat, boost recharge. */
	TEST_API FLinearColor Accent();
	/** Red-orange: low pizza, empty boost, low timer. */
	TEST_API FLinearColor Warning();
	/** Light ink on the panels. */
	TEST_API FLinearColor Text();

	/** The bundled UFont asset (Chakra Petch Bold, SIL OFL). */
	TEST_API const TCHAR* FontPackage();
	/** Absolute path of the licence file next to the font. */
	TEST_API FString FontLicencePath();
	TEST_API FSlateFontInfo Font(int32 Size);

	/** PizzaCondition strictly below this is "low". */
	constexpr float PizzaLowThreshold = 0.30f;
	constexpr int32 StyleSegments = 8;
	constexpr int32 LaserSegments = 10;
}
