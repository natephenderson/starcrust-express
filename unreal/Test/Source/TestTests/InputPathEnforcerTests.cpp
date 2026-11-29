// T-092 (code task T-093): the real input path for the round 7B actions. Key events are injected on a local player's controller (ControlsTestHelpers.h), not through SetDebugInput:
// boost presses (Gamepad B, Left Shift) advance the lockdown bar, and the parry keys (Gamepad Y, keyboard R) raise the shield. API and rules: Round7BHelpers.h.

#include "Round7BHelpers.h"

using namespace CtlTest;

namespace InputPath
{
	/** A player world with a straight tunnel and the possessed pawn on it, ready. */
	struct FPlayRig
	{
		FQaPlayerWorld W;
		ATunnelTrack* T = nullptr;
		ACrustBucketPawn* P = nullptr;
		bool bOk = false;

		explicit FPlayRig(FAutomationTestBase& Test)
		{
			if (!CtlTest::Setup(Test, W, P)) { return; }
			T = W.Spawn<ATunnelTrack>();
			if (!Test.TestNotNull(TEXT("Tunnel"), T)) { return; }
			TArray<FVector> Pts;
			for (int32 i = 0; i <= 30; ++i) { Pts.Add(FVector(30000.f * i, 0, 0)); }
			T->BuildFromPoints(Pts, 6000.f);
			P->SetActorLocation(T->GetStartTransform().GetLocation());
			P->EnforcerComp->ShootDamage = 0.f;
			P->EnforcerComp->BeamChargeSec = 1.f;
			T->StartRun(100);
			W.Tick(0.5f);
			bOk = true;
		}

		float Dist() const { return T->GetClosestDistanceAlongTunnel(P->GetActorLocation()); }

		/** A Cruiser on station 70 m ahead, then ticks (no input) until the lockdown starts. */
		bool Lock()
		{
			AEnforcerShip* E = P->EnforcerComp->SpawnEnforcer(EEnforcerKind::Cruiser, Dist() + 7000.f);
			if (!E) { return false; }
			E->SetStationOverride(7000.f, 0.f, 0.f);
			for (int32 i = 0; i < 8 * 60 && !P->EnforcerComp->IsLockedDown(); ++i) { W.Tick(CtlTest::Frame); }
			return P->EnforcerComp->IsLockedDown();
		}

		/** One press and release of Key: the press frame, then the release frame. */
		void Tap(const FKey& Key)
		{
			W.Press(Key);
			W.Tick(CtlTest::Frame);
			W.Release(Key);
			W.Tick(CtlTest::Frame);
		}
	};
}

CONTROLS_TEST(FIpBoostTaps, "Test.Lockdown.Input.BoostPressesOnGamepadBAndLeftShiftAdvanceTheBreakFreeBar")
bool FIpBoostTaps::RunTest(const FString&)
{
	for (const FKey& Key : { EKeys::Gamepad_FaceButton_Right, EKeys::LeftShift })
	{
		InputPath::FPlayRig R(*this);
		CtlTest::FReleaseAll Release(R.W);
		if (!TestTrue(TEXT("Rig"), R.bOk)) { return false; }
		const TArray<FString> Names = CtlTest::ActionNamesForKey(R.W.GetEnhancedInput(), Key);
		TestTrue(FString::Printf(TEXT("%s is a Boost key (%s)"), *Key.ToString(), *CtlTest::Join(Names)), CtlTest::AnyNameContains(Names, TEXT("Boost")));
		if (!TestTrue(TEXT("Locked down (set up)"), R.Lock())) { return false; }
		UEnforcerComponent* H = R.P->EnforcerComp;
		R.W.Tick(0.1f);
		const float Before = H->GetBreakProgress();
		R.Tap(Key);
		TestTrue(FString::Printf(TEXT("%s: one press adds about BreakPerTap (%.3f -> %.3f)"), *Key.ToString(), Before, H->GetBreakProgress()),
			H->GetBreakProgress() - Before > 0.8f * H->BreakPerTap && H->GetBreakProgress() - Before < 1.2f * H->BreakPerTap);
		// A held button is one tap.
		R.W.Press(Key);
		const float AtHold = H->GetBreakProgress();
		R.W.Tick(1.f);
		TestTrue(FString::Printf(TEXT("%s: holding adds nothing more (%.3f)"), *Key.ToString(), H->GetBreakProgress()), H->GetBreakProgress() <= AtHold + 0.16f);
		R.W.Release(Key);
		// Mashing 10 presses a second breaks the beam.
		for (int32 i = 0; i < 4 * 60 && H->IsLockedDown(); ++i)
		{
			if (i % 6 == 0) { R.W.Press(Key); }
			if (i % 6 == 1) { R.W.Release(Key); }
			R.W.Tick(CtlTest::Frame);
		}
		TestFalse(FString::Printf(TEXT("%s: mashing breaks free"), *Key.ToString()), H->IsLockedDown());
		TestFalse(TEXT("The run goes on"), R.T->IsRunFailed());
	}
	return true;
}

CONTROLS_TEST(FIpParryKeys, "Test.Parry.Input.GamepadYAndKeyboardRRaiseTheShield")
bool FIpParryKeys::RunTest(const FString&)
{
	for (const FKey& Key : { EKeys::Gamepad_FaceButton_Top, EKeys::R })
	{
		InputPath::FPlayRig R(*this);
		CtlTest::FReleaseAll Release(R.W);
		if (!TestTrue(TEXT("Rig"), R.bOk)) { return false; }
		int32 Requests = 0;
		R.P->OnParryRequested.AddLambda([&Requests]() { ++Requests; });
		TestFalse(TEXT("No shield before the press"), R.P->IsParryUp());
		R.W.Press(Key);
		R.W.Tick(CtlTest::Frame);
		TestTrue(FString::Printf(TEXT("%s raises the shield"), *Key.ToString()), R.P->IsParryUp());
		TestEqual(TEXT("one parry request"), Requests, 1);
		R.W.Tick(1.f);   // still held: no repeat
		R.W.Release(Key);
		TestEqual(TEXT("Holding the key does not repeat the parry"), Requests, 1);
		TestFalse(TEXT("The shield is down after its window"), R.P->IsParryUp());
		R.W.Tick(CtlTest::Frame);
		R.Tap(Key);
		TestEqual(TEXT("A second press, after the cooldown, is a second request"), Requests, 2);
		TestTrue(TEXT("and the shield is up again"), R.P->IsParryUp());
	}
	return true;
}
