// T-057 (code task T-058): the style ability, selection and honk buttons, through the real input path (mapping context checks and injected key events).
// v2 controls (Design Doc, Controls table): Y / F fire the selected style ability, D-pad left / right and 1 / 2 / 3 select, honk is on D-pad down (and H).
// Use power-up, Cycle power-up (X, mouse wheel) and the old D-pad right honk are gone. API and action names: see StyleTestHelpers.h.
// The old power-up and cycle tests in ControlSchemeTests.cpp and GamepadInputTests.cpp were deleted; this file is their replacement.
// NOT AUTOMATED: a real controller (device detection, glyphs), a physical mouse wheel notch (the axis is simulated here).

#include "ControlsTestHelpers.h"
#include "StyleDriveComponent.h"

using namespace CtlTest;

namespace StyleInputTest
{
	struct FRow
	{
		const TCHAR* Label;
		FKey Key;
		const TCHAR* ActionPart;
		bool bExclusive;
	};

	inline void CheckRows(FAutomationTestBase& T, const TArray<FRow>& Rows)
	{
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		if (!Setup(T, W, P)) { return; }
		for (const FRow& R : Rows)
		{
			const TArray<FString> Names = ActionNamesForKey(W.GetEnhancedInput(), R.Key);
			T.TestTrue(FString::Printf(TEXT("%s (%s) maps to '%s' (got: %s)"), R.Label, *R.Key.ToString(), R.ActionPart, *Join(Names)), AnyNameContains(Names, R.ActionPart));
			if (R.bExclusive)
			{
				T.TestTrue(FString::Printf(TEXT("%s (%s) maps to nothing else (got: %s)"), R.Label, *R.Key.ToString(), *Join(Names)), Names.Num() == 1);
			}
		}
	}

	/** Records every ability the pawn fires. */
	struct FFireLog
	{
		TArray<EStyleAbility> Fired;
		explicit FFireLog(ACrustBucketPawn& P) { P.StyleDrive->OnAbilityFired.AddLambda([this](EStyleAbility A) { Fired.Add(A); }); }
	};

	/** Press, hold for Hold seconds, release, settle. */
	inline void Tap(FQaPlayerWorld& W, const FKey& K, float Hold = 0.1f)
	{
		W.Press(K);
		Wait(W, Hold);
		W.Release(K);
		Wait(W, 0.1f);
	}

	inline int32 Selected(const ACrustBucketPawn* P) { return static_cast<int32>(P->StyleDrive->GetSelectedAbility()); }
}
using namespace StyleInputTest;

// ---------------------------------------------------------------- the mapping table

CONTROLS_TEST(FStyleMapAbility, "Test.Style.Controls.Map.StyleAbilityIsYTriangleAndF")
bool FStyleMapAbility::RunTest(const FString&)
{
	CheckRows(*this, {
		{ TEXT("Style ability (Y / Triangle)"), EKeys::Gamepad_FaceButton_Top, TEXT("StyleAbility"), true },
		{ TEXT("Style ability"), EKeys::F, TEXT("StyleAbility"), true } });
	return true;
}

CONTROLS_TEST(FStyleMapSelect, "Test.Style.Controls.Map.SelectIsDPadLeftRightAndKeysOneTwoThree")
bool FStyleMapSelect::RunTest(const FString&)
{
	CheckRows(*this, {
		{ TEXT("Select (D-pad left)"), EKeys::Gamepad_DPad_Left, TEXT("StyleSelect"), true },
		{ TEXT("Select (D-pad right)"), EKeys::Gamepad_DPad_Right, TEXT("StyleSelect"), true },
		{ TEXT("Select 1"), EKeys::One, TEXT("StyleSelect"), true },
		{ TEXT("Select 2"), EKeys::Two, TEXT("StyleSelect"), true },
		{ TEXT("Select 3"), EKeys::Three, TEXT("StyleSelect"), true } });
	return true;
}

CONTROLS_TEST(FStyleMapHonk, "Test.Style.Controls.Map.HonkIsDPadDownAndH")
bool FStyleMapHonk::RunTest(const FString&)
{
	CheckRows(*this, {
		{ TEXT("Honk (D-pad down)"), EKeys::Gamepad_DPad_Down, TEXT("Honk"), true },
		{ TEXT("Honk"), EKeys::H, TEXT("Honk"), true } });
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	TestFalse(TEXT("D-pad right is not honk any more"), AnyNameContains(ActionNamesForKey(W.GetEnhancedInput(), EKeys::Gamepad_DPad_Right), TEXT("Honk")));
	TestFalse(TEXT("D-pad left is not honk"), AnyNameContains(ActionNamesForKey(W.GetEnhancedInput(), EKeys::Gamepad_DPad_Left), TEXT("Honk")));
	return true;
}

