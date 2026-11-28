#include "StyleDriveComponent.h"
#include "CrustBucketPawn.h"
#include "HeatComponent.h"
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

// ------------------------------------------------------------------------------------------------ meter

void UStyleDriveComponent::AddStyleCharge(float Amount)
{
	if (Amount > 0.f)
	{
		const float Before = Style;
		Style = FMath::Clamp(Style + Amount, 0.f, MaxStyle);
		StyleEarned += Style - Before;
	}
}

void UStyleDriveComponent::SetStyle(float Value)
{
	Style = FMath::Clamp(Value, 0.f, MaxStyle);
}

void UStyleDriveComponent::Charge(EStyleEvent Event, float Base)
{
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	if (bHasLastEvent && Now - LastEventTime <= ChainWindowSec)
	{
		++ChainLength;
	}
	else
	{
		ChainLength = 1;
	}
	bHasLastEvent = true;
	LastEventTime = Now;
	const float Amount = Base + ChainBonus * static_cast<float>(ChainLength - 1);
	AddStyleCharge(Amount);
	LastEvent = Event;
	LastEventCharge = Amount;
	SinceEvent = 0.f;
}

void UStyleDriveComponent::NotifyGateFlown()
{
	Charge(EStyleEvent::Gate, GateCharge);
}

// ------------------------------------------------------------------------------------------------ selection

bool UStyleDriveComponent::IsAbilityOwned(EStyleAbility Ability) const
{
	return bPrototypeUnlockAllAbilities || Ability == EStyleAbility::Blink;
}

bool UStyleDriveComponent::SelectAbility(EStyleAbility Ability)
{
	if (!IsAbilityOwned(Ability))
	{
		return false;
	}
	Selected = Ability;
	return true;
}

void UStyleDriveComponent::CycleSelection(int32 Direction)
{
	const int32 Step = Direction < 0 ? -1 : 1;
	int32 Index = static_cast<int32>(Selected);
	for (int32 i = 0; i < 3; ++i)
	{
		Index = (Index + Step + 3) % 3;
		if (IsAbilityOwned(static_cast<EStyleAbility>(Index)))
		{
			Selected = static_cast<EStyleAbility>(Index);
			return;
		}
	}
}

// ------------------------------------------------------------------------------------------------ abilities

bool UStyleDriveComponent::FireSelectedAbility()
{
	ACrustBucketPawn* Pawn = GetPawn();
	if (!Pawn || Pawn->IsBlownUp() || !IsStyleFull() || bActive || !IsAbilityOwned(Selected))
	{
		return false;
	}
	Style = 0.f;
	StartAbility(Selected);
	OnAbilityFired.Broadcast(Selected);
	return true;
}

void UStyleDriveComponent::StartAbility(EStyleAbility Ability)
{
	ACrustBucketPawn* Pawn = GetPawn();
	bActive = true;
	ActiveAbility = Ability;
	SinceFire = 0.f;
	Passing.Reset();   // nothing being passed counts across a jump
	switch (Ability)
	{
	case EStyleAbility::Blink:
		ActiveTotal = ActiveLeft = FMath::Max(BlinkInvulnSec, UE_KINDA_SMALL_NUMBER);
		DoBlink();
		break;
	case EStyleAbility::CrustShield:
		ActiveTotal = ActiveLeft = FMath::Max(CrustShieldSec, UE_KINDA_SMALL_NUMBER);
		break;
	default:
		ActiveTotal = FMath::Max(WarpJumpSec, UE_KINDA_SMALL_NUMBER);
		ActiveLeft = ActiveTotal;
		SteerLockLeft = WarpSteerLockSec;
		StartWarp();
		break;
	}
	// Every style ability opens the evade window (the tractor beam checks it when it fires).
	if (Pawn)
	{
		Pawn->OpenEvadeWindow();
	}
}

void UStyleDriveComponent::EndAbility()
{
	bActive = false;
	ActiveLeft = 0.f;
}

void UStyleDriveComponent::DoBlink()
{
	ACrustBucketPawn* Pawn = GetPawn();
	if (!Pawn)
	{
		return;
	}
	const FQuat Q = Pawn->GetFlightModel().GetOrientation();
	FVector2D Stick = Pawn->GetShipInput().Steer;
	if (Stick.ContainsNaN()) { Stick = FVector2D::ZeroVector; }
	// The stick at the moment of firing: right is pure sideways, up is straight up; no stick is the nose direction.
	FVector Dir = Q.GetForwardVector();
	if (Stick.Size() > 0.2)
	{
		Dir = (Q.GetRightVector() * Stick.X + Q.GetUpVector() * Stick.Y).GetSafeNormal();
	}
	BlinkFrom = Pawn->GetActorLocation();
	FVector To = BlinkFrom + Dir * BlinkDistanceCm;
	if (const ATunnelTrack* T = GetTrack())
	{
		To = T->ClampInside(To, Pawn->GetShipRadius());
	}
	Pawn->StyleMoveShip(To, Q, false);
}

void UStyleDriveComponent::StartWarp()
{
	ACrustBucketPawn* Pawn = GetPawn();
	if (!Pawn)
	{
		EndAbility();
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
		EndAbility();
	}
}

float UStyleDriveComponent::GetActiveProgress() const
{
	if (!bActive) { return 0.f; }
	if (ActiveAbility == EStyleAbility::Warp)
	{
		return FMath::Clamp(WarpElapsed / ActiveTotal, 0.f, 1.f);
	}
	return FMath::Clamp(1.f - ActiveLeft / ActiveTotal, 0.f, 1.f);
}

void UStyleDriveComponent::ResetForRetry()
{
	Style = 0.f;
	StyleEarned = 0.f;
	EndAbility();
	SteerLockLeft = 0.f;
	SinceFire = 1.0e6f;
	bHasLastEvent = false;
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
	Charge(EStyleEvent::PerfectDodge, PerfectDodgeCharge);
	++PerfectDodgeCount;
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
		UpdateSlowMo();
	}
}

void UStyleDriveComponent::UpdateSlowMo()
{
	UWorld* World = GetWorld();
	if (!bSlowActive || !World) { return; }
	const float Elapsed = static_cast<float>(World->GetRealTimeSeconds() - SlowStartReal);
	if (Elapsed >= SlowMoSec)
	{
		EndSlowMo();
		return;
	}
	const float EaseStart = SlowMoSec - FMath::Max(SlowMoEaseSec, 0.f);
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
	if (bActive && ActiveAbility != EStyleAbility::Warp)
	{
		ActiveLeft -= DeltaTime;
		if (ActiveLeft <= 0.f)
		{
			EndAbility();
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
	const bool bRolling = Pawn->GetFlightModel().IsBarrelRolling();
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
		if (Gap <= NearMissDistanceCm && bRolling) { State->bRolled = true; }
		if (Along < 0.f || Gap > NearMissDistanceCm)
		{
			const FPassState Done = *State;
			Passing.Remove(Key);
			Judged.Add(Key);
			if (!Done.bTouched && Done.MinGap <= NearMissDistanceCm)
			{
				Charge(Done.bRolled ? EStyleEvent::RollGap : EStyleEvent::NearMiss, Done.bRolled ? RollGapCharge : NearMissCharge);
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
