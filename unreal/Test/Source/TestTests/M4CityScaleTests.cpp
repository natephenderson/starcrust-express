// T-168 (code task T-169): the M4 city camera must follow the ship in the real game, and the buildings get taller.
// Nate's m4-build1 playtest: start a run, open the console, CbCity (ACrustBucketPawn::CbCity -> OpenLevel /Game/Maps/M4_CityBlock): the camera did NOT follow the ship.
// Run: python tools/ci/run_tests.py Test.M4CityScale
//  Test.M4CityScale.Camera.FollowsShipAfterCbCity   Play In Editor on a run map, call CbCity on the possessed pawn, wait for the city to load, fly straight then turning.
//  Test.M4CityScale.Camera.FollowsShipOnDirectStart Play In Editor straight on M4_CityBlock; also checks the airspace ceiling against the tallest roof.
//    Both: the player camera manager's view target is the possessed pawn, and for 5 s of flight the view stays within 30 m of the ship and faces it (dot > 0.8).
//  Test.M4CityScale.Heights.ScaledFromOldDesign     every AGreyBoxBuilding: shortest 80 m, megatowers 1040 m, h' = 80 + (h-80)*960/440 for an old height h (5 m steps), +-1 m.
// Not covered (Director playtest): how the taller city looks and feels.

#include "Misc/AutomationTest.h"
#include "Editor.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "CrustBucketPawn.h"
#include "GreyBoxBuilding.h"
#include "FlightTestHelpers.h"
#include "M4CityHelpers.h"

namespace M4CityScale
{
	constexpr double kFollowMaxCm = 3000.0;          // 30 m
	constexpr double kFacingDot = 0.8;
	constexpr double kFlightSec = 5.0, kStraightSec = 2.5, kWarmupSec = 0.5;
	constexpr double kOldMinM = 80.0, kOldSpanM = 440.0, kNewSpanM = 960.0, kTolM = 1.0;
	constexpr double kNewMinM = 80.0, kNewMaxM = 1040.0;
	const TCHAR* kRunMap = TEXT("/Game/Maps/M1_Greybox");

	inline double NewHeightM(double OldM) { return kOldMinM + (OldM - kOldMinM) * kNewSpanM / kOldSpanM; }
	inline double OldHeightM(double NewM) { return kOldMinM + (NewM - kNewMinM) * kOldSpanM / kNewSpanM; }

	/** Roof height of a building in metres: the top of its colliding pieces (the buildings stand on Z = 0). */
	inline double RoofM(const AActor* A)
	{
		const FBox B = M4City::CollidingBounds(A);
		return B.IsValid ? B.Max.Z / 100.0 : -1.0;
	}

	struct FFollow
	{
		bool bViaCbCity = false;
		FAutomationTestBase* T = nullptr;
		int32 Phase = 0;                // 0 request PIE, 1 wait for play, 2 (CbCity only) wait for the city, 3 fly, 4 done
		double FlightT = 0.0;
		double LastWorldT = -1.0;
		double WorstDistCm = 0.0, MinDot = 1.0;
		int32 Samples = 0;
		bool bBlownUp = false;
		double CeilingM = 0.0, RoofMaxM = 0.0;
		double WaitedSec = 0.0;
		double StartRealSec = 0.0;
	};

