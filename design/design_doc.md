# Pitch

**Approved by Nate (T-046, 2026-11-24).** Design Doc v2 replaces the open-zone delivery game with a warp-tunnel racer (Nate's direction, 2026-11-24). The old pitch is kept in git history. Items marked "Writer proposal" are my reading of the redesign plan and need a Director check.

Title: "Starcrust Express" (approved by Nate, 2026-11-22). "Late Is Free" stays as the Plorzod Guarantee slogan. The project folder and code module are still named "Test".
Pip Calzoni delivers pizza for Peppy Plorzod's down the galaxy's warp-tunnel highways. Blast, weave and boost through traffic to reach the customer before the timer runs out, without getting wrecked. Every delivery earns a 1 to 5 star customer review set by the speed of the delivery and the condition of the pizza (a battered ship means a battered pizza), and your driver rating sets your pay.
Each level is one winding, fully enclosed warp tunnel, "Rainbow Road, but completely enclosed" (Nate), with a transparent shell so the galaxy shows outside. The tunnel is full of traffic, debris, asteroids and boost gates. The player gets there "by any means necessary" (Nate): a laser clears small and medium objects and every kill drops scrap to sell, near misses, perfect dodges and perfect parries charge the Warp, and Enforcer ambushes wait at set points along the tunnel.
One-line hook: "Rainbow Road, but enclosed, with a laser and a customer rating."

### Key facts

- Genre: arcade tunnel racer with combat and style scoring, and light upgrade progression.
- Perspective: 3D, single-player, third-person (camera behind the ship).
- Engine: Unreal Engine.
- Tone: comedic, bright, cartoony sci-fi. Affectionate satire of fast food chains and ride-share reviews. No real brands. Lovably terrible, never grim (see Story Bible, comedic destruction rules).
- Target session: one tunnel takes about 1 to 1.5 minutes at cruise speed (it was 2 to 3 minutes; halved by Nate's call in the T-069 playtest: "doubling the speed of everything and cutting the time requirement in half", TUNE), plus an instant retry on a fail. A sitting is a handful of tunnels (TUNE).
- Scope target (Writer proposal, Director to confirm): the vertical slice has 3 tunnels. Launch has about 8 (TUNE). One ship chassis, one style ability (the Warp), one currency (plus scrap), menu-based meta screens.

### Working title

Approved: "Starcrust Express". No change in v2.

### Decisions (T-046, Nate approved all Director recommendations, 2026-11-24)

1. **Flight in the tunnel:** free flight inside the tube (A). Walls scrape and bounce, and the camera keeps following the ship. Wall-riding (B) is the first experiment if A feels aimless.
2. **Late equals fail:** yes. The level fails and the player retries at once.
3. **Style ability button:** Y (F on keyboard). Round 7 (T-089) moved the Warp to X (F) and made Y the Parry (R), see Controls.
4. **Comedic destruction:** civilians eject in escape pods; nobody visibly dies.
5. **Meta screens:** menu-based Profile, Garage and Route map, not a flyable hub.

Other old open questions are closed by the redesign: one order at a time (a level is one delivery), Cheddar stays as the currency, PC first (gamepad and keyboard/mouse), the courier is a fixed default (Pip Calzoni) with a customisable look, and upgrades are permanent purchases. Pizza condition came back in round 7 (T-089) as the in-universe face of the hull, and it drives half of the rating (see Rating and reviews).

# Pillars

**Approved by Nate (T-046, 2026-11-24). Pillars 2 and 3 reworded by Nate's direction in round 7 (T-069 build 6 playtest, written up in T-089).** Four pillars in priority order. When two ideas conflict, the lower number wins (1 beats 4).

### 1. Faster is better

The timer is always on screen and every second counts toward the rating. The player should always know what going faster is worth.

### 2. Any means necessary

Blasting is always an option and always pays (scrap). The only prices are time and hull. Weave or blast is the player's choice in every stretch of tunnel. Neither path is "the correct one": levels must be fun and fast both ways.

### 3. Style pays

Near misses, perfect dodges and perfect parries charge the Warp. The best players do it fast and stylishly. Style comes only from finesse, never from kills, which keeps the two paths separate.

### 4. Lovably terrible

Comedy lives in reviews, Enforcer chatter and exploding cargo. Failing is funny and instant to retry. The comedy never blocks play and nobody visibly dies.

### Changes from the v1 pillars (for Director and Nate)

- "Speed is money" became "Faster is better": the tip meter is gone, the rating replaces it.
- "Power-ups are routes" is retired with the power-ups. Its job (route choice) moves to "Any means necessary" (weave or blast).
- "Look cool doing it" became "Style pays": style is now a mechanic, not only cosmetics. Cosmetics remain in the Garage and must be visible in motion.
- "Lovably terrible" is kept and now also covers the new fail states.
- Round 7 (T-089): "Any means necessary" no longer prices blasting in heat. Heat is removed, blasting always pays scrap, and the only prices are time and hull. "Style pays" now names its three sources (near misses, perfect dodges, perfect parries) and its one reward (the Warp).

# Core Loop

One level (about 1 to 1.5 minutes after the T-069 speed doubling, TUNE):
- Pick a tunnel on the Route map. The order card shows the customer, the pizza, the fare and the timer.
- Launch: the ship starts on the ramp of a Peppy Plorzod's junction with the box already loaded. The start line is the pickup, so there is no pickup leg. The timer starts at the launch.
- Fly: race down the tunnel through traffic, debris and asteroids. Weave, boost through gates, or shoot a way clear. Timer, pizza condition, scrap and the style meter are on screen.
- Handle trouble: crashes cost hull, which is the pizza's condition. Enforcer ambushes wait at set points in the tunnel and cannot be skipped: blast them for scrap, parry their tractor beams, or break free if one locks you down. A full style meter banks a Warp.
- Deliver: reach the customer's exit ramp. A short drop-in animation hands over the box and stops the timer.
- Review: the customer leaves a 1 to 5 star review with a line of text. Time left and pizza condition set the score, the score sets the stars, stars set the tip, and the driver rating sets the pay multiplier. Cheddar is paid. The scrap you salvaged goes into the ship's hold, and the Garage buys it (M3).
- Fail: wrecked (hull gone) or out of time. The customer leaves a funny 1-star review and the player retries at once (one button).
Between levels (menu screens):
- Spend Cheddar in the Garage (upgrades, cosmetics, and scrap sold, see Currency and the Garage), read the Profile (driver rating and reviews), and pick the next tunnel on the Route map.
```
Route map > Launch at junction > Weave or blast > Deliver > Review > Pay > Garage > Route map
                                      \> Fail (hull, time) > Instant retry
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
| Honk (the pizza horn) | D-pad down | H |
| Reticle nudge (T-069: adjust the aim within about 12 degrees, springs back on release; pushing the stick or mouse up moves the reticle up; round 5 flipped the stick's vertical axis to match Nate's pad, see Reticle and lock-on) | Right stick | Hold right mouse button and move the mouse |
| Look back (hold) | Right stick click (R3) | V |
| Level out (pitch and roll back to flat) | L3 + R3 pressed together | C |
| Pause | Start | Esc |
| Retry (fail and review screens) | Back | Backspace |
| Free for later | D-pad up, D-pad left, D-pad right | Mouse wheel, 1, 2, 3 |
Binding decisions:
- Nate (T-034): "Let's bind all thruster movements to one button + a directional input." One thruster button (A on gamepad, Space on keyboard) does every thruster maneuver, and the direction held with it picks which one. The thruster button with the stick pushed in any direction except near straight up or down (or Space with A / D, optionally with W or S for a diagonal) is a barrel roll in that direction (round 5, see Thrusters). With no direction it is Thrust Up (T-069 build 2 brought thrust back, see Thrusters below; it was removed in the T-039 playtest). Thrust Down is the same button with the stick pushed down. Direction is read at the moment the button is pressed (see the thrust cone rules under Thrusters, round 5). A barrel roll fires once per press. Holding A with the stick within 20 degrees of straight up or down is a thrust for as long as it is held; a fresh press with the stick at any other angle past the dead zone is the roll. A neutral stick does nothing.
- Thrusters return (Nate, T-069 build 2 playtest: "Bring back thruster up and thruster down as a movement ability. Player should be able to hold them down to continue thrusting, but they should consume boost. Thruster up should be mapped to button A with no directional input, and thruster down should be mapped to X. Pressing both at the same time should cancel each other out."). See Thrusters below. Remapped in round 4 (Nate, T-069 build 3 playtest: "map thrust up to A + direction up and thrust down to A + direction down."): thrust is now A + stick up or down, X is free again, and the keyboard is Space + W (up) and Space + S (down), held. Left Alt is no longer bound.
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
  - Cooldown is 0.6 seconds after it ends (TUNE, T-043; it was 1.0 s). It costs 10 percent of the boost meter when it starts (TUNE; Nate, T-069 build 2 playtest: "Make barrel rolls consume boost."). It needs at least that much in the meter. Below it no roll happens and the HUD flashes the meter with a "Not Enough Boost!" cue. The Recharging lockout does not block a roll while the meter still holds 10 percent, and a roll that drops the meter to 0 triggers the lockout. It does not start, end or extend Extra Crispy. During the roll the hitbox is 30 percent smaller (TUNE), so tight gaps become passable. Use it to dodge traffic, slip through a gap, line up a gate or change the ship's heading. Since round 7 a barrel roll gives no beam i-frames and does not charge the style meter by itself, but the Perfect Dodge still triggers on the start of the roll (see Style drive and Warp).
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
- Damage: see Traffic and obstacles. A hard wall hit costs 5 (Writer proposal, TUNE). Enforcer shots cost hull too, 5 per hit (TUNE), and a tractor lockdown drains hull over time (see Enforcers and encounters).
- After a hit the ship has 1 second of invulnerability (TUNE) so one scrape cannot hit twice. The lockdown's damage over time is continuous and is not blocked by it (Director confirmed). During a lockdown the rest of the wave holds fire, so the escape stays readable.
- There are two ways to fail:
  - **Wrecked:** hull reaches 0. The Crust Bucket pops in a cloud of toppings and Pip ejects in an escape pod (see Story Bible, comedic destruction). This includes dying in a lockdown.
  - **Out of time:** the timer reaches 0 before the ship passes the drop ring (T-046 decision 2).
- Captured is gone (round 7): a tractor beam is a lockdown the player can break, not an instant game over (see Enforcers and encounters).
- A fail shows a funny 1-star review and a Retry button. The review counts as 1 star in the driver rating. A fail pays nothing.
- Retry returns to the junction start in under 3 seconds (TUNE). The player can also quit to the Route map.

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

### Scrap

Round 7, Nate (T-069 build 6 playtest): "destroying things drops scraps that can be sold for more money to upgrade your ship." Shooting is rewarded. All numbers are TUNE and exposed as tunables.
- Drops: every destroyed ship or Enforcer drops scrap. Civilian ship 5, cargo ship 15 (its cargo cloud stays), Enforcer saucer 25, Enforcer cruiser 60, medium asteroid and debris 1 each. Large asteroids and star cruisers cannot be destroyed and drop nothing.
- Pickup: scrap pops out as glowing chunks. They fly to the ship once it is within ScrapMagnetRadiusCm = 2500 cm. Chunks that fall more than ScrapMissBehindCm = 3000 cm behind the ship are lost. A direct kill with the ship close enough collects almost everything. Kills far ahead are collected as the ship flies through them.
- HUD: a scrap counter with a pop on each pickup (see HUD).
- Review card: "Scrap salvaged: N" and its sale value. ScrapToCheddar = 1 Cheddar per scrap. In M3 the scrap is banked into the ship's hold on delivery and saved, and sold in the Garage (Sell Scrap tab) at 1 Cheddar each; a failed run keeps its scrap too (Pillar 2: blasting always pays, see Payout and driver rating (M3)). In M2 the total was only shown and logged per run.
- No penalties: destroying anything never lowers the score, rating or review.
- Unchanged: laser kill boost refills (debris +4, medium asteroid +6, civilian ship +8, cargo ship +12 percent) and collision speed loss (ships 50 percent, debris 75 percent).
- Scale check (Writer estimate): destroying every Enforcer in the Cheddar Reach Run layout (see Levels) is about 465 scrap (50 + 135 + 110 + 170), plus the speed-bonus saucers and traffic. At 1 Cheddar each that is the size of a Medium fare, so blasting is a real second income and not a rounding error.


### Enforcers and encounters

Heat is removed (Nate, T-069 build 6 playtest: "remove the heat system, and add triggers to the level that cause enforcers to show up"). That means no heat stars, no heat-driven spawns, no heat penalties and no CbHeat (CbHurt stays). Enforcers are now mandatory, authored encounters. All numbers are TUNE and exposed as tunables (Director numbers from the round 7 spec).

Enforcer behaviour (rebuilt in round 2, unchanged):
- In front, not behind: Enforcers come from ahead, slow to match the player's speed and hold station about 60 to 90 m ahead, staggered across lanes. They face back toward Pip and shoot backwards (5 hull per bolt hit, TUNE). The shots are visible, dodgeable bolts and can be shot down.
- A Warp breaks their station-keeping. They fall behind, then catch up and re-take station ahead over about 4 seconds.
- Enforcers can be destroyed. A saucer takes 6 hits (25 scrap) and a cruiser takes 12 (60 scrap). They say "Please stop that" while it happens.
- No ramming (Nate, T-069 playtest). Enforcers vanish when the level ends.

Encounter triggers:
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
- Perfect parry: a tractor beam connects while the shield is up. The beam reflects back along its line and that cruiser is destroyed, dropping its scrap. The parry gives the style gain (+30, chain-scaled, see Style drive and Warp), a short bullet-time flash (the Perfect Dodge slow motion: 0.3 for 0.4 s real time) and "PERFECT PARRY!" on the HUD. A perfect parry costs nothing.
- Mistimed parry: no beam connects during the window. It costs ParryMissBoostCost = 15 percent of the boost meter. If the meter holds less than that, the parry still fires and the meter goes to 0. The usual lockout rules apply.
- Cue: the beam countdown shows "PARRY... NOW!" while ParryCueSec = 0.35 s or less remains (TUNE). That is early enough that pressing Y on reaction (about 0.15 to 0.25 s later) puts the 0.2 s shield over the moment the beam connects. This replaces the old roll cue.
- Scope: the parry only affects tractor beams. Enforcer bolts are unchanged.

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
- Reward: +20 style (chain-scaled, it was +40 before round 7), a speed burst (speed set to at least boost speed for 1.0 second, without draining the meter), and a HUD pop, "Perfect Dodge!".
- Bullet time: global time dilation of 0.3 for 0.6 seconds of real time, easing back to 1.0 over the last 0.15 seconds. Timers that run in game time (the delivery timer and Extra Crispy) slow down too.
- Cooldown: 2.0 seconds of real time between Perfect Dodges, so bullet time cannot chain endlessly.
- Accessibility: a "Bullet Time" option (bSlowMoEnabled). When off, the reward is given without the slow motion.
Perfect Parry: the other chain source, +30 style (see Enforcers and encounters, Parry). Its bullet-time flash is 0.3 for 0.4 s of real time.
Warp (the only style ability; the old Warp Drive, adapted; numbers TUNE):
- A jump about 800 m ahead along the tunnel (doubled in T-069 with the speeds), then flight resumes. It follows the tunnel's curve (Writer interpretation). 800 m is still about 7 seconds of cruise.
- The ship is invulnerable during the jump and steering is locked for about 1 second. It breaks Enforcer station-keeping.
- Pressing X with a Warp banked during a tractor lockdown breaks the beam and fires the Warp as normal (see Enforcers and encounters).
- It cannot be fired during another Warp. Firing it opens no evade window (the evade window is retired).
Abilities removed in round 7: Blink and Crust Shield. Their code paths, HUD, UI text, ability select (D-pad left / right) and console commands go.

### Rating and reviews

Round 7 (Nate, T-069 build 6 playtest: "The only things that should affect your driver score are speed of the delivery and damage your ship has taken on the job (in-universe reason could be the pizzas get messed up if your ship is taking a beating)."). Every finished level ends with a customer review. The level's score sets the stars.
- Score = TimeLeftSec x TimePointsPerSec (6) + PizzaCondition x ConditionPoints (300). PizzaCondition is 1 minus (hull damage taken this run divided by max hull), clamped to 0..1 (see Hull and fail states). Style, heat, civilians and kills are not in the score. Example: 15 s left with a clean pizza is 90 + 300 = 390. The same run at 50 percent damage is 90 + 150 = 240.
- Stars: each tunnel has score thresholds for 1 to 5 stars. All thresholds are TUNE and are calibrated with the autopilot (CbAuto), and the Programmer reports the measured scores and the thresholds chosen. Calibration targets: a clean, average cruise run (about 15 s left, no damage) is 3 stars; the same with 50 percent damage is 2 stars; the best line with boost and gates, under 10 percent damage, is 5 stars.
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

### HUD

Always:
- Timer: a pizza-shaped clock that gets burnt-looking as time runs out, top centre, with a number. Always on screen from launch (Pillar 1).
- Pizza condition bar (round 7, the old hull bar relabelled "Pizza condition"): a bar with the number. A hit shows a pizza-themed cue ("Cheese Slid!", "Toppings Everywhere!", "Folded in Half!" as it falls), and "Pizza Critical" shows when it is low. The art comes later.
- Scrap counter: a number with a pop ("Scrap!") on each pickup.
- Style meter: a bar with the Warp icon and a "Chain xN" readout while a chain is live. It flashes and reads "Warp Charged! (X)" when a Warp is banked, and then it only caps at full. A collision shows "Style Lost!".
- Laser coil bar: shows the laser's overheat. "Overheated" when locked out.
- Boost meter: a bar near the bottom centre. "Boost Ready" when usable; it drains while boosting; at empty it shows "Boost Empty", then "Recharging" until 25 percent, when it flashes once. A boost gate pops the bar with a "+10%" tick. A mistimed parry flashes the bar with its 15 percent cost.
- Extra Crispy badge: while the held-speed state is active, a flaming badge above the boost bar with a draining ring. "Cooling Down" during the ease-down.
- Progress bar: a line showing the distance to the exit, with a marker for the ship.
- Gate markers: boost gates within 400 m show a small marker dot. No edge arrows.
- Enforcer indicators: an arrow at the screen edge for an Enforcer that is off screen, while a wave is running. Enforcers hold station ahead, so most are on screen. "Enforcers Ahead!" pops when a wave spawns.
- Lock-on bracket (T-069): a bracket on the target under the reticle that closes in over the 0.4 s it takes to build a lock, then shows a solid "Locked" state. A "Lock Lost" flicker when the lock breaks. Indestructible objects never show a bracket.
- Beam countdown (T-069): when a cruiser starts its 3 second charge, a countdown ring closes over the cruiser and a HUD warning ("Tractor Beam Incoming!") shows. While 0.35 seconds or less remains (ParryCueSec) it reads "PARRY... NOW!" (this replaced "Roll... NOW!" in round 7).
- Parry: a bubble flash when raised, and "PERFECT PARRY!" with the bullet-time flash on a perfect parry. "Parry Missed" shows on a mistimed one.
- Lockdown panel: "Tractor Lockdown!", "MASH BOOST!" with the break-free bar, and "or WARP (X)" beside it when a Warp is banked. "Beam Snapped!" when it breaks.
- Pops: a kill shows a small boost-refill tick on the boost bar and a scrap pop. A Perfect Dodge pops "Perfect Dodge!" with the bullet time. Not enough boost for a roll or thruster flashes the boost meter with "Not Enough Boost!".
- Control hints: the on-screen hints show Warp (X / F), Parry (Y / R) and Retry (Back / Backspace). R no longer retries.
- Radio subtitle: one line at the bottom for radio and Enforcer chatter.
Review and fail screens:
- Review card, stars, time left, pizza condition, "Scrap salvaged: N" and its sale value, two review lines, tags, Cheddar payout and driver rating change. Back (Backspace on keyboard) restarts at once. See Rating and reviews.

### Currency and the Garage

M3 doc pass (T-095). Everything below is first-pass and marked TUNE where it is a number. Items for the Director or Nate are marked "Director to confirm".

- Currency: Cheddar. Earned from fare and tip, and from selling scrap (1 Cheddar per scrap). One currency only (no premium currency, no real-money store). The pay maths is in Payout and driver rating (M3) below.
- Where it is spent: the Garage, a menu screen with 3 tabs in M3: Upgrades, Paint and Parts (cosmetics) and Sell Scrap. There is no abilities tab, because the Warp is the only ability and it is earned, not bought. The Wardrobe (courier cosmetics) and the Style capacitor upgrade are deferred past M3 (stretch). The Garage is a menu, not a flyable hub (open question 5). The mechanic who runs it is Wrench-Wrench (see Story Bible).
- Other menu screens: the Profile (driver rating, review history), the Route map (junctions and tunnels, see Levels) and Options. The flow between all of them is in Screens and flow (M3).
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
Title > Route map > Order card > Countdown > Tunnel > Review card > Payout > Route map
Route map > Garage > Route map        Route map > Profile > Route map        Title > Options > Title
Tunnel > Pause > Resume | Retry | Options | Quit to Route map
Tunnel > Fail screen > Retry (instant) | Route map
```

Screens:
- Title: the game title "Starcrust Express" over the Crust Junction forecourt, with Peppy's sign flickering. Buttons: Continue (only when a save exists, loads it and opens the Route map), Start Game (no save: asks for the courier name, default Pip Calzoni, then opens the Route map), New Game (replaces Start Game when a save exists; asks to confirm because it erases the save), Options and Quit. The first launch ever goes Title, name, Route map with Cheddar Reach Run marked "New!".
- Route map: the screen is run by Mort the counter clerk (Story Bible). A header shows the courier name and rank, the Cheddar balance, the scrap in the hold, and the driver rating. The map shows the three tunnels as cards linked to their junctions (Crust Junction, Mozzarella Merge, Stuffed Crust Roundabout, see Story Bible), each with its name, one-line description, difficulty, fare, best stars (five star pips), best time and a "New!" tag if never delivered. A locked card shows its unlock rule. A fourth card, Gorgonzola Gap Interchange, sits on the map as "Coming Soon" and cannot be opened (Director to confirm; drop it if it reads as unfinished). Buttons: Garage, Profile, Options, Back to Title. A scrap reminder shows when the hold is not empty.
- Order card (existing): customer, pizza, destination, route, fare, time limit, Launch. The customer name and type show here, and the type's quirk in one line, so the player knows what they are flying for.
- Countdown and tunnel: the flight, as today. The junction start, the Auto-Plorzod countdown and the launch are unchanged.
- Review card, then Payout: see Payout and driver rating (M3). A delivery always shows both, in that order, and then returns to the Route map. A fail shows the Fail screen (Blown Up or Out of Time, the 1-star review, Retry or Route Map) and not the payout.
- Garage: three tabs (Upgrades, Paint and Parts, Sell Scrap). Back returns to the Route map. Details in Currency and the Garage.
- Profile: the courier name (rename allowed), rank, the driver rating ("Courier Excellence Index") with its trend, the Recent Reviews list (last 20, stars, customer, comment and tags), the Best and Worst reviews, per-tunnel bests (best stars, best time) and the total Cheddar earned. A "Top Rated*" badge shows at a rating of 4.5 or more (TUNE), and a free paper hat message shows below 2.0 (Story Bible, Customer reviews and the driver rating).
- Pause menu (Start / Esc during a tunnel run): freezes the game, including the timer. Buttons: Resume, Retry (restarts the run at once, same as Back or Backspace), Options and Quit to Route map. Quit asks for a confirm: the run is abandoned with no review, no pay and no scrap. There is no Quit Game in the pause menu; Quit lives on the Title.
- Options: Music Volume and Effects Volume (sliders), Invert Y (aim), Reticle Nudge, Bullet Time, Reduce Shake and Reduce Blur (Hold to Break Free joins in M5). All of them are saved in the save file (see Save game). The same screen opens from the Title, the Route map and the pause menu.
- Messages: a short toast at the top of the screen says "Saved" when an autosave finishes and "Game Loaded" after Continue. If the save file cannot be read the Title offers to start a new game and keeps the bad file as a backup (see Save game).

Rules:
- Back (B / Esc) always steps back one screen. Nothing on a menu screen is timed.
- The Garage and Profile are reachable only from the Route map, not from the pause menu (the pause menu is for the run). Director to confirm.
- Retry stays instant (under 3 seconds, TUNE): Retry from the Fail screen, the pause menu or Back / Backspace restarts at the junction with no loading screen.

### Save game (M3)

What the game remembers between sessions. One save slot per install (TUNE; more slots are not needed for the slice). The save is one file written by the game (Unreal SaveGame). It has a version number so later builds can read it.

What the save holds:
- Courier: the name (default Pip Calzoni), the rank (derived) and the total Cheddar ever earned (used for the rank).
- Wallet: the Cheddar balance and the scrap in the hold (scrap is banked until sold, see Payout and driver rating).
- Tunnels, one record each (Cheddar Reach Run, Sauce Nebula Bypass, Pepperoni Rings Loop): whether it is unlocked, the best stars, the best score, the best time (the fastest delivered run, in seconds), the number of deliveries and the number of fails.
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
- Continue loads the save and opens the Route map. A save that cannot be read is renamed to a backup file, the Title says so ("Your save could not be read. It was backed up. Start a new game?"), and nothing is deleted.
- A save from a newer game version is not loaded (it tells the player) so it is not damaged by an older build.
- The save is written to a temporary file first and swapped in when finished, so a crash in the middle of a save cannot break the old one.
- A stable "slot 0" save path is used (Saved/SaveGames), so QA can read and write saves in tests.

### Progression

How the player moves through the three M3 tunnels. Numbers are TUNE. Writer proposal, Director to confirm.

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
- Heat: the heat stars, heat-driven Enforcer spawns, heat penalties, the Heat sink upgrade and CbHeat.
- The instant "Captured" game over (tractor beams are now a lockdown) and the beam evade i-frames (EvadeWindowSec, the "Roll... NOW!" cue).
- Blink and Crust Shield, ability select (D-pad left / right, 1, 2, 3) and the Style abilities Garage tab.
- Every style source except near misses, perfect dodges and perfect parries (boost gates, barrel roll gaps, laser kills and the cargo cloud).
- Style, heat, civilians and kills in the score, and the style-, heat- and civilian-based review pools (the old REV_GEN pools).
- Retry on R (now Backspace on the keyboard).

### Scope guardrails

- One ship chassis; one currency; no multiplayer; no procedural generation (tunnels are hand-built).
- The new systems (tunnels, traffic, laser, scrap, Enforcer encounters, style, ratings) are proven in one greybox tunnel before any art or meta progression (see Milestones).
- Hull and fail states must keep retry instant, or the "lovably terrible" pillar breaks.

# Levels

### Structure

The game is a network of warp tunnels linked at junctions. A Peppy Plorzod's sits at every junction (see Story Bible). Each level is one tunnel from a junction to a customer's exit ramp. There is no flyable hub. Between levels the player uses menu screens: the Route map (junctions linked to tunnels, with the best star count on each), the Garage and the Profile.

### Tunnels (M3)

Names reuse the v1 zones as the places the tunnels pass through. Detail in the Story Bible. The M3 slice is tunnels 1 to 3, with layout briefs in Tunnel briefs (M3) and unlock rules in Progression. Writer proposal, Director to confirm.
1. Cheddar Reach Run (starter): a wide, gentle tunnel through an asteroid-belt suburb. Light traffic, few avoid-only objects. Teaches the laser, scrap, gates and the four Enforcer encounters.
2. Sauce Nebula Bypass: a winding tunnel through a red gas cloud. Heavier traffic and the first star cruisers. Teaches the style drive.
3. Pepperoni Rings Loop: a tunnel that coils around a ringed gas giant, with ring debris outside the shell. Many gate chains. Teaches Enforcer pressure.
4. The Gorgonzola Gap Interchange (post-slice): the busiest tunnel, oncoming lanes, patrol Enforcers and the most stars on offer.

### Level design rules

- Length: about 1 to 1.5 minutes at cruise (T-069 speeds, TUNE). Greybox first, and tune the timer and star thresholds in the greybox.
- Shape: a winding spline with bends the player can read 3 seconds ahead (about 330 m at cruise). No blind turns that end in an avoid-only object.
- Lanes: 5 lanes. Every stretch must leave at least one lane fully clear of avoid-only objects for the whole length of the tunnel (so a pure weave is always possible).
- Traffic density: starter tunnel 1 to 2 ships per 100 m, mid tunnels 3, hard tunnels 5 (TUNE, Writer proposal). A blast through a dense stretch must be faster than weaving it (otherwise the laser is not a real option, Pillar 2; T-069 collision speed loss and kill boost refills back this up), and weaving must earn near misses and perfect dodges.
- Gate chains (T-069): one chain of 4 to 6 gates at least every 30 seconds of flying. Spacing about 2 to 3 seconds apart at boost speed (about 330 to 500 m). Every gate is offset from the last by a lane or a different height, so a chain needs steering. Gates sit in all lanes over the tunnel, not only the centre.
- Avoid-only objects (large asteroids and star cruisers): place them in weave sections, in front of a dense lane, never as the last thing before a tight bend and never in the first 10 seconds. Never block more than 3 of the 5 lanes at once. Always mark them with yellow-and-black hazard chevrons. A star cruiser is a good "wall" that forces a choice of side.
- Destructible clutter (debris, medium asteroids, civilian and cargo ships) fills the straights so the laser has targets and the player can see the benefit.
- Pacing: three beats per tunnel. Opening (calm, 20 percent, teach), middle (busy, 60 percent, choices and gate chains) and finale (a gauntlet, 20 percent, then a clear run to the exit).
- Junction start: the level starts at a Peppy Plorzod's junction, with a short launch ramp and a glimpse of the storefront. There is nothing to destroy in the first 5 seconds.
- Customer exit: the tunnel ends in a wide exit bay with the customer's building outside. The drop ring is large and lit. The last 150 m is clear of traffic.
- Transparent shell and the galaxy outside: the view outside should change over the level (a planet passing, a nebula, another tunnel crossing above). Landmarks outside tell the player how far along they are. The outside is never interactive and never blocks the camera.
- Enforcers (round 7): Enforcers come only from authored EnforcerEncounter triggers (see Enforcers and encounters). Place each along the spline, never in the first 10 seconds, and keep the last 150 m clear. Space waves so that one ends (25 s at most) before the next begins. Every encounter must be beatable by blasting, by threading, and by Warping away.
- Greybox test: fly each tunnel three ways (weave only, blast only, and the best line). All three must be fun, the best line must be fastest, and blast-only should be faster than weave-only by 10 to 20 percent and earn the most scrap, but with a more damaged pizza (TUNE).
- Encounter layout, Cheddar Reach Run (round 7, greybox markers are fine):

| Where (percent of the tunnel) | Entry style | Wave |
| --- | --- | --- |
| About 20 | Stakeout | 2 saucers |
| About 40 | Police station | 3 saucers and 1 cruiser |
| About 60 | On-ramp merge | 2 saucers and 1 cruiser |
| About 80 | Roadblock | 2 cruisers and 2 saucers |

- Every tunnel needs a clear "best line" that rewards boost gates and near misses, and a visibly "lazy line" that is safe and slow.

### Tunnel briefs (M3)

Layout briefs for the three M3 tunnels, written to the Level design rules above. All numbers are TUNE. Greybox first (Programmer), authored in the same way as the Cheddar Reach Run: a spline, traffic and gate placements, EnforcerEncounter markers and star thresholds calibrated with the autopilot. Lengths use cruise speed 11000 cm/s (110 m/s), par from the difficulty (Easy 53 s, Medium 68 s, Hard 83 s) and timer = par + 15 s. Percentages are of the tunnel's length along the spline. Writer proposal, Director to confirm.

| | Cheddar Reach Run | Sauce Nebula Bypass | Pepperoni Rings Loop |
| --- | --- | --- | --- |
| Junction (start) | Crust Junction | Mozzarella Merge | Stuffed Crust Roundabout |
| Difficulty, fare | Easy, 40 | Medium, 70 | Hard, 110 |
| Par, timer, length | 53 s, 68 s, about 5.8 km | 68 s, 83 s, about 7.5 km | 83 s, 98 s, about 9.1 km |
| Width | 150 m wide, 100 m at the narrowest | 150 m, 100 m at the pinches | 150 m, 100 m at the ring-shadow pinches |
| Traffic density | 1 to 2 ships per 100 m | about 3 per 100 m | about 4 to 5 per 100 m |
| Avoid-only | few large asteroids | star cruisers (first appearance) | ring boulders and a few star cruisers |
| Gate chains | as built | 3 chains, 16 gates | 5 chains, 26 gates |
| Enforcer encounters | 4 (as built) | 3 | 4, bigger waves |
| Customers | none (plain score) | Clock-Watcher, Sleepy Hermit, Critic, Cheapskate | Big Spender, Critic, Hangry Hordes, Cheapskate |
| Teaches | laser, scrap, gates, the four encounters | near misses, the Warp, the first cruiser beam | Enforcer pressure, parry, long gate chains |

The Cheddar Reach Run is kept as built (T2_TunnelGreybox, encounters at about 20, 40, 60 and 80 percent, see the table above). M3 only retunes its fare and star thresholds. The two new tunnels are specified below.

#### Sauce Nebula Bypass (tunnel 2, Medium)

- Shape: a winding tube through a red gas cloud, in four long S-bends with two gentle dips. Every bend is readable 3 seconds ahead (about 330 m at cruise). It is the first tunnel where the player must steer the line, not just hold it.
- Traffic: about 3 ships per 100 m on average (about 200 destructible: civilians, cargo, debris and medium asteroids, plus about 10 star cruisers and 4 to 6 large asteroids as avoid-only walls). Opening 1 to 2 per 100 m, middle 3 to 4, finale 3. Star cruisers are the new obstacle. They block up to 3 of the 5 lanes, wear hazard chevrons, and leave a gap along the shell or in the middle that rewards a close pass.
- The style lesson: three "near-miss alleys" (at about 20, 45 and 70 percent), each a pair of star cruisers or a lane of crossing civilians with a one-ship-wide gap. Threading an alley is worth several near misses and one perfect dodge. A player who threads all three can bank one Warp by about two thirds of the tunnel (a full meter, TUNE). The Warp then helps with the encounter at 78 percent.
- Gate chains (3, spaced 330 to 500 m, each gate offset by a lane or a height): about 12 percent (5 gates, a soft chain to teach), about 40 percent (5 gates, through the first cruiser wall), about 68 percent (6 gates, the longest, through the second near-miss alley). Gates also float in the off lanes in the finale. One chain at least every 30 seconds of flying.
- Encounters (entry styles from the Enforcer encounters section; a wave ends in 25 s at most, and at least 25 percent of the tunnel, about 19 s at cruise, separates two waves):

| Where (percent of the tunnel) | Entry style | Wave |
| --- | --- | --- |
| About 22 | Stakeout, behind a floating-restaurant billboard | 2 saucers |
| About 50 | On-ramp merge, a side tube out of the gas | 3 saucers |
| About 78 | Police station, steamed-up windows | 2 saucers and 1 cruiser |

  The total scrap on offer from the Enforcers is about 235 (50 + 75 + 110), plus 25 for each speed-bonus saucer. This is the player's first cruiser beam, so it comes last, with the Warp banked.
- Outside landmarks (the galaxy shows through the shell): thick red steam and glowing gas all along; floating restaurants with neon signs drifting past at about 15 percent; a "sauce storm" that pulses the whole view red at about 40 to 55 percent; another tunnel crossing overhead at about 70 percent; and the customer's floating nightclub ahead of the exit bay.
- Pacing: Opening (0 to 20 percent): calm, a clear first 10 seconds, the first gate chain, a single star cruiser at about 17 percent (after the first 10 seconds) to teach what they are. Middle (20 to 80 percent): busy, the alleys, two chains and two encounters. Finale (80 to 100 percent): a gauntlet (the police station, then a cargo convoy to blast), then a clear run to the drop ring. The last 150 m is clear.
- Customer: each launch picks one of the roster at random (see Progression) and shows it on the order card. Clock-Watcher (time left counts double, pizza condition half), Sleepy Hermit (10 extra seconds), Critic (pizza condition counts double, time left half) and Cheapskate (thresholds 10 percent harder, see Rating and reviews).

#### Pepperoni Rings Loop (tunnel 3, Hard)

- Shape: the tube coils around a ringed gas giant in about two and a half turns, banked into long sweeping arcs, and dives through the ring plane at about 45 percent. Bends are wide and readable 3 seconds ahead. Two ring-shadow pinches at about 30 and 62 percent narrow the tube to its 100 m minimum and darken it for a second.
- Traffic: about 4 to 5 ships per 100 m (about 380 destructible, plus about 6 star cruisers and 10 to 12 chevron-marked "ring boulders", the large asteroids, as avoid-only). Opening 2 to 3 per 100 m, middle 5, finale 4. The ring-plane crossing (about 42 to 50 percent) is a field of spinning pepperoni rocks (medium asteroids, destructible, 1 scrap each plus the boulders) across all 5 lanes with a clear line down one lane.
- Gate chains (5, so there is one every 20 seconds or less, spaced 330 to 500 m, always offset): about 10 percent (5 gates), about 28 percent (6 gates, through the first pinch), about 50 percent (6 gates, through the ring crossing), about 68 percent (5 gates), about 88 percent (4 gates, the finale sprint to the drop ring). 26 gates in total. A player who chains them all stays Extra Crispy for most of the run. Every chain can be cut short by a roll, a boost or a missed offset, so the chain is a skill test and not a free ride.
- Encounters (this is the tunnel that teaches Enforcer pressure: the waves are bigger and the third and fourth bring cruiser beams):

| Where (percent of the tunnel) | Entry style | Wave |
| --- | --- | --- |
| About 15 | Stakeout, in an alcove in a ring boulder | 3 saucers |
| About 37 | Police station | 4 saucers and 1 cruiser |
| About 59 | Roadblock, across the lanes after the ring crossing | 2 cruisers and 3 saucers |
| About 81 | On-ramp merge, a double ramp from both sides | 3 saucers and 1 cruiser |

  About 565 scrap on offer from the Enforcers (75 + 160 + 195 + 135), plus 25 per speed-bonus saucer. Four cruisers means up to four beams to parry, break free from, or shoot down first. Each wave is still beatable by blasting, threading, or a Warp.
- Outside landmarks: the gas giant's banded clouds fill the view and turn as the tunnel coils; ring debris and tumbling ice outside the shell all the way; a moon passes at about 25 percent and its shadow darkens the first pinch; the ring plane glitters as the ship crosses it at about 45 percent; a second moon and its shadow at about 65 percent; and the ring-side resort ahead of the exit bay.
- Pacing: Opening (0 to 20 percent): a clear first 10 seconds, the first chain, the stakeout. Middle (20 to 80 percent): the pinches, the ring crossing, two cruiser waves and three chains. Finale (80 to 100 percent): the on-ramp merge, then the last gate chain and a clear run to the drop ring (the last 150 m clear).
- Customer: Big Spender (a 5-star tip is doubled, no tip below 4 stars), Critic, Hangry Hordes (they eat anything: pizza condition always counts as perfect) and Cheapskate. Each launch picks one at random (see Progression) and shows it on the order card.

#### All three tunnels

- Greybox test (Level design rules): fly each three ways, weave only, blast only and the best line. The best line must be fastest, blast-only should be 10 to 20 percent faster than weave-only and earn the most scrap with a more damaged pizza. The Programmer reports the measured autopilot scores and chooses the star thresholds.
- Each type in the customer roster must be able to reach 5 stars in its tunnel, so the Programmer checks every customer type. Decision (Director, T-095): the Cheapskate's thresholds are 10 percent harder, so a 5-star threshold of about 435 becomes about 480. The Programmer checks that the best line of each tunnel can still reach it (the Cheddar Reach Run best line scored about 472, so that tunnel would need a slightly better line, but it has no customer type in M3).
- Every tunnel needs a clear best line that rewards boost gates and near misses, and a lazy line that is safe and slow.
- Cut order if behind (also in the M3 plan): the outside views for tunnel 3 first. The encounter count in tunnel 3 can drop from 4 to 3 before any tunnel is cut.

### Scope note

Tunnels 3 and 4 (and later tunnels) are the first to cut if production is behind. The vertical slice minimum is 3 tunnels.

# Art Direction

Art direction. Nate chose this house look in T-109. The full palette, do and don't lists and the prompt blocks are in `art/style/style_guide.md` (working name "faded street cel"). It is inspiration only: we never copy any existing game's city, characters, logos, signs or text, and we never use another game's screenshots as references.
- The look: an early-2000s cel-shaded street style. Flat-shaded low-poly shapes, hand-painted flat textures, no gradients, no gloss, no photo detail, 2 to 3 hard shade steps at most. Grime, stains, tape, stickers and paint-over patches are painted on as flat shapes, not noise textures. The sky is painterly with a few flat cloud shapes.
- Outlines: a bold, consistent, near-black outline (`#1A1020`) on vehicles and characters only: the Crust Bucket, traffic, Enforcers, and Pip and the other people. The environment (tunnel, junctions, buildings, signs, ground) has no outlines. This is what makes the moving things pop off a busy background.
- Palette: muted, sun-faded olive, sage, teal and dusty green with cream, dirt brown and slate, about 70 percent of the frame. Red, orange and yellow are saved for signs and accents (under 15 percent), with a rare neon pink-teal pop. The vehicles stay the most saturated things on screen: the Crust Bucket keeps its approved orange hull (`#F39A1E`), blue dome and yellow topper. Muted environment, loud vehicles.
- Signage everywhere: dense, stacked, overlapping, crooked and half-peeling signs in invented alien script (glyph shapes, not readable words). The chain's cheerful round mascot sign is a recurring shape on everything, faded and peeling. This keeps the satire in the details. The Plorzod's junction is a recurring landmark.
- Mood: cheerful, scruffy and a little neglected. Everything is slightly broken and nobody minds (Story Bible).
- The tunnel (key look): a transparent tube over a worn road with faded lane markings, painted-on grime and patches, crammed with signs along the walls and rails, with the galaxy visible outside through the shell. Tunnel colours are muted olive, sage and teal with a slate road. The galaxy outside is painterly and flat-shaded. "Rainbow Road, but completely enclosed" (Nate) is still the layout and fantasy: a winding, enclosed, readable course. It no longer means a bright rainbow palette. This is a key location, so Nate approves it. Boost gates, scrap and the laser are the exceptions that glow in saturated colour, because they are gameplay signals.
- Readability first: the player moves fast. Ship, traffic, Enforcers, gates and the exit keep strong colour and shape coding, and the environment is always quieter than any vehicle. The chase camera puts the ship large in the lower centre with the tunnel vanishing to a point ahead.
  - Enforcers: red-and-white striped police cruisers with flashing sirens and a dark outline (as in the approved Enforcer sheets).
  - Avoid-only objects (large asteroids and star cruisers): marked with yellow-and-black hazard chevrons and a flashing yellow beacon. **Director decision (T-111):** this replaces "red-and-white stripes", which now belong to Enforcers only. Why yellow and black: it is the most readable pair at speed (the highest contrast in the palette, the yellow is the sign yellow `#F2C230` and the black is the outline colour `#1A1020`), it is clearly different from red and white, and it reads as "hazard" in the real world. Red and white now mean "police", yellow and black mean "do not shoot, steer around".
  - Rule to keep: nothing else in the environment uses yellow-and-black chevrons or red-and-white stripes. Signs can use red, orange and yellow as flat fills, but no striped patterns.
- Comic destruction: confetti and sparkle pops, escape pods with rude signs, spilled cargo (see Story Bible). No gore, no bodies, no realistic fire. Pops are flat-shaded cartoon shapes, in the same style.
- Cosmetic-friendly: the ship is built from separate, swappable parts and a paint system (trails, decals, toppers, laser colour). These must read in motion and still look right with the outline.
- Technical aims for a small team: a modular tunnel kit built along splines, flat hand-painted textures and simple flat-shaded materials (an outline pass or inverted-hull outline on vehicles and characters only), few unique assets, and lots of effects (trails, laser, parry bubble, warp) to carry the spectacle. Low-poly counts are part of the look, not a limit to hide.
- No real brands, logos or recognisable trade dress, and no copied game assets.

# Audio Direction

Music needs Nate's approval.
- Music (Nate, T-098): street funk. Funky chopped breaks, slap bass, clav and Rhodes, horn stabs, vocal-style chops and scratches, bright and bouncy (the style of early-2000s street-skating game soundtracks, all original material). Approved M3 placeholders are in audio/renders/music: flight loops A and B with Enforcer layers, a lounge-funk menu loop, win stings by stars and a fail sting. Tongue-in-cheek throughout: a driving groove during flights, with intensity layers that rise as the timer drops and as an Enforcer wave arrives, a short win sting after each delivery (bigger for higher stars) and a menu loop for the Garage and Route map.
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

### M3 Vertical slice

Goal: a short, complete version of the game, playable from start to finish. The player starts at the title screen, picks a tunnel on the Route map, flies it (first art pass, placeholder audio), gets a customer review and earns Cheddar (fare, tip and scrap sold). They spend it in the Garage and see their history on the Profile. Progress is saved. There are three tunnels.

Proposed due date: 2027-02-28 (the M2 date was 2027-01-17 and M2 finished early). Director and Nate to confirm the scope and the date (T-094 plan).

Garage in M3 (Nate's old line was "cosmetics and abilities"): abilities are gone because the Warp is earned, so the Garage is three tabs: Upgrades (7 upgrades, 5 levels each), Paint and Parts (12 cosmetics) and Sell Scrap. The Wardrobe and the Style capacitor upgrade are deferred past M3 (stretch). Details in Systems, Currency and the Garage.

Tracks, in order:
1. Design (Writer, T-095, this doc pass): the screens and the flow (Screens and flow (M3)), the save (Save game (M3)), the pay formula and the driver rating (Payout and driver rating (M3)), the 7 upgrades and 12 cosmetics with prices, the layout briefs for tunnels 2 and 3 (Levels, Tunnel briefs (M3)), the unlock rules (Progression), UI text for every new screen, customer-type review pools and Enforcer barks (Script).
2. Meta systems (QA tests first, then Programmer):
   - Save game, Cheddar and Profile data: the wallet, the scrap in the hold, best stars and best time per tunnel, the review history, the driver rating, owned upgrades and cosmetics, settings. Autosave after each delivery and fail.
   - Payout: fare plus a tip from stars, times the rating multiplier, plus scrap at 1 Cheddar each. M2's per-run scrap count becomes saved scrap.
   - Upgrades applied in flight: Engine, Boost tank, Steering, Brakes, Hull plating, Laser coil, Scrap magnet, 5 levels each.
3. Menus (Programmer, UMG through MCP): title screen, Route map (3 tunnels, best stars, unlock rules), Garage (Upgrades, Paint and Parts with a preview on the ship, Sell Scrap), Profile, pause menu with retry and quit, Options, and a review card that flows into the payout, then the Route map.
4. Content: tunnels 2 and 3 (Programmer, greybox first): Sauce Nebula Bypass and Pepperoni Rings Loop, authored with encounters placed and star thresholds calibrated with the autopilot (see Tunnel briefs (M3)). The Cheddar Reach Run is kept and retuned if needed (fare 40, new thresholds).
5. Art pass (Concept Artist, then Artist, then Programmer imports):
   - Concept (new key locations): the Peppy Plorzod's junction start, the customer exit bay, the encounter set pieces (police station, wall alcove or billboard, on-ramp side tube, roadblock) and the outside views for tunnels 2 and 3.
   - 3D: the tunnel kit (shell, rails, lane markings), traffic (civilian, cargo, star cruiser), the Enforcer saucer and cruiser, the boost gate, the scrap chunk, the encounter set pieces, the junction and exit, and the Crust Bucket and Pip in game.
   - HUD art pass: timer, pizza condition, boost, style meter, scrap counter, beam and parry cues.
6. Audio (Composer, Nate approves each cue by ear): a placeholder flight loop with an Enforcer intensity layer, a menu loop, win stings by stars, a fail sting, and placeholder SFX for the key moments in the Audio Direction (laser, hits, scrap chime, siren, beam tick and hum, parry crack, Warp, gate, exit).
7. Exit: a Windows build (m3-build1) and a milestone report.

Exit test: a new player goes from the title screen through all three tunnels, buys an upgrade and a cosmetic, quits, and the save loads back (Continue shows the same Cheddar, upgrades, cosmetics, best stars and rating).

Cut order if behind (Director to confirm): 1. the outside views for tunnel 3, 2. the HUD art pass, 3. the 3D Pip in the cockpit. After that: the toppers and decals, then one encounter in tunnel 3.

Out of M3: the Gorgonzola Gap Interchange, the Wardrobe, the Style capacitor, rank rewards, real music and SFX, and more than one save slot.

### M4 Content complete (outline)

- All tunnels (about 8, TUNE), all upgrades and the full cosmetics set.
- Full script and UI text: review pools, Enforcer barks, customer lines.
- Real music and SFX pass.

### M5 Beta and polish (outline)

- Balancing the star thresholds, timers, scrap values and prices; accessibility options; bug fixing; performance; final art and audio.

### M6 Release (outline)

- Release candidate and shipping. Cut list if behind: later tunnels, the wardrobe, decals.
