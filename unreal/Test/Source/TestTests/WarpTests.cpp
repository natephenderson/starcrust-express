// Tests for FWarpDriveModel and UPowerUpInventoryComponent (T-011 API). Written before the implementation exists.
// Defaults and behaviour come from the T-011 acceptance criteria. Assumptions are marked ASSUME.

#include "Misc/AutomationTest.h"
#include "WarpDriveModel.h"             // FWarpDriveModel
#include "PowerUpInventoryComponent.h"  // UPowerUpInventoryComponent

#define WARP_TEST_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define WARP_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, WARP_TEST_FLAGS)

namespace WarpTest
{
	constexpr float PosTol = 0.01f;   // cm

	inline UPowerUpInventoryComponent* MakeInventory()
	{
		return NewObject<UPowerUpInventoryComponent>(GetTransientPackage());
	}

	// Steps with a fixed Dt until the warp ends (bounded). Returns the last position; OutSteps gets the step count.
	inline FVector RunToEnd(FWarpDriveModel& M, float Dt, int32& OutSteps)
	{
		FVector Pos = FVector::ZeroVector;
		OutSteps = 0;
		while (M.IsWarping() && OutSteps < 100000)
		{
			Pos = M.Step(Dt);
			++OutSteps;
		}
		return Pos;
	}
}
using namespace WarpTest;

// ---------------------------------------------------------------- model defaults and state

WARP_TEST(FWarpDefaults, "Test.Warp.Model.Defaults")
bool FWarpDefaults::RunTest(const FString&)
{
	const FWarpDriveModel M;
	TestEqual(TEXT("WarpDistanceCm"), M.WarpDistanceCm, 80000.f);
	TestEqual(TEXT("WarpDurationSec"), M.WarpDurationSec, 1.2f);
	TestFalse(TEXT("Not warping before Start"), M.IsWarping());
	return true;
}

WARP_TEST(FWarpStart, "Test.Warp.Model.StartBeginsWarp")
bool FWarpStart::RunTest(const FString&)
{
	FWarpDriveModel M;
	TestTrue(TEXT("Start returns true"), M.Start(FVector::ZeroVector, FVector::ForwardVector));
	TestTrue(TEXT("IsWarping after Start"), M.IsWarping());
	return true;
}

WARP_TEST(FWarpStartWhileWarping, "Test.Warp.Model.StartWhileWarpingReturnsFalse")
bool FWarpStartWhileWarping::RunTest(const FString&)
{
	FWarpDriveModel M;
	M.Start(FVector::ZeroVector, FVector::ForwardVector);
	M.Step(0.3f);
	TestFalse(TEXT("Second Start rejected"), M.Start(FVector(1000, 0, 0), FVector::UpVector));
	TestTrue(TEXT("Still warping"), M.IsWarping());

	// The rejected Start must not have changed the original warp's line or end point.
	int32 Steps = 0;
	const FVector End = RunToEnd(M, 0.1f, Steps);
	TestTrue(TEXT("Ends at original target"), End.Equals(FVector(80000, 0, 0), PosTol));
	return true;
}

// ---------------------------------------------------------------- end point and timing

WARP_TEST(FWarpEndsExactlyOneStep, "Test.Warp.Model.EndsExactlyAfterDuration")
bool FWarpEndsExactlyOneStep::RunTest(const FString&)
{
	FWarpDriveModel M;
	M.Start(FVector::ZeroVector, FVector::ForwardVector);
	const FVector End = M.Step(1.2f);
	TestTrue(TEXT("Position is Start + Forward * 80000"), End.Equals(FVector(80000, 0, 0), PosTol));
	TestFalse(TEXT("Not warping after the full duration"), M.IsWarping());
	return true;
}

