# Pitch

**Approved by Nate (T-046, 2026-11-24).** Design Doc v2 replaces the open-zone delivery game with a warp-tunnel racer (Nate's direction, 2026-11-24). The old pitch is kept in git history. Items marked "Writer proposal" are my reading of the redesign plan and need a Director check.

Title: "Starcrust Express" (approved by Nate, 2026-11-22). "Late Is Free" stays as the Plorzod Guarantee slogan. The project folder and code module are still named "Test".
Pip Calzoni delivers pizza for Peppy Plorzod's down the galaxy's warp-tunnel highways. Blast, weave and boost through traffic to reach the customer before the timer runs out, without getting wrecked or arrested. Every delivery earns a 1 to 5 star customer review, and your driver rating sets your pay.
Each level is one winding, fully enclosed warp tunnel, "Rainbow Road, but completely enclosed" (Nate), with a transparent shell so the galaxy shows outside. The tunnel is full of traffic, debris, asteroids and boost gates. The player gets there "by any means necessary" (Nate): a laser clears small and medium objects, weaving charges the style drive, and recklessness raises heat until the Enforcers come.
One-line hook: "Rainbow Road, but enclosed, with a laser and a customer rating."

### Key facts

- Genre: arcade tunnel racer with combat and style scoring, and light upgrade progression.
- Perspective: 3D, single-player, third-person (camera behind the ship).
- Engine: Unreal Engine.
- Tone: comedic, bright, cartoony sci-fi. Affectionate satire of fast food chains and ride-share reviews. No real brands. Lovably terrible, never grim (see Story Bible, comedic destruction rules).
- Target session: one tunnel takes about 1 to 1.5 minutes at cruise speed (it was 2 to 3 minutes; halved by Nate's call in the T-069 playtest: "doubling the speed of everything and cutting the time requirement in half", TUNE), plus an instant retry on a fail. A sitting is a handful of tunnels (TUNE).
- Scope target (Writer proposal, Director to confirm): the vertical slice has 3 tunnels. Launch has about 8 (TUNE). One ship chassis, 3 style abilities, one currency, menu-based meta screens.

### Working title

Approved: "Starcrust Express". No change in v2.

### Decisions (T-046, Nate approved all Director recommendations, 2026-11-24)

1. **Flight in the tunnel:** free flight inside the tube (A). Walls scrape and bounce, and the camera keeps following the ship. Wall-riding (B) is the first experiment if A feels aimless.
2. **Late equals fail:** yes. The level fails and the player retries at once.
3. **Style ability button:** Y (F on keyboard).
4. **Comedic destruction:** civilians eject in escape pods; nobody visibly dies.
5. **Meta screens:** menu-based Profile, Garage and Route map, not a flyable hub.

Other old open questions are closed by the redesign: pizza condition is out for good, one order at a time (a level is one delivery), Cheddar stays as the currency, PC first (gamepad and keyboard/mouse), the courier is a fixed default (Pip Calzoni) with a customisable look, and upgrades are permanent purchases.

# Pillars

**Approved by Nate (T-046, 2026-11-24).** Four pillars in priority order. When two ideas conflict, the lower number wins (1 beats 4).

### 1. Faster is better

The timer is always on screen and every second counts toward the rating. The player should always know what going faster is worth.

### 2. Any means necessary

The laser and recklessness are always an option, and heat is the price. Weave or blast is the player's choice in every stretch of tunnel. Neither path is "the correct one": levels must be fun and fast both ways.

### 3. Style pays

Near misses, boost gates and clean lines charge the style drive and raise the rating. The best players do it fast and stylishly. Style comes only from finesse, never from kills, which keeps the two paths separate.

### 4. Lovably terrible

Comedy lives in reviews, Enforcer chatter and exploding cargo. Failing is funny and instant to retry. The comedy never blocks play and nobody visibly dies.

### Changes from the v1 pillars (for Director and Nate)

- "Speed is money" became "Faster is better": the tip meter is gone, the rating replaces it.
- "Power-ups are routes" is retired with the power-ups. Its job (route choice) moves to "Any means necessary" (weave or blast).
- "Look cool doing it" became "Style pays": style is now a mechanic, not only cosmetics. Cosmetics remain in the Garage and must be visible in motion.
- "Lovably terrible" is kept and now also covers the new fail states.

# Core Loop

One level (about 1 to 1.5 minutes after the T-069 speed doubling, TUNE):
- Pick a tunnel on the Route map. The order card shows the customer, the pizza, the fare and the timer.
- Launch: the ship starts on the ramp of a Peppy Plorzod's junction with the box already loaded. The start line is the pickup, so there is no pickup leg. The timer starts at the launch.
- Fly: race down the tunnel through traffic, debris and asteroids. Weave, boost through gates, or shoot a way clear. Timer, hull, heat and style are on screen.
- Handle trouble: crashes cost hull. Offences raise heat. High heat brings Enforcers. Full style charge fires the selected style ability.
- Deliver: reach the customer's exit ramp. A short drop-in animation hands over the box and stops the timer.
- Review: the customer leaves a 1 to 5 star review with a line of text. Score sets the stars, stars set the tip, and the driver rating sets the pay multiplier. Cheddar is paid.
- Fail: blown up, captured by Enforcers, or out of time. The customer leaves a funny 1-star review and the player retries at once (one button).
Between levels (menu screens):
- Spend Cheddar in the Garage (upgrades, style abilities, cosmetics), read the Profile (driver rating and reviews), and pick the next tunnel on the Route map.
```
Route map > Launch at junction > Weave or blast > Deliver > Review > Pay > Garage > Route map
                                      \> Fail (hull, capture, time) > Instant retry
```
Why it loops: every tunnel is short, authored and replayable. The player can always find a faster or stylisher line for a higher star count. A better driver rating pays more, and Cheddar makes the ship faster, tougher or cooler.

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
- Heat sink (how fast heat decays)
- Style capacitor (how fast the style drive charges)
The ship now has a hull bar (see Hull and fail states). Ship feel target (Nate, T-069 playtest): high-octane and weighty. A very fast ship with real momentum, hard to throw around in traffic, with a clear sense of speed (FOV, trails, sound).

# Controls

Weighty arcade flight (Nate, T-069 playtest: "Ship handling feels too responsive and arcade-y, the flight should feel more weighty and realistic to make it harder to navigate the traffic and the tunnel"). It is still not a sim: no roll-pitch-yaw tedium, but turns have inertia and the ship carries momentum (see Flight model, Weighty handling). The ship accelerates to its cruise speed by itself. The player steers, boosts, brakes, shoots and fires style abilities. Gamepad (DualSense or Xbox layout) is the primary scheme; keyboard and mouse is fully supported. All bindings are remappable. Movement is the heart of the loop (Nate, T-027 playtest), so the maneuvers below are core, not optional. The movement model below was tuned in the M1 playtests and carries over to the tunnel, except where this section says otherwise (T-069 round 2 changes are marked).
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
| Boost (uses boost meter) | B (east face button) | Left Shift |
| Brake (hold to slow to a drift) | Left trigger (L2 / LT) | Left Ctrl |
| Laser (hold to fire) | Right trigger (R2 / RT) | Left mouse button |
| Style ability (fire the selected one) | Y (north face button) / Triangle | F |
| Select style ability | D-pad left / right | 1, 2, 3 |
| Honk (the pizza horn) | D-pad down | H |
| Reticle nudge (T-069: adjust the aim within about 12 degrees, springs back on release; pushing the stick or mouse up moves the reticle up; round 5 flipped the stick's vertical axis to match Nate's pad, see Reticle and lock-on) | Right stick | Hold right mouse button and move the mouse |
| Look back (hold) | Right stick click (R3) | V |
| Level out (pitch and roll back to flat) | L3 + R3 pressed together | C |
| Pause | Start | Esc |
| Free for later | D-pad up | Mouse wheel |
Binding decisions:
- Nate (T-034): "Let's bind all thruster movements to one button + a directional input." One thruster button (A on gamepad, Space on keyboard) does every thruster maneuver, and the direction held with it picks which one. The thruster button with the stick pushed in any direction except near straight up or down (or Space with A / D, optionally with W or S for a diagonal) is a barrel roll in that direction (round 5, see Thrusters). With no direction it is Thrust Up (T-069 build 2 brought thrust back, see Thrusters below; it was removed in the T-039 playtest). Thrust Down is the same button with the stick pushed down. Direction is read at the moment the button is pressed (see the thrust cone rules under Thrusters, round 5). A barrel roll fires once per press. Holding A with the stick within 20 degrees of straight up or down is a thrust for as long as it is held; a fresh press with the stick at any other angle past the dead zone is the roll. A neutral stick does nothing.
- Thrusters return (Nate, T-069 build 2 playtest: "Bring back thruster up and thruster down as a movement ability. Player should be able to hold them down to continue thrusting, but they should consume boost. Thruster up should be mapped to button A with no directional input, and thruster down should be mapped to X. Pressing both at the same time should cancel each other out."). See Thrusters below. Remapped in round 4 (Nate, T-069 build 3 playtest: "map thrust up to A + direction up and thrust down to A + direction down."): thrust is now A + stick up or down, X is free again, and the keyboard is Space + W (up) and Space + S (down), held. Left Alt is no longer bound.
- Boost is B / Left Shift (T-034). Brake is L2 / LT / Left Ctrl.
- The trigger counts as held past 30 percent pull (TUNE). Brake and laser are digital: there is no analog throttle or analog fire rate.
- Laser is R2 / left mouse (v2). RT was reserved for shooting (Nate, T-034), so this is the reserved slot in use.
- Style ability is Y / F (v2, answers open question 3). It took over from "Use power-up". Select ability is D-pad left / right, with 1, 2, 3 as direct keys. Honk moved from D-pad right to D-pad down (v2) because D-pad left / right now select the ability. X is free (and is free again after round 4, see Thrusters).
- Removed in v2: Use power-up, Cycle power-up (X / Square, mouse wheel).
- The right stick nudges the reticle (T-069, replacing camera pan, see Laser). Look back is R3 (hold). Recentre camera (L3 tap, middle mouse) is removed along with camera pan, because there is nothing to recentre (T-069 decision). Level out is L3 and R3 pressed together. To keep a Look back hold from firing first, it starts only after a 0.15 second delay (TUNE) in which L3 has not been pressed. Pressing both inside that window fires Level out instead.
- The right mouse button nudges the reticle (T-069, it was camera pan; the mouse otherwise steers). While it is held, mouse movement nudges the reticle and does not steer; on release the reticle springs back to centre and steering returns to normal. The left mouse button is the laser.
- Removed earlier: double-tap barrel roll, D-pad up/down thrust, the R / F thrust keys (the thrusters themselves came back in T-069 build 2 on A and X, and moved to A + stick up / down in round 4), B look back, X honk and the Tab cycle key. R is only the restart key on the review and fail screens, which are not in flight.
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
  - Distances that are about the ship's size do not double with the speeds: near miss 3 m, Blink 60 m, hull radius and the barrel roll distance (30 m then, 25 m since round 4; round 5 made it an impulse that settled at about 25 m, and round 6 raised it to about 35 m).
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
  - Cooldown is 0.6 seconds after it ends (TUNE, T-043; it was 1.0 s). It costs 10 percent of the boost meter when it starts (TUNE; Nate, T-069 build 2 playtest: "Make barrel rolls consume boost."). It needs at least that much in the meter. Below it no roll happens and the HUD flashes the meter with a "Not Enough Boost!" cue. The Recharging lockout does not block a roll while the meter still holds 10 percent, and a roll that drops the meter to 0 triggers the lockout. It does not start, end or extend Extra Crispy. During the roll the hitbox is 30 percent smaller (TUNE), so tight gaps become passable. Use it to dodge traffic, slip through a gap, line up a gate or change the ship's heading. A barrel roll through a gap near a hazard charges the style drive (see Style drive and abilities). A barrel roll also opens a 0.3 second evade window (see Evade window below), and the Perfect Dodge still triggers on the start of the roll.
Thrusters (T-069 build 2, Nate, T-069 build 2 playtest; all numbers TUNE):
- Thrust Up is A with the stick pushed up. Thrust Down is A with the stick pushed down (round 4, Nate, T-069 build 3 playtest; the up / down test became a cone in round 5, see below; it was A with no steer for up and X for down). On the keyboard, Space + W thrusts up and Space + S thrusts down. Both are held moves, not taps: while held, the ship accelerates along its own up (or down) axis to a vertical speed of 4000 cm/s, ramping in over about 0.15 seconds. On release it eases back to 0 over about 0.2 seconds.
- Thrust is added to forward flight and does not replace it. The tunnel wall still stops it.
- Boost cost: thrusting drains the boost meter at 0.2 per second, faster than boosting (0.125 per second). The thrusters do not work while the meter is empty or in the Recharging lockout. Thrust that empties the meter triggers the normal lockout.
- Thrust cone (round 5, TUNE; it replaced the round 4 dominant-axis rule): on the A press, if the stick is within 20 degrees (ThrustConeDeg) of straight up or down, A starts a thrust, held for as long as A is held. Every other direction past the dead zone is a barrel roll (see Barrel roll above). A neutral stick does nothing.
- While thrusting, the vertical stick axis drives the thrust direction instead of pitch, so the ship does not pitch. Yaw from the horizontal axis still works. Flipping the stick between up and down flips the thrust direction. Releasing A, or returning the stick to neutral, ends the thrust.
- X is no longer a thrust button and is free. Left Alt is no longer bound.
- The old "up and down held together cancel out" rule is retired, because one stick axis now picks one direction.
- Thrusters count for the Perfect Dodge (see Style drive and abilities).
- Evade window (T-069 build 2): starting a barrel roll or firing any style ability (Blink, Crust Shield, Warp) opens a 0.3 second evade window, measured from activation (round 4, Nate, T-069 build 3 playtest: "Reduce the tractor beam from 0.5s to 0.3s."; it was 0.5 s). It is a general "evade" state that hazards can opt into. Right now only the tractor beam uses it; collisions, Enforcer bolts and walls ignore it.
- Visual lean (T-037, Nate: "the ship should lean into turns. When turning left, the left side of the ship should lower"): the ship model banks into turns in proportion to yaw rate, up to 35 degrees (TUNE) at full yaw, smoothed over about 0.15 seconds (TUNE). It is cosmetic only: it moves the mesh, not the flight model, steering or hitbox, and it is added on top of manual roll and barrel roll.
- All maneuvers work normally during boost and Extra Crispy.
Flight in the tunnel (open question 1, option A is the working default, TUNE):
- Free flight inside the tube. The tube is wide enough for the 35 m barrel roll and for traffic lanes (see Tunnels).
- Walls scrape and bounce: touching the wall costs speed and bounces the ship back toward the centre. A hard hit costs 5 hull (Writer proposal, TUNE). Scraping along the wall at a shallow angle costs speed only.
- The ship cannot leave the tube. Turning around is allowed, and a "Wrong Way" marker shows after 3 seconds facing backwards.
- The M2 tunnel builder task includes the decision. If A feels aimless, the first experiment is B (wall-riding).
Notes:
- Menus: standard navigation on the d-pad/stick and mouse.
- Accessibility: hold or toggle boost and laser, adjustable camera shake and FOV effects, subtitles on (lines under 90 characters, see Script). Reticle nudge can be switched off (bolts then fire along the nose). Bullet time can be switched off (T-069 build 2, "Bullet Time" option; the Perfect Dodge then gives its rewards without the slow motion). All bindings stay remappable.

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
- Special camera moments: a short pull-back on a Warp, a flash and pop on a Blink, a drop-in on delivery, a quick shake on a hull hit and a slow-motion beat when the ship blows up. All are quick (under 1.5 seconds) and never take control away for long.
- Look back: hold R3 / V to see behind the ship (useful when Enforcers chase). The camera never clips into the tunnel wall or traffic (spring arm with collision, and the arm shortens near obstacles). The tunnel shell is transparent from inside, so the galaxy outside is always visible.
- Lock-on helper: the tunnel exit is shown as a distance-remaining readout and a progress bar. There are no edge arrows (the tunnel is a one-way line).
- No first-person view in v1 (an optional cockpit view is a stretch goal).

# Systems

All numbers are first-pass values to tune in the M2 prototype (marked TUNE). Numbers from the redesign plan are the Director's starting defaults. Numbers marked "Writer proposal" are mine and need a check.

### Tunnels

- A level is one warp tunnel: a winding, fully enclosed tube built along a spline. Length is about 1 to 1.5 minutes at cruise (about 6.6 to 9.9 km at 11000 cm/s, TUNE). The same length takes half the time after the T-069 speed doubling, which is Nate's call ("cutting the time requirement in half").
- The shell is a transparent tube with lane markings, and the galaxy shows outside it (planets, nebulae, other tunnels). Nothing outside the shell can be hit or interacted with.
- Width: the tube is wide enough that the 35 m barrel roll and a loop both fit. Starting value: 150 m across at the widest, 100 m at the narrowest (Writer proposal, TUNE). The 100 m minimum still fits a 35 m roll.
- Lanes: traffic follows fixed lanes along the spline. There are 5 lanes (centre, left, right, top, bottom, TUNE), and a stretch may use 1 to 5 of them.
- Start: the ship launches from a Peppy Plorzod's junction (see Story Bible). The start ramp is a short, safe stretch (no traffic for the first 5 seconds).
- Exit: the tunnel ends in the customer's exit ramp, a wide bay. Flying through the drop ring (about 40 m across, TUNE) is the delivery.
- Every tunnel has a par time (the time to fly the main line at cruise with no boost). Par is computed at the new cruise speed (11000 cm/s), so the time requirement halves on its own (Nate, T-069 playtest: "cutting the time requirement in half"). Timer = par time + 15 seconds (TUNE, the grace stays 15 s). Typical par times: Easy about 53 s, Medium about 68 s, Hard about 83 s (TUNE).
- Retry is instant: a fail restarts from the junction in under 3 seconds (TUNE). There are no checkpoints inside a tunnel.
- Tunnel rules for authors are in Levels, Level design rules.

### Traffic and obstacles

Traffic is authored per tunnel, flows along the lanes and reacts to nothing but collisions. Everything has a toughness (laser hits to destroy) and a collision damage to the hull.
| Object | Toughness | Collision hull damage | Laser | Notes |
| --- | --- | --- | --- | --- |
| Small debris | 1 hit | 10 | Free to destroy | Crates, panels, loose cargo |
| Civilian ship | 2 hits | 20 | Raises heat | Commuter pods, bubble cars, tour pods |
| Medium asteroid | 4 hits | 20 | Free to destroy | Drifting or static |
| Cargo ship | 4 hits | 20 | Raises heat | Spills cargo when destroyed |
| Large asteroid | Cannot be destroyed | 40 | Avoid | Static, fills a lane or two |
| Star cruiser | Cannot be destroyed | 40 | Avoid | Huge, slow, lane-hogging |
| Enforcer patrol saucer | 6 hits | 20 (Writer proposal) | Each bolt raises heat | Chasers and patrols, see Heat and enforcers (T-069: now destructible) |
| Enforcer cruiser | 12 hits | 40 | Each bolt raises heat | Tractor-beam ship, see Heat and enforcers (T-069: now destructible) |
- Civilian and cargo ships drive along their lane, mostly in the same direction as the player and slower than cruise, so the player overtakes. All traffic lane speeds doubled with the T-069 speed change. Some oncoming lanes appear in harder tunnels (TUNE).
- Debris and asteroids can be static or drifting across a lane.
- Avoid-only objects (large asteroids and star cruisers) are marked with a red-and-white stripe and a warning flash so they read at speed. This is part of the "avoid" language: red stripes mean "do not shoot".
- Damage numbers are the Director's defaults (Debris 10, ship collision 20, large asteroid or cruiser 40). Toughness and the per-ship values in the table follow the plan's laser defaults.
- Destroyed objects do not block the lane for long: debris cleans up after 3 seconds.
- Hitting a civilian or cargo ship counts as ramming (heat) and as a "civilian hit" in the score. Destroying debris and asteroids is free.
- Collision speed loss (Nate, T-069 playtest: "There's no real reason to use the laser right now... There needs to be a better risk/reward for going in gun's blazing"; TUNE, Director numbers): a collision now costs speed as well as hull. A ship collision (civilian, cargo, Enforcer) drops the ship to 50 percent of cruise speed, and debris to 75 percent. The ship then accelerates back as normal, and Extra Crispy ends. Asteroids and star cruisers: Writer proposal, same as a ship (50 percent). Clearing the lane with the laser is now the fast line. While Crust Shield is active there is no speed loss (Writer proposal).

### Hull and fail states

- Hull starts at 100 each level and does not regenerate inside the level. The Hull upgrade raises it.
- Damage: see Traffic and obstacles. A hard wall hit costs 5 (Writer proposal, TUNE). Enforcer shots cost hull too (see Heat and enforcers).
- After a hit the ship has 1 second of invulnerability (TUNE) so one scrape cannot hit twice.
- There are three ways to fail:
  - **Blown up:** hull reaches 0. The Crust Bucket pops in a cloud of toppings and Pip ejects in an escape pod (see Story Bible, comedic destruction).
  - **Captured:** a tractor beam fires and no evade window is open when the beam fires (T-069 build 2; the window is 0.3 s since round 4; it was a beam held for 3 seconds, then a 0.5 second escape window after firing; see Heat and enforcers).
  - **Out of time:** the timer reaches 0 before the ship passes the drop ring (T-046 decision 2).
- A fail shows a funny 1-star review and a Retry button. The review counts as 1 star in the driver rating. A fail pays nothing.
- Retry returns to the junction start in under 3 seconds (TUNE). The player can also quit to the Route map.

### Laser

- Fire: hold R2 / left mouse. The laser fires bolts toward the reticle, about 5 per second (TUNE). The reticle sits on the nose by default and the right stick nudges it (see Reticle and lock-on below). Bolt range doubled to 30000 cm (was 15000, TUNE).
- Overheat meter: each bolt adds heat to the laser. At full the laser locks out ("Overheated") until it cools to 40 percent (TUNE). Starting values: full in 4 seconds of continuous fire, cools at 0.25 per second (Writer proposal, TUNE). This is separate from Heat (the wanted level). The player sees it as the laser bar. Writer proposal: call it the "laser coil" in UI text so the two meters do not clash (see handoff).
- Damage: each bolt does 1 hit of toughness. Debris dies in 1, civilian ships in 2, medium asteroids and cargo ships in 4, Enforcer patrol saucers in 6 and Enforcer cruisers in 12. Large asteroids and star cruisers ignore the laser (bolts spark off them).
- Bolts do not hurt the shell or the player.
- Hit feedback: a spark on hit, a bigger flash and a sound on a kill, a crosshair that flashes on a kill, and a red flash if the target raises heat (so the player learns which targets are costly).
- Destroyed civilian and cargo ships pop comically (see Story Bible).
- Reticle and lock-on (Nate, T-069 playtest: "R3 should instead allow the player to adjust (not freely control) the reticle... There should also be a lock on system when the reticle is hovering over an object for a duration"; numbers TUNE, Director):
  - Reticle nudge: the right stick (or holding the right mouse button and moving the mouse) moves the reticle within a cone of about 12 degrees around the nose and it springs back to centre on release. Vertical axis (round 5, Nate, T-069 build 4 playtest: "aiming with the right stick is definitely inverted along the vertical axis... moving it right and up will make the reticle go right and down. Invert aiming on the vertical axis."): Nate's pad is the ground truth. The right stick's Y is negated in the reticle path by default (bReticleInvertY now defaults to true, or the code negates it and the option flips it back), so pushing the stick up moves the reticle up. The Invert Y option stays for players who want the other way, and the console command and diagnostic log line stay. Bolts fire toward the reticle. Level out (L3 + R3, C) is unchanged.
  - Lock-on: keeping the reticle over a destructible target (within a small tolerance) for 0.4 s locks it. While locked, bolts home onto that target as long as it stays inside the cone and in range. The lock breaks when the target leaves the cone or range, or dies. Indestructible objects (large asteroids, star cruisers) cannot be locked.
  - Without a lock the laser does not aim for the player: bolts fly where the reticle points, so lining up still takes steering.
- Kills refill the boost meter (Nate, T-069 playtest, Director numbers, TUNE): debris +4 percent, medium asteroid +6 percent, civilian ship +8 percent, cargo ship +12 percent. Guns blazing buys speed, but civilian and cargo kills still raise heat, so it is paid for in heat.
- Cargo pickup cloud: a cargo kill also spills a cloud of pickups. Flying through it gives +5 percent to the style meter (TUNE). This is a small, flagged exception to "kills charge nothing" (see Style drive and abilities): the player has to fly through the cloud, so it still asks for steering.
- Laser upgrades (Garage): more cooling, and one extra point of damage at level 5 (Writer proposal, TUNE).

### Heat and enforcers

Heat is the wanted level, 0 to 3 stars, shown on the HUD. It rises with offences and decays when the player behaves. T-069 round 2 rebuilt the Enforcers (Nate, T-069 playtest). All numbers are TUNE (Director numbers unless marked).
- Offences (TUNE, Writer proposal for the numbers): destroying a civilian or cargo ship +0.5 star, ramming a ship +0.5 star, each bolt that hits an Enforcer +0.5 star, and destroying an Enforcer +1 star on top. Destroying debris and asteroids is free.
- Decay: after 8 seconds without an offence heat falls by 1 star every 4 seconds (TUNE, the plan gives only the 8 seconds). The Heat sink upgrade shortens this.
- Heat 1: Enforcers arrive and match the player. They shout at the player on the radio.
- Heat 2: they shoot (5 hull per hit, TUNE). The shots are visible, dodgeable bolts.
- Heat 3: an Enforcer cruiser starts a tractor-beam charge (see Telegraphed tractor beam below).
- In front, not behind (Nate, T-069 playtest: "Have them come from in front of the player and then stay locked slightly in front of the player, traveling at the same cruising speed... see the incoming shots and respond, as well as shoot them down with a laser. Warping would break the lock, and the enforcers would have to catch up"):
  - Chasers arrive from ahead, slow to match the player's speed and hold station about 60 to 90 m ahead, staggered across lanes. They face back toward Pip and shoot backwards. Enforcer speeds doubled with the T-069 speed change.
  - A Warp breaks their station-keeping. They fall behind, then catch up and re-take station ahead over about 4 seconds.
  - Enforcers vanish when the level ends.
- Enforcers can be destroyed (T-069, they could not be before). A patrol saucer takes 6 hits and a cruiser takes 12. Each bolt still adds heat, and a kill adds +1 star. The old half-second laser stagger is retired.
- No ramming (Nate, T-069 playtest: "No counterplay to ramming, lets remove that behavior for now"). Enforcers no longer ram. The old 15 hull ram is retired.
- Telegraphed tractor beam, evade version (Nate, T-069 playtest: "Instead of having to stay in the tractor beam for 3 seconds... an onscreen indicator counting down to when the tractor beam shoots out. The player will have a short window where they can escape it using a barrel roll, style ability, etc."). Changed in build 2 (Nate, T-069 build 2 playtest: "Instead of giving the player a window after the beam connects, lets give rolling and style abilities a small invulnerability window (I-frames) that has to be active when the beam connects. The window should be about .5 seconds. The invulnerability should only apply to the tractor beam right now."):
  - At heat 3, a cruiser holding station ahead starts a 3 second charge. It is shown as an on-screen countdown ring over the cruiser plus a HUD warning (see HUD).
  - When the charge ends the beam fires (it reaches 80 m, TUNE). If an evade window is open at that moment (a barrel roll or a style ability started in the last 0.3 seconds, see Evade window under Thrusters; it was 0.5 s before round 4, Nate, T-069 build 3 playtest), the beam is dodged and the cruiser recharges for 6 seconds. The player has to time the roll or ability to land inside the last 0.3 seconds of the countdown.
  - If no evade window is open, Pip is captured at once and the run fails as Captured. The 0.5 second post-fire escape window is removed (and the evade window is 0.3 s), and so is the old rule that an ability already active at fire time counts. There is no 3 second hold any more.
  - Destroying the cruiser during the charge cancels it.
  - The old 3 second capture-progress ring is retired and replaced by the countdown ring.
- Authored patrol Enforcers sit in some tunnels and do not chase until heat 1 (Writer interpretation of "Enforcers" as traffic). They are destructible like any Enforcer, and shooting one raises heat.
- Heat counts toward the rating: the highest heat reached is subtracted from the score (see Rating and reviews).

### Style drive and abilities

The style drive is a meter charged only by finesse.
- Charges from (TUNE): a near miss (passing within about 3 m of a ship or hazard at speed), a boost gate, a barrel roll through a gap near a hazard, and a Perfect Dodge (below), and chains of these within 2 seconds (each link in the chain adds to the value). Writer proposal for values: near miss 10, gate 15, barrel-roll gap 20, chain bonus +5 per extra link (TUNE). Full is 100.
- Perfect Dodge (new, T-069 build 2; Nate, T-069 build 2 playtest: "Add a super near miss / perfect dodge feature. This happens when the player uses a barrel roll or thrust up/down to narrowly avoid a collision. This should trigger bullet time (time slows down) for a short duration, and the player should get big style points and a short burst of speed."). All numbers TUNE:
  - Trigger (round 4, Nate, T-069 build 3 playtest: "have a collision prediction system, where we are checking if a collision will happen within the next 0.3s based on the ships current position and velocity. If the player inputs a thrust or roll within that window and also avoids a collision, they get a perfect dodge."): each frame the game predicts collisions with every live traffic object, hazard and Enforcer, using the ship's current position and real velocity, each object's own velocity and the sphere radii. If the closest approach within the next 0.3 seconds (PerfectDodgeLookaheadSec, TUNE) is a hit, that object is a threat. If the player starts a barrel roll, or starts a thrust (the frame the thrust input begins), while an object is a threat, and the ship then passes that object without touching it, that is a Perfect Dodge. The input must come after the threat was first predicted, and the predicted hit must not have happened yet.
  - Not a Perfect Dodge: dodging by plain steering with no roll or thrust input; a roll or thrust started when nothing was predicted to hit; a collision that happens anyway.
  - Removed in round 4: the old 150 cm surface-gap trigger, and the rule "during a roll or thrust, or within 0.2 seconds after". The ordinary near miss stays at 300 cm for close passes that are not Perfect Dodges. A Perfect Dodge replaces the near miss or roll-gap charge for that object.
  - Reward: +40 style, counted as a chain event at its own base value; a speed burst (speed set to at least boost speed for 1.0 second, without draining the meter); and a HUD pop, "Perfect Dodge!".
  - Bullet time: global time dilation of 0.3 for 0.6 seconds of real time, easing back to 1.0 over the last 0.15 seconds. Timers that run in game time (the delivery timer and Extra Crispy) slow down too.
  - Cooldown: 2.0 seconds of real time between Perfect Dodges, so bullet time cannot chain endlessly.
  - Accessibility: a "Bullet Time" option (bSlowMoEnabled). When off, the Perfect Dodge gives the reward without the slow motion.
- Kills charge nothing. This is on purpose: blasting and weaving earn different things. The one flagged exception (T-069) is the cargo pickup cloud, which gives +5 percent when flown through (see Laser). Kills refill the boost meter instead.
- Full charge fires the selected style ability with Y / F. The meter must be full. The ability drains it. The Style capacitor upgrade makes it charge faster.
- Selection: D-pad left / right (or 1, 2, 3) picks the ability. The selected ability shows beside the meter.
- Pip starts with one ability (Blink). The others are bought in the Garage.
Abilities (Nate's early ideas, adapted; all TUNE):
- **Blink:** a short teleport in any direction, through objects. The player aims with the steer input at the moment of firing. Distance about 60 m (Writer proposal). Brief invulnerability during the blink.
- **Crust Shield:** the ship is indestructible and faster for 4 seconds. Collisions do no hull damage and ramming through civilian ships still counts for heat. Speed becomes the boost speed for the duration (without draining the meter). Firing it opens the 0.3 second evade window, so it can dodge a tractor beam (see Heat and enforcers).
- **Warp:** a jump about 800 m ahead along the tunnel (doubled in T-069 with the speeds), then flight resumes. It breaks Enforcer station-keeping. It is the old Warp Drive, adapted: no longer a pickup, and it follows the tunnel's curve (Writer interpretation). The ship is invulnerable during the jump and steering is locked for about 1 second. 800 m is still about 7 seconds of cruise.
- Abilities do not stack and cannot be fired during another ability. Blink, Warp and Crust Shield (like a barrel roll) each open a 0.3 second evade window that dodges a tractor beam if it is open when the beam fires.

### Rating and reviews

Every finished level ends with a customer review. The level's score sets the stars.
- Score = time left + style earned + hull left - heat peak - civilians hit. Writer proposal for weights (TUNE): 10 points per second left, 1 point per style point earned, 1 point per hull left, 50 points per heat star at the peak, 25 points per civilian ship hit or destroyed.
- Stars: each tunnel has score thresholds for 1 to 5 stars. A fail is always 1 star. Thresholds are set per tunnel during greybox tuning. A first-try clean run on the main line should earn 3 stars. 5 stars needs a fast, stylish or well-blasted line (TUNE; T-069 round 2 retunes the starter tunnel's thresholds). Tuning note: with par halved there are fewer seconds left to score, so the 10 points per second weight may need raising (Writer proposal).
- Customer types are reviewers with quirks. Each type applies a multiplier to one score term (see Story Bible, Recurring customer types). Examples (Writer proposal): the Clock-Watcher doubles time left, the Big Spender doubles style, the Critic doubles hull left and civilians hit, the Cheapskate makes every star threshold 20 percent harder, the Hangry Hordes ignore heat and civilians hit, the Sleepy Hermit ignores heat and gets 10 extra seconds.
- Review card: stars, a one-line comment and 1 to 3 tags driven by what happened (for example "Fast", "Stylish", "Reckless", "Smelled of pepperoni"). The text comes from the Script pool.
- The driver rating is the average of the last 20 reviews (stars, including fails). It starts at 3.0 with 5 placeholder reviews (Writer proposal, TUNE). It shows on the Profile screen with the review history, best and worst reviews and the rating trend.
- Pay: Pay = base fare x rating multiplier. The multiplier runs from 0.6x at a rating of 1.0 to 1.4x at 5.0, in a straight line: 0.6 + 0.2 x (rating - 1) (the plan gives the end points).
- Fare: Easy 100, Medium 200, Hard 400 Cheddar (the old fares, TUNE).
- Tip: the stars also set a tip, as a share of fare (the old tip curve reused, Writer proposal): 5 stars 100 percent, 4 stars 60, 3 stars 30, 2 stars 10, 1 star 0. The rating multiplier applies to fare plus tip.
- The payout screen counts the fare and tip up, then shows the multiplier.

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
- Each gate gives three things: +10 percent of the boost meter (capped at full), an instant Extra Crispy with a 1.5 second hold (it was 2.5 s, T-069), a speed ramp (T-069 build 2, Nate, T-069 build 2 playtest: "After hitting a boost ring, make the ship speed ramp up over a short period instead of immediately jumping to extra crispy speed. It is jarring hitting a boost ring now when going slow."; the ship eases from its current speed up to boost speed with an ease-out, TUNE. Round 4, Nate, T-069 build 3 playtest: the ramp starts gently and its length scales with the speed gap, interpolated linearly by gap. Round 5, Nate, T-069 build 4 playtest, made it quicker and punchier: the length runs from 0.3 seconds (GateRampSecMin) for cruise to boost up to 0.45 seconds (GateRampSecMax) from drift speed or below; the shape eases in for the first 0.05 seconds, so there is no single-frame acceleration spike, and then eases out, so most of the speed gain lands early; the camera adds an acceleration kick (see Camera); the state, HUD, meter tick and hold timer still start at once, and the 1.5 second hold counts from the gate), and a charge for the style drive (see Style drive and abilities).
- If the ship is already Extra Crispy, the gate instead adds 1.5 seconds to the remaining hold. The remaining hold is capped at 6 seconds.
- A gate taken during Recharging counts toward the 25 percent needed to unlock boost.
- A collected gate dims for the rest of the run (there is no respawn: a level is one run).
- Placement (T-069, TUNE): gates are laid in chains, but each next gate is offset by a lane or set at a different height, and spaced about 2 to 3 seconds apart at boost speed (about 330 to 500 m). Keeping a chain needs steering, a barrel roll or a well-timed boost, not just holding a line. 1.5 seconds at 16500 cm/s is only about 250 m, so the longer gaps need a boost to bridge them. Gates show a small marker only within 400 m (TUNE), never edge arrows.
- Gates cannot be shot (the laser passes through them).
Why it works: the player boosts to enter the state, lets go, uses the free speed to dive for the next gate, and gets style charge along the way. The meter refills slowly in between and the gates feed it. A skilled player chains gates and stays Extra Crispy through long stretches of a tunnel. Kills feed the meter too (see Laser), so blasting is a second way to stay fast. This is also the "faster is better" and "style pays" link.
Tuning note: the timer uses cruise speed (11000 cm/s), so gates and Extra Crispy are what turn a 3-star run into a 5-star run.

### HUD

Always:
- Timer: a pizza-shaped clock that gets burnt-looking as time runs out, top centre, with a number. Always on screen from launch (Pillar 1).
- Hull bar: a bar with the number.
- Heat stars: 0 to 3 stars, flashing when heat rises.
- Style drive: a bar with the selected ability's icon and name. It flashes when full ("Ready").
- Laser coil bar: shows the laser's overheat. "Overheated" when locked out.
- Boost meter: a bar near the bottom centre. "Boost Ready" when usable; it drains while boosting; at empty it shows "Boost Empty", then "Recharging" until 25 percent, when it flashes once. A boost gate pops the bar with a "+10%" tick.
- Extra Crispy badge: while the held-speed state is active, a flaming badge above the boost bar with a draining ring. "Cooling Down" during the ease-down.
- Progress bar: a line showing the distance to the exit, with a marker for the ship.
- Gate markers: boost gates within 400 m show a small marker dot. No edge arrows.
- Enforcer indicators: an arrow at the screen edge for an Enforcer that is off screen, only at heat 1 and above. Enforcers hold station ahead, so most are on screen.
- Lock-on bracket (T-069): a bracket on the target under the reticle that closes in over the 0.4 s it takes to build a lock, then shows a solid "Locked" state. A "Lock Lost" flicker when the lock breaks. Indestructible objects never show a bracket.
- Beam countdown (T-069, replaces the capture ring): when a cruiser starts its 3 second charge, a countdown ring closes over the cruiser and a HUD warning ("Tractor Beam Incoming!") shows. In build 2 the countdown's last half second read as a timing hint; since round 4 the cue ("Roll... NOW!") shows while 0.3 seconds or less of the countdown remains, matching the evade window, so the player knows when to roll or fire an ability; there is no prompt after the beam fires. A dodged beam shows "Beam Dodged!". Not enough boost for a roll or thruster flashes the boost meter with "Not Enough Boost!". A Perfect Dodge pops "Perfect Dodge!" with the bullet time.
- Pops: a kill shows a small boost-refill tick on the boost bar, and flying through a cargo cloud shows a style tick.
- Radio subtitle: one line at the bottom for radio and Enforcer chatter.
Review and fail screens:
- Review card, stars, score breakdown, Cheddar payout and driver rating change. R or A restarts at once. See Rating and reviews.

### Currency and the Garage

- Currency: Cheddar. Earned from fare and tip. One currency only (no premium currency, no real-money store).
- Where it is spent: the Garage, a menu screen with 4 tabs: Upgrades, Style abilities, Paint and Parts (cosmetics) and Wardrobe (courier cosmetics). It is a menu, not a flyable hub (open question 5).
- Other menu screens: the Profile (driver rating, review history) and the Route map (junctions and tunnels, see Levels).
- Prices are first-pass. A new player earns about 300 to 500 Cheddar over the first three tunnels (Writer proposal, TUNE). Upgrades are mid-priced, cosmetics span cheap to prestige.
Ship upgrades (5 levels each, cost 150, 300, 600, 1,200, 2,400 Cheddar, TUNE):
- Engine: cruise top speed (+6 percent per level).
- Boost tank: boost duration and refill rate.
- Steering: turn rate and drift grip.
- Brakes: stronger Brake.
- Hull plating: +10 maximum hull per level (Writer proposal).
- Laser coil: slower overheat, faster cooling.
- Heat sink: heat decays faster.
- Style capacitor: faster style charging.
Style abilities (Garage, TUNE): Blink is the starting ability. Crust Shield costs 400 Cheddar and Warp costs 600 Cheddar (Writer proposal). More abilities after launch are a stretch goal.
Cosmetics (no stats; bought with Cheddar; they show on the ship in the Garage, in flight and on the review card):
- Paint: colours and patterns (solid, stripes, flames, cheese-wedge, burnt-crust).
- Decals: stickers on the hull (fake sponsors, mascot faces, "How's My Driving?").
- Trails: the engine and boost trail (sparks, melted cheese, rainbow, confetti, pepperoni).
- Toppers: the rooftop sign (shapes and animated signs).
- Laser colours: the bolt colour and sound (Writer proposal).
- Courier wardrobe (stretch): suit, visor, headset, hat.
Prices: 100 to 600 Cheddar for common, 1,000 to 3,000 for prestige items. Each purchase shows a preview on the ship.

### Progression

- Tunnels unlock on the Route map with a total of stars and a driver rating (TUNE). Writer proposal: the second tunnel needs 3 stars total, and later tunnels need a driver rating of 3.0, 3.5 and so on.
- Ranks (Trainee, Courier, Senior Courier, Shift Lead, Employee of the Month) are cosmetic titles tied to total Cheddar earned, with a small free item at each rank.
- Driver rating changes pay only. It never locks the player out of replaying a tunnel.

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

### Scope guardrails

- One ship chassis; one currency; no multiplayer; no procedural generation (tunnels are hand-built).
- The new systems (tunnels, traffic, laser, heat, style, ratings) are proven in one greybox tunnel before any art or meta progression (see Milestones).
- Hull, heat and fail states must keep retry instant, or the "lovably terrible" pillar breaks.

# Levels

### Structure

The game is a network of warp tunnels linked at junctions. A Peppy Plorzod's sits at every junction (see Story Bible). Each level is one tunnel from a junction to a customer's exit ramp. There is no flyable hub. Between levels the player uses menu screens: the Route map (junctions linked to tunnels, with the best star count on each), the Garage and the Profile.

### Tunnels (proposed, for M3)

Names reuse the v1 zones as the places the tunnels pass through. Detail in the Story Bible. Writer proposal, Director to confirm.
1. Cheddar Reach Run (starter): a wide, gentle tunnel through an asteroid-belt suburb. Light traffic, few avoid-only objects. Teaches the laser, gates and the heat stars.
2. Sauce Nebula Bypass: a winding tunnel through a red gas cloud. Heavier traffic and the first star cruisers. Teaches the style drive.
3. Pepperoni Rings Loop: a tunnel that coils around a ringed gas giant, with ring debris outside the shell. Many gate chains. Teaches Enforcer pressure.
4. The Gorgonzola Gap Interchange (post-slice): the busiest tunnel, oncoming lanes, patrol Enforcers and the most stars on offer.

### Level design rules

- Length: about 1 to 1.5 minutes at cruise (T-069 speeds, TUNE). Greybox first, and tune the timer and star thresholds in the greybox.
- Shape: a winding spline with bends the player can read 3 seconds ahead (about 330 m at cruise). No blind turns that end in an avoid-only object.
- Lanes: 5 lanes. Every stretch must leave at least one lane fully clear of avoid-only objects for the whole length of the tunnel (so a pure weave is always possible).
- Traffic density: starter tunnel 1 to 2 ships per 100 m, mid tunnels 3, hard tunnels 5 (TUNE, Writer proposal). A blast through a dense stretch must be faster than weaving it (otherwise the laser is not a real option, Pillar 2; T-069 collision speed loss and kill boost refills back this up), and weaving must charge style.
- Gate chains (T-069): one chain of 4 to 6 gates at least every 30 seconds of flying. Spacing about 2 to 3 seconds apart at boost speed (about 330 to 500 m). Every gate is offset from the last by a lane or a different height, so a chain needs steering. Gates sit in all lanes over the tunnel, not only the centre.
- Avoid-only objects (large asteroids and star cruisers): place them in weave sections, in front of a dense lane, never as the last thing before a tight bend and never in the first 10 seconds. Never block more than 3 of the 5 lanes at once. Always mark them with stripes. A star cruiser is a good "wall" that forces a choice of side.
- Destructible clutter (debris, medium asteroids, civilian and cargo ships) fills the straights so the laser has targets and the player can see the benefit.
- Pacing: three beats per tunnel. Opening (calm, 20 percent, teach), middle (busy, 60 percent, choices and gate chains) and finale (a gauntlet, 20 percent, then a clear run to the exit).
- Junction start: the level starts at a Peppy Plorzod's junction, with a short launch ramp and a glimpse of the storefront. There is nothing to destroy in the first 5 seconds.
- Customer exit: the tunnel ends in a wide exit bay with the customer's building outside. The drop ring is large and lit. The last 150 m is clear of traffic.
- Transparent shell and the galaxy outside: the view outside should change over the level (a planet passing, a nebula, another tunnel crossing above). Landmarks outside tell the player how far along they are. The outside is never interactive and never blocks the camera.
- Enforcers: no Enforcers are scripted at heat 0 except patrols (destructible, see Heat and enforcers). Chasers come from the heat system.
- Greybox test: fly each tunnel three ways (weave only, blast only, and the best line). All three must be fun, the best line must be fastest, and blast-only should be faster than weave-only by 10 to 20 percent but end with high heat (TUNE).
- Every tunnel needs a clear "best line" that rewards boost gates and near misses, and a visibly "lazy line" that is safe and slow.

### Scope note

Tunnels 3 and 4 (and later tunnels) are the first to cut if production is behind. The vertical slice minimum is 3 tunnels.

# Art Direction

Direction only. The look is being explored in parallel style frames, so this section will be updated once Nate picks a style; nothing here locks the look.
- Mood: bright, cartoony, saturated sci-fi. Chunky readable shapes. A clean silhouette for the ship, traffic, Enforcers and gates at high speed.
- The tunnel (key look): a transparent tube with lane markings and glowing rails, with the galaxy visible outside. It must read as "Rainbow Road, but completely enclosed" (Nate). The concept artist's first style frames cover the tunnel interior, then the Enforcer ship, then civilian, cargo and star-cruiser ships. This is a key location, so it goes to Nate.
- Readability first: the player moves fast, so avoid-only objects (red-and-white stripes), destructible clutter, gates and the exit need strong colour and shape coding.
- Satire in the details: signs, packaging, uniforms and the chain's mascot are used as a visual joke (the cheerful chain logo on everything, mostly peeling). The Plorzod's junction is a recurring landmark.
- Comic destruction: confetti and sparkle pops, escape pods with rude signs, spilled cargo (see Story Bible). No gore, no bodies, no realistic fire.
- Cosmetic-friendly: the ship is built from separate, swappable parts and a paint system (trails, decals, toppers, laser colour) and these must read in motion.
- Technical aims for a small team: a modular tunnel kit built along splines, simple stylised materials, few unique assets, and lots of effects (trails, laser, blink, warp) to carry the spectacle.
- No real brands, logos or recognisable trade dress.

# Audio Direction

Music needs Nate's approval.
- Music: upbeat, funky, tongue-in-cheek. Think cheesy "fast-food jingle" meets arcade racer: a driving groove during flights, with intensity layers that rise as the timer drops and as heat climbs, a short win sting after each delivery (bigger for higher stars) and a menu loop for the Garage and Route map.
- SFX: chunky and punchy; strong audio for every key moment: laser fire and kills, hull hits, heat star ticks, Enforcer sirens, a tractor beam countdown tick and hum, style ability fires, boost gate pickups, the timer's last 10 seconds, the exit drop and the explosion pop. A sad trombone-style sting on a fail.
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

### M2 Tunnel prototype (greybox, about 4 to 5 weeks)

Goal: one greybox tunnel that proves the loop is fun. Each code task gets a QA test task first. Exit: a Windows build of the tunnel for Nate's playtest.
1. Tunnel builder: a spline-based tube mesh (transparent greybox shell, galaxy skybox outside), wall collision, start junction, customer exit. It includes the flight-in-tube decision (open question 1).
2. Traffic and obstacles: civilian and cargo ships flowing along lanes, debris, asteroids (drifting and static), and boost gates (converted from rings).
3. Hull, damage, fail and retry: the blow-up fail, the timer fail and an instant restart.
4. Laser (R2): destructible small and medium objects, indestructible large ones, the overheat meter and hit feedback.
5. Heat and enforcers: heat levels, Enforcer chase, attack and tractor-beam capture, and the HUD heat stars.
6. Style drive: near-miss detection, charging and the HUD. Blink first, then Crust Shield and the adapted Warp, with D-pad selection.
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

### M3 Vertical slice

- Screens: the Profile with rating history and reviews, the Garage with cosmetics and abilities, and a Route map (junctions to tunnels).
- Content: 3 tunnels.
- Art: the first art pass on the tunnel, traffic and Enforcers, the HUD art pass, and the 3D rebuild of Pip.
- Audio: placeholder music and SFX.
- Save game and Cheddar.

### M4 Content complete (outline)

- All tunnels (about 8, TUNE), all upgrades, all style abilities and the full cosmetics set.
- Full script and UI text: review pools, Enforcer barks, customer lines.
- Real music and SFX pass.

### M5 Beta and polish (outline)

- Balancing the star thresholds, timers, heat and prices; accessibility options; bug fixing; performance; final art and audio.

### M6 Release (outline)

- Release candidate and shipping. Cut list if behind: later tunnels, the wardrobe, decals.
