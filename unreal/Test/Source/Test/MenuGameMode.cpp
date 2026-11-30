#include "MenuGameMode.h"
#include "MenuHost.h"

void AMenuHUD::BeginPlay()
{
	Super::BeginPlay();
	Host = UMenuHost::Create(this);
}

void AMenuHUD::EndPlay(const EEndPlayReason::Type Reason)
{
	if (Host) { Host->Shutdown(); Host = nullptr; }
	Super::EndPlay(Reason);
}

AMenuGameMode::AMenuGameMode()
{
	DefaultPawnClass = nullptr;
	HUDClass = AMenuHUD::StaticClass();
}
