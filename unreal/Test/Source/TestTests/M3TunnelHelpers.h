// T-101 (code task T-102): API contract for the M3 vertical slice content: the two new tunnels, the tunnel registry (route map data) and the per-launch customer.
// Spec: design/design_doc.md "Tunnel briefs (M3)", "Level design rules", "Progression" (unlocks, customers by tunnel), "Payout and driver rating (M3)", "Screens and flow (M3)".
// Written before the code exists: M3TunnelRegistryTests.cpp does not compile until the Programmer adds the API below. Names are QA's: match them, or tell QA in a task note (never weaken a check).
// M3TunnelMapTests.cpp (the two maps) compiles today and just fails until the maps exist.
// Where an older test contradicts this file, THIS FILE WINS (QA already changed the two Cheapskate tests from 20 to 10 percent, see CHANGED BEHAVIOUR).
//
// ===================================================== MAPS (the Programmer builds them like T2_TunnelGreybox: Scripts/build_*.py, place encounters, set thresholds)
//
//   /Game/Maps/M3_SauceNebulaBypass      one ATunnelTrack (Difficulty = Medium, CustomerType = None, bPickCustomerFromRoster = true), one drop ring, one PlayerStart, 3 AEnforcerEncounter
//   /Game/Maps/M3_PepperoniRingsLoop     the same with Difficulty = Hard and 4 AEnforcerEncounter
//   /Game/Maps/T2_TunnelGreybox          the Cheddar Reach Run, kept as built: Easy, CustomerType = None, bPickCustomerFromRoster = false (the default), 4 encounters; only the star thresholds are retuned.
//   The tests check (see M3MapChecks.h for the exact ranges, all the brief's number with a tolerance):
//     length / par:      Sauce par 64..72 s (brief 68 s, 7.5 km), Rings par 78..88 s (brief 83 s, 9.1 km), par = length / 11000, timer = par + 15
//     width:             radius 5000..7500 everywhere, narrowest <= 5200 (100 m), widest >= 7000 (about 150 m), no kink over 10 degrees per 10 m
//     shape:             Sauce: >= 4 heading runs of >= 25 degrees, >= 270 degrees of total turning, >= 2 falling runs (dips) of >= 8 m. Rings: total turning 720..1300 degrees (about 2.5 coils),
//                        the centre line drops >= 15 m between 38 and 52 percent (the ring-plane dive), pinches (<= 5200 radius) within 3 percent of 30 and 62 percent
//     lanes:             TrafficPlacements use all 5 lanes; at least one lane has no avoid-only object (LargeAsteroid, StarCruiser, Enforcer) anywhere; avoid-only objects within 100 m cover <= 3 lanes
//     clear stretches:   no traffic placed OR met (where the player catches a moving ship, see MeetingCm) before GetSafeStartLengthCm (5 s); no avoid-only before 10 s (110000 cm);
//                        no traffic in the last 150 m (placed or met); no Enforcer-type traffic and no PatrolPlacements (Enforcers come only from encounters)
//     density:           placements per 100 m (placement distance): Sauce 2.5..3.5 overall, opening 0.8..2.5, middle 2.7..4.3, finale 2.3..3.7. Rings 3.8..5.2 overall, opening 1.8..3.4, middle 4.2..5.8, finale 3.3..4.8
//     mix:               Sauce: 170..230 destructible, 8..12 star cruisers, 4..6 large asteroids. Rings: 330..430 destructible, 5..7 star cruisers, 10..12 large asteroids (the ring boulders)
//                        (destructible = every type that is not avoid-only). Both: civilians, cargo, small debris and medium asteroids all present.
//     Sauce extras:      alleys: within 5 percent of 20, 45 and 70 percent there are >= 2 star cruisers or >= 3 civilians; exactly one star cruiser before 20 percent, met at 12..20 percent and after 10 s
//     Rings extras:      ring crossing, met between 42 and 50 percent: >= 15 medium asteroids, in >= 4 lanes, with >= 1 lane free of medium and large asteroids and cruisers
//     gate chains:       a chain = gates whose neighbours are <= 600 m apart, 4 or more of them. Sauce: exactly 3 chains of 5, 5, 6 gates starting at 12 / 40 / 68 percent (+-4); Rings: exactly 5 chains of
//                        5, 6, 6, 5, 4 gates starting at 10 / 28 / 50 / 68 / 88 percent (+-4), 26 gates in all and no loose gates. Sauce may also have up to 6 loose gates (the finale's floating off-lane gates)
//                        that stand > 600 m from any chain gate or sit in groups of fewer than 4. Spacing inside a chain 300..550 m, each gate >= 12 m (1200 cm) from the previous one across the tube (lane or height offset).
//                        Gates sit in >= 4 lanes. A chain every 30 s: the stretch before the first chain, between chains (end to start) and after the last is <= 30 s at cruise; Rings chains also start <= 22 s apart.
//     encounters:        Sauce 22 % Stakeout 2 saucers | 50 % OnRamp 3 saucers | 78 % Station 2 saucers + 1 cruiser (positions +-3 percent, triggers >= 25 percent of the length apart).
//                        Rings 15 % Stakeout 3 | 37 % Station 4 + 1 cruiser | 59 % Roadblock 3 saucers + 2 cruisers | 81 % OnRamp 3 + 1 (>= 20 percent apart).
//                        None before 10 s, none past Length - 150 m; a roadblock's ships (DistanceCm + RoadblockAheadCm) also end before Length - 150 m. Sides are not tested.
//     stars + fare:      StarThresholds has 4 positive, strictly ascending values, the top one in 200..1000 (calibrated with the autopilot, not a placeholder); the map's ScoreTuning keeps
//                        CheapskateThresholdScale 1.1. Difficulty Medium (fare 70) and Hard (fare 110).
//
// ===================================================== CODE API (module Test, all TEST_API)
//
// ---- 1. CHANGED BEHAVIOUR: FRunScoreTuning::CheapskateThresholdScale = 1.1f (was 1.2f). The Design Doc says 10 percent harder ("435 becomes about 480"). Two old tests were changed to match.
//
// ---- 2. NEW TunnelRegistry.h   (the Route map's data: three tunnels and the Coming Soon card)
//   struct FTunnelInfo     { ETunnelId Id; FName NameUiId, DescUiId, JunctionUiId; FString MapPath; ETunnelDifficulty Difficulty; int32 Fare; int32 UnlockStars; bool bComingSoon; TArray<ECustomerType> Roster; };
//   struct FOrderCardInfo  { ETunnelId Tunnel; ECustomerType Customer; FName CustomerUiId; FName QuirkUiId; int32 Fare; float TimerSec; };
//   struct FTunnelRegistry (pure statics)
//     static const TArray<FTunnelInfo>& GetAll();          // FOUR entries in route-map order: Cheddar Reach Run, Sauce Nebula Bypass, Pepperoni Rings Loop, Gorgonzola Gap Interchange (bComingSoon = true:
//                                                          //   MapPath empty, Roster empty, Fare 0, Id unused). The first three have bComingSoon = false and a map that exists.
//     static const FTunnelInfo* Find(ETunnelId);           // the playable three; never null for them
//     static const TArray<ECustomerType>& GetRoster(ETunnelId);   // Cheddar: EMPTY (plain score, no customer type). Sauce, in this order: ClockWatcher, SleepyHermit, Critic, Cheapskate.
//                                                          //   Rings, in this order: BigSpender, Critic, HangryHordes, Cheapskate.
//     static ECustomerType PickCustomer(ETunnelId, float Roll01);   // equal chances: roster[floor(Roll01 x N)], Roll01 clamped to 0..1 (1 gives the last). An empty roster gives ECustomerType::None.
//     static FName QuirkUiId(ECustomerType);               // "UI_CUSTTYPE_NONE_QUIRK", "UI_CUSTTYPE_CLOCK_QUIRK", ..._SPENDER_, _CRITIC_, _CHEAP_, _HORDES_, _HERMIT_  (all rows exist in design/ui_text.csv)
//   Values: Cheddar { Id CheddarReachRun, NameUiId UI_TUNNEL_CHEDDAR_NAME, DescUiId UI_TUNNEL_CHEDDAR_DESC, JunctionUiId UI_JUNCTION_CRUST_NAME, MapPath /Game/Maps/T2_TunnelGreybox, Easy, Fare 40, UnlockStars 0 }
//           Sauce   { SauceNebulaBypass, UI_TUNNEL_SAUCE_NAME / _DESC, UI_JUNCTION_MOZZARELLA_NAME, /Game/Maps/M3_SauceNebulaBypass, Medium, 70, 2 }
//           Rings   { PepperoniRingsLoop, UI_TUNNEL_RINGS_NAME / _DESC, UI_JUNCTION_STUFFED_NAME, /Game/Maps/M3_PepperoniRingsLoop, Hard, 110, 6 }
//           Gap     { NameUiId UI_TUNNEL_GAP_NAME, DescUiId UI_TUNNEL_GAP_DESC, JunctionUiId UI_JUNCTION_GORGONZOLA_NAME, bComingSoon }
//   Fare = FRunScoring::FareFor(Difficulty); UnlockStars = FMetaRules::UnlockStarsNeeded(Id); Difficulty = the one FMetaRules::TunnelFor maps to that Id.
//
// ---- 3. ATunnelTrack additions (the customer is picked per LAUNCH, shown on the order card first, and kept by Retry)
//   UPROPERTY(EditAnywhere, Category = "Rating") bool bPickCustomerFromRoster = false;   // true on the two new maps. False (default) = today's behaviour: the CustomerType property is the customer.
//   ECustomerType RollCustomer();       // the order card's pick for the NEXT launch. With bPickCustomerFromRoster and a non-empty roster of FMetaRules::TunnelFor(Difficulty): FTunnelRegistry::PickCustomer
//                                       //   with a random roll (each roster type equally likely), remembered as the pending customer; returns it. Otherwise returns CustomerType and remembers nothing.
//   ECustomerType GetOrderCustomer() const;   // the pending pick when there is one, else the CustomerType property. What the order card shows.
//   ECustomerType GetRunCustomer() const;     // the customer of the run in progress / last run (the one RunCustomer already holds)
//   FOrderCardInfo GetOrderCard() const;      // Tunnel = TunnelFor(Difficulty); Customer = GetOrderCustomer(); CustomerUiId = FRunScoring::CustomerUiId (empty name for None); QuirkUiId = FTunnelRegistry::QuirkUiId;
//                                             //   Fare = FRunScoring::FareFor(Difficulty); TimerSec = GetTimerSeconds() + (the customer is SleepyHermit ? ScoreTuning.HermitExtraSeconds : 0)
//   StartRun(...) is a fresh LAUNCH: with bPickCustomerFromRoster and a non-empty roster it uses the pending pick (consuming it) or rolls one if none was rolled; the run's customer (RunCustomer, the outcome's
//                                       //   CustomerType, the pay, the review) is that pick. Without the flag it behaves as today (RunCustomer = CustomerType).
//   RestartRun() (Retry) KEEPS the run's customer: it must not roll again, whatever StartRun(Fare) inside it does today.
//
// ---- 4. Nothing else changes: FRunScoring::FareFor already gives 40 / 70 / 110, ComputePay already has the Big Spender rule, ApplyRunOutcome already records per tunnel.
//
// NOT AUTOMATED (Director to playtest): that the best line is fastest and blast-only is 10 to 20 percent faster than weave-only (the greybox test), that every customer type can reach 5 stars with the calibrated
//   thresholds (Programmer's autopilot report), that every encounter is beatable by blasting / threading / Warping, bends readable 3 s ahead, avoid-only objects never the last thing before a tight bend,
//   the outside views and landmarks, the ring-shadow darkening, the "double ramp from both sides" of Rings' 81 percent merge (EEncounterSide has Left and Right only), the order card and Route map screens (UMG).

#pragma once

#include "M3Helpers.h"
#include "M3MapChecks.h"
#include "TunnelRegistry.h"
