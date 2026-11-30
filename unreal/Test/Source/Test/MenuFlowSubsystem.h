#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MenuFlow.h"
#include "MenuFlowSubsystem.generated.h"

class ATunnelTrack;

/**
 * Owns the menu flow (FMenuFlow) across map loads, opens the maps the flow asks for and quits the game when the flow says so (T-106).
 * It binds the flow to the ATunnelTrack of a tunnel map as soon as that map's actors are initialised. The widgets reach the flow with
 * UMenuFlowSubsystem::Get(WorldContext)->GetFlow() and only read its views / call its actions.
 */
UCLASS()
class TEST_API UMenuFlowSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Null when there is no game instance (a test world, the editor outside PIE). */
	static UMenuFlowSubsystem* Get(const UObject* WorldContext);

	FMenuFlow& GetFlow() { return *Flow; }
	const FMenuFlow& GetFlow() const { return *Flow; }

	/** Binds the flow to a tunnel's track. The order card's customer pick becomes the run's customer when the run comes from a Launch (the countdown screen). */
	void BindTrack(ATunnelTrack* Track);

private:
	void HandleOpenMap(const FString& PackagePath);
	void HandleQuitGame();
	void HandleWorldActorsInitialized(const UWorld::FActorsInitializedParams& Params);

	TUniquePtr<FMenuFlow> Flow;
	FDelegateHandle OpenMapHandle, QuitHandle, WorldHandle;
};
