// Shared helper for world-level tests: a transient game world that can be ticked headless (-nullrhi).
// Spawn actors with Spawn<T>(), advance time with Tick(). The world is destroyed when the helper goes out of scope.

#pragma once

#include "CoreMinimal.h"
#include "HAL/PlatformTime.h"
#include "CoreGlobals.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"

struct FQaTestWorld
{
	UWorld* World = nullptr;

	FQaTestWorld()
	{
		World = UWorld::CreateWorld(EWorldType::Game, false, TEXT("QaTestWorld"));
		FWorldContext& Ctx = GEngine->CreateNewWorldContext(EWorldType::Game);
		Ctx.SetCurrentWorld(World);
		World->InitializeActorsForPlay(FURL());
		World->BeginPlay();
		if (!World->HasBegunPlay())
		{
			// No game mode in this bare world: start play on the world settings directly.
			World->GetWorldSettings()->NotifyBeginPlay();
		}
	}

	~FQaTestWorld()
	{
		if (World)
		{
			GEngine->DestroyWorldContext(World);
			World->DestroyWorld(false);
		}
	}

	FQaTestWorld(const FQaTestWorld&) = delete;
	FQaTestWorld& operator=(const FQaTestWorld&) = delete;

	bool IsReady() const { return World && World->HasBegunPlay(); }

	template <class T>
	T* Spawn(const FVector& Location = FVector::ZeroVector, const FRotator& Rotation = FRotator::ZeroRotator)
	{
		return World->SpawnActor<T>(T::StaticClass(), Location, Rotation);
	}

	// T-071: spawns T with Init(T*) run BEFORE BeginPlay, so tunables the actor copies at BeginPlay (the pawn's flight model tunables) take effect.
	template <class T, class TInit>
	T* SpawnWith(TInit&& Init, const FVector& Location = FVector::ZeroVector, const FRotator& Rotation = FRotator::ZeroRotator)
	{
		const FTransform Xf(Rotation, Location);
		T* A = World->SpawnActorDeferred<T>(T::StaticClass(), Xf);
		if (A)
		{
			Init(A);
			A->FinishSpawning(Xf);
		}
		return A;
	}

	// Ticks the world in fixed 1/60 s frames for (about) Seconds of game time.
	void Tick(float Seconds)
	{
		constexpr float Dt = 1.f / 60.f;
		const int32 Frames = FMath::RoundToInt(Seconds / Dt);
		for (int32 i = 0; i < Frames; ++i)
		{
			// Actor tick functions skip a frame they already visited, so each manual world tick needs a new frame number.
			++GFrameCounter;
			World->Tick(LEVELTICK_All, Dt);
		}
	}
};
