#include "StyleDriveComponent.h"
#include "StarcrustAudio.h"
#include "CrustBucketPawn.h"
#include "EnforcerComponent.h"
#include "TunnelTrack.h"
#include "TrafficObject.h"
#include "EnforcerShip.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"

UStyleDriveComponent::UStyleDriveComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

ACrustBucketPawn* UStyleDriveComponent::GetPawn() const
{
	return Cast<ACrustBucketPawn>(GetOwner());
}

ATunnelTrack* UStyleDriveComponent::GetTrack()
{
	if (!Track.IsValid())
	{
		if (UWorld* World = GetWorld())
		{
			for (TActorIterator<ATunnelTrack> It(World); It; ++It)
			{
				Track = *It;
				break;
			}
		}
	}
	return Track.Get();
}

float UStyleDriveComponent::Now() const
{
	return GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
}

// ------------------------------------------------------------------------------------------------ meter

void UStyleDriveComponent::ApplyGain(float Amount)
{
	if (!(Amount > 0.f))
	{
		return;
	}
	StyleEarned += Amount;
	if (WarpCharges < MaxWarpCharges)
	{
		Style += Amount;
		if (Style >= MaxStyle)
		{
			// A full meter banks one Warp charge and starts over; the overflow is dropped.
			++WarpCharges;
			Style = 0.f;
		}
	}
	else
	{
		// A charge is banked (at the cap): the meter keeps filling but stops at full.
		Style = FMath::Min(Style + Amount, MaxStyle);
	}
}

void UStyleDriveComponent::AddStyleCharge(float Amount)
{
	ApplyGain(Amount);
}

void UStyleDriveComponent::SetStyle(float Value)
{
	Style = FMath::Clamp(Value, 0.f, FMath::Max(0.f, MaxStyle - 1.f));
}

int32 UStyleDriveComponent::GetChainCount() const
{
	return (bHasLastPerfect && Now() - LastPerfectTime <= StyleChainWindowSec) ? ChainLength : 0;
}

void UStyleDriveComponent::RegisterPerfectEvent(EStyleEvent Event, float Base)
{
	const int32 Steps = GetChainCount();
	const float Multiplier = FMath::Min(1.f + StyleChainStepBonus * static_cast<float>(Steps), StyleChainMaxMultiplier);
	const float Amount = Base * Multiplier;
	ChainLength = Steps + 1;
	bHasLastPerfect = true;
	LastPerfectTime = Now();
	LastEvent = Event;
	LastEventCharge = Amount;
	SinceEvent = 0.f;
	ApplyGain(Amount);
}

void UStyleDriveComponent::NotifyCollision()
{
	Style = FMath::Max(0.f, Style - CollisionStylePenalty);
	// The chain is broken.
	bHasLastPerfect = false;
	ChainLength = 0;
}

// ------------------------------------------------------------------------------------------------ the Warp

bool UStyleDriveComponent::FireWarp()
{
	ACrustBucketPawn* Pawn = GetPawn();
	if (!Pawn || Pawn->IsBlownUp() || WarpCharges <= 0 || bActive)
	{
		return false;
	}
	--WarpCharges;
	bActive = true;
	SinceFire = 0.f;
	Passing.Reset();   // nothing being passed counts across a jump
	ActiveTotal = FMath::Max(WarpJumpSec, UE_KINDA_SMALL_NUMBER);
	SteerLockLeft = WarpSteerLockSec;
	StartWarp();
	// A Warp breaks a tractor lockdown (and the beam immunity starts).
	if (Pawn->EnforcerComp) { Pawn->EnforcerComp->BreakLockdown(); }
	OnWarpFired.Broadcast();
	FStarcrustAudio::PlaySfx(FName(TEXT("SFX_WARP_FIRE")));
	return true;
}

void UStyleDriveComponent::EndWarp()
{
	bActive = false;
}

void UStyleDriveComponent::StartWarp()
{
	ACrustBucketPawn* Pawn = GetPawn();
	if (!Pawn)
	{
		EndWarp();
		return;
	}
	WarpElapsed = 0.f;
	WarpStartLocation = Pawn->GetActorLocation();
	WarpStartOrientation = Pawn->GetFlightModel().GetOrientation();
	WarpForward = WarpStartOrientation.GetForwardVector();
	if (const ATunnelTrack* T = GetTrack())
	{
		WarpStartDist = T->GetClosestDistanceAlongTunnel(WarpStartLocation);
		const FTunnelFrame F = T->GetTunnelFrameAt(WarpStartDist);
		const FVector Rel = WarpStartLocation - F.Center;
		WarpOffset = FVector2D(FVector::DotProduct(Rel, F.Right), FVector::DotProduct(Rel, F.Up));
		WarpTravel = FMath::Clamp(WarpDistanceCm, 0.f, FMath::Max(0.f, T->GetLengthCm() - WarpStartDist));
	}
	else
	{
		WarpTravel = WarpDistanceCm;
	}
}

