// Aim distance for the crosshair and the balance autopilot used by the headless run simulations (T-061).
#include "CrustBucketPawn.h"
#include "TunnelTrack.h"
#include "TrafficObject.h"
#include "BoostGate.h"
#include "StyleDriveComponent.h"
#include "HeatComponent.h"
#include "EngineUtils.h"
#include "Engine/Engine.h"
#include "Kismet/KismetSystemLibrary.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"

float ACrustBucketPawn::GetAimDistanceCm(bool* bOutOnTarget) const
{
	if (bOutOnTarget) { *bOutOnTarget = false; }
	UWorld* World = GetWorld();
	if (!World) { return AimFarDistanceCm; }
	const FVector Origin = GetActorLocation();
	const FVector Dir = GetAimDirection();
	float HitDist = LaserRangeCm;
	bool bFound = false;
	for (TActorIterator<ATrafficObject> It(World); It; ++It)
	{
		const ATrafficObject* O = *It;
		if (!IsValid(O) || O->IsDestroyed()) { continue; }
		const FVector ToC = O->GetActorLocation() - Origin;
		const double R = O->GetCollisionRadius();
		const double Along = FVector::DotProduct(ToC, Dir);
		const double PerpSq = ToC.SizeSquared() - Along * Along;
		if (PerpSq > R * R || Along + R < 0.0) { continue; }
		const float Entry = static_cast<float>(FMath::Max(0.0, Along - FMath::Sqrt(R * R - PerpSq)));
		if (Entry > LaserRangeCm || Entry >= HitDist) { continue; }
		HitDist = Entry;
		bFound = true;
	}
	if (bFound)
	{
		if (bOutOnTarget) { *bOutOnTarget = true; }
		return FMath::Max(HitDist, 800.f);
	}
	return AimFarDistanceCm;
}

void ACrustBucketPawn::CbAuto(int32 Mode, int32 Flags)
{
	AutoMode = FMath::Clamp(Mode, 0, 3);
	AutoFlags = Flags;
	AutoTime = 0.f;
	AutoNextLogCm = 0.f;
	AutoOffset = FVector2D::ZeroVector;
	AutoMaxWallFrac = 0.f;
	AutoMaxWallD = 0.f;
	if (AutoMode == 0)
	{
		Input = FShipInput();
	}
	else if (StyleDrive)
	{
		StyleDrive->SelectAbility(EStyleAbility::CrustShield);
	}
}

void ACrustBucketPawn::CbShotAt(float Meters)
{
	AutoShotAtCm.Add(Meters * 100.f);
}

