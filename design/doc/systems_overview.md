# Systems Overview, Retired Features and Scope

Part of the Design Doc (index: `design/design_doc.md`). Moved here unchanged from the single doc in T-167.

# Systems

All numbers are first-pass values to tune in the M2 prototype (marked TUNE). Numbers from the redesign plan are the Director's starting defaults. Numbers marked "Writer proposal" are mine and need a check.

**City note (T-155).** The game is now one open night city (see City structure (`design/doc/city_structure.md`)). Many sections below were written for the M3 tunnel slice and are kept because their rules carry over. Read them like this: "tunnel" or "level" for a flight means an **order** in the city, "Route map" means the **city map**, and "junction start" means a **Plorzod's launch ramp**. The rules that depended on one fixed tunnel (the tube clamp, encounters at set distances along a spline, the Warp following the tube curve, the progress bar, fixed per-tunnel fares and unlocks) are replaced by the city rules (World collision, Wayfinding, the city par, Enforcers in the city) and survive only inside the Understreet. Where a section still says "M3", it describes the tunnel slice as built.

### The city: how each system carries over

| System | Carries over? | What changes in the city |
| --- | --- | --- |
| Flight model (auto-cruise, weighty turn, sharp turn, barrel roll, thrust, boost, brake, level out, Extra Crispy) | Yes, unchanged | None. The M4 prototype measures the real minimum turn radius at cruise and boost, and the avenue, alley and corner sizes are drawn from it. The grid fits the ship. |
| Camera | Mostly | A collision-aware spring arm, look-ahead into corners and an alley rule. See Camera (`design/doc/collision_and_camera.md`). |
| Tube clamp | Becomes world collision | Kept only inside the Understreet. See World collision (`design/doc/collision_and_camera.md`). |
| Traffic | Yes, new source | A road graph with lanes per avenue and alley (cars on the ground, ships in the air). See Traffic and obstacles (`design/doc/city_structure.md`). |
| Enforcers and encounters | Changes | Waves form ahead of the player's heading from a nearby precinct. See Enforcers and encounters (`design/doc/combat_and_enforcers.md`). |
| Boost gates and Slice gates (T-150) | Yes | They become gate lines on the route graph: avenue lines, alley branches, skyway ribbons. A gate collected during an order is used up and re-arms after about 30 s (TUNE) so a line can be run again. Slice gates sit where banking matters (sky-bridge gaps, narrow alleys). Slice gate counts are per district and gate line, not per tunnel. |
| Laser and mega laser (T-150) | Yes, unchanged | More targets in the street (signs, stalls, awnings, cargo, drones). The 2.5 s beam stops at buildings, vaporises traffic and clutter, and opens a lane through a jam. Mega kills stay non-lethal comedy (escape pods). |
| Dodge Momentum (T-150) | Yes, unchanged | A perfect dodge shortens the barrel roll cooldown to 0.15 s for 3.0 s. |
| Scrap, Garage, Cheddar, upgrades, cosmetics | Yes | Unchanged. The Garage stays a menu, opened at a Plorzod's or from the pause menu. |
| Style meter, Warp, Perfect Dodge, Near miss | Yes, with one fix | The Warp ray-tests. See Style drive and Warp (`design/doc/flight_and_controls.md`). |
| Rating, pay, driver rating, reviews | Yes | Time uses the city par (see Rating and reviews (`design/doc/meta_and_economy.md`)). Review lines add the destination type. |
| HUD | Mostly | The progress bar becomes a destination marker and distance, and a minimap is added. Gate markers and Enforcer arrows stay. **The T-154 pop-up rules stay: no new text pop-ups for any city feature.** |
| Menus and save | Mostly | The Route map becomes the city map with the order board. Save adds open Plorzod's, found shortcuts and the last Plorzod's visited. |
| Autopilot (CbAuto) and tests | Changes | It must fly a route on the graph (a path planner). A large QA tooling item. |
| Audio | Extends | A district layer on the flight music, and street, sky and tunnel ambience. Music needs Nate's approval. |

### Retired in v2

These v1 systems are removed. They are kept here so the history is visible; details are in git.
- Open delivery zones with three height bands and the "flat level" design rules.
- The shop pickup loop and the Quick Pickup bonus (the start line is the pickup).
- Power-up pickups, slots and charges, including Gravity Shifter and Wormhole (Warp Drive became a style ability).
- The flyable hub station, Plorzod Station Prime as a place to fly around (menu screens replace it).
- The 5-order shift and the shift report.
- The tip tiers (Blazing, Hot, Warm, Lukewarm) and "Late is free" (late is now a fail and a 1-star review).
- Customer tip modifiers (replaced by reviewer quirks).
- Magnet and Cargo Rack upgrades.
- Pepperoni Rings as a pickup (now boost gates).

Retired in round 7 (T-089):
- Heat: the heat stars, heat-driven Enforcer spawns in deliveries, heat penalties, the Heat sink upgrade and CbHeat. (A new, different heat meter returns in free roam only, T-158, see Free-roam heat (`design/doc/combat_and_enforcers.md`).)
- The instant "Captured" game over (tractor beams are now a lockdown) and the beam evade i-frames (EvadeWindowSec, the "Roll... NOW!" cue).
- Blink and Crust Shield, ability select (D-pad left / right, 1, 2, 3) and the Style abilities Garage tab.
- Every style source except near misses, perfect dodges and perfect parries (boost gates, barrel roll gaps, laser kills and the cargo cloud).
- Style, heat, civilians and kills in the score, and the style-, heat- and civilian-based review pools (the old REV_GEN pools).
- Retry on R (now Backspace on the keyboard).

### Scope guardrails

- One ship chassis; one currency; no multiplayer; no pedestrians; no economy beyond orders, fare, tip, rating and the Garage in the first slice. The city is built from a modular kit with hand dressing at landmarks (a procedural placement layer for repeated pieces is allowed, Writer proposal, Director to confirm). Understreet tunnels are hand-built.
- The city systems (world collision, camera, road-graph traffic, wayfinding, Enforcer patrols) are proven in a grey-box city block (M4) before any art spend. The M3 systems (laser, scrap, style, ratings) are already proven (see Milestones (`design/doc/milestones.md`)).
- Hull and fail states must keep retry instant, or the "lovably terrible" pillar breaks.