void UStyleDriveComponent::AdvanceWarp(float DeltaSeconds)
{
	ACrustBucketPawn* Pawn = GetPawn();
	if (!Pawn || !IsWarpJumping())
	{
		return;
	}
	WarpElapsed += DeltaSeconds;
	const float T = FMath::Clamp(WarpElapsed / ActiveTotal, 0.f, 1.f);
	const float E = T * T * (3.f - 2.f * T);
	FVector Location;
	FQuat Orientation = WarpStartOrientation;
	if (const ATunnelTrack* Tunnel = GetTrack())
	{
		const float Dist = WarpStartDist + WarpTravel * E;
		const FTunnelFrame F = Tunnel->GetTunnelFrameAt(Dist);
		Location = Tunnel->ClampInside(F.Center + F.Right * WarpOffset.X + F.Up * WarpOffset.Y, Pawn->GetShipRadius());
		const FQuat Target = FRotationMatrix::MakeFromXZ(F.Forward, F.Up).ToQuat();
		Orientation = FQuat::Slerp(WarpStartOrientation, Target, E);
	}
	else
	{
		Location = WarpStartLocation + WarpForward * (WarpTravel * E);
	}
	Pawn->StyleMoveShip(Location, Orientation, true);
	if (T >= 1.f)
	{
		EndWarp();
	}
}

float UStyleDriveComponent::GetActiveProgress() const
{
	if (!bActive) { return 0.f; }
	return FMath::Clamp(WarpElapsed / ActiveTotal, 0.f, 1.f);
}

void UStyleDriveComponent::ResetForRetry()
{
	Style = 0.f;
	StyleEarned = 0.f;
	WarpCharges = 0;
	EndWarp();
	SteerLockLeft = 0.f;
	SinceFire = 1.0e6f;
	bHasLastPerfect = false;
	ChainLength = 0;
	LastEvent = EStyleEvent::None;
	LastEventCharge = 0.f;
	SinceEvent = 1.0e6f;
	Passing.Reset();
	Judged.Reset();
	PerfectDodgeCount = 0;
	bHadDodge = false;
	BurstLeft = 0.f;
	Predictions.Reset();
	bManeuverSynced = false;
	EndSlowMo();
}

// ------------------------------------------------------------------------------------------------ perfect dodge

float UStyleDriveComponent::GetSecondsSincePerfectDodge() const
{
	const UWorld* World = GetWorld();
	if (!bHadDodge || !World) { return 1.0e6f; }
	return static_cast<float>(World->GetRealTimeSeconds() - LastDodgeReal);
}

float UStyleDriveComponent::GetPerfectDodgeCooldownLeftSec() const
{
	const UWorld* World = GetWorld();
	if (!bHadDodge || !World) { return 0.f; }
	return FMath::Max(0.f, PerfectDodgeCooldownSec - static_cast<float>(World->GetRealTimeSeconds() - LastDodgeReal));
}

void UStyleDriveComponent::StartPerfectDodge()
{
	ACrustBucketPawn* Pawn = GetPawn();
	UWorld* World = GetWorld();
	RegisterPerfectEvent(EStyleEvent::PerfectDodge, PerfectDodgeCharge);
	++PerfectDodgeCount;
	FStarcrustAudio::PlaySfx(FName(TEXT("SFX_PERFECT_DODGE")));
	bHadDodge = true;
	LastDodgeReal = World ? World->GetRealTimeSeconds() : 0.0;
	BurstLeft = PerfectDodgeSpeedSec;
	if (Pawn)
	{
		Pawn->StartSpeedBurst();
	}
	if (World && Pawn && Pawn->bSlowMoEnabled)
	{
		bSlowActive = true;
		SlowStartReal = LastDodgeReal;
		SlowTotalSec = SlowMoSec;
		UpdateSlowMo();
	}
}

void UStyleDriveComponent::StartPerfectParry()
{
	ACrustBucketPawn* Pawn = GetPawn();
	UWorld* World = GetWorld();
	RegisterPerfectEvent(EStyleEvent::PerfectParry, PerfectParryCharge);
	if (World && Pawn && Pawn->bSlowMoEnabled)
	{
		bSlowActive = true;
		SlowStartReal = World->GetRealTimeSeconds();
		SlowTotalSec = ParrySlowMoSec + FMath::Max(SlowMoEaseSec, 0.f);
		UpdateSlowMo();
	}
}