WARP_TEST(FWarpEndsExactlyAnyDt, "Test.Warp.Model.EndPointIndependentOfDt")
bool FWarpEndsExactlyAnyDt::RunTest(const FString&)
{
	const FVector Start(500.f, -2000.f, 300.f);
	const FVector Fwd = FVector(1.f, 2.f, -0.5f).GetSafeNormal();
	const FVector Expected = Start + Fwd * 80000.f;

	const float Dts[] = { 1.f / 120.f, 1.f / 60.f, 1.f / 30.f, 0.1f, 0.25f, 0.5f };
	for (const float Dt : Dts)
	{
		FWarpDriveModel M;
		M.Start(Start, Fwd);
		int32 Steps = 0;
		const FVector End = RunToEnd(M, Dt, Steps);
		TestTrue(*FString::Printf(TEXT("Dt %.4f ends at Start + Forward * 80000"), Dt), End.Equals(Expected, PosTol));
		TestFalse(*FString::Printf(TEXT("Dt %.4f stops warping"), Dt), M.IsWarping());
		TestTrue(*FString::Printf(TEXT("Dt %.4f takes about 1.2 s (%d steps)"), Dt, Steps),
			FMath::IsNearlyEqual(Steps * Dt, 1.2f, Dt + 1e-3f));
	}
	return true;
}

WARP_TEST(FWarpHugeDt, "Test.Warp.Model.OvershootingDtClampsToEnd")
bool FWarpHugeDt::RunTest(const FString&)
{
	FWarpDriveModel M;
	M.Start(FVector(100, 200, 300), FVector::RightVector);
	const FVector End = M.Step(10.f);   // far longer than 1.2 s
	TestTrue(TEXT("Clamped to the exact end point, no overshoot"), End.Equals(FVector(100, 80200, 300), PosTol));
	TestFalse(TEXT("Not warping"), M.IsWarping());
	return true;
}

WARP_TEST(FWarpIsWarpingDuring, "Test.Warp.Model.IsWarpingTrueDuringFalseAfter")
bool FWarpIsWarpingDuring::RunTest(const FString&)
{
	FWarpDriveModel M;
	M.Start(FVector::ZeroVector, FVector::ForwardVector);
	for (int32 i = 0; i < 5; ++i)   // 5 x 0.2 = 1.0 s, still inside the warp
	{
		M.Step(0.2f);
		TestTrue(*FString::Printf(TEXT("Warping after %.1f s"), 0.2f * (i + 1)), M.IsWarping());
	}
	M.Step(0.25f);   // 1.25 s total
	TestFalse(TEXT("Done after 1.25 s"), M.IsWarping());
	return true;
}

WARP_TEST(FWarpStartAfterFinish, "Test.Warp.Model.CanStartAgainAfterFinish")
bool FWarpStartAfterFinish::RunTest(const FString&)
{
	FWarpDriveModel M;
	M.Start(FVector::ZeroVector, FVector::ForwardVector);
	M.Step(2.f);
	TestTrue(TEXT("Start accepted after the first warp ended"), M.Start(FVector(80000, 0, 0), FVector::ForwardVector));
	TestTrue(TEXT("Warping again"), M.IsWarping());
	const FVector End = M.Step(1.2f);
	TestTrue(TEXT("Second warp ends 80000 further"), End.Equals(FVector(160000, 0, 0), PosTol));
	return true;
}

// ---------------------------------------------------------------- linear progress

WARP_TEST(FWarpLinear, "Test.Warp.Model.ProgressIsLinear")
bool FWarpLinear::RunTest(const FString&)
{
	FWarpDriveModel M;
	M.Start(FVector::ZeroVector, FVector::ForwardVector);
	FVector P = M.Step(0.3f);
	TestTrue(TEXT("25% of the time: 20000 cm"), P.Equals(FVector(20000, 0, 0), PosTol));
	P = M.Step(0.3f);
	TestTrue(TEXT("50% of the time: 40000 cm"), P.Equals(FVector(40000, 0, 0), PosTol));
	P = M.Step(0.3f);
	TestTrue(TEXT("75% of the time: 60000 cm"), P.Equals(FVector(60000, 0, 0), PosTol));
	TestTrue(TEXT("Still warping at 75%"), M.IsWarping());
	return true;
}

WARP_TEST(FWarpLinearAlongForward, "Test.Warp.Model.MovesAlongForwardFromStart")
bool FWarpLinearAlongForward::RunTest(const FString&)
{
	const FVector Start(1000.f, 2000.f, 3000.f);
	FWarpDriveModel M;
	M.Start(Start, FVector::UpVector);
	const FVector P = M.Step(0.6f);   // half way
	TestTrue(TEXT("Half way up from Start"), P.Equals(FVector(1000, 2000, 43000), PosTol));
	return true;
}