	class FFollowCommand : public IAutomationLatentCommand
	{
	public:
		explicit FFollowCommand(TSharedRef<FFollow> InS) : S(InS) {}
		bool Update() override
		{
			FAutomationTestBase& T = *S->T;
			if (S->StartRealSec == 0.0) { S->StartRealSec = FPlatformTime::Seconds(); }
			const double RealWait = FPlatformTime::Seconds() - S->StartRealSec;
			switch (S->Phase)
			{
			case 0:
			{
				FRequestPlaySessionParams P;
				P.WorldType = EPlaySessionWorldType::PlayInEditor;
				P.EditorPlaySettings = NewObject<ULevelEditorPlaySettings>();
				P.EditorPlaySettings->SetPlayNetMode(PIE_Standalone);
				GEditor->RequestPlaySession(P);
				S->Phase = 1;
				S->StartRealSec = FPlatformTime::Seconds();
				return false;
			}
			case 1:
			{
				if (RealWait > 120.0) { T.AddError(TEXT("Play In Editor did not start within 120 s")); S->Phase = 4; return false; }
				UWorld* W = GEditor->PlayWorld;
				if (!W || !W->HasBegunPlay() || !W->GetFirstPlayerController() || !W->GetFirstPlayerController()->GetPawn()) { return false; }
				if (S->bViaCbCity)
				{
					ACrustBucketPawn* Pawn = Cast<ACrustBucketPawn>(W->GetFirstPlayerController()->GetPawn());
					if (!T.TestNotNull(TEXT("Run map: the player possesses a ship"), Pawn)) { S->Phase = 4; return false; }
					Pawn->CbCity();
					S->Phase = 2;
					S->StartRealSec = FPlatformTime::Seconds();
					return false;
				}
				S->Phase = 3;
				return false;
			}
			case 2:
			{
				if (RealWait > 120.0) { T.AddError(TEXT("The city did not load after CbCity within 120 s")); S->Phase = 4; return false; }
				UWorld* W = GEditor->PlayWorld;
				if (!W || !W->HasBegunPlay() || !W->GetName().Contains(TEXT("M4_CityBlock"))) { return false; }
				APlayerController* PC = W->GetFirstPlayerController();
				if (!PC || !PC->GetPawn()) { return false; }
				S->Phase = 3;
				return false;
			}
			case 3:
				return Fly(T);
			default:
				if (GEditor->PlayWorld) { GEditor->RequestEndPlayMap(); }
				return !GEditor->PlayWorld;
			}
		}

	private:
		TSharedRef<FFollow> S;