CONTROLS_TEST(FStyleMapRetired, "Test.Style.Controls.Map.UsePowerUpAndCycleBindingsAreRetired")
bool FStyleMapRetired::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	int32 Count = 0;
	for (const FEnhancedActionKeyMapping& M : W.GetEnhancedInput()->GetEnhancedActionMappingsView())
	{
		if (!M.Action) { continue; }
		++Count;
		TestFalse(FString::Printf(TEXT("%s on %s is not a power-up action"), *M.Action->GetName(), *M.Key.ToString()), M.Action->GetName().Contains(TEXT("PowerUp")));
		TestFalse(FString::Printf(TEXT("%s on %s is not a cycle action"), *M.Action->GetName(), *M.Key.ToString()), M.Action->GetName().Contains(TEXT("Cycle")));
	}
	TestTrue(TEXT("There are mappings to look at"), Count > 10);
	for (const TPair<FKey, const TCHAR*>& K : TArray<TPair<FKey, const TCHAR*>>{
		// T-078: X is Thrust Down now (see Test.Thrust.Map.*), no longer free.
		{ EKeys::MouseWheelAxis, TEXT("Mouse wheel (old cycle, free in v2)") },
		{ EKeys::Gamepad_DPad_Up, TEXT("D-pad up (free)") } })
	{
		const TArray<FString> Names = ActionNamesForKey(W.GetEnhancedInput(), K.Key);
		TestTrue(FString::Printf(TEXT("%s is unbound (got: %s)"), K.Value, *Join(Names)), Names.Num() == 0);
	}
	return true;
}

// ---------------------------------------------------------------- Y / F fire the selected ability

CONTROLS_TEST(FStyleInputFire, "Test.Style.Controls.Input.YAndFFireTheSelectedAbilityWhenTheMeterIsFull")
bool FStyleInputFire::RunTest(const FString&)
{
	for (const FKey& K : { EKeys::Gamepad_FaceButton_Top, EKeys::F })
	{
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		if (!Setup(*this, W, P)) { return false; }
		FReleaseAll Guard(W);
		FFireLog Log(*P);
		P->StyleDrive->AddStyleCharge(100.f);
		Tap(W, K);
		if (TestEqual(FString::Printf(TEXT("%s: fired once"), *K.ToString()), Log.Fired.Num(), 1))
		{
			TestEqual(FString::Printf(TEXT("%s: it was Blink, the default selection"), *K.ToString()), static_cast<int32>(Log.Fired[0]), static_cast<int32>(EStyleAbility::Blink));
		}
		TestEqual(FString::Printf(TEXT("%s: the meter was drained"), *K.ToString()), P->StyleDrive->GetStyle(), 0.f);
	}

	// Whatever is selected is what fires.
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	FFireLog Log(*P);
	P->StyleDrive->SelectAbility(EStyleAbility::CrustShield);
	P->StyleDrive->AddStyleCharge(100.f);
	Tap(W, EKeys::Gamepad_FaceButton_Top);
	if (TestEqual(TEXT("Y with Crust Shield selected: one fire"), Log.Fired.Num(), 1))
	{
		TestEqual(TEXT("It was Crust Shield"), static_cast<int32>(Log.Fired[0]), static_cast<int32>(EStyleAbility::CrustShield));
	}
	TestTrue(TEXT("The shield is running"), P->StyleDrive->IsAbilityActive() && P->StyleDrive->GetActiveAbility() == EStyleAbility::CrustShield);
	return true;
}

CONTROLS_TEST(FStyleInputNotFull, "Test.Style.Controls.Input.YAndFDoNothingWhenTheMeterIsNotFull")
bool FStyleInputNotFull::RunTest(const FString&)
{
	for (const FKey& K : { EKeys::Gamepad_FaceButton_Top, EKeys::F })
	{
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		if (!Setup(*this, W, P)) { return false; }
		FReleaseAll Guard(W);
		FFireLog Log(*P);
		const FVector Before = P->GetActorLocation();
		P->StyleDrive->AddStyleCharge(80.f);
		Tap(W, K);
		TestEqual(FString::Printf(TEXT("%s: nothing fired"), *K.ToString()), Log.Fired.Num(), 0);
		TestEqual(FString::Printf(TEXT("%s: the meter is untouched"), *K.ToString()), P->StyleDrive->GetStyle(), 80.f);
		TestFalse(FString::Printf(TEXT("%s: nothing is running"), *K.ToString()), P->StyleDrive->IsAbilityActive());
		TestTrue(FString::Printf(TEXT("%s: the ship only flew on (%f cm)"), *K.ToString(), FVector::Dist(Before, P->GetActorLocation())), FVector::Dist(Before, P->GetActorLocation()) < 3000.f);
	}
	return true;
}

