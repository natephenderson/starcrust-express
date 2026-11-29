// T-090 (code task T-091): the round 7 controls (spec work/T-069/m2_round7_spec.md section 6), through the real input path. Replaces StyleInputTests.cpp.
//   Warp: gamepad X, keyboard F.  Parry: gamepad Y, keyboard R (only the BINDING is tested here; what the parry does is T-092).  Retry: Back, Backspace (R is not retry any more).
//   Gone: the ability select (D-pad left / right, 1 / 2 / 3), Blink and Crust Shield.  Honk stays on D-pad down and H.
// API and action names: Round7AHelpers.h (actions are matched by a part of their name, like the other control tests).
// NOT AUTOMATED: a real controller (device detection, glyphs), the key hints in the HUD and the README.

#include "Round7AHelpers.h"
using namespace RatingTest;

using namespace CtlTest;

namespace R7AInput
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

	/** Press, hold for Hold seconds, release, settle. */
	inline void Tap(FQaPlayerWorld& W, const FKey& K, float Hold = 0.1f)
	{
		W.Press(K);
		Wait(W, Hold);
		W.Release(K);
		Wait(W, 0.1f);
	}
}
using namespace R7AInput;

// ---------------------------------------------------------------- the mapping table

CONTROLS_TEST(FR7MapWarp, "Test.Round7A.Controls.Map.WarpIsGamepadXAndF")
bool FR7MapWarp::RunTest(const FString&)
{
	CheckRows(*this, {
		{ TEXT("Warp (X)"), EKeys::Gamepad_FaceButton_Left, TEXT("Warp"), true },
		{ TEXT("Warp"), EKeys::F, TEXT("Warp"), true } });
	return true;
}

CONTROLS_TEST(FR7MapParry, "Test.Round7A.Controls.Map.ParryIsGamepadYAndRAndTheirOnlyBinding")
bool FR7MapParry::RunTest(const FString&)
{
	CheckRows(*this, {
		{ TEXT("Parry (Y)"), EKeys::Gamepad_FaceButton_Top, TEXT("Parry"), true },
		{ TEXT("Parry"), EKeys::R, TEXT("Parry"), true } });
	// Y and R are not the Warp or the Retry any more.
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	for (const FKey& K : { FKey(EKeys::Gamepad_FaceButton_Top), FKey(EKeys::R) })
	{
		const TArray<FString> Names = ActionNamesForKey(W.GetEnhancedInput(), K);
		TestFalse(FString::Printf(TEXT("%s is not the Warp (got: %s)"), *K.ToString(), *Join(Names)), AnyNameContains(Names, TEXT("Warp")));
		TestFalse(FString::Printf(TEXT("%s is not Retry (got: %s)"), *K.ToString(), *Join(Names)), AnyNameContains(Names, TEXT("Retry")));
	}
	return true;
}

CONTROLS_TEST(FR7MapRetry, "Test.Round7A.Controls.Map.RetryIsBackAndBackspaceAndNoLongerR")
bool FR7MapRetry::RunTest(const FString&)
{
	CheckRows(*this, {
		{ TEXT("Retry (Back)"), EKeys::Gamepad_Special_Left, TEXT("Retry"), true },
		{ TEXT("Retry"), EKeys::BackSpace, TEXT("Retry"), true } });
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	TestFalse(TEXT("R is not Retry"), AnyNameContains(ActionNamesForKey(W.GetEnhancedInput(), EKeys::R), TEXT("Retry")));
	return true;
}

CONTROLS_TEST(FR7MapHonk, "Test.Round7A.Controls.Map.HonkStaysOnDPadDownAndH")
bool FR7MapHonk::RunTest(const FString&)
{
	CheckRows(*this, {
		{ TEXT("Honk (D-pad down)"), EKeys::Gamepad_DPad_Down, TEXT("Honk"), true },
		{ TEXT("Honk"), EKeys::H, TEXT("Honk"), true } });
	return true;
}

