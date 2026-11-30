// T-115 (code task T-116): the style drive's SFX: the perfect dodge and the Warp. Rig: StyleTest::FStyleRig and the perfect dodge helpers (PerfectDodgeHelpers.h). Contract: M3AudioHelpers.h.
// Test names: Test.M3Audio.<Area>.<Behaviour>.

#include "M3AudioHelpers.h"
#include "PerfectDodgeHelpers.h"

using namespace M3Audio;

M3A_TEST(FAudPerfectDodge, "Test.M3Audio.Dodge.APerfectDodgePlaysItsCueOnce")
bool FAudPerfectDodge::RunTest(const FString&)
{
	FAudioScope A;
	StyleTest::FStyleRig R;
	R3::FDilationGuard Guard(R.W.World);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	FStarcrustAudio::ClearEvents();
	PD::DodgeByRoll(R);
	TestEqual(TEXT("One perfect dodge (set up)"), R.S->GetPerfectDodgeCount(), 1);
	TestEqual(TEXT("SFX_PERFECT_DODGE once"), Sfx(TEXT("SFX_PERFECT_DODGE")), 1);
	return true;
}

M3A_TEST(FAudNearMissSilent, "Test.M3Audio.Dodge.APlainNearMissPlaysNoDodgeCue")
bool FAudNearMissSilent::RunTest(const FString&)
{
	FAudioScope A;
	StyleTest::FStyleRig R;
	R3::FDilationGuard Guard(R.W.World);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	FStarcrustAudio::ClearEvents();
	PD::PlaceBeside(R, 30.f);
	PD::TickUntilJudged(R);
	TestEqual(TEXT("No perfect dodge (set up)"), R.S->GetPerfectDodgeCount(), 0);
	TestEqual(TEXT("No SFX_PERFECT_DODGE"), Sfx(TEXT("SFX_PERFECT_DODGE")), 0);
	return true;
}

M3A_TEST(FAudWarpFire, "Test.M3Audio.Warp.FiringTheWarpPlaysItsCueOnceAndARefusedFirePlaysNone")
bool FAudWarpFire::RunTest(const FString&)
{
	FAudioScope A;
	StyleTest::FStyleRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	TestFalse(TEXT("No charge banked (set up)"), R.S->HasWarpCharge());
	FStarcrustAudio::ClearEvents();
	TestFalse(TEXT("A fire with no charge is refused (set up)"), R.S->FireWarp());
	TestEqual(TEXT("A refused Warp is silent"), Sfx(TEXT("SFX_WARP_FIRE")), 0);
	TestTrue(TEXT("A banked charge fires (set up)"), R.FireWarp());
	TestEqual(TEXT("SFX_WARP_FIRE once"), Sfx(TEXT("SFX_WARP_FIRE")), 1);
	R.WaitForAbilityEnd();
	TestEqual(TEXT("Not again when the jump ends"), Sfx(TEXT("SFX_WARP_FIRE")), 1);
	return true;
}