CONTROLS_TEST(FStyleInputOnce, "Test.Style.Controls.Input.HoldingFireFiresOncePerPress")
bool FStyleInputOnce::RunTest(const FString&)
{
	for (const FKey& K : { EKeys::Gamepad_FaceButton_Top, EKeys::F })
	{
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		if (!Setup(*this, W, P)) { return false; }
		FReleaseAll Guard(W);
		FFireLog Log(*P);
		P->StyleDrive->AddStyleCharge(100.f);
		W.Press(K);
		Wait(W, 0.5f);
		P->StyleDrive->AddStyleCharge(100.f);   // full again while the button is still down: a held button must not fire again
		Wait(W, 1.0f);
		W.Release(K);
		Wait(W, 0.1f);
		TestEqual(FString::Printf(TEXT("%s held 1.5 s: one fire"), *K.ToString()), Log.Fired.Num(), 1);
		TestEqual(FString::Printf(TEXT("%s: the second charge is still there"), *K.ToString()), P->StyleDrive->GetStyle(), 100.f);
		Tap(W, K);
		TestEqual(FString::Printf(TEXT("%s: a new press fires again"), *K.ToString()), Log.Fired.Num(), 2);
	}
	return true;
}

// ---------------------------------------------------------------- selection

CONTROLS_TEST(FStyleInputDPad, "Test.Style.Controls.Input.DPadRightAndLeftCycleTheSelectionAndWrap")
bool FStyleInputDPad::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	FPawnEvents Ev(*P);
	TestEqual(TEXT("Starts on Blink"), Selected(P), static_cast<int32>(EStyleAbility::Blink));
	const EStyleAbility Right[] = { EStyleAbility::CrustShield, EStyleAbility::Warp, EStyleAbility::Blink };
	for (const EStyleAbility Want : Right)
	{
		Tap(W, EKeys::Gamepad_DPad_Right);
		TestEqual(TEXT("D-pad right: next ability"), Selected(P), static_cast<int32>(Want));
	}
	const EStyleAbility Left[] = { EStyleAbility::Warp, EStyleAbility::CrustShield, EStyleAbility::Blink };
	for (const EStyleAbility Want : Left)
	{
		Tap(W, EKeys::Gamepad_DPad_Left);
		TestEqual(TEXT("D-pad left: previous ability"), Selected(P), static_cast<int32>(Want));
	}
	TestEqual(TEXT("Selecting never honks"), Ev.Honk, 0);
	TestEqual(TEXT("Selecting never fires"), Ev.StyleFired, 0);
	return true;
}

CONTROLS_TEST(FStyleInputHeldSelect, "Test.Style.Controls.Input.HoldingASelectButtonMovesTheSelectionOneStep")
bool FStyleInputHeldSelect::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	W.Press(EKeys::Gamepad_DPad_Right);
	Wait(W, 1.5f);
	W.Release(EKeys::Gamepad_DPad_Right);
	Wait(W, 0.1f);
	TestEqual(TEXT("D-pad right held 1.5 s: one step (Crust Shield)"), Selected(P), static_cast<int32>(EStyleAbility::CrustShield));
	W.Press(EKeys::Gamepad_DPad_Left);
	Wait(W, 1.5f);
	W.Release(EKeys::Gamepad_DPad_Left);
	Wait(W, 0.1f);
	TestEqual(TEXT("D-pad left held 1.5 s: one step back (Blink)"), Selected(P), static_cast<int32>(EStyleAbility::Blink));
	return true;
}

CONTROLS_TEST(FStyleInputKeys, "Test.Style.Controls.Input.KeysOneTwoThreePickAbilitiesDirectly")
bool FStyleInputKeys::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	FPawnEvents Ev(*P);
	Tap(W, EKeys::Three);
	TestEqual(TEXT("3 picks Warp"), Selected(P), static_cast<int32>(EStyleAbility::Warp));
	Tap(W, EKeys::Two);
	TestEqual(TEXT("2 picks Crust Shield"), Selected(P), static_cast<int32>(EStyleAbility::CrustShield));
	Tap(W, EKeys::One);
	TestEqual(TEXT("1 picks Blink"), Selected(P), static_cast<int32>(EStyleAbility::Blink));
	Tap(W, EKeys::Two);
	Tap(W, EKeys::Two);
	TestEqual(TEXT("Picking the selected one again keeps it"), Selected(P), static_cast<int32>(EStyleAbility::CrustShield));
	TestEqual(TEXT("Keys never fire an ability"), Ev.StyleFired, 0);
	return true;
}

