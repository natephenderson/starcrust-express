#include "MenuFlowSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "TunnelTrack.h"

void UMenuFlowSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Flow = MakeUnique<FMenuFlow>();
	OpenMapHandle = Flow->OnOpenMap.AddUObject(this, &UMenuFlowSubsystem::HandleOpenMap);
	QuitHandle = Flow->OnQuitGame.AddUObject(this, &UMenuFlowSubsystem::HandleQuitGame);
	WorldHandle = FWorldDelegates::OnWorldInitializedActors.AddUObject(this, &UMenuFlowSubsystem::HandleWorldActorsInitialized);
}

void UMenuFlowSubsystem::Deinitialize()
{
	FWorldDelegates::OnWorldInitializedActors.Remove(WorldHandle);
	if (Flow.IsValid())
	{
		Flow->OnOpenMap.Remove(OpenMapHandle);
		Flow->OnQuitGame.Remove(QuitHandle);
	}
	Flow.Reset();
	Super::Deinitialize();
}

UMenuFlowSubsystem* UMenuFlowSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UMenuFlowSubsystem>() : nullptr;
}

void UMenuFlowSubsystem::BindTrack(ATunnelTrack* Track)
{
	if (!Track || !Flow.IsValid()) { return; }
	if (Flow->GetScreen() == EMenuScreen::Countdown)
	{
		// A run that came from a Launch: the order card's customer is the run's customer.
		Track->bPickCustomerFromRoster = false;
		Track->CustomerType = Flow->GetOrderCard().Customer;
	}
	Flow->BindRun(Track);
}

void UMenuFlowSubsystem::HandleOpenMap(const FString& PackagePath)
{
	UGameplayStatics::OpenLevel(this, FName(*PackagePath));
}

void UMenuFlowSubsystem::HandleQuitGame()
{
	UWorld* World = GetWorld();
	UKismetSystemLibrary::QuitGame(World, World ? World->GetFirstPlayerController() : nullptr, EQuitPreference::Quit, false);
}

void UMenuFlowSubsystem::HandleWorldActorsInitialized(const UWorld::FActorsInitializedParams& Params)
{
	UWorld* World = Params.World;
	if (!World || World != GetWorld()) { return; }
	for (TActorIterator<ATunnelTrack> It(World); It; ++It)
	{
		BindTrack(*It);
		break;
	}
}