void ACrustBucketPawn::TickAutopilot(float DeltaSeconds)
{
	UWorld* World = GetWorld();
	ATunnelTrack* Track = nullptr;
	for (TActorIterator<ATunnelTrack> It(World); It; ++It) { Track = *It; break; }
	if (!Track) { AutoMode = 0; return; }
	AutoTime += DeltaSeconds;
	const FVector Pos = GetActorLocation();
	const float D = Track->GetClosestDistanceAlongTunnel(Pos);

	for (int32 i = AutoShotAtCm.Num() - 1; i >= 0; --i)
	{
		if (D >= AutoShotAtCm[i]) { AutoShotAtCm.RemoveAt(i); UKismetSystemLibrary::ExecuteConsoleCommand(World, TEXT("HighResShot 1920x1080"), GetWorld()->GetFirstPlayerController()); }
	}
	const FTunnelRunOutcome& Out = Track->GetRunOutcome();
	if (Out.bFinished)
	{
		if (AutoFlags & 128)
		{
			AutoCardTime += DeltaSeconds;
			if (AutoCardTime > 1.5f && !AutoCardShot) { AutoCardShot = true; UKismetSystemLibrary::ExecuteConsoleCommand(World, TEXT("HighResShot 1920x1080"), GetWorld()->GetFirstPlayerController()); }
			if (AutoCardTime < 3.f) { return; }
		}
		UE_LOG(LogTemp, Display, TEXT("T061SIM result mode=%d flags=%d delivered=%d fail=%d stars=%d score=%.1f time=%.1f left=%.2f style=%.1f hull=%.1f heatpeak=%.1f civ=%d scoreTime=%.1f scoreStyle=%.1f scoreHull=%.1f scoreHeat=%.1f scoreCiv=%.1f maxWall=%.3f at=%.0f"),
			AutoMode, AutoFlags, Out.bDelivered ? 1 : 0, static_cast<int32>(Out.FailReason), Out.Stars, Out.Score, AutoTime, Out.SecondsRemaining, Out.StyleEarned, Out.HullLeft,
			Out.HeatPeak, Out.CiviliansHit, Out.ScoreTime, Out.ScoreStyle, Out.ScoreHull, Out.ScoreHeat, Out.ScoreCivilians, AutoMaxWallFrac, AutoMaxWallD);
		const int32 Flags = AutoFlags;
		AutoMode = 0;
		Input = FShipInput();
		if (Flags & 16)
		{
#if WITH_EDITOR
			GEngine->Exec(World, TEXT("QUIT_EDITOR"));
#else
			GEngine->Exec(World, TEXT("quit"));
#endif
		}
		return;
	}
	if (Hull < AutoLastHull - 0.01f)
	{
		const ATrafficObject* Near = nullptr;
		float NearD = 1.0e9f;
		for (TActorIterator<ATrafficObject> It(World); It; ++It)
		{
			const float Dist = static_cast<float>(FVector::Dist(It->GetActorLocation(), Pos));
			if (IsValid(*It) && Dist < NearD) { NearD = Dist; Near = *It; }
		}
		UE_LOG(LogTemp, Display, TEXT("T061SIM hit d=%.0f t=%.2f hull=%.0f->%.0f offset=(%.0f,%.0f) nearest type=%d lane=%d dist=%.0f speed=%.0f"), D, AutoTime, AutoLastHull, Hull, AutoOffset.X, AutoOffset.Y,
			Near ? static_cast<int32>(Near->GetTrafficType()) : -1, Near ? static_cast<int32>(Near->GetLane()) : -1, NearD, Flight.GetSpeed());
	}
	AutoLastHull = Hull;
	{
		const FTunnelFrame WF = Track->GetTunnelFrameAt(D);
		const float Frac = static_cast<float>(FVector::Dist(Pos, WF.Center)) / FMath::Max(1.f, Track->GetRadiusAt(D));
		if (Frac > AutoMaxWallFrac) { AutoMaxWallFrac = Frac; AutoMaxWallD = D; }
	}
	if (D >= AutoNextLogCm)
	{
		UE_LOG(LogTemp, Display, TEXT("T061SIM at d=%.0f t=%.2f speed=%.0f hull=%.0f style=%.0f heat=%.1f"), D, AutoTime, Flight.GetSpeed(), Hull,
			StyleDrive ? StyleDrive->GetStyleEarned() : 0.f, HeatComp ? HeatComp->GetHeat() : 0.f);
		AutoNextLogCm = D + 5000.f;
	}

	// Pick the line to fly: the centre line, or the cheapest of a grid of lines around traffic (and toward the next boost gate).
	if (AutoMode >= 2)
	{
		const float Speed = FMath::Max(Flight.GetSpeed(), 6000.f);
		const float Lane = Track->LaneOffsetCm;
		float BestCost = 1.0e12f;
		FVector2D Best = AutoOffset;
		TArray<FVector2D> Cands;
		for (int32 ix = -4; ix <= 4; ++ix) { for (int32 iy = -4; iy <= 4; ++iy) { Cands.Add(FVector2D(ix * Lane * 0.25f, iy * Lane * 0.25f)); } }
		if (AutoMode >= 3)
		{
			// Hunt the nearest uncollected gate ahead.
			float BestGateD = 1.0e12f;
			bool bGate = false;
			FVector2D GateOff = FVector2D::ZeroVector;
			for (ABoostGate* G : Track->GetSpawnedGates())
			{
				if (!IsValid(G) || G->IsCollected()) { continue; }
				const float Gd = G->GetDistanceAlongTunnel();
				if (Gd < D + 3000.f || Gd > D + 50000.f || Gd >= BestGateD) { continue; }
				const FTunnelFrame GF = Track->GetTunnelFrameAt(Gd);
				const FVector Rel = G->GetActorLocation() - GF.Center;
				BestGateD = Gd;
				GateOff = FVector2D(FVector::DotProduct(Rel, GF.Right), FVector::DotProduct(Rel, GF.Up));
				bGate = true;
			}
			if (bGate) { Cands.Add(GateOff); }
		}
		for (const FVector2D& C : Cands)
		{
			if (C.Size() > Track->GetRadiusAt(D + 16000.f) - 900.f) { continue; }
			if (D > Track->GetLengthCm() - 22000.f && !C.IsNearlyZero()) { continue; }   // the last stretch: straight at the drop ring
			float Cost = static_cast<float>((C - AutoOffset).Size()) * 0.0006f + static_cast<float>(C.Size()) * 0.0012f;
			for (TActorIterator<ATrafficObject> It(World); It; ++It)
			{
				const ATrafficObject* O = *It;
				if (!IsValid(O) || O->IsDestroyed()) { continue; }
				const float Od = O->GetDistanceAlongTunnel();
				if (Od < D - 400.f || Od > D + 48000.f) { continue; }
				// Where the object will be when the ship gets there.
				const float Ov = O->GetLaneSpeed();
				const float Closing = Speed - Ov;
				const float T = Closing > 200.f ? FMath::Max(0.f, (Od - D) / Closing) : 0.f;
				const float AtD = Od + Ov * T;
				const FTunnelFrame OF = Track->GetTunnelFrameAt(AtD);
				const FVector Rel = O->GetActorLocation() - OF.Center;
				const FVector2D OOff(FVector::DotProduct(Rel, OF.Right), FVector::DotProduct(Rel, OF.Up));
				const float Gap = static_cast<float>((OOff - C).Size()) - O->GetCollisionRadius() - 200.f - 0.5f * O->GetDriftAmplitudeCm();
				const bool bShootable = (AutoFlags & 6) && !O->IsIndestructible() && (!(AutoFlags & 4) || O->GetLaserRule() == ETrafficLaserRule::Free);
				const float Urgency = 1.f + 16000.f / FMath::Max(2000.f, AtD - D);
				// Soft clearance cost: nothing past 600 cm of clearance, rising steeply as the gap closes (a shootable object is worth less to avoid).
				const float Close = FMath::Clamp((600.f - Gap) / 600.f, 0.f, 1.f);
				Cost += Close * Close * (bShootable ? 30.f : 600.f) * Urgency;
				if (Gap > 100.f && Gap < 350.f) { Cost -= 1.f; }   // a near miss is worth a little
			}
			if (Cost < BestCost) { BestCost = Cost; Best = C; }
		}
		AutoOffset = Best;
	}

	const float Look = 5000.f + Flight.GetSpeed() * 0.35f;
	const FTunnelFrame TF = Track->GetTunnelFrameAt(D + Look);
	const FVector Target = TF.Center + TF.Right * AutoOffset.X + TF.Up * AutoOffset.Y;
	const FVector Local = GetActorQuat().UnrotateVector(Target - Pos);
	const float Yaw = FMath::Atan2(static_cast<float>(Local.Y), static_cast<float>(Local.X));
	const float Pitch = FMath::Atan2(static_cast<float>(Local.Z), FMath::Sqrt(static_cast<float>(Local.X * Local.X + Local.Y * Local.Y)));
	FShipInput In;
	In.Steer = FVector2D(FMath::Clamp(Yaw / 0.3f, -1.f, 1.f), FMath::Clamp(Pitch / 0.3f, -1.f, 1.f));
	if (AutoFlags & 1)
	{
		const EBoostState BS = Flight.GetBoostState();   // keep holding boost while it drains (T-077: the old Ready-only test let go after one frame)
		In.bBoost = (BS == EBoostState::Draining && Flight.GetBoostMeter() > 0.02f) || (BS == EBoostState::Ready && !Flight.IsExtraCrispy() && Flight.GetBoostMeter() > 0.3f);
	}
	if (AutoFlags & 6)
	{
		bool bOn = false;
		const float Aim = GetAimDistanceCm(&bOn);
		In.bLaser = bOn && Aim < 24000.f;
		if (In.bLaser && (AutoFlags & 4))
		{
			// Only free targets: find what the bolt would hit.
			In.bLaser = false;
			for (TActorIterator<ATrafficObject> It(World); It; ++It)
			{
				const ATrafficObject* O = *It;
				if (!IsValid(O) || O->IsDestroyed()) { continue; }
				const FVector ToC = O->GetActorLocation() - Pos;
				const double Along = FVector::DotProduct(ToC, Flight.GetForward());
				const double PerpSq = ToC.SizeSquared() - Along * Along;
				const double R = O->GetCollisionRadius();
				if (Along > 0.0 && PerpSq < R * R && Along - R < Aim + 50.f)
				{
					In.bLaser = O->GetLaserRule() == ETrafficLaserRule::Free;
					break;
				}
			}
		}
	}
	if ((AutoFlags & 32) && HeatComp)
	{
		// Times a barrel roll for the tractor beam: the evade window opens with the roll and lasts EvadeWindowSec, so the roll goes in a third of the window before the beam fires.
		if (HeatComp->IsBeamCharging())
		{
			const float Left = HeatComp->GetBeamChargeRemainingSec();
			if (!AutoRolledThisCharge && Left > 0.f && Left <= EvadeWindowSec * 0.6f)
			{
				AutoRolledThisCharge = true;
				In.bThruster = true;
				In.Steer = FVector2D(1.0, 0.0);
				UE_LOG(LogTemp, Display, TEXT("T061SIM beam countdown: rolling with %.2f s left (evade window %.2f s)"), Left, EvadeWindowSec);
			}
		}
		else { AutoRolledThisCharge = false; }
	}
	if ((AutoFlags & 8) && StyleDrive && StyleDrive->IsStyleFull() && !StyleDrive->IsAbilityActive())
	{
		StyleDrive->FireSelectedAbility();
	}
	Input = In;
}