CONTROLS_TEST(FStyleInputLocked, "Test.Style.Controls.Input.LockedAbilitiesAreRefusedWhenThePrototypeFlagIsOff")
bool FStyleInputLocked::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	P->StyleDrive->bPrototypeUnlockAllAbilities = false;
	Tap(W, EKeys::Two);
	TestEqual(TEXT("2 is refused (Crust Shield locked)"), Selected(P), static_cast<int32>(EStyleAbility::Blink));
	Tap(W, EKeys::Three);
	TestEqual(TEXT("3 is refused (Warp locked)"), Selected(P), static_cast<int32>(EStyleAbility::Blink));
	Tap(W, EKeys::Gamepad_DPad_Right);
	TestEqual(TEXT("D-pad right stays on Blink"), Selected(P), static_cast<int32>(EStyleAbility::Blink));
	Tap(W, EKeys::Gamepad_DPad_Left);
	TestEqual(TEXT("D-pad left stays on Blink"), Selected(P), static_cast<int32>(EStyleAbility::Blink));
	Tap(W, EKeys::One);
	TestEqual(TEXT("1 still picks Blink"), Selected(P), static_cast<int32>(EStyleAbility::Blink));
	return true;
}

// ---------------------------------------------------------------- honk

CONTROLS_TEST(FStyleInputHonk, "Test.Style.Controls.Input.DPadDownAndHHonkOncePerPress")
bool FStyleInputHonk::RunTest(const FString&)
{
	for (const FKey& K : { EKeys::Gamepad_DPad_Down, EKeys::H })
	{
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		if (!Setup(*this, W, P)) { return false; }
		FReleaseAll Guard(W);
		FPawnEvents Ev(*P);
		W.Press(K);
		Wait(W, 1.5f);
		W.Release(K);
		Wait(W, 0.1f);
		TestEqual(FString::Printf(TEXT("%s held 1.5 s: one honk"), *K.ToString()), Ev.Honk, 1);
		Tap(W, K);
		TestEqual(FString::Printf(TEXT("%s: a second press honks again"), *K.ToString()), Ev.Honk, 2);
		TestEqual(FString::Printf(TEXT("%s: honking does not change the selection"), *K.ToString()), Selected(P), static_cast<int32>(EStyleAbility::Blink));
		TestEqual(FString::Printf(TEXT("%s: honking fires no ability"), *K.ToString()), Ev.StyleFired, 0);
	}
	return true;
}

CONTROLS_TEST(FStyleInputNoHonk, "Test.Style.Controls.Input.DPadLeftRightYAndFDoNotHonk")
bool FStyleInputNoHonk::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	FPawnEvents Ev(*P);
	for (const FKey& K : { EKeys::Gamepad_DPad_Right, EKeys::Gamepad_DPad_Left, EKeys::Gamepad_FaceButton_Top, EKeys::F, EKeys::One, EKeys::Two, EKeys::Three })
	{
		Tap(W, K, 0.2f);
	}
	TestEqual(TEXT("None of them honks"), Ev.Honk, 0);
	return true;
}

// ---------------------------------------------------------------- the old power-up buttons do nothing

CONTROLS_TEST(FStyleInputOldButtons, "Test.Style.Controls.Input.XAndTheMouseWheelDoNothingAndTheMeterIsKept")
bool FStyleInputOldButtons::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	FPawnEvents Ev(*P);
	P->StyleDrive->AddStyleCharge(100.f);
	Tap(W, EKeys::Gamepad_FaceButton_Left, 0.2f);   // X: the old cycle button
	Axis(W, EKeys::MouseWheelAxis, 1.f);            // a wheel notch: the old cycle
	Wait(W, 0.2f);
	Axis(W, EKeys::MouseWheelAxis, 0.f);
	Axis(W, EKeys::MouseWheelAxis, -1.f);
	Wait(W, 0.2f);
	Axis(W, EKeys::MouseWheelAxis, 0.f);
	Wait(W, 0.1f);
	TestEqual(TEXT("Nothing fired"), Ev.StyleFired, 0);
	TestEqual(TEXT("Nothing honked"), Ev.Honk, 0);
	TestEqual(TEXT("The selection did not move"), Selected(P), static_cast<int32>(EStyleAbility::Blink));
	TestEqual(TEXT("The meter is untouched"), P->StyleDrive->GetStyle(), 100.f);
	return true;
}
