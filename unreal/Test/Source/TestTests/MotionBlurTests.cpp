// T-041 (code task T-042), Nate's T-039 playtest (work/T-040/spec.md section 9): "Less motion blur." Motion blur was the engine default (0.5).
// Set the motion blur amount to 0.2 (TUNE) project-wide (and in any post-process volume), and keep the "reduce" option in Accessibility.
//
// WHERE the Programmer sets it (QA picked the properties that are checkable without a rendered frame; the engine has no single project-wide
// "amount" setting, so the pawn's camera carries it, because the pawn is what the player looks through in every map):
//   ACrustBucketPawn::MotionBlurAmount          UPROPERTY(EditAnywhere, Category = "Camera") float, default 0.2f. The tunable.
//   ACrustBucketPawn::Camera->PostProcessSettings.bOverride_MotionBlurAmount = true and .MotionBlurAmount = MotionBlurAmount (0.2), with
//                                               Camera->PostProcessBlendWeight = 1 (the default), set in the constructor or BeginPlay.
//   Every APostProcessVolume in the greybox map (Content/Maps/M1_Greybox): if it overrides the motion blur amount (bOverride_MotionBlurAmount), the value is
//                                               at most 0.2. A volume that does not override it is fine (the camera setting wins over volumes).
// NOT AUTOMATED: that the blur looks right, and the Accessibility "reduce" toggle (there is no such option in the code yet, so nothing to keep or test; the
// Programmer should tell the Director if the toggle is meant to exist). The Director playtests the look.

#include "Misc/AutomationTest.h"
#include "CrustBucketPawn.h"
#include "Camera/CameraComponent.h"
#include "Engine/PostProcessVolume.h"
#include "WorldTestHelpers.h"
#include "ZoneMapHelpers.h"

#define MB_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define MB_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, MB_FLAGS)

MB_TEST(FMbDefault, "Test.Camera.MotionBlur.PawnDefaultAmountIsPointTwo")
bool FMbDefault::RunTest(const FString&)
{
	const ACrustBucketPawn* P = GetDefault<ACrustBucketPawn>();
	TestEqual(TEXT("MotionBlurAmount"), P->MotionBlurAmount, 0.2f);
	return true;
}

MB_TEST(FMbCamera, "Test.Camera.MotionBlur.TheCameraOverridesTheEngineDefaultWithPointTwo")
bool FMbCamera::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>();
	if (!TestNotNull(TEXT("Pawn"), P) || !TestNotNull(TEXT("Camera"), P->Camera.Get())) { return false; }
	W.Tick(0.2f);
	const FPostProcessSettings& PP = P->Camera->PostProcessSettings;
	TestTrue(TEXT("The camera overrides the motion blur amount"), PP.bOverride_MotionBlurAmount);
	TestEqual(TEXT("Motion blur amount is 0.2 (the engine default is 0.5)"), PP.MotionBlurAmount, 0.2f);
	TestTrue(FString::Printf(TEXT("The camera's post process is fully applied (blend weight %f)"), P->Camera->PostProcessBlendWeight), P->Camera->PostProcessBlendWeight >= 0.999f);
	return true;
}

MB_TEST(FMbTunableIsApplied, "Test.Camera.MotionBlur.ChangingThePawnTunableChangesTheCamera")
bool FMbTunableIsApplied::RunTest(const FString&)
{
	// The tunable is what the camera uses, not a second hard-coded copy: spawn with a different value and the camera follows it after BeginPlay.
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	FActorSpawnParameters Params;
	Params.bDeferConstruction = true;
	ACrustBucketPawn* P = W.World->SpawnActor<ACrustBucketPawn>(ACrustBucketPawn::StaticClass(), FTransform::Identity, Params);
	if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
	P->MotionBlurAmount = 0.1f;
	P->FinishSpawning(FTransform::Identity);
	W.Tick(0.1f);
	TestEqual(TEXT("The camera used the tunable (0.1)"), P->Camera->PostProcessSettings.MotionBlurAmount, 0.1f);
	return true;
}

MB_TEST(FMbVolumes, "Test.Camera.MotionBlur.NoPostProcessVolumeInTheGreyboxMapRaisesItAboveTwoTenths")
bool FMbVolumes::RunTest(const FString&)
{
	UWorld* World = ZoneMap::LoadM1(*this);
	if (!World) { return false; }
	int32 Looked = 0;
	for (const APostProcessVolume* V : ZoneMap::All<APostProcessVolume>(World))
	{
		++Looked;
		if (V->Settings.bOverride_MotionBlurAmount)
		{
			TestTrue(FString::Printf(TEXT("%s overrides the motion blur amount: %f is at most 0.2"), *V->GetName(), V->Settings.MotionBlurAmount), V->Settings.MotionBlurAmount <= 0.2f + KINDA_SMALL_NUMBER);
		}
	}
	AddInfo(FString::Printf(TEXT("Checked %d post process volume(s) in the greybox map"), Looked));
	return true;
}