CONTROLS_TEST(FR7MapNoSelect, "Test.Round7A.Controls.Map.TheAbilitySelectIsGoneAndItsKeysAreFree")
bool FR7MapNoSelect::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	int32 Count = 0;
	for (const FEnhancedActionKeyMapping& M : W.GetEnhancedInput()->GetEnhancedActionMappingsView())
	{
		if (!M.Action) { continue; }
		++Count;
		const FString Name = M.Action->GetName();
		for (const TCHAR* Banned : { TEXT("StyleSelect"), TEXT("StyleAbility"), TEXT("Blink"), TEXT("Shield"), TEXT("PowerUp"), TEXT("Cycle") })
		{
			TestFalse(FString::Printf(TEXT("%s on %s is not a '%s' action"), *Name, *M.Key.ToString(), Banned), Name.Contains(Banned));
		}
	}
	TestTrue(TEXT("There are mappings to look at"), Count > 10);
	for (const TPair<FKey, const TCHAR*>& K : TArray<TPair<FKey, const TCHAR*>>{
		{ EKeys::Gamepad_DPad_Left, TEXT("D-pad left (free)") },
		{ EKeys::Gamepad_DPad_Right, TEXT("D-pad right (free)") },
		{ EKeys::Gamepad_DPad_Up, TEXT("D-pad up (free)") },
		{ EKeys::One, TEXT("1 (free)") },
		{ EKeys::Two, TEXT("2 (free)") },
		{ EKeys::Three, TEXT("3 (free)") },
		{ EKeys::MouseWheelAxis, TEXT("Mouse wheel (free)") } })
	{
		const TArray<FString> Names = ActionNamesForKey(W.GetEnhancedInput(), K.Key);
		TestTrue(FString::Printf(TEXT("%s is unbound (got: %s)"), K.Value, *Join(Names)), Names.Num() == 0);
	}
	return true;
}

// ---------------------------------------------------------------- X / F fire the Warp

CONTROLS_TEST(FR7InputWarp, "Test.Round7A.Controls.Input.XAndFFireTheWarpWhenAChargeIsBanked")
bool FR7InputWarp::RunTest(const FString&)
{
	for (const FKey& K : { FKey(EKeys::Gamepad_FaceButton_Left), FKey(EKeys::F) })
	{
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		if (!Setup(*this, W, P)) { return false; }
		FReleaseAll Guard(W);
		FPawnEvents Ev(*P);
		P->StyleDrive->AddStyleCharge(100.f);
		if (!TestEqual(TEXT("A charge is banked (set up)"), P->StyleDrive->GetWarpCharges(), 1)) { return false; }
		Tap(W, K);
		TestEqual(FString::Printf(TEXT("%s: the Warp fired once"), *K.ToString()), Ev.StyleFired, 1);
		TestEqual(FString::Printf(TEXT("%s: the charge was spent"), *K.ToString()), P->StyleDrive->GetWarpCharges(), 0);
	}
	return true;
}

CONTROLS_TEST(FR7InputWarpNoCharge, "Test.Round7A.Controls.Input.XAndFDoNothingWithoutABankedCharge")
bool FR7InputWarpNoCharge::RunTest(const FString&)
{
	for (const FKey& K : { FKey(EKeys::Gamepad_FaceButton_Left), FKey(EKeys::F) })
	{
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		if (!Setup(*this, W, P)) { return false; }
		FReleaseAll Guard(W);
		FPawnEvents Ev(*P);
		const FVector Before = P->GetActorLocation();
		P->StyleDrive->AddStyleCharge(80.f);
		Tap(W, K);
		TestEqual(FString::Printf(TEXT("%s: nothing fired"), *K.ToString()), Ev.StyleFired, 0);
		TestEqual(FString::Printf(TEXT("%s: the meter is untouched"), *K.ToString()), P->StyleDrive->GetStyle(), 80.f);
		TestFalse(FString::Printf(TEXT("%s: nothing is running"), *K.ToString()), P->StyleDrive->IsWarpActive());
		TestTrue(FString::Printf(TEXT("%s: the ship only flew on (%f cm)"), *K.ToString(), FVector::Dist(Before, P->GetActorLocation())), FVector::Dist(Before, P->GetActorLocation()) < 3000.f);
	}
	return true;
}

CONTROLS_TEST(FR7InputWarpOnce, "Test.Round7A.Controls.Input.HoldingTheWarpKeyFiresOncePerPress")
bool FR7InputWarpOnce::RunTest(const FString&)
{
	for (const FKey& K : { FKey(EKeys::Gamepad_FaceButton_Left), FKey(EKeys::F) })
	{
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		if (!Setup(*this, W, P)) { return false; }
		FReleaseAll Guard(W);
		FPawnEvents Ev(*P);
		P->StyleDrive->AddStyleCharge(100.f);
		W.Press(K);
		Wait(W, 0.5f);
		P->StyleDrive->AddStyleCharge(100.f);   // a new charge while the button is still down: a held button must not fire again
		Wait(W, 2.0f);
		W.Release(K);
		Wait(W, 0.1f);
		TestEqual(FString::Printf(TEXT("%s held 2.5 s: one fire"), *K.ToString()), Ev.StyleFired, 1);
		TestEqual(FString::Printf(TEXT("%s: the second charge is still banked"), *K.ToString()), P->StyleDrive->GetWarpCharges(), 1);
		Tap(W, K);
		TestEqual(FString::Printf(TEXT("%s: a new press fires again"), *K.ToString()), Ev.StyleFired, 2);
	}
	return true;
}

