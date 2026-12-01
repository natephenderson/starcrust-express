# Pitch

**Direction approved by Nate (T-155, 2026-11-30): Option B, the mega city.** Design Doc v3 replaces the one-tunnel-per-level racer with a night city to fly around, free roam in and deliver across. The full plan and the decisions list are in `design/proposals/mega_city.md` (status: approved). The v2 pitch ("Rainbow Road, but enclosed") is kept in git history. M3 stays on record as the milestone that proved the movement, the feel and the art direction (see Milestones). Items marked "Writer proposal" still need a Director check.

Title: "Starcrust Express" (approved by Nate, 2026-11-22). "Late Is Free" stays as the Plorzod Guarantee slogan. The project folder and code module are still named "Test".
Pip Calzoni delivers pizza for Peppy Plorzod's across Gorgonzola Prime, a neon-lit mega city that never switches off. Take an order at any Plorzod's, then fly the Crust Bucket your own way through avenues, alleys, skyways and underground tunnels to the customer before the timer runs out. Every delivery earns a 1 to 5 star customer review from the speed of the delivery and the condition of the pizza (a battered ship means a battered pizza), and your driver rating sets your pay. Between orders, roam the city, hunt for faster lines and shortcuts, and make a living.
Getting there is "by any means necessary" (Nate): a laser clears small and medium objects and every kill drops scrap to sell, near misses, perfect dodges and perfect parries charge the Warp, boost-gate lines mark the fast roads, and Enforcer patrols watch their districts.
One-line hook: "Any customer. Any route. Late is free, but not for you."

### Key facts

- Genre: arcade city courier with combat and style scoring, free roam and light upgrade progression.
- Perspective: 3D, single-player, third-person (camera behind the ship).
- Engine: Unreal Engine.
- Setting: Gorgonzola Prime at night: neon signs, large floodlights, very tall futuristic buildings, flying ships and Enforcers in the air with the saucer, and futuristic cars on the ground (Nate, T-152). Look target frames are in `art/reference/city/`.
- Tone: comedic, bright, cartoony sci-fi. Affectionate satire of fast food chains and ride-share reviews. No real brands. Lovably terrible, never grim (see Story Bible, comedic destruction rules). No pedestrians are shown, so nobody visibly dies.
- Target session: one order takes about 1 to 1.5 minutes at cruise speed (TUNE, kept from the T-069 playtest call "cutting the time requirement in half"), plus an instant retry on a fail. A sitting is a handful of orders plus some free roam (TUNE).
- Scale (TUNE): a flyable core of about 5 km by 5 km with a ceiling of about 1.5 km, and a non-flyable skyline ring of impostor towers around it.
- Scope target (Writer proposal, Director to confirm): the first city slice (M5) is two districts and one Understreet connector. The full city (M6) is about 7 districts. One ship chassis, one style ability (the Warp), one currency (plus scrap), menu-based meta screens.

### Working title

Approved: "Starcrust Express". No change in v3.

### Decisions (T-046, Nate approved all Director recommendations, 2026-11-24)

Where T-155 changes one, the note says so.
1. **Flight:** free flight (A). Walls scrape and bounce, and the camera keeps following the ship. *T-155: in the city the tunnel's soft wall becomes world collision (see Systems, World collision), and the tube clamp stays only inside the Understreet.*
2. **Late equals fail:** yes. The order fails and the player retries at once.
3. **Style ability button:** Y (F on keyboard). Round 7 (T-089) moved the Warp to X (F) and made Y the Parry (R), see Controls.
4. **Comedic destruction:** civilians eject in escape pods; nobody visibly dies.
5. **Meta screens:** menu-based Profile, Garage and map, not a flyable hub. *T-155: the Route map becomes the city map (see Systems, Screens and flow), and the Garage and menus stay menu-based (Nate, 2026-11-30: Director recommendation).*

Other old open questions are closed: one order at a time, Cheddar stays as the currency, PC first (gamepad and keyboard/mouse), the courier is a fixed default (Pip Calzoni) with a customisable look, and upgrades are permanent purchases. Pizza condition came back in round 7 (T-089) as the in-universe face of the hull, and it drives half of the rating (see Rating and reviews).

### Decisions (T-155, Nate approved Option B, 2026-11-30)

Nate: "Option B is a go. I think we will redesign tunnels from the ground up for the city instead of reusing the ones we have now. We can say that M3 was a milestone for the movement and feel and art direction of the game. Use your recommendations for the rest of the options." The decisions, all in force:
1. **Direction:** Option B, the mega city, with a grey-box prototype (M4) first and a go/no-go before the big art spend.
2. **M3:** recorded as the milestone for the movement, the feel and the art direction. Its flight model, menus, HUD, Garage, save, Enforcers, gates and ink look all carry into the city. The three tunnel maps are retired as levels.
3. **Tunnels:** the underground tunnels are redesigned from scratch for the city (the Understreet). The tunnel tech, the look and the flight model carry over, the three existing tunnel maps do not.
4. **City:** Gorgonzola Prime, with districts named from the junction names. A 5 km by 5 km core with a 1.5 km ceiling (TUNE). Missions of about 1 to 1.5 minutes (TUNE).
5. **Night look:** glow on neon and lights only. Vehicles stay the readable shapes (outlines and rim light). The street is dark and low in saturation.
6. **Collision:** grazes slide, hits bounce and cost speed and pizza, a head-on is a heavy hit, and only hull 0 or the clock ends a run.
7. **Wayfinding:** the destination beacon and the route trail are on by default. A minimap on the HUD and a full map the player can open are both in scope. An expert mode comes later.
8. **Economy (first slice):** orders, fare, tip, rating and the Garage only. Rent, bills, shifts and district reputation are not committed.
9. **Garage and menus:** stay menu-based.
10. **No pedestrians.**
11. **Free roam:** respawn is free. A free-roam Enforcer chase is on by default.

# Pillars

**Approved by Nate (T-046, 2026-11-24). Pillars 2 and 3 reworded by Nate's direction in round 7 (T-069 build 6 playtest, written up in T-089). Reworded for the city and a fifth pillar added in T-155 (Nate approved Option B, 2026-11-30).** Five pillars in priority order. When two ideas conflict, the lower number wins (1 beats 5). Pillar 5 is the lowest priority and the only one that can be sacrificed to keep the other four.

### 1. Faster is better

The timer is always on screen and every second counts toward the rating. The player should always know what going faster is worth. In a free route, "faster" is also a question the player answers: the best line is something to find, not something authored.

### 2. Any means necessary

Blasting is always an option and always pays (scrap). The only prices are time and hull. Weave, blast, boost, or find a shortcut. Route choice is the new "weave or blast": the long safe avenue, the risky alley, the tunnel under the district. Neither is "the correct one": the city must be fun and fast both ways.

### 3. Style pays

Near misses, perfect dodges and perfect parries charge the Warp. The best players do it fast and stylishly. Style comes only from finesse, never from kills, which keeps the two paths separate. Alleys, gaps and tight corners give style a home.

### 4. Lovably terrible

Comedy lives in reviews, Enforcer chatter, customers and exploding cargo. Failing is funny and instant to retry. The comedy never blocks play and nobody visibly dies (no pedestrians are shown).

### 5. Know the city

Knowing the city is the player's progression as much as the Garage: the shortcut, the tunnel mouth, the gate line, the Plorzod's with the quick launch. A player who has learned Gorgonzola Prime beats par by routes no map shows. This replaces the old "Rainbow Road, but enclosed" idea of a course you learn lap by lap. It is the lowest priority: if wayfinding, density or content volume must give, this pillar gives first.

### Changes from the v1 and v2 pillars (for Director and Nate)

- "Speed is money" became "Faster is better": the tip meter is gone, the rating replaces it.
- "Power-ups are routes" is retired with the power-ups. Its job (route choice) moves to "Any means necessary".
- "Look cool doing it" became "Style pays": style is now a mechanic, not only cosmetics. Cosmetics remain in the Garage and must be visible in motion.
- "Lovably terrible" is kept and now also covers the new fail states.
- Round 7 (T-089): "Any means necessary" no longer prices blasting in heat. Heat is removed, blasting always pays scrap, and the only prices are time and hull. "Style pays" now names its three sources (near misses, perfect dodges, perfect parries) and its one reward (the Warp).
- T-155 (city): pillars 1 to 4 survive and gain a city reading ("faster" and "weave or blast" become route questions). Pillar 5, "Know the city", is new. What is lost: the tube as a visual identity ("Rainbow Road, but completely enclosed"), the transparent shell showing the galaxy, and one-level-one-delivery authoring.

# Core Loop

One order (about 1 to 1.5 minutes at cruise, TUNE), flown in the open city:
- Order: at a Peppy Plorzod's the order board offers 3 orders. Each card shows the customer type, the destination and district, the fare, the par and the star-goal hints. The player picks one.
- Launch: the ship starts on the Plorzod's launch ramp with the box already loaded. There is no pickup leg. The timer starts at the launch.
- Fly: the route is the player's. The destination beacon and a HUD marker show where the customer is; the route trail, the minimap and the city map help. Weave, boost through gate lines, shoot a way clear, cut through an alley or drop into an Understreet tunnel. Timer, pizza condition, scrap and the style meter are on screen.
- Handle trouble: collisions cost speed and pizza condition (a graze slides, a hit bounces, a head-on is heavy). Enforcer patrols form ahead of the player's heading from a nearby precinct: blast them for scrap, parry their tractor beams, break free if one locks you down, or Warp away. A full style meter banks a Warp.
- Deliver: fly through the drop ring at the destination (a window, balcony, hatch or pad). A short drop-in animation hands over the box and stops the timer.
- Review: the customer leaves a 1 to 5 star review with a line of text. Time left and pizza condition set the score, the score sets the stars, stars set the tip, and the driver rating sets the pay multiplier. Cheddar is paid. The scrap you salvaged goes into the ship's hold, and the Garage buys it.
- Back to the city: after the card the player is back in the city at a Plorzod's (the one they started at, or the nearest open one, TUNE). They take the next order, roam, or open the Garage, Profile and city map.
- Fail: wrecked (hull gone) or out of time. The customer leaves a funny 1-star review and the player retries at once (one button) from the launch ramp. Only hull 0 or the clock ends a run.

Free roam (no order, no timer, no review) is the mode for learning the city: gate lines and time trials, style spots, shortcut hunting, scrap, Enforcer patrols and discovery. It is entered from the title, from the city map, or after a delivery. See City structure, Free roam.

Between orders (menu screens):
- Spend Cheddar in the Garage (upgrades, cosmetics, and scrap sold, see Currency and the Garage), read the Profile (driver rating and reviews), and pick the next order on the order board or the city map.
```
City map or Plorzod's > Order board > Launch > Fly (weave, blast, boost, shortcut) > Deliver > Review > Pay > City
                                                       \> Fail (hull, time) > Instant retry
Free roam (any time): city > gate lines, shortcuts, scrap, Enforcers > city
```
Why it loops: every order is short and replayable, and the city never changes under the player's feet. The player can always find a faster or stylisher line for a higher star count, and knowing the city (Pillar 5) is its own progression. A better driver rating pays more, and Cheddar makes the ship faster, tougher or cooler.

# Player Character

### The courier

The player is a new hire at Peppy Plorzod's: an underpaid, over-caffeinated delivery pilot. The default name is Pip Calzoni (rename allowed in the first menu). The courier appears as a small figure in the cockpit, on the Profile screen and on review cards, never in a cutscene closeup in v1. Appearance (suit colour, visor, headset, mascot hat) is customisable. Personality and voice are in the Story Bible. The courier does not speak in v1 (the comedy comes from the radio, Plorzod, the Enforcers and the customers' reviews).
Pip keeps a driver rating, the average of the stars from the last 20 reviews (see Rating and reviews).

### The ship

The ship is a Plorzod's Delivery Pod, nicknamed "the Crust Bucket": a small, slightly dented flying saucer with a clear glass dome over the cockpit, so the courier is always visible inside, and a Peppy Plorzod's topper (a lit-up company sign) mounted on top of the dome. (Ship shape per Nate, 2026-11-22.) The laser fires from the topper (Writer proposal, art to confirm). One chassis for v1; extra chassis are a post-launch stretch.
Ship stats (all upgradeable, see Currency and the Garage):
- Top speed (the cruise speed the ship accelerates to by itself)
- Boost (speed, meter size and refill; see Boost, Extra Crispy and Boost gates)
- Handling (turn rate and slip grip)
- Brakes (how strong the brake is)
- Hull (maximum hull)
- Laser (damage and cooling)
- Scrap magnet (Writer proposal, replaces the Heat sink: how far scrap is pulled in)
- Style capacitor (how big each style gain is, Writer proposal)
The ship has a hull bar, shown to the player as the pizza's condition (see Hull and fail states). Ship feel target (Nate, T-069 playtest): high-octane and weighty. A very fast ship with real momentum, hard to throw around in traffic, with a clear sense of speed (FOV, trails, sound).

# Controls