		bool Fly(FAutomationTestBase& T)
		{
			UWorld* W = GEditor->PlayWorld;
			APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
			ACrustBucketPawn* Pawn = PC ? Cast<ACrustBucketPawn>(PC->GetPawn()) : nullptr;
			if (!Pawn || !PC->PlayerCameraManager) { T.AddError(TEXT("City: no possessed ship or no camera manager")); S->Phase = 4; return false; }
			if (!W->GetName().Contains(TEXT("M4_CityBlock"))) { T.AddError(FString::Printf(TEXT("Expected the city world, got %s"), *W->GetName())); S->Phase = 4; return false; }
			APlayerCameraManager* Cam = PC->PlayerCameraManager;

			if (S->FlightT == 0.0 && S->Samples == 0)
			{
				// One-time checks.
				T.TestTrue(TEXT("The camera's view target is the possessed ship"), Cam->GetViewTarget() == Pawn);
				T.TestTrue(TEXT("The pawn is possessed by the local player"), Pawn->GetController() == PC);
				for (TActorIterator<AGreyBoxBuilding> It(W); It; ++It) { S->RoofMaxM = FMath::Max(S->RoofMaxM, RoofM(*It)); }
				S->CeilingM = Pawn->AirspaceMaxCm.Z / 100.0;
				T.TestTrue(FString::Printf(TEXT("Airspace ceiling %.0f m is above the tallest roof %.0f m"), S->CeilingM, S->RoofMaxM), S->RoofMaxM > 0.0 && S->CeilingM > S->RoofMaxM);
			}

			const double Now = W->GetTimeSeconds();
			if (S->LastWorldT < 0.0) { S->LastWorldT = Now; return false; }
			const double Dt = Now - S->LastWorldT;
			S->LastWorldT = Now;
			S->FlightT += Dt;

			// Straight, then a steady turn. The input is set every frame.
			const float Yaw = S->FlightT < kStraightSec ? 0.f : 0.6f;
			Pawn->SetDebugInput(FlightTest::MakeInput(false, FVector2D(Yaw, 0.f)));

			if (Pawn->IsBlownUp()) { S->bBlownUp = true; }
			if (S->FlightT > kWarmupSec && !S->bBlownUp)
			{
				const FVector Ship = Pawn->GetActorLocation();
				const FMinimalViewInfo& View = Cam->GetCameraCacheView();
				const double Dist = FVector::Dist(View.Location, Ship);
				const double Dot = FVector::DotProduct(View.Rotation.Vector(), (Ship - View.Location).GetSafeNormal());
				S->WorstDistCm = FMath::Max(S->WorstDistCm, Dist);
				S->MinDot = FMath::Min(S->MinDot, Dot);
				++S->Samples;
			}
			if (S->FlightT < kFlightSec) { return false; }

			T.TestTrue(FString::Printf(TEXT("Flown long enough to judge (%d samples, ship %s)"), S->Samples, S->bBlownUp ? TEXT("blew up") : TEXT("alive")), S->Samples > 60);
			T.TestTrue(FString::Printf(TEXT("Camera stays within 30 m of the ship (worst %.1f m)"), S->WorstDistCm / 100.0), S->WorstDistCm <= kFollowMaxCm);
			T.TestTrue(FString::Printf(TEXT("Camera faces the ship (lowest dot %.2f, need > %.1f)"), S->MinDot, kFacingDot), S->MinDot > kFacingDot);
			S->Phase = 4;
			return false;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FM4ScaleFollowAfterCbCity, "Test.M4CityScale.Camera.FollowsShipAfterCbCity", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FM4ScaleFollowAfterCbCity::RunTest(const FString&)
{
	if (!M3Art::LoadMapWorld(*this, M4CityScale::kRunMap)) { return false; }
	TSharedRef<M4CityScale::FFollow> S = MakeShared<M4CityScale::FFollow>();
	S->bViaCbCity = true;
	S->T = this;
	ADD_LATENT_AUTOMATION_COMMAND(M4CityScale::FFollowCommand(S));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FM4ScaleFollowDirect, "Test.M4CityScale.Camera.FollowsShipOnDirectStart", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FM4ScaleFollowDirect::RunTest(const FString&)
{
	if (!M4City::Load(*this)) { return false; }
	TSharedRef<M4CityScale::FFollow> S = MakeShared<M4CityScale::FFollow>();
	S->T = this;
	ADD_LATENT_AUTOMATION_COMMAND(M4CityScale::FFollowCommand(S));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FM4ScaleHeights, "Test.M4CityScale.Heights.ScaledFromOldDesign", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FM4ScaleHeights::RunTest(const FString&)
{
	using namespace M4CityScale;
	UWorld* W = M4City::Load(*this);
	if (!W) { return false; }
	double Min = 1e9, Max = 0.0, MaxRegular = 0.0;
	int32 N = 0, Off = 0, NonMega = 0;
	for (TActorIterator<AGreyBoxBuilding> It(W); It; ++It)
	{
		const double H = RoofM(*It);
		if (H < 0.0) { AddError(FString::Printf(TEXT("%s has no colliding piece"), *It->GetName())); continue; }
		++N;
		Min = FMath::Min(Min, H);
		Max = FMath::Max(Max, H);
		const bool bMega = It->ActorHasTag(M4City::Tag::Megatower());
		if (bMega)
		{
			TestTrue(FString::Printf(TEXT("%s: megatower is %.1f m, want %.0f m"), *It->GetName(), H, kNewMaxM), FMath::Abs(H - kNewMaxM) <= kTolM);
			continue;
		}
		++NonMega;
		MaxRegular = FMath::Max(MaxRegular, H);
		// Maps back to an old design height: the old ones are 5 m steps (80..400, the 100 m pylons, the 120 m bridge landing, the 80 m rooftop plot).
		const double Old = OldHeightM(H);
		const double Snapped = FMath::RoundToDouble(Old / 5.0) * 5.0;
		if (FMath::Abs(NewHeightM(Snapped) - H) > kTolM) { ++Off; AddError(FString::Printf(TEXT("%s: %.1f m is not 80 + (h-80)*960/440 of any old 5 m height (nearest old %.0f m -> %.1f m)"), *It->GetName(), H, Snapped, NewHeightM(Snapped))); }
	}
	TestTrue(FString::Printf(TEXT("Enough buildings (%d)"), N), N >= 12 && NonMega > 0);
	TestTrue(FString::Printf(TEXT("Shortest building stays 80 m (is %.1f m)"), Min), FMath::Abs(Min - kNewMinM) <= kTolM);
	TestTrue(FString::Printf(TEXT("Tallest building is the megatower at 1040 m (is %.1f m)"), Max), FMath::Abs(Max - kNewMaxM) <= kTolM);
	TestTrue(FString::Printf(TEXT("Tallest regular building is at most the old 400 m scaled, %.1f m (is %.1f m)"), NewHeightM(400.0), MaxRegular), MaxRegular <= NewHeightM(400.0) + kTolM);
	TestEqual(TEXT("Buildings off the height mapping"), Off, 0);
	return true;
}