void UStyleDriveComponent::UpdateSlowMo()
{
	UWorld* World = GetWorld();
	if (!bSlowActive || !World) { return; }
	const float Elapsed = static_cast<float>(World->GetRealTimeSeconds() - SlowStartReal);
	if (Elapsed >= SlowTotalSec)
	{
		EndSlowMo();
		return;
	}
	const float EaseStart = SlowTotalSec - FMath::Max(SlowMoEaseSec, 0.f);
	float Scale = SlowMoScale;
	if (SlowMoEaseSec > UE_KINDA_SMALL_NUMBER && Elapsed > EaseStart)
	{
		Scale = FMath::Lerp(SlowMoScale, 1.f, FMath::Clamp((Elapsed - EaseStart) / SlowMoEaseSec, 0.f, 1.f));
	}
	UGameplayStatics::SetGlobalTimeDilation(World, Scale);
}

void UStyleDriveComponent::EndSlowMo()
{
	if (UWorld* World = GetWorld())
	{
		if (bSlowActive || !FMath::IsNearlyEqual(UGameplayStatics::GetGlobalTimeDilation(World), 1.f, 0.00001f))
		{
			UGameplayStatics::SetGlobalTimeDilation(World, 1.f);
		}
	}
	bSlowActive = false;
}

void UStyleDriveComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// Level change, destroy or quit: never leave the world slowed.
	EndSlowMo();
	Super::EndPlay(EndPlayReason);
}

// ------------------------------------------------------------------------------------------------ tick and near misses

void UStyleDriveComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	SinceFire += DeltaTime;
	SinceEvent += DeltaTime;
	SteerLockLeft = FMath::Max(0.f, SteerLockLeft - DeltaTime);
	BurstLeft = FMath::Max(0.f, BurstLeft - DeltaTime);
	if (bSlowActive)
	{
		// The run ended (fail or delivery) or the ship is wrecked: bullet time ends with it.
		const ATunnelTrack* T = GetTrack();
		const ACrustBucketPawn* P = GetPawn();
		if ((T && T->GetRunOutcome().bFinished) || (P && P->IsBlownUp()))
		{
			EndSlowMo();
		}
		else
		{
			UpdateSlowMo();
		}
	}
	TickNearMisses();
}

void UStyleDriveComponent::TickNearMisses()
{
	const ACrustBucketPawn* Pawn = GetPawn();
	UWorld* World = GetWorld();
	if (!Pawn || !World || Pawn->IsBlownUp() || IsWarpJumping())
	{
		return;
	}
	for (auto It = Judged.CreateIterator(); It; ++It)
	{
		if (!It->IsValid()) { It.RemoveCurrent(); }
	}
	for (auto It = Passing.CreateIterator(); It; ++It)
	{
		if (!It.Key().IsValid() || It.Key()->IsDestroyed()) { It.RemoveCurrent(); }
	}

	const FVector ShipLoc = Pawn->GetActorLocation();
	const FVector Fwd = Pawn->GetFlightModel().GetForward();
	const float ShipRadius = Pawn->GetShipRadius();
	// A roll or thrust that STARTS this tick arms every object that was predicted on the last tick (UpdatePredictions).
	const FShipFlightModel& Flight = Pawn->GetFlightModel();
	bool bManeuverStart = false;
	if (bManeuverSynced)
	{
		bManeuverStart = Flight.GetBarrelRollCount() > LastRollCount || (Flight.IsThrusterHeld() && !bLastThrustHeld);
	}
	LastRollCount = Flight.GetBarrelRollCount();
	bLastThrustHeld = Flight.IsThrusterHeld();
	bManeuverSynced = true;
	UpdatePredictions(Pawn, bManeuverStart);
	for (TActorIterator<ATrafficObject> It(World); It; ++It)
	{
		ATrafficObject* O = *It;
		if (!IsValid(O) || O->IsDestroyed() || O->IsA<AEnforcerShip>())
		{
			continue;
		}
		const TWeakObjectPtr<ATrafficObject> Key(O);
		if (Judged.Contains(Key))
		{
			continue;
		}
		const FVector ToObj = O->GetActorLocation() - ShipLoc;
		const float Along = static_cast<float>(FVector::DotProduct(ToObj, Fwd));
		const float Gap = static_cast<float>(ToObj.Size()) - ShipRadius - O->GetCollisionRadius();
		// A perfect dodge: armed by a roll or thrust between the prediction and the contact, never touched, now behind the ship. The gap at the pass does not matter.
		if (const FPredState* Pred = Predictions.Find(Key))
		{
			if (Pred->bArmed && !Pred->bTouched && Along < 0.f && GetPerfectDodgeCooldownLeftSec() <= 0.f)
			{
				Passing.Remove(Key);
				Judged.Add(Key);
				StartPerfectDodge();
				continue;
			}
		}
		FPassState* State = Passing.Find(Key);
		if (!State)
		{
			if (Gap > NearMissDistanceCm) { continue; }
			if (Along < 0.f)
			{
				// First seen already behind the ship (jumped over, or spawned there): not a pass.
				Judged.Add(Key);
				continue;
			}
			State = &Passing.Add(Key);
		}
		State->MinGap = FMath::Min(State->MinGap, Gap);
		if (Gap <= 0.f) { State->bTouched = true; }
		if (Along < 0.f || Gap > NearMissDistanceCm)
		{
			const FPassState Done = *State;
			Passing.Remove(Key);
			Judged.Add(Key);
			if (!Done.bTouched && Done.MinGap <= NearMissDistanceCm)
			{
				// A near miss is a flat gain: no chain step, and it neither refreshes nor breaks the chain.
				LastEvent = EStyleEvent::NearMiss;
				LastEventCharge = NearMissCharge;
				SinceEvent = 0.f;
				ApplyGain(NearMissCharge);
			}
		}
	}
}

