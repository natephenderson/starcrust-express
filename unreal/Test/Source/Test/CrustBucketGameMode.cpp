#include "CrustBucketGameMode.h"
#include "CrustBucketPawn.h"
#include "CrustBucketHUD.h"

ACrustBucketGameMode::ACrustBucketGameMode()
{
	DefaultPawnClass = ACrustBucketPawn::StaticClass();
	HUDClass = ACrustBucketHUD::StaticClass();
}