CONTROLS_TEST(FR7InputOthersNoWarp, "Test.Round7A.Controls.Input.YRAndTheOldSelectKeysDoNotFireTheWarp")
bool FR7InputOthersNoWarp::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	FPawnEvents Ev(*P);
	P->StyleDrive->AddStyleCharge(100.f);
	for (const FKey& K : { FKey(EKeys::Gamepad_DPad_Right), FKey(EKeys::Gamepad_DPad_Left), FKey(EKeys::One), FKey(EKeys::Two), FKey(EKeys::Three) })
	{
		Tap(W, K, 0.2f);
	}
	TestEqual(TEXT("None of the old select keys fired anything"), Ev.StyleFired, 0);
	TestEqual(TEXT("None honked"), Ev.Honk, 0);
	TestEqual(TEXT("The Warp charge is still banked"), P->StyleDrive->GetWarpCharges(), 1);
	// Y and R are the parry: whatever it does, it is not the Warp.
	for (const FKey& K : { FKey(EKeys::Gamepad_FaceButton_Top), FKey(EKeys::R) })
	{
		Tap(W, K, 0.2f);
		Wait(W, 0.6f);
	}
	TestEqual(TEXT("Y and R fired no Warp"), Ev.StyleFired, 0);
	TestEqual(TEXT("and the charge is still banked"), P->StyleDrive->GetWarpCharges(), 1);
	TestEqual(TEXT("and nothing honked"), Ev.Honk, 0);
	return true;
}

CONTROLS_TEST(FR7InputHonk, "Test.Round7A.Controls.Input.DPadDownAndHHonkOncePerPress")
bool FR7InputHonk::RunTest(const FString&)
{
	for (const FKey& K : { FKey(EKeys::Gamepad_DPad_Down), FKey(EKeys::H) })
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
		TestEqual(FString::Printf(TEXT("%s: honking fires no Warp"), *K.ToString()), Ev.StyleFired, 0);
	}
	return true;
}

// ---------------------------------------------------------------- retry

CONTROLS_TEST(FR7RetryKeys, "Test.Round7A.Controls.Input.BackspaceAndBackRestartTheRunAndRDoesNot")
bool FR7RetryKeys::RunTest(const FString&)
{
	for (int32 Mode = 0; Mode < 3; ++Mode)
	{
		FRunRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		const FKey Key = Mode == 0 ? FKey(EKeys::BackSpace) : (Mode == 1 ? FKey(EKeys::Gamepad_Special_Left) : FKey(EKeys::R));
		const FString N = Mode == 0 ? TEXT("Backspace") : (Mode == 1 ? TEXT("Back") : TEXT("R"));
		R.Start();
		R.W.Tick(2.f);
		R.P->ApplyHullDamage(20.f);
		R.W.Tick(0.2f);
		const float Dist0 = R.T->GetClosestDistanceAlongTunnel(R.P->GetActorLocation());
		if (!TestTrue(*(N + TEXT(": the ship has flown and is hurt (set up)")), Dist0 > 10000.f && R.P->GetHull() < 90.f)) { return false; }
		R.W.Press(Key);
		R.W.Tick(2.f / 60.f);
		R.W.Release(Key);
		R.W.Tick(2.f / 60.f);
		if (Mode < 2)
		{
			TestTrue(*(N + TEXT(": the run restarted (hull full)")), FMath::IsNearlyEqual(R.P->GetHull(), R.P->GetMaxHull(), 0.01f));
			TestTrue(*(N + TEXT(": back near the start")), R.T->GetClosestDistanceAlongTunnel(R.P->GetActorLocation()) < 3000.f);
		}
		else
		{
			TestTrue(*(N + TEXT(": the run was NOT restarted (still hurt)")), R.P->GetHull() < 90.f);
			TestTrue(*(N + TEXT(": the ship flew on")), R.T->GetClosestDistanceAlongTunnel(R.P->GetActorLocation()) >= Dist0);
		}
	}
	return true;
}