// ------------------------------------------------------------------------------------------------ collision prediction

namespace
{
	/** The first time in 0..Lookahead the two spheres touch, with R the object relative to the ship and V its relative velocity. -1 when they do not (or already overlap). */
	float PredictContact(const FVector& R, const FVector& V, float Reach, float Lookahead)
	{
		const double R2 = R.SizeSquared();
		const double S2 = static_cast<double>(Reach) * Reach;
		if (R2 <= S2) { return -1.f; }
		const double A = V.SizeSquared();
		if (A < 1.0e-6) { return -1.f; }
		const double B = FVector::DotProduct(R, V);
		if (B >= 0.0) { return -1.f; }
		const double Disc = B * B - A * (R2 - S2);
		if (Disc < 0.0) { return -1.f; }
		const double T = (-B - FMath::Sqrt(Disc)) / A;
		return (T >= 0.0 && T <= Lookahead) ? static_cast<float>(FMath::Max(T, 1.0e-4)) : -1.f;
	}
}

void UStyleDriveComponent::UpdatePredictions(const ACrustBucketPawn* Pawn, bool bManeuverStart)
{
	UWorld* World = GetWorld();
	if (!Pawn || !World) { return; }
	for (auto It = Predictions.CreateIterator(); It; ++It)
	{
		if (!It.Key().IsValid() || It.Key()->IsDestroyed()) { It.RemoveCurrent(); }
	}
	const ATunnelTrack* Tunnel = GetTrack();
	const FVector ShipLoc = Pawn->GetActorLocation();
	const FVector ShipVel = Pawn->GetFlightModel().GetVelocity();
	const float ShipRadius = Pawn->GetShipRadius();
	for (TActorIterator<ATrafficObject> It(World); It; ++It)
	{
		ATrafficObject* O = *It;
		if (!IsValid(O) || O->IsDestroyed()) { continue; }
		FPredState& P = Predictions.FindOrAdd(TWeakObjectPtr<ATrafficObject>(O));
		const FVector R = O->GetActorLocation() - ShipLoc;
		const float Reach = ShipRadius + O->GetCollisionRadius();
		if (R.Size() <= Reach) { P.bTouched = true; }
		// What was predicted on the last tick is what a roll or thrust that starts now reacts to.
		if (bManeuverStart && P.bPredicted && !P.bTouched) { P.bArmed = true; }
		// The object's own velocity: its lane speed along the tunnel (negative = oncoming).
		FVector ObjVel = FVector::ZeroVector;
		if (Tunnel && !FMath::IsNearlyZero(O->GetLaneSpeed()))
		{
			ObjVel = Tunnel->GetTunnelFrameAt(O->GetDistanceAlongTunnel()).Forward * static_cast<double>(O->GetLaneSpeed());
		}
		const float T = PredictContact(R, ObjVel - ShipVel, Reach, PerfectDodgeLookaheadSec);
		P.bPredicted = T > 0.f;
		P.ContactSec = T;
	}
}

bool UStyleDriveComponent::IsThreatPredicted(const ATrafficObject* O) const
{
	const FPredState* P = O ? Predictions.Find(TWeakObjectPtr<ATrafficObject>(const_cast<ATrafficObject*>(O))) : nullptr;
	return P && P->bPredicted;
}

ATrafficObject* UStyleDriveComponent::GetPredictedThreat() const
{
	ATrafficObject* Best = nullptr;
	float BestT = 1.0e9f;
	for (const TPair<TWeakObjectPtr<ATrafficObject>, FPredState>& Pair : Predictions)
	{
		if (Pair.Value.bPredicted && Pair.Key.IsValid() && Pair.Value.ContactSec < BestT)
		{
			BestT = Pair.Value.ContactSec;
			Best = Pair.Key.Get();
		}
	}
	return Best;
}

float UStyleDriveComponent::GetPredictedContactSec() const
{
	const ATrafficObject* O = GetPredictedThreat();
	const FPredState* P = O ? Predictions.Find(TWeakObjectPtr<ATrafficObject>(const_cast<ATrafficObject*>(O))) : nullptr;
	return P ? P->ContactSec : -1.f;
}
