#include "CbSpringArm.h"
#include "TunnelTrack.h"
#include "EngineUtils.h"
#include "Engine/World.h"

const ATunnelTrack* UCbSpringArm::FindTrack()
{
	if (CachedTrack.IsValid()) { return CachedTrack.Get(); }
	UWorld* World = GetWorld();
	if (!World) { return nullptr; }
	// No track yet: look again at most twice a second (most worlds have none).
	const double Now = World->GetTimeSeconds();
	if (Now < NextSearchTime) { return nullptr; }
	NextSearchTime = Now + 0.5;
	for (TActorIterator<ATunnelTrack> It(World); It; ++It)
	{
		CachedTrack = *It;
		return *It;
	}
	return nullptr;
}

FVector UCbSpringArm::BlendLocations(const FVector& DesiredArmLocation, const FVector& TraceHitLocation, bool bHitSomething, float DeltaTime)
{
	const FVector Result = Super::BlendLocations(DesiredArmLocation, TraceHitLocation, bHitSomething, DeltaTime);
	// The lagged arm state is stored before this call, so clamping the end point here leaves the lag smooth: the camera slides along the wall.
	if (const ATunnelTrack* Track = FindTrack())
	{
		return Track->ClampInside(Result, TunnelMarginCm);
	}
	return Result;
}