WARP_TEST(FWarpLinearAnyDt, "Test.Warp.Model.PartialProgressIndependentOfDt")
bool FWarpLinearAnyDt::RunTest(const FString&)
{
	// Half way (0.6 s) reached by one big step and by many small steps must agree.
	FWarpDriveModel A;
	A.Start(FVector::ZeroVector, FVector::ForwardVector);
	const FVector Big = A.Step(0.6f);

	FWarpDriveModel B;
	B.Start(FVector::ZeroVector, FVector::ForwardVector);
	FVector Small = FVector::ZeroVector;
	for (int32 i = 0; i < 6; ++i)
	{
		Small = B.Step(0.1f);
	}
	TestTrue(TEXT("Big step == 6 small steps"), Big.Equals(Small, 0.5f));
	TestTrue(TEXT("Both at 40000"), Big.Equals(FVector(40000, 0, 0), 0.5f));
	return true;
}

// ---------------------------------------------------------------- power-up inventory

WARP_TEST(FInvDefaults, "Test.Warp.Inventory.Defaults")
bool FInvDefaults::RunTest(const FString&)
{
	const UPowerUpInventoryComponent* Inv = MakeInventory();
	TestEqual(TEXT("Slots"), Inv->Slots, 1);
	TestEqual(TEXT("Starts with 0 charges"), Inv->GetCharges(), 0);   // ASSUME: empty at construction
	return true;
}

WARP_TEST(FInvAddUpToSlots, "Test.Warp.Inventory.AddChargeUpToSlotsThenFalse")
bool FInvAddUpToSlots::RunTest(const FString&)
{
	UPowerUpInventoryComponent* Inv = MakeInventory();
	TestTrue(TEXT("First add fits the single default slot"), Inv->AddCharge());
	TestEqual(TEXT("1 charge"), Inv->GetCharges(), 1);
	TestFalse(TEXT("Second add fails when full"), Inv->AddCharge());
	TestEqual(TEXT("Still 1 charge"), Inv->GetCharges(), 1);

	UPowerUpInventoryComponent* Three = MakeInventory();
	Three->Slots = 3;
	TestTrue(TEXT("Add 1 of 3"), Three->AddCharge());
	TestTrue(TEXT("Add 2 of 3"), Three->AddCharge());
	TestTrue(TEXT("Add 3 of 3"), Three->AddCharge());
	TestEqual(TEXT("3 charges"), Three->GetCharges(), 3);
	TestFalse(TEXT("Add 4 of 3 fails"), Three->AddCharge());
	TestEqual(TEXT("Still 3 charges"), Three->GetCharges(), 3);
	return true;
}

WARP_TEST(FInvConsume, "Test.Warp.Inventory.ConsumeChargeFalseAtZero")
bool FInvConsume::RunTest(const FString&)
{
	UPowerUpInventoryComponent* Inv = MakeInventory();
	TestFalse(TEXT("Consume on empty fails"), Inv->ConsumeCharge());
	TestEqual(TEXT("Still 0"), Inv->GetCharges(), 0);

	Inv->AddCharge();
	TestTrue(TEXT("Consume with 1 charge"), Inv->ConsumeCharge());
	TestEqual(TEXT("0 after consume"), Inv->GetCharges(), 0);
	TestFalse(TEXT("Consume again fails"), Inv->ConsumeCharge());
	TestEqual(TEXT("Never negative"), Inv->GetCharges(), 0);
	return true;
}

WARP_TEST(FInvRefill, "Test.Warp.Inventory.AddAfterConsumeSucceeds")
bool FInvRefill::RunTest(const FString&)
{
	UPowerUpInventoryComponent* Inv = MakeInventory();
	Inv->AddCharge();
	Inv->ConsumeCharge();
	TestTrue(TEXT("Slot freed by consume"), Inv->AddCharge());
	TestEqual(TEXT("1 charge"), Inv->GetCharges(), 1);

	UPowerUpInventoryComponent* Two = MakeInventory();
	Two->Slots = 2;
	Two->AddCharge();
	Two->AddCharge();
	Two->ConsumeCharge();
	TestEqual(TEXT("1 left of 2"), Two->GetCharges(), 1);
	TestTrue(TEXT("Room for one more"), Two->AddCharge());
	TestFalse(TEXT("Full again"), Two->AddCharge());
	return true;
}
