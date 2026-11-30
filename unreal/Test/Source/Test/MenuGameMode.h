#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "MenuGameMode.generated.h"

class UMenuHost;

/** HUD of the title map: only hosts the menu screens. */
UCLASS()
class TEST_API AMenuHUD : public AHUD
{
	GENERATED_BODY()
public:
	AMenuHUD() { PrimaryActorTick.bCanEverTick = false; }
protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
	UPROPERTY(Transient) TObjectPtr<UMenuHost> Host;
};

/** Game mode of the title map (M3_Title): no pawn, the menu HUD. */
UCLASS()
class TEST_API AMenuGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	AMenuGameMode();
};
