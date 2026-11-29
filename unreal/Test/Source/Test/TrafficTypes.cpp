#include "TrafficTypes.h"

FTrafficSpec FTrafficSpec::For(ETrafficType Type)
{
	FTrafficSpec S;
	auto Set = [&S](int32 Toughness, float Damage, ETrafficLaserRule Rule, bool bAvoid, bool bCivilian, float Radius)
	{
		S.Toughness = Toughness; S.HullDamage = Damage; S.LaserRule = Rule; S.bAvoidOnly = bAvoid; S.bCivilian = bCivilian; S.RadiusCm = Radius;
	};
	switch (Type)
	{
	case ETrafficType::SmallDebris:    Set(1, 10.f, ETrafficLaserRule::Free,       false, false, 150.f); break;
	case ETrafficType::Civilian:       Set(2, 20.f, ETrafficLaserRule::RaisesHeat, false, true,  350.f); break;
	case ETrafficType::MediumAsteroid: Set(4, 20.f, ETrafficLaserRule::Free,       false, false, 600.f); break;
	case ETrafficType::Cargo:          Set(4, 20.f, ETrafficLaserRule::RaisesHeat, false, true,  700.f); break;
	case ETrafficType::LargeAsteroid:  Set(0, 40.f, ETrafficLaserRule::Avoid,      true,  false, 1500.f); break;
	case ETrafficType::StarCruiser:    Set(0, 40.f, ETrafficLaserRule::Avoid,      true,  false, 1900.f); break;
	case ETrafficType::Enforcer:       Set(12, 40.f, ETrafficLaserRule::RaisesHeat, false, false, 1700.f); break;   // T-076: the Cruiser row; shootable and lockable now
	}
	switch (Type)
	{
	case ETrafficType::SmallDebris:    S.CollisionSpeedFraction = 0.75f; S.KillBoostRefill = 0.04f; break;
	case ETrafficType::MediumAsteroid: S.KillBoostRefill = 0.06f; break;
	case ETrafficType::Civilian:       S.KillBoostRefill = 0.08f; break;
	case ETrafficType::Cargo:          S.KillBoostRefill = 0.12f; break;
	case ETrafficType::Enforcer:       S.KillBoostRefill = 0.15f; break;
	default: break;
	}
	// Scrap a kill drops (spec round 7 section 1). The Enforcer row is the Cruiser; the saucer is 25 (AEnforcerShip::GetScrapValue).
	switch (Type)
	{
	case ETrafficType::SmallDebris:    S.ScrapValue = 1; break;
	case ETrafficType::MediumAsteroid: S.ScrapValue = 1; break;
	case ETrafficType::Civilian:       S.ScrapValue = 5; break;
	case ETrafficType::Cargo:          S.ScrapValue = 15; break;
	case ETrafficType::Enforcer:       S.ScrapValue = 60; break;
	default: break;
	}
	return S;
}