Weighty arcade flight (Nate, T-069 playtest: "Ship handling feels too responsive and arcade-y, the flight should feel more weighty and realistic to make it harder to navigate the traffic and the tunnel"). It is still not a sim: no roll-pitch-yaw tedium, but turns have inertia and the ship carries momentum (see Flight model, Weighty handling). The ship accelerates to its cruise speed by itself. The player steers, boosts, brakes, shoots, parries and fires the Warp. Gamepad (DualSense or Xbox layout) is the primary scheme; keyboard and mouse is fully supported. All bindings are remappable. Movement is the heart of the loop (Nate, T-027 playtest), so the maneuvers below are core, not optional. The movement model below was tuned in the M1 playtests and carries over to the tunnel, except where this section says otherwise (T-069 round 2 changes are marked).
This section includes the T-043 changes (auto-cruise, Brake, barrel roll cooldown, sharp turn), which are being built now.
| Action | Gamepad | Keyboard and mouse |
| --- | --- | --- |
| Steer (pitch and yaw) | Left stick | Mouse, or W/S (pitch) and A/D (yaw) |
| Roll left / roll right | Left bumper (LB) / right bumper (RB) | Q (left) / E (right) |
| Sharp turn (hold while steering to that side) | LB for left, RB for right | Q for left, E for right |
| Thruster: directional barrel roll (any stick angle except straight up or down) | A + left stick pushed in the roll direction (10 o'clock rolls left and up, 3 o'clock right, 4 o'clock right and down) | Space + A / D (sideways), Space + W+A / W+D (diagonal up), Space + S+A / S+D (diagonal down) |
| Thruster up (hold, costs boost) | A held with the stick within 20 degrees of straight up (thrust cone) | Space + W (hold) |
| Thruster down (hold, costs boost) | A held with the stick within 20 degrees of straight down (thrust cone) | Space + S (hold) |
| Perfect Dodge (automatic, no button) | Start a barrel roll or thrust within 0.3 s of a predicted collision, then miss the object | Same |
| Boost (uses boost meter; also mashed to break a tractor lockdown) | B (east face button) | Left Shift |
| Brake (hold to slow to a drift) | Left trigger (L2 / LT) | Left Ctrl |
| Laser (hold to fire) | Right trigger (R2 / RT) | Left mouse button |
| Warp (needs a banked charge; also breaks a tractor lockdown) | X (west face button) / Square | F |
| Parry (0.2 s shield, reflects tractor beams) | Y (north face button) / Triangle | R |
| Mega laser (T-150, input confirmed by Nate in T-154; needs a full Mega meter, tap to fire, see Mega laser) | D-pad up | G, or middle mouse button |
| Honk (the pizza horn) | D-pad down | H |
| Reticle nudge (T-069: adjust the aim within about 12 degrees, springs back on release; pushing the stick or mouse up moves the reticle up; round 5 flipped the stick's vertical axis to match Nate's pad, see Reticle and lock-on) | Right stick | Hold right mouse button and move the mouse |
| Look back (hold) | Right stick click (R3) | V |
| Level out (pitch and roll back to flat) | L3 + R3 pressed together | C |
| Pause | Start | Esc |
| Retry (fail and review screens) | Back | Backspace |
| Free for later | D-pad left, D-pad right | Mouse wheel, 1, 2, 3 |
Binding decisions:
- Nate (T-034): "Let's bind all thruster movements to one button + a directional input." One thruster button (A on gamepad, Space on keyboard) does every thruster maneuver, and the direction held with it picks which one. The thruster button with the stick pushed in any direction except near straight up or down (or Space with A / D, optionally with W or S for a diagonal) is a barrel roll in that direction (round 5, see Thrusters). With no direction it is Thrust Up (T-069 build 2 brought thrust back, see Thrusters below; it was removed in the T-039 playtest). Thrust Down is the same button with the stick pushed down. Direction is read at the moment the button is pressed (see the thrust cone rules under Thrusters, round 5). A barrel roll fires once per press. Holding A with the stick within 20 degrees of straight up or down is a thrust for as long as it is held; a fresh press with the stick at any other angle past the dead zone is the roll. A neutral stick does nothing.
- Thrusters return (Nate, T-069 build 2 playtest: "Bring back thruster up and thruster down as a movement ability. Player should be able to hold them down to continue thrusting, but they should consume boost. Thruster up should be mapped to button A with no directional input, and thruster down should be mapped to X. Pressing both at the same time should cancel each other out."). See Thrusters below. Remapped in round 4 (Nate, T-069 build 3 playtest: "map thrust up to A + direction up and thrust down to A + direction down."): thrust is now A + stick up or down, X is free again, and the keyboard is Space + W (up) and Space + S (down), held. Left Alt is no longer bound.
- Mega laser (T-150, input confirmed by Nate in T-154): gamepad triggers L2 (brake) and R2 (laser) are taken, and A, B, X, Y, the bumpers, the stick clicks and D-pad down (Honk) are in use, so the mega is on **D-pad up** on the gamepad and **G or the middle mouse button** on keyboard and mouse (both free). It is a tap, not a hold: the beam runs its full 2.5 s once released, so the left thumb is off the stick only for a moment. Binding stays remappable. D-pad left and right remain free.
- Boost is B / Left Shift (T-034). Brake is L2 / LT / Left Ctrl.
- The trigger counts as held past 30 percent pull (TUNE). Brake and laser are digital: there is no analog throttle or analog fire rate.
- Laser is R2 / left mouse (v2). RT was reserved for shooting (Nate, T-034), so this is the reserved slot in use.
- Warp is X / F and Parry is Y / R (round 7, Nate, T-069 build 6 playtest). Before round 7, Y / F fired the selected style ability and D-pad left / right (1, 2, 3) selected it. Blink and Crust Shield are removed, so the Warp is the only style ability and there is nothing to select. Honk stays on D-pad down (H) and D-pad left / right are free. Retry moved from R to Backspace on the keyboard (the gamepad's Back is unchanged), because R is now the Parry.
- Removed in v2: Use power-up, Cycle power-up (X / Square, mouse wheel).
- The right stick nudges the reticle (T-069, replacing camera pan, see Laser). Look back is R3 (hold). Recentre camera (L3 tap, middle mouse) is removed along with camera pan, because there is nothing to recentre (T-069 decision). Level out is L3 and R3 pressed together. To keep a Look back hold from firing first, it starts only after a 0.15 second delay (TUNE) in which L3 has not been pressed. Pressing both inside that window fires Level out instead.
- The right mouse button nudges the reticle (T-069, it was camera pan; the mouse otherwise steers). While it is held, mouse movement nudges the reticle and does not steer; on release the reticle springs back to centre and steering returns to normal. The left mouse button is the laser.
- Removed earlier: double-tap barrel roll, D-pad up/down thrust, the R / F thrust keys (the thrusters themselves came back in T-069 build 2 on A and X, and moved to A + stick up / down in round 4), B look back, X honk and the Tab cycle key. R was the restart key on the review and fail screens until round 7. It is now the Parry in flight, and Backspace restarts.
Flight model (M1 playtests, 2026-11-22, T-027, T-037, T-039; T-043 changes marked):
- The ship flies the way it points. Pitch up or down and the ship keeps climbing or diving along that line. Inside a tunnel this lets the ship use the whole cross-section.
- Pitch holds: the ship does NOT auto-level its pitch. When the player lets go of up/down, it keeps its current pitch and direction until the player steers again. There is no pitch limit (T-037): holding up or down flies a full loop. The chase camera follows the ship's own up vector (see Camera). Inside a tube, a loop usually meets the wall (see Flight in the tunnel, below).
- No roll auto-level (T-039): with no roll input the ship keeps its current roll. Roll input (Q / E, bumpers) changes it. Level out is the only way the ship returns to flat.
- Q rolls the ship left and E rolls it right. The left and right bumpers match.
- Auto-cruise and Brake (T-043, Nate: "Make the ship accelerate up to max cruising speed on its own and L2 be the brake again - this frees up both fingers for LB and RB maneuvers at high speeds."):
  - With no input the ship accelerates to the cruise top speed, 11000 cm/s, at 8000 cm/s^2 (TUNE). T-069 doubled it (Nate, T-069 playtest: "This should feel high-octane, like you're blazing through the tunnel... Lets try doubling the speed of everything and cutting the time requirement in half"). It was 5500 at 4000.
  - Holding Brake slows the ship at 8000 cm/s^2 (TUNE, BrakeDecel) down to a slow drift of 1600 cm/s (TUNE, BrakeDriftSpeed), both doubled in T-069. It never fully stops (Nate: "it should keep a slow drift"). Releasing Brake returns to cruise. The Brakes upgrade makes the brake stronger.
  - Brake ends Extra Crispy early, as does a collision. After the hold ends, Extra Crispy eases to 11000 (or toward the drift speed if braking).
  - Nothing named Accelerate remains as an input (IA_Brake replaces IA_Accelerate).
- Sharp turn (T-043, Nate: "Holding LB or RB increases the sharpness of your turn on the corresponding side (LB for left turns and RB for right turns)."): while LB (Q) is held and the steer input yaws left, yaw rate is multiplied by 1.75 (TUNE, SharpTurnMultiplier). The same for RB (E) and right. Holding LB while steering right does nothing extra. LB and RB keep their manual roll (Director call, flagged to Nate: if the roll fights the sharp turn in play, the fix is to drop the roll from the bumpers). Visual lean follows the actual yaw rate, so a sharp turn leans further (capped at 35 degrees).
- Weighty handling (Nate, T-069 playtest, all numbers TUNE, exposed as tunables):
  - Turn inertia: yaw and pitch rates ramp toward the stick target at a finite angular acceleration, reaching full rate in about 0.35 s, and ramp down the same way. The ship no longer stops turning the instant the stick is released.
  - Momentum and slip: the velocity direction lags the nose and blends toward the nose heading with a time constant of about 0.3 s. The ship carries momentum through turns and drifts a little wide. The Steering upgrade (turn rate and slip grip) shortens the lag.
  - Lower top turn rates: about 70 percent of the M1 yaw and pitch rates. Sharp turn (x1.75) and barrel roll are unchanged, so the barrel roll is the quick dodge.
  - Distances that are about the ship's size do not double with the speeds: near miss 3 m, hull radius and the barrel roll distance (30 m then, 25 m since round 4; round 5 made it an impulse that settled at about 25 m, and round 6 raised it to about 35 m).
- Level out (Nate, T-023): pressing L3 and R3 together (C) smoothly returns pitch and roll to flat at 120 degrees per second (TUNE), keeping the current heading. Any pitch input cancels it. It is never automatic.
- Boost speeds and meter are in Boost, Extra Crispy and Boost gates.
Thruster maneuvers (one button plus a direction):
- Barrel roll (round 5, Nate, T-069 build 4 playtest: "I want the movement to feel similar to rocket league, where an air dodge/barrel roll feels like it is grounded in physics... right now if the player is turning right then barrel rolls left, the direction and speed of the ship dont really change."; all numbers TUNE and exposed as tunables): a physical, directional dodge. It replaces the scripted slide and carry of rounds 3 and 4, which layered a fixed offset on top of an unchanged path. The visual is unchanged: a 360 degree spin about the ship's long axis in 0.6 seconds that eases out (ease-out cubic, T-037). The movement is new:
  - One momentum vector: the flight model keeps a single world-space velocity vector, and the roll writes into it. It is not an overlay, and there is no scripted position curve.
  - Roll impulse: on the roll start frame the ship gets an instant velocity change of 7350 cm/s (RollImpulse; round 5 shipped 5250, round 6 raised it after Nate asked for more aggressive rolls) along the roll direction (see Direction below). The impulse is tuned so a roll from straight, level cruise moves the ship about 3500 cm sideways (plus or minus 15 percent) by the time it settles, and 2100 to 3500 cm of that in the first 0.6 seconds, so it still dodges.
  - Loosened grip: the sideways part of the velocity (relative to the nose) normally bleeds back toward the nose with the 0.3 second velocity lag (VelocityLagSec). During the roll and for 0.35 seconds after it (RollLooseSec) the grip loosens to 0.55 seconds (RollGripSec), so the momentum change is felt and the ship drifts out of the roll. This replaces RollCarryFraction and the separate carry decay, which are removed.
  - Forward speed: the forward part of the impulse adds speed along the nose. That speed returns to the current target speed at the normal accel and brake rate, and is not clamped instantly.
  - Counter-turn: turn hard right for 1 second, then roll left, and the ship's velocity direction swings left of where it would have been without the roll and keeps moving left for at least 0.3 seconds after the roll ends. Where the ship is heading really changes.
  - Direction (Nate, build 4 playtest: "if you hold L3 at the 10 oclock position and roll, the ending position after the roll should be left and slightly above... 4 oclock... right and slightly lower."): on the A press the left stick's angle is read in the ship's right / up plane. Stick X maps to the ship's right vector and stick Y to its up vector, where pushing the stick physically up means the ship's up whether or not pitch is inverted. The result is normalised and tilted toward the nose by 20 degrees (BarrelRollForwardAngleDeg, as before), and that is the impulse direction. 10 o'clock rolls left and up, 4 o'clock right and down, 3 o'clock straight right as before. The vertical part is scaled by RollVerticalScale (1.0), so a 10 o'clock roll ends roughly 1750 cm up and 3030 cm left (30 degrees above horizontal). The visual spin follows the sign of the horizontal part: left-ish is a left spin.
  - Roll or thrust: A with the stick within 20 degrees (ThrustConeDeg) of straight up or down starts a thrust (see Thrusters). Any other stick direction past the dead zone is a roll, so a pure vertical roll cannot happen. A neutral stick does nothing. On the keyboard, Space + A / D rolls sideways, Space + W+A / W+D rolls diagonally up, Space + S+A / S+D rolls diagonally down, and Space + W or S alone thrusts.
  - Cooldown is 0.6 seconds after it ends (TUNE, T-043; it was 1.0 s; shortened for a while after a Perfect Dodge, see Dodge Momentum below; no HUD indicator, see its Feedback line). It costs 10 percent of the boost meter when it starts (TUNE; Nate, T-069 build 2 playtest: "Make barrel rolls consume boost."). It needs at least that much in the meter. Below it no roll happens and the HUD flashes the meter with a "Not Enough Boost!" cue. The Recharging lockout does not block a roll while the meter still holds 10 percent, and a roll that drops the meter to 0 triggers the lockout. It does not start, end or extend Extra Crispy. During the roll the hitbox is 30 percent smaller (TUNE), so tight gaps become passable. Use it to dodge traffic, slip through a gap, line up a gate or change the ship's heading. Since round 7 a barrel roll gives no beam i-frames and does not charge the style meter by itself, but the Perfect Dodge still triggers on the start of the roll (see Style drive and Warp).
  - Dodge Momentum (T-150, Nate, T-147 playtest notes: "Barrel roll cooldown reduced for a duration after perfect dodge to make it easier to chain them together."; all numbers TUNE and exposed as tunables): a Perfect Dodge opens a short window in which the barrel roll cooldown is much shorter, so the player can roll again straight away to line up the next dodge.
    - Window: DodgeMomentumSec = 3.0 s (TUNE) of real time, counted from the end of the Perfect Dodge's bullet time, so the slow motion does not eat it. Each new Perfect Dodge restarts the window to full. It does not stack, and a collision ends it at once (the same event that breaks the style chain).
    - Effect: while the window is open the roll's cooldown is DodgeMomentumCooldownSec = 0.15 s (TUNE) after the roll ends, instead of the normal 0.6 s. If the roll is already cooling down when the Perfect Dodge is confirmed (the dodge is confirmed when the ship clears the object, often just after the roll ends), the remaining cooldown is cut to 0.15 s at most.
    - What does not change: the 10 percent boost cost per roll, the "needs 10 percent in the meter" rule, the Recharging lockout rules and the 30 percent smaller hitbox. The shorter cooldown only helps while there is boost to pay for the rolls, so chaining stays a decision and not a free ride. The 2.0 s Perfect Dodge cooldown also stays (it limits the bullet time), so the window is for rolling to the next threat, and the next Perfect Dodge can score from 2.0 s after the last.
    - Fit with the style chain: the 3.0 s window is a little shorter than the 4 s StyleChainWindowSec (TUNE), so a player who keeps rolling and dodging inside the window also keeps the style chain alive.
    - Only a Perfect Dodge opens it. A Perfect Parry does not (open question for Nate) and a plain near miss does not. A Perfect Dodge started by a thrust does open it (thrusts count as Perfect Dodges), although the benefit is for rolls only.
    - Feedback (T-154, Nate: "don't let the player know when the barrel roll is ready, it should be something they learn intuitively"): none on the HUD. There is no barrel roll ready pip, no cooldown arc and no "Dodge Momentum" pop. The player finds out by rolling again and feeling that it works. Sound and VFX cues may hint at it in a later pass; they are not specified here.
Thrusters (T-069 build 2, Nate, T-069 build 2 playtest; all numbers TUNE):
- Thrust Up is A with the stick pushed up. Thrust Down is A with the stick pushed down (round 4, Nate, T-069 build 3 playtest; the up / down test became a cone in round 5, see below; it was A with no steer for up and X for down). On the keyboard, Space + W thrusts up and Space + S thrusts down. Both are held moves, not taps: while held, the ship accelerates along its own up (or down) axis to a vertical speed of 4000 cm/s, ramping in over about 0.15 seconds. On release it eases back to 0 over about 0.2 seconds.
- Thrust is added to forward flight and does not replace it. The tunnel wall still stops it.
- Boost cost: thrusting drains the boost meter at 0.2 per second, faster than boosting (0.125 per second). The thrusters do not work while the meter is empty or in the Recharging lockout. Thrust that empties the meter triggers the normal lockout.
- Thrust cone (round 5, TUNE; it replaced the round 4 dominant-axis rule): on the A press, if the stick is within 20 degrees (ThrustConeDeg) of straight up or down, A starts a thrust, held for as long as A is held. Every other direction past the dead zone is a barrel roll (see Barrel roll above). A neutral stick does nothing.
- While thrusting, the vertical stick axis drives the thrust direction instead of pitch, so the ship does not pitch. Yaw from the horizontal axis still works. Flipping the stick between up and down flips the thrust direction. Releasing A, or returning the stick to neutral, ends the thrust.
- X is no longer a thrust button. Since round 7 it is the Warp. Left Alt is no longer bound.
- The old "up and down held together cancel out" rule is retired, because one stick axis now picks one direction.
- Thrusters count for the Perfect Dodge (see Style drive and Warp).
- Evade window (retired in round 7, Nate, T-069 build 6 playtest): rolls and style abilities used to open a short invulnerability window (EvadeWindowSec, 0.5 s then 0.3 s) that dodged the tractor beam. It is removed, along with the "Roll... NOW!" cue. The beam is now answered by the Parry (see Enforcers and encounters). Collisions, Enforcer bolts and walls never used the window.
- Visual lean (T-037, Nate: "the ship should lean into turns. When turning left, the left side of the ship should lower"): the ship model banks into turns in proportion to yaw rate, up to 35 degrees (TUNE) at full yaw, smoothed over about 0.15 seconds (TUNE). It is cosmetic only: it moves the mesh, not the flight model, steering or hitbox, and it is added on top of manual roll and barrel roll.
- All maneuvers work normally during boost and Extra Crispy.
Flight in the tunnel (open question 1, option A is the working default, TUNE):
- Free flight inside the tube. The tube is wide enough for the 35 m barrel roll and for traffic lanes (see Tunnels).
- Walls scrape and bounce: touching the wall costs speed and bounces the ship back toward the centre. A hard hit costs 5 hull (Writer proposal, TUNE). Scraping along the wall at a shallow angle costs speed only.
- The ship cannot leave the tube. Turning around is allowed, and a "Wrong Way" marker shows after 3 seconds facing backwards.
- The M2 tunnel builder task includes the decision. If A feels aimless, the first experiment is B (wall-riding).
Notes:
- Menus: standard navigation on the d-pad/stick and mouse.
- Accessibility: hold or toggle boost and laser, adjustable camera shake and FOV effects, subtitles on (lines under 90 characters, see Script). Reticle nudge can be switched off (bolts then fire along the nose). Bullet time can be switched off (T-069 build 2, "Bullet Time" option; the Perfect Dodge then gives its rewards without the slow motion). All bindings stay remappable. Writer proposal: a "Hold to Break Free" option lets a held boost fill the tractor lockdown break-free bar at the same rate as about 6 taps per second, for players who cannot mash.

# Camera

Third-person chase camera behind and slightly above the ship. Inside the tunnel it must stay readable in tight bends.
- Default position: about 8 ship-lengths behind and 2 above, looking slightly ahead of the ship, not at it.
- Follows the ship's up vector (T-037): the camera takes its up direction from the ship, not the world, so in a full loop the camera swings over the top with the ship and the ship never appears to flip relative to the camera. It also follows manual roll (Q / E, bumpers).
- Barrel-roll camera (T-039, Nate: "Have the camera stay fixed relative to the ship for barrel rolls only."): during a barrel roll the camera ignores the roll's 360 degree spin and keeps the up vector it had when the roll started. Any manual pitch or roll during the roll still applies. The cosmetic lean is mesh-only and never moves the camera.
- Lag and lead: the camera follows with a small lag on turns, and swings out slightly into the turn so the player can see where they are heading.
- Speed feel: the FOV stays at the cruise FOV (75 degrees) at and below the cruise top speed (11000 cm/s) and widens from there to the boost FOV (100 degrees) at boost speed (16500 cm/s). It always follows actual speed (round 4, Nate, T-069 build 3 playtest: "Hitting a boost ring at low speed still feels jerky. The distance between the camera and ship changes too quickly."), so Extra Crispy no longer snaps it to 100: it reaches 100 only as the ship reaches boost speed. It is smoothed with a critically damped interpolation over 0.12 seconds (FOVSmoothSec, TUNE; it was 0.35 s before round 5, see Acceleration kick below). The curve was rescaled for the T-069 speeds, and the camera lag must keep up at them (the ship must not leave the frame). There is a subtle radial blur and a tiny shake on boost, each with an option to reduce. Motion blur is set to 0.2 project-wide (TUNE, T-039), and the reduce option stays in Accessibility.
- Camera pan and Recentre removed (Nate, T-069 playtest: "Being able to pan the camera is less important. R3 should instead allow the player to adjust (not freely control) the reticle"). The right stick and the right mouse button no longer pan the camera, and L3 / middle mouse no longer recentre it. The right stick nudges the reticle instead (see Laser). The chase camera is the only view, plus Look back.
- Extra Crispy camera: the FOV follows speed like everywhere else (round 4). At boost speed it is 100 degrees, and it eases back toward the cruise FOV as the ship slows. There is no instant jump to 100 when the state starts.
- Smoothed camera trail (round 4, shortened in round 5, TUNE): the speed that drives the camera lag and trailing distance is low-pass filtered over 0.1 seconds (CameraSpeedSmoothSec; it was 0.3 s in round 4), so the arm and trail change over a few frames and never in one frame. The trail cap (CameraLagMaxCm) is unchanged.
- Acceleration kick (new in round 5, Nate, T-069 build 4 playtest: "it feels better now because it doesn't just instantly move back, but its too slow moving now. It should be a quick but not instantaneous move backwards, to invoke the sense of a quick acceleration that pushes you back in your seat."; all numbers TUNE): the camera reads the ship's forward acceleration, smoothed with 0.06 seconds on the way up (CamKickRiseSec) and 0.45 seconds on the way down (CamKickFallSec). It adds extra trail distance of 250 cm per 10000 cm/s^2 of forward acceleration (CamKickCmPer10k), capped at 400 cm (CamKickMaxCm), on top of the speed-based trail, and extra FOV of 3 degrees per 10000 cm/s^2 (CamKickFOVPer10k), capped at 5 degrees (CamKickFOVMaxDeg). Braking (negative acceleration) pushes the camera forward by a smaller amount, at 0.5 times the gain. The kick does not apply during the Warp jump, which has its own camera. Target feel: hitting a ring from drift, the camera falls back noticeably within about 0.1 to 0.2 seconds, then eases back to the normal boost trail over about 0.5 seconds, with no one-frame jumps. Test: the camera-to-ship distance changes by less than 120 cm in any single 1/60 second frame, while reaching at least 70 percent of its peak pullback within 0.2 seconds of the gate.
- Special camera moments: a short pull-back on a Warp, a bubble flash and a quick bullet-time beat on a perfect parry, a drop-in on delivery, a quick shake on a hull hit and a slow-motion beat when the ship blows up. All are quick (under 1.5 seconds) and never take control away for long.
- Look back: hold R3 / V to see behind the ship (useful when Enforcers chase). The camera never clips into a wall or traffic (spring arm with collision, and the arm shortens near obstacles). **In the city (T-155)** the spring arm is collision-aware, looks ahead into corners, and uses a shorter arm and a different FOV in alleys, keeping the barrel-roll and up-vector rules. This is the item that needs the most iteration, and the M4 go/no-go tests it (no clipping in the test alley).
- Lock-on helper: the destination beacon, the destination marker with a distance, the route trail and the minimap show where the customer is (see Wayfinding). There are no edge arrows for the destination. Inside an Understreet tunnel the exit is shown as a distance-remaining readout and a progress bar.
- No first-person view in v1 (an optional cockpit view is a stretch goal).

# Systems

All numbers are first-pass values to tune in the M2 prototype (marked TUNE). Numbers from the redesign plan are the Director's starting defaults. Numbers marked "Writer proposal" are mine and need a check.

**City note (T-155).** The game is now one open night city (see City structure). Many sections below were written for the M3 tunnel slice and are kept because their rules carry over. Read them like this: "tunnel" or "level" for a flight means an **order** in the city, "Route map" means the **city map**, and "junction start" means a **Plorzod's launch ramp**. The rules that depended on one fixed tunnel (the tube clamp, encounters at set distances along a spline, the Warp following the tube curve, the progress bar, fixed per-tunnel fares and unlocks) are replaced by the city rules (World collision, Wayfinding, the city par, Enforcers in the city) and survive only inside the Understreet. Where a section still says "M3", it describes the tunnel slice as built.

### The Understreet tunnels

The Understreet is the city's underground tunnel network (see City structure and the Story Bible). It is **redesigned from scratch for the city**: the three M3 tunnels (Cheddar Reach Run, Sauce Nebula Bypass, Pepperoni Rings Loop) are retired as levels (Nate, T-155). The tunnel tech, the look and the flight model carry over. The tube rules below apply only inside the Understreet. Everywhere else the ship flies under world collision (see World collision).

What carries over from the M3 tunnels (tech, look and feel, not the maps):
- The tunnel builder: a tube built along a spline from a modular kit, with lane markings, rails and gantries.
- The tube clamp (soft wall: the ship scrapes and bounces, T-046 decision 1) and the lane traffic that follows splines.
- Spline-based EnforcerEncounter triggers and the four entry styles (stakeout, police station, roadblock, on-ramp merge).
- The Warp following the tube's curve, the progress readout along the spline, and the par and star calibration with the autopilot.
- The look: worn road, faded lane paint, painted-on grime, dense stacked signage, ink lines and the muted palette. Underground, the neon is limited to signs and lights, as in the night variant of the style guide.

What does not carry over: the three tunnel maps, their briefs, par times and encounter layouts, and the transparent shell over the galaxy (the Understreet is under a city, not in open space). A few "rim runs" may open to the skyline through lit gaps in the wall (Writer proposal, an art call).

Rules for the Understreet (all numbers TUNE, Writer proposal, Director to confirm):
- Role: express connectors between districts, shortcuts and style areas. A crossing is about 3 to 4 km, which takes about 30 seconds at cruise. They are the distance trick that keeps a cross-city order inside 1 to 1.5 minutes.
- Width: wide enough for the 35 m barrel roll. Radius 60 m (120 m across) as standard, 50 m narrow, and 75 m (150 m across) for express tubes. T-159 measured the loops: a loop at cruise is 200 m across and fits nowhere, while a loop with the sharp turn is 115 m across and fits only an express tube.
- Lanes: traffic follows fixed lanes along the spline, up to 5 (centre, left, right, top, bottom). Every stretch leaves at least one lane clear of avoid-only objects, so a pure weave is always possible.
- Gate chains: a chain of 4 to 6 gates at least every 30 seconds of flying, spacing about 2 to 3 seconds apart at boost speed, each gate offset from the last by a lane or a height. Slice gates sit where banking matters.
- Enforcers: authored encounters along the spline (never in the first 10 seconds, last 150 m clear, one wave at a time, as in Enforcers and encounters). Every encounter must be beatable by blasting, by threading and by Warping away.
- Mouths: each end is a lit tunnel mouth in a district, easy to spot from the air and from the map. The ship is handed from world collision to the tube clamp at the mouth and back at the far end, with a short blend and no hitch (the hand-over is tested early in M4). A mouth is also a shortcut the player can find (Pillar 5), and some mouths are hidden.
- Exits: any Understreet exit can double as a delivery. An "underground diner" order ends with a tunnel-side hatch (see City structure, Destination types).
- Retry is instant: a fail restarts from the launch ramp in under 3 seconds (TUNE). There are no checkpoints inside a tunnel or the city.

### World collision

**Today (M3).** The ship cannot leave the tube. The wall is soft: the ship scrapes and bounces (T-046 decision 1), and a ship collision costs speed and hull.

**City (Nate approved the Director recommendation, 2026-11-30).** Buildings, the ground, bridges and signs are real obstacles. This is the biggest design risk of Option B, because an unforgiving wall at 110 to 165 m/s would break the "lovably terrible, instant to retry" loop. The rules below are the design the M4 prototype must prove. All numbers are TUNE.
1. **Sweep, don't teleport.** The ship's collision shape is swept along its movement each frame (continuous collision), so it cannot tunnel through a thin wall at boost speed. The shape is a sphere or capsule a little smaller than the visible ship (a generous hitbox, as the 30 percent smaller roll hitbox already is).
2. **Three outcomes, by angle.**
   - **Graze** (a shallow angle, under about 30 degrees): the ship slides along the wall, loses a little speed (about 10 to 15 percent), throws sparks with a scrape sound, and takes a small continuous pizza-condition cost.
   - **Hit** (about 30 to 70 degrees): a bounce, a collision speed loss and a hull and pizza cost in line with a ship collision today (see Traffic and obstacles).
   - **Head-on** (steeper than about 70 degrees at speed): a heavy hit. A hard bounce, the biggest speed loss, a large pizza cost and a camera shake.
   - **Nothing ends a run except hull 0 or the clock**, as today. A head-on never ends it by itself.
3. **No sticking.** A ship stuck against a surface for more than about 1 second is pushed out along the surface normal. Corners and the ground never become traps.
4. **A soft cushion.** A thin repulsion band (about 3 to 5 m) near walls turns a small touch into a graze and nudges the ship parallel to the wall. This replaces the tube's forgiveness. It can be reduced or switched off in Options (an expert option).
5. **Simple collision geometry.** Buildings use box and convex hulls, not per-polygon meshes, so a graze slides smoothly along a flat face. Detail (balconies, signs) is visual-only unless it is a hazard.
6. **Edges of the world.** A soft ceiling and boundary in the form of "restricted airspace": Enforcers respond, and past a limit a push-back force turns the ship around. There is no gravity, so the ground is just another wall to graze.
7. **The tunnels keep the tube clamp** (see above).
8. **Props and traffic.** Ships and cars collide as in Traffic and obstacles (comic destruction, escape pods). Soft street clutter (stalls, awnings, signs, banners) breaks with the laser or by flying through it, for a small cost and a scrap drop. Buildings are never destructible, and the mega laser stops at them.
9. **The Warp** uses a ray test so it never ends inside a wall (see Style drive and Warp).
10. **A fairness rule.** A graze never costs more than about one star of pizza condition in total over a long wall slide.

**Considered and rejected.** An invisible ghost corridor keeps every tube rule but removes route choice, which is the point of Option B. True hard walls with an instant fail would make alleys punishing. The M4 go/no-go (see Milestones) decides whether "hit" and "head-on" cost enough.

### Wayfinding, minimap and the city map

The tube told the player where to go. The city does it with light, signs, a route aid and maps. The aim: a first-time player finds the destination without opening the map, and an expert can ignore every aid. Decided by Nate on 2026-11-30: the minimap and the full map are both **in scope**, and the beacon and the route trail are **on by default**.
1. **Destination beacon (always on).** The drop ring is marked by a tall vertical light beam in the order's colour that stands above the skyline at night, plus a HUD marker with distance. When the target is hidden behind towers, a faint flat marker stays on the HUD.
2. **Route trail (on by default, Options toggle).** A short ribbon of light arrows on the recommended route (the shortest flyable route on the route graph), shown about 3 seconds ahead, never the whole path. It teaches avenues and gate lines. It is not the fastest line, so a player who finds a shortcut beats it.
3. **Minimap (in scope).** On the HUD: the nearby streets, the destination direction, the route, and nearby gates and Enforcers. An Options toggle can hide it. See HUD.
4. **City map (in scope).** A full map the player can open at any time (its own button, and from the Pause menu and the order board). It shows districts, open Plorzod's, the destination, the route and discovered shortcuts. It replaces the old Route map (see Screens and flow). **The city map never pauses the game (Nate, T-158, decided).** Opening it with its button in flight leaves traffic, Enforcers and the delivery timer running, so it is a translucent overlay the player can leave at once. The pause menu still freezes the game, and the map opened from the pause menu is frozen with it. At a Plorzod's the order board is not a flight state, so it is not live.
5. **The Guide's voice.** Auto-Plorzod gives short spoken turn calls as comedy ("Turn left at the Plorzod's. Then right at the other Plorzod's."). Subtitles only, and no pop-up text (T-154).
6. **Expert mode (later, not in the first slice).** No trail, no beacon, no minimap, only the address (district, tower name and a shape code on the sign) and a pay bonus. It rewards Pillar 5.

The city itself helps:
- **District colour.** Each district has its own neon colour and floodlight colour, so the skyline tells the player where they are.
- **Landmarks.** Each district has one unmistakable landmark (a tower, a giant rooftop Plorzod's sign, a crane).
- **Gate lines** run along the main avenues and show where the fast roads are.
- **Signs are legible in shape, not text.** The glyphs stay invented and unreadable (art rule), so the address on a destination is a **shape code** (colour plus symbol), not a word.
- **Risk:** at night, signs and the beacon compete with the Crust Bucket and the Enforcers for attention. The readability rules in Art Direction apply and the M4 wayfinding test checks them.

### The city: how each system carries over

| System | Carries over? | What changes in the city |
| --- | --- | --- |
| Flight model (auto-cruise, weighty turn, sharp turn, barrel roll, thrust, boost, brake, level out, Extra Crispy) | Yes, unchanged | None. The M4 prototype measures the real minimum turn radius at cruise and boost, and the avenue, alley and corner sizes are drawn from it. The grid fits the ship. |
| Camera | Mostly | A collision-aware spring arm, look-ahead into corners and an alley rule. See Camera. |
| Tube clamp | Becomes world collision | Kept only inside the Understreet. See World collision. |
| Traffic | Yes, new source | A road graph with lanes per avenue and alley (cars on the ground, ships in the air). See Traffic and obstacles. |
| Enforcers and encounters | Changes | Waves form ahead of the player's heading from a nearby precinct. See Enforcers and encounters. |
| Boost gates and Slice gates (T-150) | Yes | They become gate lines on the route graph: avenue lines, alley branches, skyway ribbons. A gate collected during an order is used up and re-arms after about 30 s (TUNE) so a line can be run again. Slice gates sit where banking matters (sky-bridge gaps, narrow alleys). Slice gate counts are per district and gate line, not per tunnel. |
| Laser and mega laser (T-150) | Yes, unchanged | More targets in the street (signs, stalls, awnings, cargo, drones). The 2.5 s beam stops at buildings, vaporises traffic and clutter, and opens a lane through a jam. Mega kills stay non-lethal comedy (escape pods). |
| Dodge Momentum (T-150) | Yes, unchanged | A perfect dodge shortens the barrel roll cooldown to 0.15 s for 3.0 s. |
| Scrap, Garage, Cheddar, upgrades, cosmetics | Yes | Unchanged. The Garage stays a menu, opened at a Plorzod's or from the pause menu. |
| Style meter, Warp, Perfect Dodge, Near miss | Yes, with one fix | The Warp ray-tests. See Style drive and Warp. |
| Rating, pay, driver rating, reviews | Yes | Time uses the city par (see Rating and reviews). Review lines add the destination type. |
| HUD | Mostly | The progress bar becomes a destination marker and distance, and a minimap is added. Gate markers and Enforcer arrows stay. **The T-154 pop-up rules stay: no new text pop-ups for any city feature.** |
| Menus and save | Mostly | The Route map becomes the city map with the order board. Save adds open Plorzod's, found shortcuts and the last Plorzod's visited. |
| Autopilot (CbAuto) and tests | Changes | It must fly a route on the graph (a path planner). A large QA tooling item. |
| Audio | Extends | A district layer on the flight music, and street, sky and tunnel ambience. Music needs Nate's approval. |

### Traffic and obstacles

In the Understreet, traffic is authored per tunnel, flows along the lanes and reacts to nothing but collisions. **In the city (T-155)** traffic follows a **road graph**: lanes on every avenue and alley, with cars on the ground and ships in the air lanes (skyways with their own flows: tour pods, cargo ships, Enforcer patrols). Density is local around the player, with a hard live bound (80 in T-143, TUNE) and a budget per layer. Cars at junctions follow simple rules (stop, yield), not full AI. Futuristic cars run on the ground, flying ships run in the sky, and the player is free to use all of it. Delivery drones, window-washer rigs and couriers share the low air. Soft street clutter (stalls, awnings, signs, banners) is destructible for scrap. Buildings never are. No pedestrians are shown. Everything has a toughness (laser hits to destroy) and a collision damage to the hull.
| Object | Toughness | Collision hull damage | Scrap when destroyed | Notes |
| --- | --- | --- | --- | --- |
| Small debris | 1 hit | 10 | 1 | Crates, panels, loose cargo |
| Civilian ship | 2 hits | 20 | 5 | Commuter pods, bubble cars, tour pods |
| Medium asteroid | 4 hits | 20 | 1 | Drifting or static |
| Cargo ship | 4 hits | 20 | 15 | Spills a cargo cloud, which stays |
| Large asteroid | Cannot be destroyed | 40 | None | Avoid. Static, fills a lane or two |
| Star cruiser | Cannot be destroyed | 40 | None | Avoid. Huge, slow, lane-hogging |
| Enforcer saucer | 6 hits | 20 (Writer proposal) | 25 | Wave member, see Enforcers and encounters |
| Enforcer cruiser | 12 hits | 40 | 60 | Tractor-beam ship, see Enforcers and encounters |
- Civilian and cargo ships drive along their lane, mostly in the same direction as the player and slower than cruise, so the player overtakes. All traffic lane speeds doubled with the T-069 speed change. Some oncoming lanes appear in harder tunnels (TUNE).
- Debris and asteroids can be static or drifting across a lane.
- Avoid-only objects (large asteroids and star cruisers) are marked with yellow-and-black hazard chevrons and a flashing yellow beacon so they read at speed. This is part of the "avoid" language: yellow-and-black means "do not shoot". Red and white stripes belong to Enforcers only (Art Direction, Director decision T-111).
- Damage numbers are the Director's defaults (Debris 10, ship collision 20, large asteroid or cruiser 40). Toughness and the per-ship values in the table follow the plan's laser defaults.
- Destroyed objects do not block the lane for long: debris cleans up after 3 seconds.
- Destroying anything is free and pays scrap (see Scrap). Destroying anything never lowers the score, rating or review: round 7 removed the civilian penalty, the heat penalty and every kill-based deduction. A collision still costs hull and speed, and now costs style (see Style drive and Warp).
- Collision speed loss (Nate, T-069 playtest: "There's no real reason to use the laser right now... There needs to be a better risk/reward for going in gun's blazing"; TUNE, Director numbers): a collision now costs speed as well as hull. A ship collision (civilian, cargo, Enforcer) drops the ship to 50 percent of cruise speed, and debris to 75 percent. The ship then accelerates back as normal, and Extra Crispy ends. Asteroids and star cruisers: Writer proposal, same as a ship (50 percent). Clearing the lane with the laser is now the fast line.

### Hull and fail states

- Hull starts at 100 each level and does not regenerate inside the level. The Hull upgrade raises it.
- Pizza condition (round 7, Nate, T-069 build 6 playtest: "the pizzas get messed up if your ship is taking a beating"): the hull bar is the pizza's condition in the HUD and on the review card. PizzaCondition = 1 minus (hull damage taken this run divided by max hull), clamped to 0..1. A higher Hull upgrade makes the same hit a smaller share of the pizza.
- Damage: see Traffic and obstacles. In the Understreet a hard wall hit costs 5 (Writer proposal, TUNE). In the city the wall rules are graze, hit and head-on (see World collision). Enforcer shots cost hull too, 5 per hit (TUNE), and a tractor lockdown drains hull over time (see Enforcers and encounters).
- After a hit the ship has 1 second of invulnerability (TUNE) so one scrape cannot hit twice. The lockdown's damage over time is continuous and is not blocked by it (Director confirmed). During a lockdown the rest of the wave holds fire, so the escape stays readable.
- There are two ways to fail:
  - **Wrecked:** hull reaches 0. The Crust Bucket pops in a cloud of toppings and Pip ejects in an escape pod (see Story Bible, comedic destruction). This includes dying in a lockdown.
  - **Out of time:** the timer reaches 0 before the ship passes the drop ring (T-046 decision 2).
- Captured is gone (round 7): a tractor beam is a lockdown the player can break, not an instant game over (see Enforcers and encounters).
- A fail shows a funny 1-star review and a Retry button. The review counts as 1 star in the driver rating. A fail pays nothing.
- Retry returns to the launch ramp in under 3 seconds (TUNE). The player can also quit to the city map. In free roam a wrecked ship respawns at the nearest open Plorzod's for free (Nate, 2026-11-30).

### Laser

- Fire: hold R2 / left mouse. The laser fires bolts toward the reticle, about 5 per second (TUNE). The reticle sits on the nose by default and the right stick nudges it (see Reticle and lock-on below). Bolt range doubled to 30000 cm (was 15000, TUNE).
- Overheat meter: each bolt adds heat to the laser. At full the laser locks out ("Overheated") until it cools to 40 percent (TUNE). Starting values: full in 4 seconds of continuous fire, cools at 0.25 per second (Writer proposal, TUNE). The player sees it as the laser bar, and the UI calls it the "laser coil".
- Damage: each bolt does 1 hit of toughness. Debris dies in 1, civilian ships in 2, medium asteroids and cargo ships in 4, Enforcer patrol saucers in 6 and Enforcer cruisers in 12. Large asteroids and star cruisers ignore the laser (bolts spark off them).
- Bolts do not hurt the shell or the player.
- Hit feedback: a spark on hit, a bigger flash and a sound on a kill, a crosshair that flashes on a kill, and a scrap pop on a kill (see Scrap).
- Destroyed civilian and cargo ships pop comically (see Story Bible).
- Reticle and lock-on (Nate, T-069 playtest: "R3 should instead allow the player to adjust (not freely control) the reticle... There should also be a lock on system when the reticle is hovering over an object for a duration"; numbers TUNE, Director):
  - Reticle nudge: the right stick (or holding the right mouse button and moving the mouse) moves the reticle within a cone of about 12 degrees around the nose and it springs back to centre on release. Vertical axis (round 5, Nate, T-069 build 4 playtest: "aiming with the right stick is definitely inverted along the vertical axis... moving it right and up will make the reticle go right and down. Invert aiming on the vertical axis."): Nate's pad is the ground truth. The right stick's Y is negated in the reticle path by default (bReticleInvertY now defaults to true, or the code negates it and the option flips it back), so pushing the stick up moves the reticle up. The Invert Y option stays for players who want the other way, and the console command and diagnostic log line stay. Bolts fire toward the reticle. Level out (L3 + R3, C) is unchanged.
  - Lock-on: keeping the reticle over a destructible target (within a small tolerance) for 0.4 s locks it. While locked, bolts home onto that target as long as it stays inside the cone and in range. The lock breaks when the target leaves the cone or range, or dies. Indestructible objects (large asteroids, star cruisers) cannot be locked.
  - Without a lock the laser does not aim for the player: bolts fly where the reticle points, so lining up still takes steering.
- Kills refill the boost meter (Nate, T-069 playtest, Director numbers, TUNE): debris +4 percent, medium asteroid +6 percent, civilian ship +8 percent, cargo ship +12 percent. Guns blazing buys speed and scrap. The only prices are time and hull (Pillar 2).
- Cargo cloud: a cargo kill still spills a cloud of silly cargo, which stays as a comic and as something to dodge. It no longer charges the style meter (round 7: only near misses, perfect dodges and perfect parries do). The 15 scrap from the kill is the reward.
- Laser upgrades (Garage): slower overheat and faster cooling only. The laser's damage never changes (Director, T-095).

### Mega laser (power-up, T-150)

Nate (T-147 playtest notes): "We should add a power up that shoots one large laser directly in front of the ship, vaporizing everything it touches. Builds up as you destroy stuff with the regular laser. Need a meter for this too. It can be tied to a trigger." All numbers are TUNE and exposed as tunables. It serves Pillar 2 (any means necessary): it charges only from the blaster path, never from style, and it never changes the score. This is one new power, and the Pillars and scope are unchanged (the old "power-ups are routes" idea stays retired, because this is a single earned meter like the Warp and not a pickup).

Charging:
- A Mega meter from 0 to 100 (MegaMax, TUNE). It fills only from kills made with the regular laser (bolts, including homing bolts). Mega kills, collisions, parry kills, scrap and gates do not charge it.
- Charge per kill (TUNE): debris 1, medium asteroid 2, civilian ship 3, cargo ship 5, Enforcer saucer 6, Enforcer cruiser 12.
- Pacing check (Writer estimate, TUNE): one full charge is about 30 civilian kills, or fewer with Enforcers in the mix. Cheddar Reach Run has about 60 to 120 ships and 9 saucers and 4 cruisers across its four waves, so a player who blasts most of the tunnel should earn 2 to 3 charges, a mixed player 1, and a pure weaver none. That is the Pillar 2 trade: blasting earns this and weaving earns Warps. The Programmer checks it in the greybox.
- The meter holds one charge. When it is full it stays full (it caps, like the Warp meter) until the beam is fired. MaxMegaCharges = 1 (TUNE).
- It starts at 0 on every launch and a retry resets it. It does not carry between tunnels. A Garage upgrade for it is out of scope for M3 (open question).

Firing:
- Input: see Controls (recommended D-pad up on the gamepad, G or middle mouse on keyboard and mouse, alternatives in the open questions). A tap fires it, and it needs a full meter. It runs to the end and cannot be cancelled.
- It needs no target. It fires one beam straight out of the nose along the ship's forward axis, not toward the reticle, so the reticle nudge does not move it. The player aims by flying the ship, which is "directly in front of the ship".
- Beam: MegaDurationSec = 2.5 s (TUNE), about 275 m of flight at cruise. Length MegaRangeCm = 40000 cm (TUNE; the regular bolt range is 30000). Width MegaWidthCm = 1200 cm, 12 m (TUNE), about one lane wide. A short wind-up of 0.3 s (TUNE) shows the beam charging at the topper before it fires. The ship is not invulnerable.
- The ship during the beam:
  - Steering stays on, but yaw and pitch rates are multiplied by 0.6 (MegaTurnMult, TUNE), so the beam is swept and not whipped about, and the weighty feel stays.
  - Boost, brake, barrel roll, thrust and the parry still work. The Warp is blocked during the beam (it would waste the charge).
  - The regular laser is off during the beam and comes back 0.3 s after it ends (TUNE).
  - Speed is not changed by the beam.
- The beam never harms the player, the shell, gates or scrap chunks.

What it destroys:
- Everything destructible, in one touch, with no toughness check: debris, asteroids, civilian and cargo ships, Enforcer saucers and cruisers. Vaporised civilian and cargo ships still pop comically and eject their escape pods (nobody visibly dies, see Story Bible). Enemy bolts in the beam are removed too.
- Avoid-only objects (large asteroids and star cruisers): **Writer recommendation, yes: the beam vaporises them as well** (Nate said "everything it touches"). They drop no scrap and give no charge (nothing changes in the traffic table). The mega is then the one tool that opens a lane blocked by a hazard, which rewards saving it. It bends the "yellow-and-black means do not shoot" language only for the mega, because the regular laser still sparks off them. The cue: while the Mega is ready, avoid-only beacons blink faster and the HUD shows "Mega can clear this" at the first one in range (TUNE). Open question for Nate, since the opposite (hazards are immune and the beam sparks off them) is also valid.
- A note on the brief: the older wording called these "red-and-white can't-shoot objects". Since T-111 the can't-shoot hazards are yellow-and-black, and red-and-white stripes are Enforcers only (Art Direction). The rule is the same with the new colours.
- Boost gates, scrap chunks and the exit drop ring are not destroyed (gates cannot be shot, and the ring is the delivery).
- Level rule that stays: every stretch still leaves at least one lane clear of avoid-only objects (Level design rules). The mega is never required, and a hazard wall can always be weaved.

Enforcers, lockdown, heat and scoring (decisions, TUNE):
- Enforcers: saucers and cruisers die to the beam at once, drop their normal scrap and count as destroyed for the wave. A cruiser that dies while charging a tractor beam cancels the charge, as with the regular laser. A wave that is wiped out ends early, as today. The beam does not change the triggers: waves still start on the spline, and the speed-bonus saucer rule is unchanged.
- Tractor lockdown: the mega cannot be fired during a lockdown (all inputs are disabled, as for the regular laser). A lockdown that starts during the beam (a cruiser outside the beam connects) ends the beam on the spot, and the charge is not refunded. Open question: should a banked mega also break a lockdown, like the Warp? Default no, so that mashing, the parry and the Warp stay the answers.
- Parry: unchanged and still available during the beam. A perfect parry that kills a cruiser pays its scrap as usual and does not charge the mega.
- Heat (the laser coil): the beam adds no heat and is not blocked by "Overheated". The regular laser is off during the beam, so the coil cools as normal for 2.5 s. It does not reset the coil: the mega is a coil break, not a coil reset.
- Scoring: nothing changes. The score is still time left plus pizza condition (see Rating and reviews), with no kill, style or mega term. The mega helps the score only through the run it makes: a clear lane with no collisions keeps the pizza clean and the speed up. Vaporised objects pay their normal scrap. The boost refill from kills (see Laser) does not apply to mega kills (TUNE), so the mega cannot refill the whole boost meter. No style is earned or lost, and firing it does not break the style chain. Open question: any direct mega reward.
- Perfect Dodge and near misses: objects destroyed by the beam do not count as dodged and give no style. Perfect Dodges still work against anything outside the beam.

Feedback: a thick, bright beam in the laser colour with a white core, a cartoon pop on everything it hits (confetti and a flash, no gore), a camera push (FOV +5 degrees for the duration, TUNE, with the reduce option), a deep hum, a bigger scrap burst, and the HUD meter draining over the duration (see HUD). The art rule holds: saturated glow is for gameplay signals, and the beam is one.

Level design (Writer proposal): the mega is a power fantasy, so give it targets. Keep a dense stretch of destructible clutter about every 25 to 30 percent of a tunnel, and put at least one hazard wall in Sauce Nebula Bypass and Pepperoni Rings Loop where a beam opens a shortcut. Cheddar Reach Run needs no change.

### Scrap

Round 7, Nate (T-069 build 6 playtest): "destroying things drops scraps that can be sold for more money to upgrade your ship." Shooting is rewarded. All numbers are TUNE and exposed as tunables.
- Drops: every destroyed ship or Enforcer drops scrap. Civilian ship 5, cargo ship 15 (its cargo cloud stays), Enforcer saucer 25, Enforcer cruiser 60, medium asteroid and debris 1 each. Large asteroids and star cruisers cannot be destroyed and drop nothing.
- Pickup: scrap pops out as glowing chunks. They fly to the ship once it is within ScrapMagnetRadiusCm = 2500 cm. Chunks that fall more than ScrapMissBehindCm = 3000 cm behind the ship are lost. A direct kill with the ship close enough collects almost everything. Kills far ahead are collected as the ship flies through them.
- HUD: a scrap counter with a pop on each pickup (see HUD).
- Review card: "Scrap salvaged: N" and its sale value. ScrapToCheddar = 1 Cheddar per scrap. In M3 the scrap is banked into the ship's hold on delivery and saved, and sold in the Garage (Sell Scrap tab) at 1 Cheddar each; a failed run keeps its scrap too (Pillar 2: blasting always pays, see Payout and driver rating (M3)). In M2 the total was only shown and logged per run.
- No penalties: destroying anything never lowers the score, rating or review.
- Unchanged: laser kill boost refills (debris +4, medium asteroid +6, civilian ship +8, cargo ship +12 percent) and collision speed loss (ships 50 percent, debris 75 percent).
- Scale check (Writer estimate): destroying every Enforcer in the retired Cheddar Reach Run layout (see City structure, Retired: the M3 tunnel levels) is about 465 scrap (50 + 135 + 110 + 170), plus the speed-bonus saucers and traffic. At 1 Cheddar each that is the size of a Medium fare, so blasting is a real second income and not a rounding error.


### Enforcers and encounters

Heat is removed from deliveries and from the score (Nate, T-069 build 6 playtest, and it comes back only in free roam, see Free-roam heat, T-158: "remove the heat system, and add triggers to the level that cause enforcers to show up"). That means no heat stars, no heat-driven spawns, no heat penalties and no CbHeat (CbHurt stays). Enforcers are now mandatory, authored encounters. All numbers are TUNE and exposed as tunables (Director numbers from the round 7 spec).

Enforcer behaviour (rebuilt in round 2, unchanged):
- In front, not behind: Enforcers come from ahead, slow to match the player's speed and hold station about 60 to 90 m ahead, staggered across lanes. They face back toward Pip and shoot backwards (5 hull per bolt hit, TUNE). The shots are visible, dodgeable bolts and can be shot down.
- A Warp breaks their station-keeping. They fall behind, then catch up and re-take station ahead over about 4 seconds.
- Enforcers can be destroyed. A saucer takes 6 hits (25 scrap) and a cruiser takes 12 (60 scrap). They say "Please stop that" while it happens.
- No ramming (Nate, T-069 playtest). Enforcers vanish when the level ends.

Enforcers in the city (T-155, Nate approved Option B). Enforcer patrol packs roam their precinct districts, and a few fixed encounters stay (roadblocks, stakeouts, police stations, on-ramps). The tractor beam, parry, lockdown, mash boost and scrap rules below are unchanged. What changes is where a wave comes from:
- A wave forms **ahead of the player's heading** from a nearby precinct tower, so it works for any route. It handles the player turning around, and the survivors give up after EncounterMaxSec or when the player outruns them.
- Precincts and patrol routes are placed on the route graph. A restricted district has heavier patrols (a soft wall instead of a hard one).
- Enforcers are in the air with the saucer (patrol saucers and cruisers) and may also drive on the ground at checkpoints. Buildings block beams (a cruiser needs a line of sight).
- Free roam (T-158): there is no chase toggle. Patrols ignore a peaceful player, and trouble raises heat, which makes them engage (see Free-roam heat). The player can avoid the patrols or fight for scrap.
- Deliveries (T-158): Enforcers are always part of a delivery, as authored encounters and patrols on the route.
- The Understreet keeps the spline triggers below.

Encounter triggers (Understreet tunnels, and fixed set pieces):
- A placeable EnforcerEncounter actor sits at a distance along the tunnel spline. When the ship passes it, a wave spawns. A wave lists its saucers and cruisers, an entry style, a side and spawn delays.
- A wave ends when everything in it is destroyed, or after EncounterMaxSec = 25 s. The survivors then peel away.
- Only one wave runs at once. A new trigger waits until the current wave ends, for up to 5 s, then spawns anyway.
- Speed bonus: if the ship is going at least 1.2 times cruise when it triggers a wave, EncounterSpeedBonusSaucers = 1 extra saucer joins it. This is not a penalty for speed. It means more targets and more scrap.
- Encounters are mandatory: they cannot be skipped by flying past. The ship can destroy the wave, outlast it (25 s) or Warp away from it.

Entry styles (Director proposal for Nate; all four are built in round 7):
1. **Stakeout:** saucers parked in alcoves or behind billboards on the tunnel wall. Their lights come on 1 s before they launch as the ship passes, and they slot in ahead. Sign: "NOT A STAKEOUT".
2. **Police station (checkpoint):** a lit station structure on the shell with a "SLOW DOWN" sign. A larger squad pulls out of it into the lanes ahead, including the first cruiser.
3. **Roadblock:** two cruisers parked across the lanes, leaving a gap, with saucers. The player shoots through or threads the gap. The cruisers start their beam charges as the ship approaches.
4. **On-ramp merge:** a side tube merges into the tunnel. A patrol joins from it beside the ship, then moves ahead.

Further ideas, not built in round 7:
- A speed-trap camera that calls in a squad when the ship passes it fast.
- A high-speed chase finale near the customer exit.
- Enforcers escorting a "confiscated pizza" convoy that can be blasted for bonus scrap.
- A rival delivery driver.

Tractor beam: lockdown and escape (Nate, T-069 build 6 playtest: "make the enforcers slow you down and lock you in place, slowly dealing damage over time to your hull... You have to break free by rapidly tapping the boost button, or you can spend a warp to escape if you have one charged."):
- Charge (unchanged): a cruiser on station starts a 3 second charge, shown as an on-screen countdown ring over the cruiser plus a HUD warning. The beam reaches 80 m (TUNE). Destroying the cruiser during the charge cancels it. A cruiser starts a charge once it is on station (roadblock cruisers start as the ship approaches), and again BeamCooldownSec after a beam ends (Director confirmed).
- Parry: if a Parry shield is up when the beam connects, it is a perfect parry (see Parry below). The beam never locks the ship.
- Lockdown: when the beam connects and is not parried, Lockdown starts.
  - No control. Steering, roll, thrust, boost-as-speed and the laser are all disabled.
  - Speed. The ship eases to cruise speed (11000) over 0.5 s. The cruiser matches it and holds 60 m ahead, with the beam visible between them.
  - Damage. LockdownDamagePerSec = 5 percent of max hull per second.
  - HUD. "MASH BOOST!" with a break-free bar, and "or WARP (X)" when a Warp is banked.
- Break free by mashing boost: each boost press adds BreakPerTap = 0.15 (T-092 review; 0.12 was too slow). The bar decays at BreakDecayPerSec = 0.35. At 1.0 the beam snaps. About 6 taps per second breaks free in about 1.7 s.
- Break free with a Warp: press X with a Warp banked. The beam breaks and the Warp fires as normal.
- After breaking free: BeamImmunitySec = 1.5 s of immunity from beams, and the cruiser's beam recharges after BeamCooldownSec = 6 s.
- Failing: a lockdown can still end the run, but only if the hull hits 0, which is the normal wreck.
- Removed: the instant game-over capture, and the roll and ability evade i-frames against the beam (EvadeWindowSec and the "Roll... NOW!" cue).

Parry (Nate, T-069 build 6 playtest: "a 0.2 second shield that reflects tractor beams and destroys the enforcer that shot it if timed correctly (perfect parry). It should consume boost meter but only if the parry isnt timed correctly."):
- Press Y (R on keyboard) to raise a shield for ParryWindowSec = 0.2 s, with a quick bubble flash. ParryCooldownSec = 0.4 s runs from the end of the window.
- Perfect parry: a tractor beam connects while the shield is up. The beam reflects back along its line and that cruiser is destroyed, dropping its scrap. The parry gives the style gain (+30, chain-scaled, see Style drive and Warp), and a short bullet-time flash (the Perfect Dodge slow motion: 0.3 for 0.4 s real time). There is no "PERFECT PARRY!" HUD pop (T-154: the reflected beam and the destroyed cruiser already show it). A perfect parry costs nothing.
- Mistimed parry: no beam connects during the window. It costs ParryMissBoostCost = 15 percent of the boost meter. If the meter holds less than that, the parry still fires and the meter goes to 0. The usual lockout rules apply.
- Cue: the beam countdown shows "PARRY... NOW!" while ParryCueSec = 0.35 s or less remains (TUNE). That is early enough that pressing Y on reaction (about 0.15 to 0.25 s later) puts the 0.2 s shield over the moment the beam connects. This replaces the old roll cue.
- Scope: the parry only affects tractor beams. Enforcer bolts are unchanged.

### Free-roam heat (T-158)

Nate, on the M4 plan: enforcer behaviour is required during delivery missions and optional in free roam, but it is not a toggle. It uses the heat system, where attacking ships or Enforcers and causing trouble makes them engage the player, and heat is lost by disengaging or losing the Enforcers. This brings back the M2 heat idea (a wanted level that rises with offences and decays when the player behaves, removed in round 7, T-089) and adapts it to the open city. Heat is a free-roam system: it never touches a delivery's score, rating or review (the round 7 rule stands). All numbers are TUNE and exposed as tunables.

**Enforcers in deliveries.** Enforcers are always part of a delivery. Authored encounters (roadblocks, stakeouts, police stations, on-ramps) sit on the route as set pieces, and patrol packs roam the districts the route crosses, exactly as in Enforcers and encounters. They do not depend on heat, they cannot be switched off, and they cannot be skipped. A delivery is the "required" Enforcer experience; free roam is the "optional" one.

**Free roam: Enforcers respond to trouble.** Patrols still roam their precinct districts in free roam. At heat 0 a patrol ignores the player: it flies its route, and the player can pass, race it or leave it alone. Enforcers only engage once heat is above 0. Peaceful play is a valid way to roam. There is no Options toggle for the chase.

**What raises heat.** Heat is a meter from 0 to 100 (HeatMax, TUNE). Offences add to it:
| Offence | Heat added (TUNE) |
| --- | --- |
| Shooting a civilian or cargo ship (per hit) | +4 |
| Wrecking a civilian or cargo ship | +10 |
| Ramming a civilian or cargo ship (a collision at speed) | +8 |
| Shooting an Enforcer (per hit) | +6 |
| Wrecking an Enforcer | +15 on top |
| A reckless crash: a head-on or hard wall hit (see World collision), or a crash into a Plorzod's or a landmark | +6 |
| Flying in restricted airspace | +5 per second while inside |
| Wrecking cargo drops or the cargo cloud of a hauler | +3 |
Destroying debris and asteroids is free, and so are grazes, near misses and boosting. Hits on a patrol that is already chasing the player add heat as normal, so a long fight keeps the meter high. Pillar 2 still holds: blasting always pays scrap. Heat is the price of the fight in free roam, not a penalty on the score.

**Heat levels and the Enforcer response.** The meter has three levels (thresholds are TUNE). Each level keeps the round 7 Enforcer behaviour: they form ahead of the player, hold station ahead and face back, and use the same saucer, cruiser, parry, lockdown and scrap rules.
| Level | Meter | Enforcer response |
| --- | --- | --- |
| 0 Calm | below 20 | Patrols ignore the player. |
| 1 Noticed | 20 to 49 | The nearest patrol turns and matches the player's speed. Its radio chatter starts ("Please stop that"). It does not shoot. |
| 2 Pursuit | 50 to 79 | A full wave forms ahead from the nearest precinct tower, 2 saucers (TUNE). They shoot (5 hull a bolt, TUNE), and a second patrol joins from the next precinct. |
| 3 Lockdown | 80 to 100 | A larger wave with a cruiser (up to 3 saucers and 1 cruiser, TUNE). The cruiser starts the tractor-beam charge and can lock the ship down (mash boost, parry or Warp to break it, see Enforcers and encounters). Nearby precinct towers send reinforcements, up to EncounterMaxActive = 8 Enforcers (TUNE). |
Raising heat across a threshold sends the response in at once. Dropping below it lets the extra units peel away. One wave can run at a time per precinct, and the survivors give up as in a normal encounter (see below).

**How heat drops.** Heat is lost by getting away from the Enforcers. All rates are TUNE.
- **Time:** after HeatCalmSec = 6 s with no offence, heat falls by 4 per second.
- **Disengaging:** while no Enforcer has a line of sight to the ship, the fall is doubled (8 per second). Buildings block sight, so ducking behind a tower counts.
- **Outrunning:** an Enforcer that is more than 300 m from the ship (TUNE) gives up, and the meter falls by 10 once for each one that does. The Warp breaks their station-keeping and so is a good escape.
- **Hiding:** inside a narrow alley (too tight for a wave to form, TUNE) or an Understreet tunnel, Enforcers cannot follow in a wave (they peel away at the mouth). Inside either, heat falls at triple the base rate (12 per second) once the ship is out of sight.
- **Destroying the wave:** wrecking every Enforcer chasing the player ends the pursuit, but the kills added heat, so the meter stays high and the next patrol comes. Fighting is a valid choice that costs time later.
- **Plorzod's:** a Plorzod's is a safe zone. Enforcers will not enter 150 m (TUNE) of it, and heat falls at triple the base rate inside. Landing there clears it fast.
- **Respawn:** a wrecked ship respawns at the nearest open Plorzod's with heat at 0.
- Leaving a restricted district stops its heat gain. It does not clear the meter.
A pursuit ends when heat is at 0 and no Enforcer is within 300 m. EncounterMaxSec (25 s) still ends a single wave, but at level 2 or 3 a fresh wave forms ahead as long as heat stays high, so the player has to lose them, not just outlast one.

**The HUD (techline style, T-154 pop-up rules).** Heat is shown on a thin techline bar, the same line weight and segmented style as the laser coil bar and the Mega meter, stacked directly above the coil bar at bottom left. It has 10 segments (TUNE) and three tick marks at the level thresholds. It fills red-orange and the bar pulses once when a level is crossed. It is hidden at heat 0 and fades in at the first offence. A small siren icon sits at its left end, no number and no label. **No text pop-ups:** there is no "Wanted" banner, no star counter and no "Heat Up!" message. The Enforcer edge arrows (while a wave is running) and the sirens carry the rest. A faint red vignette edge and a siren loop that builds with the level are future sound and VFX work (the later feedback pass, T-154). During a delivery the heat bar is hidden. If a delivery starts while hot (see below), it stays visible until it falls to 0.

**Heat and a delivery started while hot.** Default (Writer proposal, TUNE): the order board is at a Plorzod's, a safe zone, so heat is normally already falling when the player takes an order. If it is not zero, it carries into the delivery, capped at level 1 (HeatDeliveryCap = 49). It decays as usual, and while it lasts one extra patrol follows the courier, on top of the authored encounters. The delivery's timer, score and review do not read heat. Heat does not rise during a delivery: offences there still pay scrap and still have no score cost, so the round 7 rule is untouched. This is an open question for Nate (see the handoff).

### Style drive and Warp

Round 7 (Nate, T-069 build 6 playtest: "only increase from near misses, perfect dodges, and perfect parries. Near misses should increase it the least. Successful chained perfect dodges and parries should be worth more... Running into other ships should decrease the meter. The reward is the warp ability."). The style meter fills from three skilled actions only and has one reward, a banked Warp. All numbers are TUNE and exposed as tunables.
- Gains: near miss +4 (passing within about 3 m of a ship or hazard at speed), Perfect Dodge +20, Perfect Parry +30.
- Chain: a Perfect Dodge or Perfect Parry within StyleChainWindowSec = 4 s of the previous one is a chain step. Each step multiplies the gain by 1 + 0.5 times the steps so far, capped at 3 times. Example: the third Perfect Dodge in a chain is worth +40, and the third Perfect Parry is worth +60. Near misses neither count as a chain step nor break the chain. The HUD shows "Chain xN".
- Loss: colliding with any traffic object or Enforcer costs 15 and breaks the chain. Wall scrapes do not cost meter.
- Nothing else charges it. Boost gates, laser kills, the cargo cloud and barrel roll gaps are no longer sources. This keeps blasting and weaving earning different things.
- Reward: when the meter fills (100) it banks one Warp charge, up to MaxWarpCharges = 1, and the meter resets to 0. While a charge is banked, the meter keeps filling but caps at full.
- Fire the banked Warp with X / F. It needs a banked charge. The Style capacitor upgrade makes each gain bigger (Writer proposal).
Perfect Dodge (T-069 build 2, trigger rebuilt in round 4; numbers TUNE):
- Trigger: each frame the game predicts collisions with every live traffic object, hazard and Enforcer, using the ship's current position and real velocity, each object's own velocity and the sphere radii. If the closest approach within the next 0.3 seconds (PerfectDodgeLookaheadSec) is a hit, that object is a threat. If the player starts a barrel roll, or starts a thrust (the frame the thrust input begins), while an object is a threat, and the ship then passes that object without touching it, that is a Perfect Dodge. The input must come after the threat was first predicted, and the predicted hit must not have happened yet.
- Not a Perfect Dodge: dodging by plain steering with no roll or thrust input; a roll or thrust started when nothing was predicted to hit; a collision that happens anyway.
- A Perfect Dodge replaces the near miss for that object. The ordinary near miss stays at 300 cm for close passes that are not Perfect Dodges.
- Reward: +20 style (chain-scaled, it was +40 before round 7), a speed burst (speed set to at least boost speed for 1.0 second, without draining the meter), and the bullet time. There is no "Perfect Dodge!" HUD pop (T-154: the bullet time and the burst already show it); sound and VFX will carry the feedback later.
- Bullet time: global time dilation of 0.3 for 0.6 seconds of real time, easing back to 1.0 over the last 0.15 seconds. Timers that run in game time (the delivery timer and Extra Crispy) slow down too.
- Cooldown: 2.0 seconds of real time between Perfect Dodges, so bullet time cannot chain endlessly.
- Dodge Momentum (T-150): a Perfect Dodge also shortens the barrel roll cooldown from 0.6 s to 0.15 s for 3.0 s (TUNE), so the next roll is ready at once (see Controls, Thruster maneuvers).
- Accessibility: a "Bullet Time" option (bSlowMoEnabled). When off, the reward is given without the slow motion.
Perfect Parry: the other chain source, +30 style (see Enforcers and encounters, Parry). Its bullet-time flash is 0.3 for 0.4 s of real time.
Warp (the only style ability; the old Warp Drive, adapted; numbers TUNE):
- A jump about 800 m ahead (doubled in T-069 with the speeds, about 7 seconds of cruise), then flight resumes. In an Understreet tunnel it follows the tube's curve. **In the city (T-155)** it jumps forward along the ship's heading to the **last clear point within 800 m** (a ray test), so it never ends inside a wall.
- The ship is invulnerable during the jump and steering is locked for about 1 second. It breaks Enforcer station-keeping.
- Pressing X with a Warp banked during a tractor lockdown breaks the beam and fires the Warp as normal (see Enforcers and encounters).
- It cannot be fired during another Warp. Firing it opens no evade window (the evade window is retired).
Abilities removed in round 7: Blink and Crust Shield. Their code paths, HUD, UI text, ability select (D-pad left / right) and console commands go.

### Rating and reviews

Round 7 (Nate, T-069 build 6 playtest: "The only things that should affect your driver score are speed of the delivery and damage your ship has taken on the job (in-universe reason could be the pizzas get messed up if your ship is taking a beating)."). Every finished level ends with a customer review. The level's score sets the stars.
- Score = TimeLeftSec x TimePointsPerSec (6) + PizzaCondition x ConditionPoints (300). PizzaCondition is 1 minus (hull damage taken this run divided by max hull), clamped to 0..1 (see Hull and fail states). Style, heat, civilians and kills are not in the score. Example: 15 s left with a clean pizza is 90 + 300 = 390. The same run at 50 percent damage is 90 + 150 = 240.
- Stars: each tunnel has score thresholds for 1 to 5 stars. All thresholds are TUNE and are calibrated with the autopilot (CbAuto), and the Programmer reports the measured scores and the thresholds chosen. Calibration targets: a clean, average cruise run (about 15 s left, no damage) is 3 stars; the same with 50 percent damage is 2 stars; the best line with boost and gates, under 10 percent damage, is 5 stars.
- City par (T-155): par is the time to fly the shortest flyable route between the launch and the drop ring at cruise (see City structure, Par time and orders), so the thresholds scale from each order's par instead of being calibrated per tunnel. The autopilot calibrates by route. The review lines add the destination type.
- A failed run (out of time or wrecked) stays 0 stars on the results screen (not delivered). The customer's 1-star review is still added to the driver rating, as before.
- Customer types are reviewers with quirks. Each type applies a multiplier to one score term (see Story Bible, Recurring customer types). Writer proposal (TUNE), reworked for the two remaining score terms: the Clock-Watcher doubles time left and halves pizza condition, the Critic doubles pizza condition and halves time left, the Hangry Hordes do not care about the pizza (it always counts as perfect, condition 1.0), the Sleepy Hermit gets 10 extra seconds (Director, T-103: each quirk shifts what matters but keeps the plain star bars reachable; the multipliers are tunables QuirkTimeMult and QuirkConditionMult per type), the Cheapskate makes every star threshold 10 percent harder, and the Big Spender doubles the tip at 5 stars and gives none below 4 (pay only, the score is plain). In the M2 greybox the customer is none (neutral) and every run uses the plain score.
- Review card: stars, the time left, the pizza condition, "Scrap salvaged: N" with its sale value (1 Cheddar per scrap, banked in the hold and sold in the M3 Garage), two comment lines and 1 to 3 tags.
- Review comments are picked by time and pizza condition only (round 7). One line comes from the time pool (fast, ok, slow) and one from the pizza pool (pristine, dinged, smashed). Cut-offs are TUNE: fast means at least FastTimeFraction of the timer left, slow means under JustInTimeSeconds left; pristine is 0.85 or more, dinged is 0.40 to 0.85, smashed is under 0.40. Comedy angles: a soggy, smashed or "folded in half" pizza when the condition is low (the pepperoni is in the box lid), and praise for speed. Kills, style, heat and civilians never change a review. The text comes from the Script pools (REV_TIME_ and REV_PZ_).
- Tags (1 to 3): Fast, Just in time, Perfect pie, Clean flying, Dented box, Soggy, Folded in half, Still warm, or on a fail Exploded and Late. The tag rules follow the same time and condition cut-offs.
- The driver rating is the average of the last 20 reviews (stars, including fails). It starts at 3.0 with 5 placeholder reviews (Writer proposal, TUNE). It shows on the Profile screen with the review history, best and worst reviews and the rating trend.
- Pay: Pay = round((fare + tip) x rating multiplier), plus scrap sold separately. The multiplier runs from 0.6x at a rating of 1.0 to 1.4x at 5.0, in a straight line: 0.6 + 0.2 x (rating - 1) (the plan gives the end points). The M3 formula, fares and a worked example are in Payout and driver rating (M3).
- Fare: the M2 fares were Easy 100, Medium 200, Hard 400. For M3 each tunnel has its own small fare, Cheddar Reach Run 40, Sauce Nebula Bypass 70, Pepperoni Rings Loop 110 (TUNE, see Payout and driver rating (M3)).
- Tip: the stars also set a tip, as a share of fare (the old tip curve reused, Writer proposal): 5 stars 100 percent, 4 stars 60, 3 stars 30, 2 stars 10, 1 star 0. The rating multiplier applies to fare plus tip.
- The payout screen counts the fare and tip up, then shows the multiplier, the total and the scrap salvaged (see Payout and driver rating (M3)).

### Boost, Extra Crispy and Boost gates

Movement is the core of the loop (Nate, T-027 playtest: "traversal/movement is key to making this gameplay loop feel fun"). The M1 movement work carries over unchanged, and the Pepperoni Rings become boost gates. All numbers are TUNE.
Boost meter:
- Speeds (doubled in T-069, Nate: "doubling the speed of everything"): cruise top speed is 11000 cm/s, reached on its own (T-043). Boost accelerates the ship to boost speed, 16500 cm/s (still 1.5 times cruise). Boost works at any time.
- The meter drains at 0.125 per second while boosting (8 seconds from full) and refills at 0.05 per second whenever the ship is not actually boosting (20 seconds from empty). The slow refill always runs, including while the player holds boost in the Recharging lockout. The reuse threshold is 25 percent.
- At empty the meter shows "Boost Empty", then "Recharging" until it refills to 25 percent, when it flashes once and is usable again. If boost is still held when the meter reaches 25 percent, boost starts at once. Boost tank upgrades make the bar longer and faster to refill.
Extra Crispy (the held-speed state, Nate's T-027 idea):
- Entering: when the ship's speed reaches 95 percent of boost speed (15675 cm/s) while boosting, or when it flies through a boost gate, the ship goes Extra Crispy.
- While Extra Crispy the ship holds boost speed (16500 cm/s) for 2.5 seconds, with or without boosting. A hold gained from a boost gate is shorter, 1.5 seconds (see Boost gates). If the player lets go of boost, the meter stops draining and the speed carries on for free.
- After the hold the ship eases over 1.5 seconds toward its normal target: cruise (11000 cm/s), or the drift speed if the player is braking.
- Boosting during the state still drains the meter but does not extend the hold. The best play is to enter, let go, and aim for the next gate.
- Re-entering: if the player boosts back up to 15675 cm/s while easing down, the state starts again with a fresh 2.5 second hold. Flying through a gate starts it again with the gate's 1.5 second hold.
- Ending early: a collision that costs speed (see Traffic and obstacles), or Brake, ends the state at once, and the ship eases to its lower speed. Maneuvers (barrel roll, roll, level out) do not end it.
- Feedback: a HUD "Extra Crispy" badge with a ring that drains with the remaining hold time, then "Cooling Down". A long flame trail, FOV at 100 degrees once at boost speed, a strong whoosh and a short radial blur. Shake and blur follow the existing reduce options.
Boost gates (converted from Pepperoni Rings):
- Large glowing hoops (about 18 m across, TUNE; it was about 40 m. Nate, T-069 playtest: "Boost gates are too large and easy to chain together"): pepperoni red with a melted-cheese glow, floating along the lanes. Flying through the opening collects the gate.
- Each gate gives three things: +10 percent of the boost meter (capped at full), an instant Extra Crispy with a 1.5 second hold (it was 2.5 s, T-069), a speed ramp (T-069 build 2, Nate, T-069 build 2 playtest: "After hitting a boost ring, make the ship speed ramp up over a short period instead of immediately jumping to extra crispy speed. It is jarring hitting a boost ring now when going slow."; the ship eases from its current speed up to boost speed with an ease-out, TUNE. Round 4, Nate, T-069 build 3 playtest: the ramp starts gently and its length scales with the speed gap, interpolated linearly by gap. Round 5, Nate, T-069 build 4 playtest, made it quicker and punchier: the length runs from 0.3 seconds (GateRampSecMin) for cruise to boost up to 0.45 seconds (GateRampSecMax) from drift speed or below; the shape eases in for the first 0.05 seconds, so there is no single-frame acceleration spike, and then eases out, so most of the speed gain lands early; the camera adds an acceleration kick (see Camera); the state, HUD, meter tick and hold timer still start at once, and the 1.5 second hold counts from the gate).
- If the ship is already Extra Crispy, the gate instead adds 1.5 seconds to the remaining hold. The remaining hold is capped at 6 seconds.
- A gate taken during Recharging counts toward the 25 percent needed to unlock boost.
- A collected gate dims for the rest of the run (there is no respawn: a level is one run).
- Placement (T-069, TUNE): gates are laid in chains, but each next gate is offset by a lane or set at a different height, and spaced about 2 to 3 seconds apart at boost speed (about 330 to 500 m). Keeping a chain needs steering, a barrel roll or a well-timed boost, not just holding a line. 1.5 seconds at 16500 cm/s is only about 250 m, so the longer gaps need a boost to bridge them. Gates show a small marker only within 400 m (TUNE), never edge arrows.
- Gates cannot be shot (the laser passes through them).
Why it works: the player boosts to enter the state, lets go, uses the free speed to dive for the next gate, and keeps the speed up. The meter refills slowly in between and the gates feed it. A skilled player chains gates and stays Extra Crispy through long stretches of a tunnel. Kills feed the meter too (see Laser), so blasting is a second way to stay fast. This is the "faster is better" link.
Tuning note: the timer uses cruise speed (11000 cm/s), so gates and Extra Crispy are what turn a 3-star run into a 5-star run.

#### Slice gates (angled boost gates, T-150)

Nate (T-147 playtest notes): "We should make new boost gates that you have to pass through with your ship at a certain angle of rotation, to encourage the player to rotate throughout the level. Entering them at the wrong angle doesn't give boost meter or a speed boost." All numbers are TUNE and exposed as tunables. Items marked Writer proposal need a Director check.
- What it is: a second kind of boost gate, the **Slice gate** (a pizza-cutter slot). Round gates stay as they are. A Slice gate is a long, narrow oval frame (about 30 m by 12 m, TUNE) instead of a round hoop, tilted to a marked roll angle. The top of the frame carries a pizza-slice notch that marks "the topper goes this way up". Same pepperoni red and cheese glow as a round gate, so it reads as a boost gate first.
- The rule: the ship must fly through the opening (the same pass-through check as a round gate) with its roll within SliceToleranceDeg = 25 degrees (TUNE) of the gate's marked angle, measured when the ship crosses the gate plane. The angle is the ship's roll about its own forward axis, measured against the gate's own up direction (which follows the tunnel spline), so it works on a bend, on a climb or after a loop. The roll that counts is the ship's real roll: manual roll (Q / E, bumpers), the barrel roll's spin and Level out all change it. The cosmetic turn lean does not.
- Why it fits the flight model: there is no roll auto-level (T-039), so the ship keeps the roll it has. A gate set 60 degrees to the right needs the player to roll there and hold it, which is the point. A barrel roll also works as a timed skill shot, because a 360 degree spin in 0.6 s passes through every angle once. It is allowed but never required.
- Reward (Writer proposal, TUNE): a little better than a round gate, because it asks for more. +15 percent of the boost meter (a round gate gives +10), an instant Extra Crispy with a 2.0 second hold (a round gate gives 1.5 s), the same speed ramp and camera kick, and 2.0 s added to a hold already running (the 6 second cap stays). It shows a "+15%" tick on the boost bar and no "Slice!" pop text (T-154: no new pop-ups; the gate flash, the speed ramp and later sound and VFX tell the player). It does not charge the style meter (style still comes only from near misses, perfect dodges and perfect parries).
- Wrong angle: no boost meter, no Extra Crispy, no speed ramp. There is no other penalty: no hull, no speed loss, no style loss. The player only loses the reward, which is already a cost in a game where every second counts. The frame flashes red-orange and plays a flat "thunk". There is no "Wrong Angle" text (T-154). The missed gate dims like a collected one (a level is one run, no respawn).
- No "Almost!" band (T-154, Nate: no more pop-up texts like "Almost"): there is no near-miss on the angle, no arrow and no half reward. Inside SliceToleranceDeg the gate pays, outside it pays nothing. SliceNearMissDeg is removed. The roll guide (see HUD) is the only teaching aid, and sound and VFX will make a miss obvious later.
- Direction: the gate accepts only its marked angle, not that angle plus 180 degrees, because the notch marks the top. A gate with the notch at the bottom is a legal "fly upside down" gate. Open question: accept both for easier play.
- How the angle is shown (inside the 400 m marker range, TUNE):
  - The frame is tilted to the required angle with the notch at its top. From any distance the long axis tells the player how much to roll.
  - A ghost outline of the Crust Bucket in the opening, tilted to the required roll, appears from 250 m (TUNE).
  - A roll guide on the HUD (see HUD): a thin techline arc around the reticle with a tick for the ship's current roll and a notch for the next Slice gate's roll. When the tick is inside the tolerance, the arc and the gate frame both turn green-gold, and the tick sits inside the notch, so the signal does not rely on colour alone.
  - From 150 m (TUNE) the frame glows steadily when the ship is aligned and flickers when it is not.
- Placement rules (Writer proposal, TUNE):
  - Slice gates replace some gates in the chains, they are not extra. At most 1 gate in 3 of a chain is a Slice gate, and a chain never starts with one. The gate counts of the retired M3 tunnels (see City structure, Retired: the M3 tunnel levels) do not change.
  - Teaching: Cheddar Reach Run gets none or one, at an easy angle of 30 degrees or less. Sauce Nebula Bypass gets 3 to 4 at angles up to 60 degrees. Pepperoni Rings Loop gets 6 to 8 at angles up to 90 degrees. This is the Director's call and it adds no new content type to the slice beyond the gate itself.
  - Angles: consecutive Slice gates in a chain differ by at most 90 degrees (TUNE), at the usual 2 to 3 seconds apart at boost speed. The Programmer measures the real manual roll rate, and the step must be lowered if the roll cannot keep up.
  - Never in the first 10 seconds, never in the last 150 m, never within 4 seconds of an Enforcer wave starting (TUNE), and never in a pinch where the ship needs the full width to thread.
  - Every Slice gate needs a clear, safe approach: no avoid-only object in the 150 m before it. The lazy line flies past it and loses only the bonus.
  - Offset each gate from the last by a lane or a height, like round gates.
- Accessibility: a "Gate Angle Assist" option widens the tolerance to 40 degrees (TUNE). The HUD roll guide stays on either way.
- Tests and autopilot: the autopilot (CbAuto) takes a Slice gate only when its roll is inside the tolerance, so the calibrated star thresholds include them.

### HUD

Always:
- Timer: a pizza-shaped clock that gets burnt-looking as time runs out, top centre, with a number. Always on screen from launch (Pillar 1).
- Pizza condition bar (round 7, the old hull bar relabelled "Pizza condition"): a bar with the number. A hit shows a pizza-themed cue ("Cheese Slid!", "Toppings Everywhere!", "Folded in Half!" as it falls), and "Pizza Critical" shows when it is low. The art comes later.
- Scrap counter: a number with a pop ("Scrap!") on each pickup.
- Style meter: a bar with the Warp icon and a "Chain xN" readout while a chain is live. It flashes and reads "Warp Charged! (X)" when a Warp is banked, and then it only caps at full. A collision shows "Style Lost!".
- Laser coil bar: shows the laser's overheat. "Overheated" when locked out.
- Boost meter: a bar near the bottom centre. "Boost Ready" when usable; it drains while boosting; at empty it shows "Boost Empty", then "Recharging" until 25 percent, when it flashes once. A boost gate pops the bar with a "+10%" tick. A mistimed parry flashes the bar with its 15 percent cost.
- Extra Crispy badge: while the held-speed state is active, a flaming badge above the boost bar with a draining ring. "Cooling Down" during the ease-down.
- Destination marker (T-155): replaces the progress bar. A marker on the beacon and the drop ring shows the direction and the distance to the customer, always on (see Wayfinding). Inside an Understreet tunnel the old progress line along the tube is used.
- Heat bar (T-158, free roam): a thin techline bar above the laser coil bar, no text. See Free-roam heat.
- Minimap (T-155, in scope): a small map on the HUD with the nearby streets, the destination direction, the route, and nearby gates and Enforcers. A toggle in Options hides it. The full city map opens with its own button and from the pause menu (see Screens and flow).
- Route trail (T-155): a short ribbon of light arrows 3 seconds ahead on the recommended route, on by default, with an Options toggle.
- Gate markers: boost gates within 400 m show a small marker dot, and gate lines show as a ribbon on the minimap. No edge arrows.
- Enforcer indicators: an arrow at the screen edge for an Enforcer that is off screen, while a wave is running. Enforcers hold station ahead, so most are on screen. "Enforcers Ahead!" pops when a wave spawns.
- Lock-on bracket (T-069): a bracket on the target under the reticle that closes in over the 0.4 s it takes to build a lock, then shows a solid "Locked" state. A "Lock Lost" flicker when the lock breaks. Indestructible objects never show a bracket.
- Beam countdown (T-069): when a cruiser starts its 3 second charge, a countdown ring closes over the cruiser and a HUD warning ("Tractor Beam Incoming!") shows. While 0.35 seconds or less remains (ParryCueSec) it reads "PARRY... NOW!" (this replaced "Roll... NOW!" in round 7).
- Parry: a bubble flash when raised, and the bullet-time flash on a perfect parry (no "PERFECT PARRY!" text, T-154). "Parry Missed" shows on a mistimed one.
- Lockdown panel: "Tractor Lockdown!", "MASH BOOST!" with the break-free bar, and "or WARP (X)" beside it when a Warp is banked. "Beam Snapped!" when it breaks.
- Pops: a kill shows a small boost-refill tick on the boost bar and a scrap pop. A Perfect Dodge shows no pop text, only the bullet time (T-154). Not enough boost for a roll or thruster flashes the boost meter with "Not Enough Boost!".
- Control hints: the on-screen hints show Warp (X / F), Parry (Y / R) and Retry (Back / Backspace). R no longer retries.
- Mega meter (T-150, see Mega laser): a thin techline bar, the same line weight and segmented style as the laser coil bar, placed directly under the coil bar at bottom left. A small "MEGA" label and a beam icon sit at its left end. It is split into 10 segments (TUNE) and fills as the regular laser kills things, with a small tick on each kill that adds charge. When it is full, the whole bar brightens to the laser colour, pulses and thickens, and the "MEGA" label changes to the bound input icon (D-pad up / G). There is no "MEGA READY" pop text (T-154), and the ready state never uses colour alone: the bar also thickens and the icon appears. While the beam is firing the bar drains over the 2.5 s duration with "MEGA" flashing, and then it resets to empty. During a lockdown a full bar stays full and dims.
- Roll guide (T-150, see Slice gates): a thin techline arc around the reticle that appears only when a Slice gate is within 400 m (TUNE). A tick shows the ship's roll, and a notch shows the gate's required roll. The tick sits inside the notch and the arc turns green-gold when it is within tolerance. No text pops when the gate is passed (T-154).
- Barrel roll: no ready indicator (T-154, Nate: the player should learn it intuitively). There is no pip, no cooldown arc and no Dodge Momentum arc. "Not Enough Boost!" still flashes the boost meter when a roll is refused, because that is a rule the player cannot guess.
- Removed pop-ups (T-154, Nate: "all of these are evident in other ways"): "Barrel Roll!" (and the "Roll Through!" style text), "Perfect Dodge!", "PERFECT PARRY!" and "Slowed Down!". The bullet time, the reflected beam, the speed change and the ship's own motion already show these things. **Kept: "Near Miss!" and "MASH BOOST!"** because the player cannot tell these from the world. No new pop-up texts are added for the T-150 features.
- Future feedback (T-154): sound cues and visual effects will replace the removed pop-ups and make the T-150 features readable (mega meter, gate hits and misses, dodges, parries). That is a later pass with the Composer and the Artist. Until then these moments have no text.
- Control hints (T-150): the hints add Mega laser (D-pad up / G) while the meter is full. They are button hints, not a "ready" message, and they never mention the barrel roll.
- Radio subtitle: one line at the bottom for radio and Enforcer chatter.
Review and fail screens:
- Review card, stars, time left, pizza condition, "Scrap salvaged: N" and its sale value, two review lines, tags, Cheddar payout and driver rating change. Back (Backspace on keyboard) restarts at once. See Rating and reviews.

### Decisions on the T-150 open questions (T-154, Nate approved with the Writer defaults)

Nate approved the T-150 pass with the defaults below. Where he said more, his words are quoted. Nothing here changes the pitch or the pillars.
1. **Mega laser input: D-pad up (gamepad), G or middle mouse button (keyboard and mouse).** Decided. A tap, not a hold. The alternatives (R3, LB+RB, a deep R2 pull, D-pad left or right) are dropped.
2. **The mega vaporises avoid-only hazards** (large asteroids and star cruisers): yes, with no scrap and no charge. Decided.
3. **A banked mega does not break a tractor lockdown.** Decided.
4. **Mega kills pay scrap as normal, with no boost refill, no score and no style.** Decided.
5. **Dodge Momentum opens on a perfect dodge only,** not on a perfect parry. Decided.
6. **Dodge Momentum cuts the cooldown only** (0.6 s to 0.15 s for 3.0 s), not the 10 percent boost cost. Decided.
7. **Slice gates:** tolerance 25 degrees, accepts only the marked angle (the notch marks the top), the reward of +15 percent meter and a 2.0 s hold, and the counts per tunnel (none or 1 in Cheddar Reach Run, 3 to 4 in Sauce Nebula Bypass, 6 to 8 in Pepperoni Rings Loop, replacing some round gates). Decided. The "Almost!" band and any half reward are cancelled (Nate: no more pop-up texts like "Almost").
8. **Mega beyond M3:** not upgradeable in the Garage and no carry-over between tunnels. Decided.
9. **Scope:** the three T-150 features (Dodge Momentum, Slice gates, the mega) stay as written. The Director owns which milestone they land in.
10. **Script and UI text:** the new HUD words ("Slice!", "Almost!", "Wrong Angle", "MEGA READY", "Dodge Momentum") are all cancelled, so none go into the Script. Only the "Gate Angle Assist" option label and control-hint text are needed. "Mega can clear this" is also not written: the beam-opens-a-shortcut idea is shown by level design, not text.
11. **Barrel roll feedback (new, T-154):** no ready indicator and no pop-ups for barrel roll, perfect dodge, perfect parry or slowed down. Near Miss and Mash Boost stay. Sound and VFX replace them later.

### Currency and the Garage

M3 doc pass (T-095). Everything below is first-pass and marked TUNE where it is a number. Items for the Director or Nate are marked "Director to confirm".

- Currency: Cheddar. Earned from fare and tip, and from selling scrap (1 Cheddar per scrap). One currency only (no premium currency, no real-money store). The pay maths is in Payout and driver rating (M3) below.
- Where it is spent: the Garage, a menu screen with 3 tabs in M3: Upgrades, Paint and Parts (cosmetics) and Sell Scrap. There is no abilities tab, because the Warp is the only ability and it is earned, not bought. The Wardrobe (courier cosmetics) and the Style capacitor upgrade are deferred past M3 (stretch). The Garage is a menu, not a flyable hub (open question 5). The mechanic who runs it is Wrench-Wrench (see Story Bible).
- Other menu screens: the Profile (driver rating, review history), the city map (districts, Plorzod's and shortcuts, see City structure) and Options. The flow between all of them is in Screens and flow (M3).
- Prices are first-pass. A new player earns about 300 to 500 Cheddar over the first three tunnels (TUNE), enough for one level 1 upgrade (150) and a cheap cosmetic (100 to 200). Every upgrade level costs 150, 300, 600, 1,200, 2,400 (TUNE). Cosmetics span cheap to prestige.
- Total to buy everything in the M3 shop: 32,550 for all 7 upgrades at level 5 (7 x 4,650) and 5,920 for the 12 cosmetics. A slice player sees only the first two or three levels of each upgrade; the top levels are for the post-slice grind. Decision (Director, T-095): keep 150 to 2,400 for now, marked TUNE for the M5 balance pass. The slice only needs a player to afford 1 or 2 upgrades and a cosmetic.
- The Garage never sells anything that changes the score formula directly. Upgrades make the ship better (and a tougher hull does keep the pizza in better condition, see Hull plating), and cosmetics have no stats.
- Style abilities: the Warp is the only one, earned by the style meter and not bought. Blink and Crust Shield were removed in round 7. More abilities after launch are a stretch goal.
- Garage screens, in detail:
  - Upgrades tab: one row per upgrade (7 rows). Each row shows the name, 5 level pips, the current effect and the next level's effect, and the price. Buy opens a confirm (see below). A maxed upgrade shows "Max Level".
  - Paint and Parts tab: five groups (Paint, Decals, Trails, Toppers, Laser colour). Each item shows its name, price and Owned, Equipped or Buy. Selecting an item previews it on the ship, which turns slowly on the Garage pad. Buy then Equip. One item per group is equipped at a time. The equipped set shows on the ship in flight and on the review card.
  - Sell Scrap tab: shows the scrap in the hold and its value, with one Sell All Scrap button. The sale is 1 Cheddar per scrap, no fee. The tab shows the result ("Sold N scrap for N Cheddar") and Wrench-Wrench comments on it.
  - Purchase confirm: a small dialog, "Buy {Item} for {Price} Cheddar?", with Buy and Cancel. A successful purchase plays a cash-register cue and the balance counts down. If the balance is too low the Buy button is greyed and the line "Not enough Cheddar. You need {Need} more." shows. Nothing is refundable (TUNE, Director to confirm).
  - The Cheddar balance and the scrap count show at the top of every menu screen.
- Courier wardrobe (stretch, not M3): suit, visor, headset, hat.

### Garage upgrades (M3)

The 7 upgrades for M3. Each has 5 levels. Level prices are the same for every upgrade (TUNE): 150, 300, 600, 1,200 and 2,400 Cheddar. Every effect below is a number on an existing tunable (the "Tunable" column), applied to the ship when a run starts from the saved upgrade levels. The base values are the current defaults. The Style capacitor is not in M3 (deferred, see Currency and the Garage). All prices are TUNE for the M5 balance pass.

| Upgrade | Tunable(s) | Base | Level 1 | Level 2 | Level 3 | Level 4 | Level 5 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Engine | TopSpeed (cm/s) | 11000 | 11440 | 11880 | 12320 | 12760 | 13200 |
| Engine | BoostSpeed (cm/s), kept at 1.5 x TopSpeed | 16500 | 17160 | 17820 | 18480 | 19140 | 19800 |
| Boost tank | BoostDrainPerSec (lower is longer) | 0.125 | 0.1175 | 0.110 | 0.1025 | 0.095 | 0.0875 |
| Boost tank | BoostRefillPerSec | 0.05 | 0.055 | 0.060 | 0.065 | 0.070 | 0.075 |
| Steering | TurnRate (deg/s) | 63 | 66 | 69 | 72 | 75 | 78 |
| Steering | VelocityLagSec (lower is more grip) | 0.30 | 0.28 | 0.26 | 0.24 | 0.22 | 0.20 |
| Brakes | BrakeDecel (cm/s per s) | 8000 | 8800 | 9600 | 10400 | 11200 | 12000 |
| Hull plating | MaxHull | 100 | 110 | 120 | 130 | 140 | 150 |
| Laser coil | LaserFullSeconds (continuous fire to overheat) | 4.0 | 4.4 | 4.8 | 5.2 | 5.6 | 6.0 |
| Laser coil | LaserCoolPerSec | 0.25 | 0.28 | 0.31 | 0.34 | 0.37 | 0.40 |
| Scrap magnet | ScrapMagnetRadiusCm | 2500 | 3000 | 3500 | 4000 | 4500 | 5000 |
| Scrap magnet | ScrapMissBehindCm | 3000 | 3300 | 3600 | 3900 | 4200 | 4500 |

What each does in play (these are also the "next level" lines the Garage shows):
- Engine: +4 percent top speed and boost speed per level, +20 percent at level 5 (TUNE). This replaces the earlier +6 percent per level proposal: at +6 percent, level 5 cruise (14300) is within 15 percent of the stock boost speed and boost stops mattering (approved by the Director, T-095). The timer still uses the tunnel's own par at 11000 cm/s, so a faster ship finishes with more time left, which is score.
- Boost tank: at level 5 the meter lasts 11.4 s from full (it was 8 s) and refills from empty in 13.3 s (it was 20 s). The 25 percent reuse threshold, gates (+10 percent) and kill refills are unchanged.
- Steering: +24 percent turn rate and tighter drift grip at level 5.
- Brakes: +50 percent brake deceleration at level 5.
- Hull plating: +10 maximum hull per level, +50 at level 5. Because pizza condition is 1 minus damage taken divided by max hull, a tougher hull keeps the pizza better for the same crash, so this one does feed the score (intended: the pizza is protected by the ship).
- Laser coil: heat only. The laser fires 50 percent longer before it overheats at level 5, and it cools 60 percent faster. Bolt damage never changes (Director decision, T-095), so a saucer always takes 6 hits and a cruiser 12.
- Scrap magnet: the pull radius doubles at level 5 (50 m), and chunks can fall further behind before they are lost.

Calibration note (the Programmer's tunnel task reports it): star thresholds are calibrated on the stock ship. A fully upgraded ship will score higher on every tunnel (more time left from Engine, a better pizza from Hull plating). That is the point of upgrades, but the Programmer should report the autopilot score for a stock ship and a level 3 ship and a maxed ship on each tunnel, so we can see whether a maxed ship gets 5 stars on autopilot. If it does, either accept it as the power fantasy or add a rule that the 5-star threshold is set from the average of the stock and maxed best lines.

### Starter cosmetics (M3)

The starter cosmetics for M3: 12 items, no stats (TUNE on every price). The default look of each group is free and always owned: Plorzod Orange paint, no decal, the standard exhaust trail, the stock Plorzod's topper and the red laser. Cheap items are within reach after the first three tunnels. Prestige items cost 900 or more.

| Group | Item | Price | Notes |
| --- | --- | --- | --- |
| Paint | Tomato Red | 100 | Solid paint. The cheapest item, the exit-test buy. |
| Paint | Cheese Wedge | 200 | Yellow with cheese-wedge cut-outs. |
| Paint | Hot Flames | 450 | Orange and red flames along the hull. |
| Paint | Gold Crust | 1,500 | Prestige. Shiny gold with a burnt-crust rim. |
| Decal | How's My Driving? | 120 | A bumper sticker with a phone number that rings Auto-Plorzod. |
| Decal | Peppy Mascot | 250 | Peppy Plorzod's face on the door, always smiling, always sweating. |
| Trail | Melted Cheese | 300 | The exhaust and boost trail drips yellow. |
| Trail | Confetti | 600 | A party-popper trail. Lovably terrible. |
| Topper | Spinning Slice | 350 | A slowly turning pizza slice on the roof sign. |
| Topper | Neon OPEN 24 HOURS | 900 | Prestige. A buzzing neon sign. One letter flickers. |
| Laser colour | Basil Green | 150 | Green bolts. Same sound. |
| Laser colour | Rainbow Zap | 1,000 | Prestige. Bolts cycle through colours and make a tiny trumpet sound. |

Total: 5,920 Cheddar. No item is hidden, timed or random (no loot boxes).
- Equip rules: one item per group is equipped at a time. A new item is equipped on purchase unless the player cancels. The equipped set is saved and shown on the ship in flight, on the Garage pad and on the review card.
- Ranks give a free item at each rank later (Progression). In M3 ranks are titles only.
- Cut order if short on art time: the two toppers first, then the decals, then the laser colours. Paint and trails alone satisfy the exit test.

### Payout and driver rating (M3)

How a delivery turns into Cheddar in M3. This replaces the M2 fare table (Easy 100, Medium 200, Hard 400) and the "scrap is not paid out" note. Every number is TUNE and a tunable.

#### The formula

- Pay = round((Fare + Tip) x RatingMultiplier). Scrap is separate (below).
- Fare: set per tunnel (TUNE): Cheddar Reach Run 40, Sauce Nebula Bypass 70, Pepperoni Rings Loop 110. Difficulty (Easy, Medium, Hard) still sets the par time and the timer, but the fare is now a plain per-tunnel number, tuned small so the star tip, the rating and scrap all matter.
- Tip = round(Fare x TipShare). TipShare by stars: 5 stars 100 percent, 4 stars 60, 3 stars 30, 2 stars 10, 1 star 0 (unchanged from round 7).
- RatingMultiplier = 0.6 + 0.2 x (DriverRating - 1), from 0.6 at a rating of 1.0 to 1.4 at 5.0, and 1.0 at 3.0 (unchanged). The multiplier uses the rating from before this run, so a review never changes its own pay (Writer proposal, Director to confirm). It affects the next delivery.
- Scrap: each chunk collected is 1 Cheddar (ScrapToCheddar = 1). The rating multiplier does not apply to scrap, and the star tip does not either. Scrap is the "any means necessary" income and rewards blasting.
- A failed run (wrecked or out of time) pays no fare and no tip, but it keeps the scrap collected before the fail (Director decision, Pillar 2: blasting always pays). The scrap goes into the hold and the Fail screen shows it. Its 1-star review is still added to the driver rating. Quitting from the pause menu is not a fail: no review, no pay, no scrap, nothing saved from that run (the run is abandoned).
- Customer quirks that touch pay: the Big Spender doubles the tip at 5 stars and pays no tip below 4 stars (applied to the tip before the rating multiplier). The Cheapskate does not change pay, but his star thresholds are 10 percent harder. See Tunnel briefs (M3) for which customers appear where.

#### Banked scrap (Director decision, T-095)

Decision (Director, T-095): scrap is banked. Collected scrap goes into the ship's hold on delivery and is saved. The player sells it with one button in the Garage (Sell Scrap tab, 1 Cheddar each, no fee). The Route map and every menu header show "Scrap in the hold: N". Reasons: the plan has a Sell Scrap tab, banked scrap keeps a choice open later (a cargo hold limit, a price that moves, scrap as a crafting input), and the Garage is where Cheddar is spent, so it is the natural place to cash in. The cost is one extra button press. The alternative is to auto-sell on the payout screen (no tab, fewer taps, and the "new player earns 300 to 500" total is simply paid at the end of each run). The Director chose banking, so the Sell Scrap tab stays.
- Scrap from a failed run is kept: the pod ejects with the hold. Scrap from a run abandoned through the pause menu is not.
- The hold has no limit in M3.

#### Worked example

Cheddar Reach Run, fare 40, a clean 4-star delivery, driver rating 3.4 before the run, 85 scrap collected:
- Tip: 40 x 60 percent = 24.
- Fare plus tip: 40 + 24 = 64.
- Multiplier: 0.6 + 0.2 x (3.4 - 1) = 1.08.
- Pay: round(64 x 1.08) = round(69.12) = 69 Cheddar.
- Scrap: 85 chunks go into the hold, worth 85 Cheddar when sold.
- Total value of the run: 69 + 85 = 154 Cheddar.

#### New player, first three tunnels (the 300 to 500 target)

A new player starts at rating 3.0 (multiplier 1.0), plays each tunnel once and blasts about half of the Enforcers. The rating moves a little after each review (see below):

| Tunnel | Stars | Fare | Tip | Rating before | Multiplier | Pay | Scrap sold | Run total |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Cheddar Reach Run | 3 | 40 | 12 | 3.0 | 1.00 | 52 | 40 | 92 |
| Sauce Nebula Bypass | 3 | 70 | 21 | 3.0 | 1.00 | 91 | 60 | 151 |
| Pepperoni Rings Loop | 2 | 110 | 11 | 3.0 | 1.00 | 121 | 80 | 201 |
| Total | | | | | | 264 | 180 | 444 |

- A rough first try (2 stars everywhere, about 20 scrap each): about 290 Cheddar.
- A strong first try (4, 4 and 3 stars, about 100 scrap each): about 630 Cheddar.
- A new player typically lands near 440, inside the 300 to 500 target (TUNE). That buys a level 1 upgrade (150) and a cheap cosmetic (100 to 200), which is the M3 exit test, with a little to spare. A level 2 upgrade (300) takes about one more full pass.
- An expert with 5 stars and about 200 scrap per tunnel earns about 1,000 per pass. That is fine: the top upgrade prices are meant to take many passes.

#### Driver rating

- The driver rating is the rolling average of the stars of the last 20 reviews (RatingWindow = 20, TUNE). Failed runs count as 1 star. A review leaves the window when 20 newer reviews exist.
- It starts at 3.0, because the save starts with 5 placeholder 3-star reviews (TUNE). The placeholders are in the window and drop out as real reviews arrive, so early reviews move the rating more: with 5 placeholders, each new review is 1/6 of the average at first, falling to 1/20.
- Example: the rating after five 5-star reviews in a row is (5 x 3 + 5 x 5) / 10 = 4.0, a 1.2x multiplier. After three 5-stars: (15 + 15) / 8 = 3.75, a 1.15x multiplier. A fail (1 star) at 3.0 with 5 placeholders: (15 + 1) / 6 = 2.67, a 0.93x multiplier.
- The rating is shown to one decimal. The multiplier is computed from the unrounded rating and clamped to 1.0 to 5.0.
- The rating changes pay only. It never locks a tunnel (the M3 unlock rules use stars, see Progression).
- Window size (Director to confirm): 20 is the existing number. Over a three-tunnel slice it moves slowly once the placeholders are gone, because a single 5-star review changes it by only 0.1. A window of 10 would feel more responsive. I kept 20 so the Story Bible and the tests stay as they are.

#### Payout screen (order of reveal)

The review card shows first (stars, time left, pizza condition, comments, tags). Continue leads to the Delivery Report, which counts up: Fare, Tip, then the Driver Rating Bonus (the multiplier), then Total, then "Scrap salvaged: N" with the note that it went into the hold, then "Rating Up" or "Rating Down" with the new rating, and "New Best!" if the stars or the time beat the saved best. Continue leads to the Route map. If a tunnel unlocked, the Route map opens on it with a "New!" tag and Mort says so. A fail skips the payout and shows the Fail screen (Retry, Route Map) with the 1-star review and the scrap it kept.

#### Tunables for the Programmer

FareCheddarReach = 40, FareSauceNebula = 70, FareRingsLoop = 110, TipShare[5 to 1] = 1.0, 0.6, 0.3, 0.1, 0, RatingWindow = 20, RatingStart = 3.0, RatingStartPlaceholders = 5, RatingMultMin = 0.6, RatingMultMax = 1.4, ScrapToCheddar = 1.

### Screens and flow (M3)

The M3 menu screens and how the player moves between them. Menus are UMG screens (Programmer, through MCP). No screen is a flyable place. Every screen works with a gamepad (D-pad and A / B) and with keyboard and mouse.

```
Title > City (at a Plorzod's) > Order board > Countdown > Flight > Review card > Payout > City
City > Garage > City        City > Profile > City        City > City map > City        Title > Options > Title
Flight or free roam > Pause > Resume | Retry | City map | Options | Quit to the city
Flight > Fail screen > Retry (instant) | City
```

Screens:
- Title: the game title "Starcrust Express" over the Crust Junction forecourt, with Peppy's sign flickering. Buttons: Continue (only when a save exists, loads it and opens the Route map), Start Game (no save: asks for the courier name, default Pip Calzoni, then opens the Route map), New Game (replaces Start Game when a save exists; asks to confirm because it erases the save), Options and Quit. The first launch ever goes Title, name, Route map with Cheddar Reach Run marked "New!".
- City map (T-155, replaces the Route map): the screen is run by Mort the counter clerk (Story Bible). It is the full map of Gorgonzola Prime that the player can open at any time (its own button, the pause menu and the order board). It shows the districts, the open and undiscovered Plorzod's, the destination and the recommended route of the current order, the Understreet mouths and discovered shortcuts, and the player's position. A header shows the courier name and rank, the Cheddar balance, the scrap in the hold and the driver rating. From a Plorzod's the same screen opens as the order board with 3 orders. Locked districts show their unlock rule. Buttons: Garage, Profile, Options, Back. A scrap reminder shows when the hold is not empty. M3 as built showed three tunnel cards (Cheddar Reach Run, Sauce Nebula Bypass, Pepperoni Rings Loop) with a fourth, Gorgonzola Gap Interchange, as "Coming Soon"; those cards are retired with the tunnels.
- Order board and order card: at a Plorzod's, 3 orders, each with the customer name and type, the type's quirk in one line, the destination type and district, the fare, the par and the time limit, and Launch. The type shows here so the quirk is a choice of risk and not a surprise.
- Countdown and flight: the Plorzod's launch ramp, the Auto-Plorzod countdown and the launch. The route is the player's.
- Review card, then Payout: see Payout and driver rating (M3). A delivery always shows both, in that order, and then returns to the city. A fail shows the Fail screen (Blown Up or Out of Time, the 1-star review, Retry or Route Map) and not the payout.
- Garage: three tabs (Upgrades, Paint and Parts, Sell Scrap). Back returns to the city. Details in Currency and the Garage.
- Profile: the courier name (rename allowed), rank, the driver rating ("Courier Excellence Index") with its trend, the Recent Reviews list (last 20, stars, customer, comment and tags), the Best and Worst reviews, per-tunnel bests (best stars, best time) and the total Cheddar earned. A "Top Rated*" badge shows at a rating of 4.5 or more (TUNE), and a free paper hat message shows below 2.0 (Story Bible, Customer reviews and the driver rating).
- Pause menu (Start / Esc during a run or in free roam): freezes the game, including the timer and the Enforcers. The in-flight city map button does not pause (T-158). Buttons: Resume, Retry (restarts the run at once, same as Back or Backspace), Options and Quit to the city. Quit asks for a confirm: the run is abandoned with no review, no pay and no scrap. There is no Quit Game in the pause menu; Quit lives on the Title.
- Options: Music Volume and Effects Volume (sliders), Invert Y (aim), Reticle Nudge, Bullet Time, Reduce Shake and Reduce Blur (Hold to Break Free joins in M5). All of them are saved in the save file (see Save game). The same screen opens from the Title, the Route map and the pause menu.
- Messages: a short toast at the top of the screen says "Saved" when an autosave finishes and "Game Loaded" after Continue. If the save file cannot be read the Title offers to start a new game and keeps the bad file as a backup (see Save game).

Rules:
- Back (B / Esc) always steps back one screen. Nothing on a menu screen is timed.
- The Garage and Profile are reachable from the city map and at a Plorzod's, not from the pause menu during an order (the pause menu is for the run). Director to confirm.
- Retry stays instant (under 3 seconds, TUNE): Retry from the Fail screen, the pause menu or Back / Backspace restarts at the junction with no loading screen.

### Save game (M3)

What the game remembers between sessions. One save slot per install (TUNE; more slots are not needed for the slice). The save is one file written by the game (Unreal SaveGame). It has a version number so later builds can read it.

What the save holds:
- Courier: the name (default Pip Calzoni), the rank (derived) and the total Cheddar ever earned (used for the rank).
- Wallet: the Cheddar balance and the scrap in the hold (scrap is banked until sold, see Payout and driver rating).
- Tunnels, one record each (Cheddar Reach Run, Sauce Nebula Bypass, Pepperoni Rings Loop): whether it is unlocked, the best stars, the best score, the best time (the fastest delivered run, in seconds), the number of deliveries and the number of fails.
- City (T-155, small additions): the Plorzod's the player has opened, the shortcuts and tunnel mouths found, the last Plorzod's visited, the best time on each gate line (time trial) and the guidance options (trail, minimap, beacon). The per-tunnel records above are replaced by per-order and per-gate-line bests in the city.
- Reviews: the history of reviews, newest last. Each entry has the tunnel, the customer, the stars, the time left, the pizza condition, the comment line IDs and the tag IDs. The last 20 set the rating. Older reviews are kept for the Profile list (up to 100, then the oldest drop off, TUNE). It also holds the 5 starting placeholder reviews and the best and worst review ever.
- Driver rating: stored with the history and recomputed from it on load, so it can never drift from the reviews.
- Garage: the level of each of the 7 upgrades (0 to 5), the cosmetics owned and the cosmetic equipped in each of the 5 groups.
- Settings: music and effects volume, Invert Y, Reticle Nudge, Bullet Time, Reduce Shake and Reduce Blur (Hold to Break Free in M5).
- Small flags: first-time hints shown, and the save version.

When it saves (autosave, no Save button):
- After each delivery, as soon as the payout is applied and before the Continue button, so quitting at the payout screen loses nothing.
- After each fail, because the 1-star review counts toward the rating. The Fail screen saves in the background and Retry never waits for it.
- After every Garage action (a purchase, an equip, a scrap sale) and when an Options value changes.
- Not saved: a run in progress. Quitting a tunnel from the pause menu, or closing the game mid-run, throws that run away (no review, no pay, no scrap). The save is as it was after the last delivery or fail. A fail saves the scrap it kept.
- The game shows a short "Saved" toast and a small disk icon when a write happens.

Load and errors:
- Continue loads the save and puts the player at their last Plorzod's in the city. A save that cannot be read is renamed to a backup file, the Title says so ("Your save could not be read. It was backed up. Start a new game?"), and nothing is deleted.
- A save from a newer game version is not loaded (it tells the player) so it is not damaged by an older build.
- The save is written to a temporary file first and swapped in when finished, so a crash in the middle of a save cannot break the old one.
- A stable "slot 0" save path is used (Saved/SaveGames), so QA can read and write saves in tests.

### Progression

**City progression (T-155).** In the city the player moves through districts and ranks instead of three tunnels. Writer proposal, Director to confirm, all TUNE: Crust Junction is open from the start. Other districts open as the rank rises (a locked district is "restricted airspace" with heavy Enforcers rather than a hard wall), and each new Plorzod's found is an order board and a respawn point. Total stars, the unlock rules and the per-tunnel bests below describe the M3 tunnel slice as built and are kept for the rank thresholds and the customer rules. The economy stays orders, fare, tip, rating and the Garage (Nate, 2026-11-30).

How the player moved through the three M3 tunnels (as built). Numbers are TUNE.

- Route map unlock rules (stars only, no rating gate in M3). "Total stars" is the sum of the best stars on each tunnel (a tunnel's best is 0 until delivered, 1 to 5 after). A fail gives 0.
  - Cheddar Reach Run: open from the start.
  - Sauce Nebula Bypass: unlocks at 2 total stars (one delivered run at 2 stars or more on the Cheddar Reach Run).
  - Pepperoni Rings Loop: unlocks at 6 total stars (for example 3 and 3). A player who earns 2 and 2 has 4 and has to improve a tunnel first, which is a gentle push to learn the lanes and gates.
  - Gorgonzola Gap Interchange: not in M3 (shown as "Coming Soon", see Screens and flow).
  - A locked card reads "Locked: needs {Need} total stars (you have {Have})". Once a tunnel unlocks, it stays unlocked (the flag is saved), even if the player is later below the total.
  - Any unlocked tunnel can be replayed as often as the player likes. The best stars, best score and best time are kept per tunnel and only ever go up.
- Why stars and not the driver rating: a rating gate would punish a player who fails often (a fail is a 1-star review) by locking them out of the tunnels that would let them earn it back. The driver rating changes pay only. Rating gates can return in M4 for the later tunnels (the old proposal was 3.0, then 3.5).
- Customers by tunnel: the Cheddar Reach Run uses no customer type (the plain score and the generic time and pizza review pools), because it teaches the base rules. The Sauce Nebula Bypass and the Pepperoni Rings Loop pick one customer type per launch from the roster in the Tunnel briefs, equal chances (TUNE). The order card shows the type and its quirk before the player launches, so the quirk is a choice of risk and not a surprise. Retry keeps the same customer. Director to confirm; the fallback is "no customer types in M3" and the new type review pools wait for M4.
- Ranks are cosmetic titles tied to total Cheddar ever earned (pay and scrap sold, not spent): Trainee from the start, Courier at 300, Senior Courier at 1,000, Shift Lead at 2,500 and Employee of the Month at 6,000 (TUNE). The rank shows on the Route map header and the Profile. The small free item per rank (Story Bible, Rank ceremonies) is stretch in M3, not required.
- The driver rating changes pay only. It never locks the player out of replaying a tunnel.
- First session: a new player should reach the Route map, deliver Cheddar Reach Run, unlock Sauce Nebula Bypass, buy something in the Garage and be on the third tunnel within 20 to 30 minutes (TUNE). That is the M3 exit test (see Milestones).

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
- Heat: the heat stars, heat-driven Enforcer spawns in deliveries, heat penalties, the Heat sink upgrade and CbHeat. (A new, different heat meter returns in free roam only, T-158, see Free-roam heat.)
- The instant "Captured" game over (tractor beams are now a lockdown) and the beam evade i-frames (EvadeWindowSec, the "Roll... NOW!" cue).
- Blink and Crust Shield, ability select (D-pad left / right, 1, 2, 3) and the Style abilities Garage tab.
- Every style source except near misses, perfect dodges and perfect parries (boost gates, barrel roll gaps, laser kills and the cargo cloud).
- Style, heat, civilians and kills in the score, and the style-, heat- and civilian-based review pools (the old REV_GEN pools).
- Retry on R (now Backspace on the keyboard).

### Scope guardrails

- One ship chassis; one currency; no multiplayer; no pedestrians; no economy beyond orders, fare, tip, rating and the Garage in the first slice. The city is built from a modular kit with hand dressing at landmarks (a procedural placement layer for repeated pieces is allowed, Writer proposal, Director to confirm). Understreet tunnels are hand-built.
- The city systems (world collision, camera, road-graph traffic, wayfinding, Enforcer patrols) are proven in a grey-box city block (M4) before any art spend. The M3 systems (laser, scrap, style, ratings) are already proven (see Milestones).
- Hull and fail states must keep retry instant, or the "lovably terrible" pillar breaks.

# City structure

City structure replaces the old Levels section (T-155, Nate approved Option B, 2026-11-30). The game is no longer a network of separate tunnel levels. It is one big night city, Gorgonzola Prime, that the player flies around, free roams and delivers across. All numbers are TUNE. Every cost and size is a Writer estimate until the Programmer and the Artist size it (see `design/proposals/mega_city.md`). The city is original: it copies no film, game, map or brand, and all names, signs and glyphs are invented.

### Structure

- One city, built district by district from a modular kit. Every district has a Peppy Plorzod's launch ramp, its own neon colour, a landmark and a role in the missions.
- The player takes an order at a Plorzod's, launches, and chooses their own way to the customer. The timer, the rating, the laser, the Warp and the Enforcers all stay. What goes is the single fixed route. What arrives is route choice, a place to learn, and a free-roam sandbox.
- The job fantasy is "making a living as a pizza courier in this city". The first slice delivers it as orders, fare, tip, rating and the Garage only (Nate, 2026-11-30). A daily bill, a shift of 5 orders and district reputation are **not committed**.
- No flyable hub: the Garage, Profile and city map stay menu screens. There are no pedestrians.

### Design principle: the movement draws the map

The city is built around the ship, not the other way round. Cruise is 110 m/s (11000 cm/s) and boost is 165 m/s. At cruise the ship covers 6.6 km in a minute. The first prototype task measures the ship's real minimum turn radius at cruise and at boost, with and without the sharp turn (LB / RB). Avenue width, alley width and corner radius are drawn from those numbers. If an alley needs a perfect line to survive at cruise, the alley is too narrow.

### Scale

- An order takes about 1 to 1.5 minutes at cruise, so routes are about 6 to 10 km of flight, more if the player winds, less with gates, boost and tunnels.
- The flyable core is about 5 km by 5 km (25 square km) with a ceiling of about 1.5 km. Beyond it is a non-flyable skyline ring of impostor towers. It is huge for the art, so it is built from a modular kit, district by district.
- The Understreet is the distance trick: a 3 to 4 km underground crossing takes about 30 seconds at cruise.

### Layers (what the player flies through)

| Layer | Height | What it is | Who is there |
| --- | --- | --- | --- |
| Underground (the Understreet) | below 0 | The tunnel network linking districts. Tube rules. | Cargo, civilians, Enforcer roadblocks |
| Street | 0 to 30 m | Avenues and alleys at ground level, kerbs, awnings, street signs | Futuristic cars on the ground, in lanes |
| Low air | 30 to 150 m | Between the towers: the upper level of the alleys, sky-bridges, balconies, billboards | Delivery drones, window-washer rigs, couriers |
| Skyways | 150 to 500 m | Elevated avenues, stacked air lanes between districts | Flying ships, tour pods, cargo, Enforcer saucers on patrol |
| Spire level | 500 m to 1.5 km | The very tall towers' upper floors, rooftops, floodlight crowns, corporate pads | Corporate shuttles, Enforcer precincts, floodlights |

The ground is a real layer: cars below, ships above, the player in between and free to use all of it.

### The grid: avenues and alleys

**Measured flight footprint (T-159; deterministic flight model, current tunables):**

| | Cruise | Cruise + sharp | Boost | Boost + sharp | Brake held |
| --- | --- | --- | --- | --- | --- |
| Sustained turn radius | 100 m | 57 m | 150 m | 86 m | 15 m |
| 90° corner (forward × side) | 153 × 150 m | 130 × 129 m | 229 × 225 m | 195 × 193 m | 22 × 22 m |

- Braking into a turn from cruise gives a 75 × 29 m corner.
- Pulling into the vertical takes 153 m forward and 150 m up.
- A barrel roll ends 35 m to the side.
- The collision sphere has a radius of 1.6 m.

What follows from this:
- Avenues are for cruise and boost.
- Alleys are for the brake and the sharp turn.
- Boost has no clean line through an alley corner.
- Chamfered corners don't change the racing line much. Their job is to turn hits into grazes and keep the camera clear.

**Grid sizes for the M4 prototype (Director, from T-159; all TUNE, the playtest decides):**
- **Main avenues:** 160 m wide (120 m narrow, 200 m boulevard), 500 m apart centre to centre, 3 to 5 lanes of traffic, long sight lines, boost-gate chains down the middle. These are the fast lines.
- **Alleys and cross streets:** 70 m wide as standard, so a 90° alley corner at cruise doesn't need a perfect line. The block also has **one 55 m "tight" alley** to compare in the playtest. At 55 m a cruise corner is a 0.15 s perfect line, and the brake becomes the real tool. Alley pitch is 135 to 160 m, with 1 to 2 lanes. Alleys are slower and denser, full of near misses, Slice gates and shortcuts.
- **Corner chamfers:** 40 m legs at avenue-avenue corners, 20 m elsewhere.
- **Vertical clearances:**
  - Sky-bridges leave 60 m clear (40 m minimum).
  - The megatower shaft is 100 m wide, with a 160 m run-in and no bridge over it.
- **Plazas and roundabouts:** open volumes where lines meet. A good place for a roadblock or a gate cluster.
- **Sharp 60 to 90 degree corners** at junctions and tower corners: the sharp turn and the barrel roll as a sidestep have a job.
- **Shafts:** vertical gaps between mega-towers, for drops and climbs (thrust up and down and no pitch limit already allow this).
- **Everything has a route:** there is no dead alley without something in it (a gate, a shortcut, a customer, a patrol). The M1 open zone felt "slow and empty", so the city fixes that with density.

### Districts

Working names, all from the Story Bible junction names, so the city feels like part of the same world. Locked districts are a Writer proposal and are not required for the first slice: the city opens as the player ranks up, and a locked district is "restricted airspace" with heavy Enforcers rather than a hard wall.

| District | Character | Layout and flying | Mission role |
| --- | --- | --- | --- |
| **Crust Junction** (start) | Peppy Plorzod's HQ district: mid-rise shops, wide avenues, big floodlights | Wide, forgiving, the best place to learn | Tutorial orders, short fares, the first Peppy's |
| **Mozzarella Merge** | The transit district: stacked skyways, merging air lanes, big interchanges | Long straights, high speed, many gate lines | Medium fares, speed training |
| **Anchovy Avenue** | The slums ("banned in four systems"): tight crooked alleys, laundry lines, stacked tenements | Narrow, dense, low and winding | Low tips, hard flying, the best shortcuts |
| **Stuffed Crust Roundabout** | A ring of apartment towers around a giant plaza and a ring road | Round avenues, balcony drop-offs | Apartment orders, mid fares |
| **Pineapple Fork** | The disputed district: two halves of a market and a canal of air, with two competing sets of signs | Mixed, with forks and false turns | Comedy hub, market orders |
| **Gorgonzola Heights** | The corporate spires: the tallest towers, floodlight crowns, glass and neon, security airspace | Big climbs, shafts, strict Enforcers | High fares, hard orders, skyscraper orders |
| **Gorgonzola Gap Interchange** | The central interchange: a giant vertical hub where the underground meets the skyways | Deep shafts, the busiest traffic, jams | The most lucrative orders, late game |
| **The Understreet** | The underground tunnel network | Tube rules (see Systems, The Understreet tunnels) | Connectors and shortcuts |

### Peppy's locations (mission starts)

- A Plorzod's is in every district (the Story Bible says every junction has one, and they are all identical). Each is a **launch ramp** the player starts from. The box is already loaded and there is no pickup leg.
- Early on only Crust Junction's Plorzod's is open. Others are discovered by flying past them (each one found becomes an order board, a respawn and a repair point). Writer proposal.
- Each Plorzod's is the **order board**: a menu with 3 orders at that location.
- The Plorzod's rooftop sign is the biggest, most obvious neon in each district, so it doubles as a landmark.

### Destination types (varied ends)

| Type | Where | How the drop works | Flying flavour |
| --- | --- | --- | --- |
| Apartment | Stuffed Crust Roundabout, Pineapple Fork | A balcony or window drop ring | Tall repeated facades with many similar balconies, so the sign matters |
| Corporate skyscraper | Gorgonzola Heights | A rooftop pad or an executive window | Big climbs, floodlit crowns, security Enforcers |
| Slum | Anchovy Avenue | A stoop, a laundry-line balcony, a hatch | Tight alleys, a drop ring in an alley |
| Market and street stall | Pineapple Fork | A stall hatch at street level | Crowded, low and slow, destructible clutter |
| Rooftop club or restaurant | Mozzarella Merge, Heights | A rooftop terrace | Loud neon, skyway approach |
| Dock and warehouse | The rim | A loading bay | Long industrial straights, cargo traffic |
| Underground diner | The Understreet | A tunnel-side hatch | Tube flying, then a short street exit |
| Rival (Orbital Oven Co.) office | Heights | A high window, the customer is a rival's employee | A comic order with extra Enforcers |

The drop stays arcade: pass through a **drop ring** at the destination (a window, balcony, hatch or pad) at any speed, from the approach the ring faces. Pillar 1 says there is no reason to slow down. Each type has its own approach and review flavour (the customer types come from the Story Bible).

### Par time and orders

- **Par** is the time to fly the **shortest flyable route** between the launch and the drop ring on the route graph (the tool that places roads and gates) at cruise with no boost, plus a margin (TUNE). Timer = par + 15 seconds (TUNE). Shortcuts and boost beat par (Pillar 1). Star thresholds scale from par as they do now (see Rating and reviews).
- The first orders are authored. Later ones are drawn from a pool of start and destination pairs, with a fare from the distance and the difficulty (Writer proposal).
- The order board offers 3 orders (destination type, district, fare, par and star-goal hints).

### Free roam

Free roam is the mode with no order and no timer. It is where players learn the city (Pillar 5) and the cheapest way to make the city fun before the mission layer exists, so it comes first in the roadmap.
- **No fail state.** Pizza condition still shows damage, but there is no timer and no review. **A wrecked ship respawns at the nearest open Plorzod's for free** (Nate, 2026-11-30).
- **Gate lines.** Boost-gate chains down every main avenue, with branches through alleys. A line can be run as a time trial (a ghost and a best time, TUNE).
- **Style spots.** Tight alleys and gaps tagged on the map where near misses and perfect dodges are likely.
- **Shortcut hunting.** Hidden tunnel mouths, half-built walkways, a gap between two towers. Finding one puts it on the map and may pay a scrap cache.
- **Scrap.** Destroyed clutter drops scrap, and scrap sells in the Garage. Salvage yards are scrap-rich areas.
- **Enforcers and heat (T-158).** Patrol packs roam their precinct districts and ignore a peaceful player. Attacking ships or Enforcers, reckless crashes and restricted airspace raise heat, and Enforcers engage as heat rises (see Free-roam heat). Heat falls when the player disengages, breaks line of sight, hides in an alley or the Understreet, or escapes. Nate: no Options toggle. The player can avoid the patrols or fight for scrap (Pillar 2). Deliveries always have Enforcers.
- **Discovery.** Every Plorzod's and shortcut found goes on the map and into the save.

### City design rules

- Fit the ship: every avenue, alley and corner is sized from the measured turn radius (see the principle above).
- Density, not distance: every alley carries traffic and an event (Pillar 4 and the "slow and empty" lesson).
- Every district has at least one **gate line** that is the obvious fast way, and at least one hidden shortcut that beats it (Pillar 5).
- Every order must be reachable by a pure weave (a route with no avoid-only objects blocking it) and fast by blasting (Pillar 2). The M3 greybox test carries over: fly each order weave only, blast only and the best line. The best line must be fastest, blast-only should beat weave-only by 10 to 20 percent, and weave-only must earn near misses and perfect dodges.
- Avoid-only objects (large clutter, star cruisers, security barriers) are marked with yellow-and-black hazard chevrons. They are never the last thing before a tight corner and never in the first 10 seconds.
- Drop rings face a street approach, so a straight line over the rooftops cannot skip the city. The last 150 m before a ring is clear of traffic.
- Enforcer precincts have a station (a tower) that sends patrols. A wave forms ahead of the player's heading and gives up when the player outruns it or turns away (see Enforcers and encounters).
- Neon is limited to signs and lights. The street is dark and low in saturation (see Art Direction).
- Retry is instant from the launch ramp, and nothing in the city may add a loading screen to it.

### Retired: the M3 tunnel levels

The three M3 tunnels were built to prove the movement, the feel and the art direction, and they did that job (see Milestones, M3). They are **retired as levels** (Nate, T-155). Their layouts, briefs, encounter tables and star calibration are in git history and the M3 handoff notes and are not carried into the city. Kept for the record:

| Retired tunnel | Fare, par | What it taught |
| --- | --- | --- |
| Cheddar Reach Run (starter) | 40, 53 s | laser, scrap, gates, the four Enforcer encounters |
| Sauce Nebula Bypass | 70, 68 s | near misses, the Warp, the first cruiser beam |
| Pepperoni Rings Loop | 110, 83 s | Enforcer pressure, parry, long gate chains |

The customer roster and star calibration approach carry over. Their names stay as place names in the Story Bible's history. New Understreet connectors are designed for the city from scratch (see Systems, The Understreet tunnels).

### Scope note

M5 is the first vertical slice (two districts, one Understreet connector). Districts and destination types beyond it are the first to cut if production is behind. The M4 prototype decides whether the plan is reachable before the art spend, and the fallback is in Milestones.

# Art Direction

Art direction. Nate chose this house look in T-109. The full palette, do and don't lists and the prompt blocks are in `art/style/style_guide.md` (working name "faded street cel"). It is inspiration only: we never copy any existing game's city, characters, logos, signs or text, and we never use another game's screenshots as references.
- The look: an early-2000s cel-shaded street style. Flat-shaded low-poly shapes, hand-painted flat textures, no gradients, no gloss, no photo detail, 2 to 3 hard shade steps at most. Grime, stains, tape, stickers and paint-over patches are painted on as flat shapes, not noise textures. The sky is painterly with a few flat cloud shapes. **Night city variant (T-155, Nate approved the Director recommendations, 2026-11-30):** the city is a night scene. See the night bullet below and the night-city section of `art/style/style_guide.md`.
- Outlines (T-141 and T-143, approved by Nate; updated in T-154): vehicles and characters keep the bold, consistent, near-black outline (`#1A1020`): the Crust Bucket, traffic, Enforcers, and Pip and the other people. The environment (tunnel, junctions, buildings, signs, ground) now also has ink lines, but thinner and in a dark olive so they never compete with the vehicles. Inside models, thin crease lines mark panel edges, rim edges and facets. Vehicles stay the boldest lines on screen, which is what keeps the moving things popping off a busy background.
- Palette: muted, sun-faded olive, sage, teal and dusty green with cream, dirt brown and slate, about 70 percent of the frame. Red, orange and yellow are saved for signs and accents (under 15 percent), with a rare neon pink-teal pop. The vehicles stay the most saturated things on screen: the Crust Bucket keeps its approved orange hull (`#F39A1E`), blue dome and yellow topper. Muted environment, loud vehicles.
- Night city (T-155; key look, Nate approves the key locations): Gorgonzola Prime at night, with neon signs, large floodlights, very tall futuristic buildings, flying ships and Enforcers in the air with the saucer, and futuristic cars on the ground (approved frames in `art/reference/city/`). The rules: **glow is limited to neon signs and lights** (neon, floodlights, window lights, beacons and the gameplay glows below). The street is dark and low in saturation, with the day palette's olive, sage and slate pushed to deep blue-black and dim teal. **Vehicles stay the readable shapes**: bold near-black outlines plus a light rim, and they stay the most saturated, brightest solid things in the frame. Neon never sits behind a vehicle at a similar colour and brightness. Floodlights are cone meshes and shafts, not real lights, and bloom is a restrained effect on emissive signs only (it stays off vehicles, buildings and the street). Each district has its own neon and floodlight colour. The glyphs stay invented and unreadable (shape codes, not words). The T-149 ink lines stay (thinner dark lines on the environment, and the near-black outline on vehicles).
- Signage everywhere: dense, stacked, overlapping, crooked and half-peeling signs in invented alien script (glyph shapes, not readable words). The chain's cheerful round mascot sign is a recurring shape on everything, faded and peeling. This keeps the satire in the details. The Plorzod's junction is a recurring landmark.
- Mood: cheerful, scruffy and a little neglected. Everything is slightly broken and nobody minds (Story Bible).
- The tunnel (key look): a transparent tube over a worn road with faded lane markings, painted-on grime and patches, crammed with signs along the walls and rails, with the galaxy visible outside through the shell. Tunnel colours are muted olive, sage and teal with a slate road. The galaxy outside is painterly and flat-shaded. **T-155:** this is the M3 tunnel look and now the basis of the Understreet's look. The transparent shell over the galaxy and "Rainbow Road, but completely enclosed" (Nate) are retired with the three M3 tunnels, and underground the tube is a lit, worn city tunnel. This is a key location, so Nate approves it. Boost gates, scrap and the laser are the exceptions that glow in saturated colour, because they are gameplay signals.
- Readability first: the player moves fast. Ship, traffic, Enforcers, gates and the exit keep strong colour and shape coding, and the environment is always quieter than any vehicle. The chase camera puts the ship large in the lower centre with the tunnel vanishing to a point ahead.
  - Enforcers: red-and-white striped police cruisers with flashing sirens and a dark outline (as in the approved Enforcer sheets).
  - Avoid-only objects (large asteroids and star cruisers): marked with yellow-and-black hazard chevrons and a flashing yellow beacon. **Director decision (T-111):** this replaces "red-and-white stripes", which now belong to Enforcers only. Why yellow and black: it is the most readable pair at speed (the highest contrast in the palette, the yellow is the sign yellow `#F2C230` and the black is the outline colour `#1A1020`), it is clearly different from red and white, and it reads as "hazard" in the real world. Red and white now mean "police", yellow and black mean "do not shoot, steer around".
  - Rule to keep: nothing else in the environment uses yellow-and-black chevrons or red-and-white stripes. Signs can use red, orange and yellow as flat fills, but no striped patterns.
- Comic destruction: confetti and sparkle pops, escape pods with rude signs, spilled cargo (see Story Bible). No gore, no bodies, no realistic fire. Pops are flat-shaded cartoon shapes, in the same style.
- Cosmetic-friendly: the ship is built from separate, swappable parts and a paint system (trails, decals, toppers, laser colour). These must read in motion and still look right with the outline.
- Technical aims for a small team: a modular city kit (facades, towers, roofs, bridges, signs, floodlights, neon) built district by district, instanced and flat-painted, plus a modular tunnel kit built along splines for the Understreet, flat hand-painted textures and simple flat-shaded materials (an outline pass or inverted-hull outline on vehicles and characters only), few unique assets, and lots of effects (trails, laser, parry bubble, warp) to carry the spectacle. Low-poly counts are part of the look, not a limit to hide.
- Night rendering budget (T-155): T-143 took the game to about 2.8 ms a frame with Lumen, ray tracing and distance fields off, and the night city keeps them off. Neon and floodlights are emissive materials and baked or fake light cones, with a small count of real shadow-casting lights, impostor towers, HLOD and instancing, and a strict budget on the lowest preset (see the M4 frame-rate test).
- No real brands, logos or recognisable trade dress, and no copied game assets.

# Audio Direction

Music needs Nate's approval.
- Music (Nate, T-098): street funk. Funky chopped breaks, slap bass, clav and Rhodes, horn stabs, vocal-style chops and scratches, bright and bouncy (the style of early-2000s street-skating game soundtracks, all original material). Approved M3 placeholders are in audio/renders/music: flight loops A and B with Enforcer layers, a lounge-funk menu loop, win stings by stars and a fail sting. Tongue-in-cheek throughout: a driving groove during flights, with intensity layers that rise as the timer drops and as an Enforcer wave arrives, a short win sting after each delivery (bigger for higher stars) and a menu loop for the Garage and Route map.
- City audio (T-155): the flight music gets a district layer, and the city adds street, sky and tunnel ambience (traffic hum, distant sirens, neon buzz) that changes by layer and district. Underground has its own ambience. Auto-Plorzod's spoken turn calls are a comedy layer (subtitles only, no pop-up text). Music still needs Nate's approval.
- SFX: chunky and punchy; strong audio for every key moment: laser fire and kills, hull hits, scrap pickup chimes, Enforcer sirens, a tractor beam countdown tick and hum, the parry bubble and a perfect parry crack, the lockdown strain, Warp fires, boost gate pickups, the timer's last 10 seconds, the exit drop and the explosion pop. A sad trombone-style sting on a fail.
- Radio and voice: Auto-Plorzod, Enforcer chatter and customer lines; most spoken lines are short barks. Voice is a stretch goal (placeholder text-to-speech or text only). All lines are in the Script doc.
- Mix priority: the timer and hull-warning cues must stay audible over the music and the laser.
- UI sounds: cheeky, like a till or a kitchen bell.

# Milestones

### M0 Pre-production (done)

- Design Doc v1 and Story Bible v1 approved by Nate.
- Visual style chosen from the style frames.
- M1 plan written.

### M1 Playable prototype (greybox only, done)

Goal: prove that flying the ship is fun and that speed-for-tips works.
- Fly the ship: arcade flight, boost, throttle and autobrake, chase camera, gamepad and keyboard/mouse.
- One small greybox test zone, one delivery with timer, tip meter and payout, and one power-up (Warp Drive).
- Result: the movement feels good (Nate, T-042 playtest), but the open zone felt slow and empty ("nothing happening"). This led to the v2 redesign. The M1 movement work (boost, Extra Crispy, barrel roll, lean, chase camera, Level out) carries over.

### M2 Tunnel prototype (greybox, done)

Goal: one greybox tunnel that proves the loop is fun. Each code task gets a QA test task first. Exit: a Windows build of the tunnel for Nate's playtest.
1. Tunnel builder: a spline-based tube mesh (transparent greybox shell, galaxy skybox outside), wall collision, start junction, customer exit. It includes the flight-in-tube decision (open question 1).
2. Traffic and obstacles: civilian and cargo ships flowing along lanes, debris, asteroids (drifting and static), and boost gates (converted from rings).
3. Hull, damage, fail and retry: the blow-up fail, the timer fail and an instant restart.
4. Laser (R2): destructible small and medium objects, indestructible large ones, the overheat meter and hit feedback.
5. Heat and enforcers: heat levels, Enforcer chase, attack and tractor-beam capture, and the HUD heat stars. (Reworked in round 7 into authored encounters and the tractor lockdown. Heat is removed.)
6. Style drive: near-miss detection, charging and the HUD. Blink first, then Crust Shield and the adapted Warp, with D-pad selection. (Reworked in round 7: Warp only.)
7. Rating and review screen: the score, the 1 to 5 stars, and a review card with placeholder text from the Writer.
8. One authored greybox tunnel, tuned to 2 to 3 minutes, then a Windows build for Nate's playtest.
Alongside (does not block the code):
- Concept Artist: the warp-tunnel look as style frames, then the Enforcer ship, then civilian, cargo and star-cruiser ships.
- Writer: a pool of customer reviews per star level and per customer type, Enforcer radio barks, and junction and route names.
- T-043 / T-044 movement changes (auto-cruise, Brake, barrel roll cooldown, sharp turn) land first.
- Retired M2 tasks: the hub, Gravity Shifter, second zone, shop pickup loop and storefront concept (the Plorzod's junction keeps the storefront concept alive later).
Exit test (Writer proposal, TUNE): in the one tunnel, the weave, blast and best lines are all playable, the best line is fastest, and a first-time player finishes with a 3 star review or better (in 2 to 3 minutes before T-069, now about half that).

### M2 round 2 and playtest build 2 (T-069 to T-077)

M2 is not signed off. Nate's first playtest (T-069): "I like the direction overall, but I think some things need changing and tuning." Round 2 changes and a retuned build are the next playtest. All numbers are TUNE tunables.
1. High-octane speed: every speed doubled (cruise 11000, boost 16500, accel and brake doubled, Warp 800 m), par time computed at the new speed, FOV curve and camera lag rescaled (T-071 tests, T-072 code).
2. Weighty handling: turn inertia, momentum and slip, 70 percent top turn rates (T-071 / T-072).
3. Boost gates: 18 m opening, offset chains, 1.5 s hold (T-071 / T-072, layout in T-077).
4. Laser risk and reward: collision speed loss, kill boost refills and the cargo cloud (T-073 / T-074).
5. Reticle and lock-on: camera pan and Recentre removed, right stick nudges the reticle, lock-on and homing (T-073 / T-074).
6. Enforcers rebuilt: station ahead, destructible, no ramming, telegraphed beam (T-075 / T-076; the escape window was replaced by evade i-frames in round 3).
7. Playtest build 2 (T-077): re-author the Cheddar Reach Run for the new speeds and the smaller, offset gate chains (density stays 1 to 2 ships per 100 m); set the customer to none (neutral) so heat and ships hit count; retune stars so a first clean run gets 3 stars and a fast, stylish or well-blasted run gets 5; package a Windows build with an updated README.

### M2 round 3 and playtest build 3 (T-079 and following)

Nate's build 2 playtest (T-069): "Last play test feels very good." Round 3 is feel refinements only; no scope change. All numbers are TUNE tunables, and each change must pass QA's tests and ship in the playtest build.
1. Thrusters return: Thrust Up (A with no direction) and Thrust Down (X), held, 4000 cm/s, 0.2 boost per second, cancel when both are held.
2. Barrel rolls cost 10 percent boost, with a "Not Enough Boost!" cue.
3. Reticle Y fixed: stick or mouse up moves the reticle up.
4. Tractor beam uses evade i-frames: a roll or style ability opens a 0.5 second evade window that must be open when the beam fires; the post-fire escape window is removed.
5. Boost gates ramp speed over 0.5 seconds instead of snapping.
6. Perfect Dodge: bullet time, +40 style, a speed burst, a 2 second cooldown, and a Bullet Time accessibility option.
7. Playtest build 3: after tests are green and merged, package a Windows build (T-079) with an updated README (new controls and a what's-new section). Nate plays it before M2 sign-off.

### M2 round 4 and playtest build 4 (T-083 and following)

Nate's build 3 playtest (T-069): final refinements before M2 sign-off. Round 4 is feel refinements only; no scope change. Every number is a TUNE tunable and exposed as one. This round has no screenshots: the deliverable is QA-green code plus playtest build 4.
1. Barrel roll slide: 2500 cm (was 3000) over the same 0.6 s, angled 20 degrees ahead of the side vector, with 35 percent of the peak slide speed carried into the main velocity.
2. Perfect Dodge by collision prediction: a predicted hit within 0.3 s plus a roll or thrust input, then a clean pass. The 150 cm gap rule is removed.
3. Tractor beam evade window 0.5 s to 0.3 s, and the "Roll... NOW!" cue shows in the last 0.3 s.
4. Thrust remap: A + stick up / down (dominant axis decides; the stick's vertical axis drives thrust, not pitch, while thrusting). X is free; keyboard Space + W / Space + S; Left Alt unbound.
5. Camera at boost gates: FOV follows speed smoothly (no Extra Crispy snap, 0.35 s), the camera trail speed is smoothed (0.3 s), and the gate ramp is a smoothstep of 0.5 to 0.9 s depending on the speed gap.
6. Playtest build 4: package a Windows build with an updated README (new thrust controls, roll feel, a "What's new in build 4" section). The Director publishes it as m2-build4. Nate plays it before M2 sign-off.

### M2 round 5 and playtest build 5 (T-084 and following)

Nate's build 4 playtest (T-069): feel refinements before M2 sign-off. No scope change. Every number is a TUNE tunable and exposed as one. Nate says the Perfect Dodge and the 0.3 second beam window feel better, so they are unchanged, except that the Perfect Dodge must keep triggering on the start of the new roll. This round has no screenshots: the deliverable is QA-green code plus playtest build 5.
1. Physical barrel roll: the scripted slide and the carry (RollCarryFraction) are gone. A 5250 cm/s impulse (RollImpulse, as shipped) goes into one momentum vector, grip loosens to 0.55 seconds during and 0.35 seconds after the roll, and the roll settles about 2500 cm to the side (round 6 raised this, see below). Rolling against a turn swings the ship's heading.
2. Directional roll: the stick angle picks the roll direction in the ship's right / up plane, tilted 20 degrees toward the nose (10 o'clock is left and up, 4 o'clock right and down). A with the stick within 20 degrees of straight up or down (ThrustConeDeg) is still thrust. Keyboard diagonals: Space + W+A / W+D up, Space + S+A / S+D down.
3. Boost ring camera: gate ramp shortened to 0.3 to 0.45 seconds with an ease-in then ease-out, camera trail smoothing 0.1 seconds, FOV smoothing 0.12 seconds, and a new acceleration kick that pulls the camera back (up to 400 cm and 5 degrees) and settles over about 0.5 seconds, with no frame-to-frame jump over 120 cm.
4. Reticle vertical axis inverted by default so the stick moves the reticle the way it is pushed.
5. Playtest build 5: package a Windows build with an updated README (physical and directional roll, the thrust cone, camera kick, reticle flip, a "What's new in build 5" section). The Director publishes it as m2-build5. Nate plays it before M2 sign-off.

### M2 round 6 and playtest build 6 (T-087, T-088)

Nate's build 5 playtest: he wants more aggressive barrel rolls. No scope change. Every number is a TUNE tunable and exposed as one.
1. Stronger roll: RollImpulse goes from 5250 to 7350 cm/s. A roll from straight, level cruise now settles about 3500 cm (35 m) sideways (plus or minus 15 percent), with 2100 to 3500 cm of that in the first 0.6 seconds. A 10 o'clock roll ends about 3030 cm left and 1750 cm up.
2. The tunnel stays as is: the 100 m minimum width still fits a 35 m roll.
3. Tests: QA retargeted the pawn roll distance test to 3500 cm (T-087). The change merged green in T-088.

### M2 round 7 and playtest build 7 (T-089 to T-093)

Nate's build 6 playtest (T-069): "Movement feels good for now, I think we can consider it done for m2." Round 7 redesigns systems and does not touch movement, apart from removing the roll's i-frames against the beam. Every number is a TUNE tunable and exposed as one. This round has no screenshots: the deliverable is QA-green code plus playtest build 7, published to GitHub Releases as m2-build7.
1. Pillars: Pillar 2 and Pillar 3 reworded (see Pillars). Heat is removed.
2. Scrap: every kill drops scrap (civilian 5, cargo 15, saucer 25, cruiser 60, asteroid and debris 1), pulled in within 2500 cm, lost 3000 cm behind. A scrap counter on the HUD, "Scrap salvaged: N" on the review card (1 Cheddar each, selling in M3). No kill-based penalties.
3. Driver rating from speed and hull only: Score = TimeLeftSec x 6 + PizzaCondition x 300. The hull bar becomes "Pizza condition". Star thresholds are calibrated with the autopilot, and the Programmer reports the measured scores. Review comments come from the new time and pizza-condition pools.
4. Mandatory Enforcer encounters: the EnforcerEncounter actor and four entry styles (stakeout, police station, roadblock, on-ramp merge), laid out in the Cheddar Reach Run at about 20, 40, 60 and 80 percent.
5. Tractor beam lockdown: no control, eased to cruise speed, 5 percent hull per second, break free by mashing boost (0.15 per tap) or by spending a Warp. Beam immunity 1.5 s, beam cooldown 6 s. No instant game over.
6. Parry on Y (R): a 0.2 s shield, perfect parry reflects the beam and destroys the cruiser, a mistimed parry costs 15 percent boost. The beam cue reads "PARRY... NOW!".
7. Style meter rework: only near misses (+4), perfect dodges (+20) and perfect parries (+30) charge it, chains up to 3 times, collisions cost 15, a full meter banks one Warp. Blink, Crust Shield and ability select are removed.
8. Controls: Warp on X (F), Parry on Y (R), Retry on Backspace (Back unchanged). The README and HUD hints are updated.
9. Autopilot (CbAuto): fights through or ignores the encounters, mashes boost in a lockdown, and has an option to parry beams so the star calibration and smoke runs work.
10. Playtest build 7: package a Windows build with an updated README (controls, scrap, pizza condition and the rating, Enforcer encounters, lockdown and escape, parry, style meter and Warp, and a "What's new in build 7" section). The Director publishes it as m2-build7. Nate plays it before M2 sign-off.

Result (M2 done): Nate signed M2 off on playtest build 7 (m2-build7) on 2026-11-29. One greybox tunnel, the Cheddar Reach Run, proves the loop: traffic, laser, scrap, the four Enforcer encounters, tractor lockdown and parry, the Warp, pizza condition and the star review. It finished ahead of the 2027-01-17 date. Movement was called done in the T-069 build 6 playtest, and the systems are tuned in the Systems section. The meta layer (save, Cheddar, Garage, Route map, tunnels 2 and 3) moves to M3.

### M3 Vertical slice (done): the movement, feel and art-direction milestone

Recorded by Nate's direction (T-155, 2026-11-30): "M3 was a milestone for the movement and feel and art direction of the game." M3 proved the flight model, the camera and speed feel, the ship handling, the Enforcer encounters, the laser, the Warp and style drive, the gates, the HUD, the menus, the Garage, the save and payout, and the ink-line look (T-141, T-143, T-149). It was built as a three-tunnel slice (Cheddar Reach Run, Sauce Nebula Bypass, Pepperoni Rings Loop) from the title screen through a review and a payout, with the Garage, Profile and save.

What it was meant to prove, in the original plan: a short, complete version of the game, playable from start to finish. The player starts at the title screen, picks a tunnel on the Route map, flies it, gets a customer review and earns Cheddar (fare, tip and scrap sold). They spend it in the Garage and see their history on the Profile. Progress is saved.

What carries into the city: everything except the three tunnel maps and the tube clamp. The flight model, the camera (with a collision-aware arm added), the HUD (with a destination marker and a minimap added), the menus (the Route map becomes the city map), the Garage, the save, the payout and rating, the Enforcers, the gates and Slice gates, the laser and the mega laser, scrap, the Warp and the ink-line look all carry over. The tunnel tech and the tube look carry over into the Understreet. The three tunnel maps are retired as levels (see City structure).

The M3 exit test (kept for the record): a new player goes from the title screen through all three tunnels, buys an upgrade and a cosmetic, quits, and the save loads back (Continue shows the same Cheddar, upgrades, cosmetics, best stars and rating). The M3 tracks (meta systems, menus, content, art pass, audio) and the Garage scope (7 upgrades, 12 cosmetics, three tabs) are described in Systems (Currency and the Garage, Screens and flow, Save game) and in git history.

Out of M3 and still open: the Wardrobe, the Style capacitor, rank rewards, real music and SFX, and more than one save slot.

### M4 Grey-box city prototype

Goal: prove flight, collision, camera and frame rate in streets, cheaply, before any art spend. The Programmer starts it as soon as the Director schedules it. All sizes are Writer estimates (see `design/proposals/mega_city.md`, section 10), and the Programmer and Artist must size them.

Contents:
- A 1 km by 1 km grey-box block: 3 avenues, a grid of alleys, 2 mega-towers with a shaft, a rooftop, one plaza and one tunnel mouth into a new grey-box Understreet tunnel (the tunnel tech reused, the map new).
- Placeholder ground cars and air ships, one Plorzod's ramp and 3 test destinations. **No art and no new menus.**
- World collision (see Systems, World collision), a collision-aware camera, a destination beacon and route trail, a minimap if the cost is small, a frame-time overlay, and a streaming test across a bigger empty box at boost speed.
- The measured turn radius at cruise and boost (with and without the sharp turn), written down; the grid widths follow from it.

**M4 go/no-go (all measurable; the M4 exit test):**
1. **Flight feel.** A fresh player and Nate can take 90 degree corners at cruise on avenues and alleys of the proposed widths without the sharp turn being required for every corner. The measured minimum turn radius is written down and the grid widths follow from it.
2. **Collision feel.** In 10 minutes of play, grazes are slides, not stops. Nobody calls the walls unfair. The "stuck" case never occurs.
3. **Camera.** No clipping through a wall in the test alley, and no snap in more than a few cases per 10 minutes.
4. **Frame rate.** Holds the 60 fps cap on the Medium preset with comfortable headroom (a target: at least 30 percent of the frame budget free), and the 144 Hz preset is measured and reported. A streaming test at boost speed shows no frame spike over a set limit.
5. **Wayfinding.** A fresh player finds three destinations in a row, using the beacon and trail, without opening the map.
6. **Traffic.** A dense street runs inside the traffic budget without a drop in frame rate.

If 1, 2 or 4 fails, we do not build M5. The fallback is a single city route built as a special level (Option A in the T-151 proposal), and Nate decides.

### M5 City vertical slice

Goal: two districts and a loop, with a first art pass.
- Crust Junction and one hard district (Anchovy Avenue or Gorgonzola Heights), one Understreet connector designed from scratch, 6 to 8 authored orders across 3 destination types.
- The order board and the city map with the minimap, the road graph with traffic, air lanes, gate lines (Boost and Slice), an Enforcer precinct and patrol, and the city kit first pass in the night look.
- Free roam with time trials, a save of discovered Plorzod's and shortcuts, and placeholder audio.
- Script and UI text for the order board, the city map, free roam and the destination types.

Exit test: a new player takes 5 orders, finds a shortcut, buys an upgrade and the save loads back.

### M6 Content complete

- All districts, the full city kit, more destination types, the order pool and the fare table, rank unlocks, and the Understreet connectors.
- The full script and UI text: destination review pools, Enforcer barks, customer lines.
- Real music and SFX pass (Nate approves music). Expert mode (later, optional).
- Exit test: every district and destination type is reachable and balanced.

### M7 Beta and polish

- Balancing the star thresholds, fares, timers, scrap values and prices; accessibility options; the guidance options; bug fixing; performance on all presets; final art and audio.
- Exit: a release candidate.

### M8 Release

- Release candidate and shipping. Cut list if behind: later districts and destination types, the wardrobe, decals, expert mode.
