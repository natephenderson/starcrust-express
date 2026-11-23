# Pitch

Title: "Starcrust Express" (approved by Nate, 2026-11-22). "Late Is Free" stays as the Plorzod Guarantee slogan. The project folder and code module are still named "Test".
You are a delivery pilot for Peppy Plorzod's, the galaxy's worst pizza chain. Every order has a timer. Get the pizza to the customer before it runs out, or they get it for free and you get no tip. Beat the clock by a wide margin and the tip gets bigger.
To get there ASAP you use power-ups: warp drives, gravity shifters and wormholes. They are not just speed boosts. They open shortcuts, so the best route is the one you work out and pull off. Tips buy ship upgrades and cosmetics, so you zip across space and time looking cool.
One-line hook: "Delivery driving, but the map is the galaxy and the boss is a menace."

### Key facts

- Genre: arcade space delivery / time-attack racer with light upgrade progression.
- Perspective: 3D, single-player, third-person (camera behind the ship).
- Engine: Unreal Engine.
- Tone: comedic, bright, cartoony sci-fi. Affectionate satire of fast food chains. No real brands.
- Target session: an order (pickup flight, then the timed delivery) takes 2 to 4 minutes; a shift (5 orders) takes about 12 to 18 minutes.
- Scope target: small team, so one hub, 4 delivery zones, 3 power-ups, one ship chassis with upgrade and cosmetic slots.

### Working title

Three suggestions, in order of preference:
- Late Is Free (the core joke and the core rule in three words)
- Warp Speed Pepperoni (bright, says what it is)
- Plorzod's Pizza Hyperdrive (leans on the chain; long)

### Open questions for Nate

- Pizza condition (heat, sauce slosh, toppings sliding off) as an extra layer on top of the timer: in or out for v1? Recommendation: out for M1 and M2, revisit at M3. See Systems.
- One order at a time, or can the player stack 2 or 3 orders on a run (more tips, more risk)? Recommendation: one at a time for v1; stacking is a stretch goal.
- Do you like "Cheddar" as the currency name (tips are paid in Cheddar), or do you want something else?
- Fallout for a late delivery: the draft is comedic only (free-pizza stamp, customer rant, shift rating drops), with no fail state. Is that the right level of consequence?
- Is the courier a fixed character (default name Pip Calzoni) or a fully customisable blank slate? Draft says fixed default, rename allowed, look customisable.
- Is the game PC first (gamepad and keyboard/mouse)? Any console target?
- Approval needed: the pillar wording tweaks listed under Pillars.
- Hazards: bumping into things costs time, not lives. Fine, or do you want damage or repair costs?
- Are you happy with ship upgrades being permanent purchases, and power-ups being consumable charges that cost Cheddar per run?

# Pillars

Four pillars. When two ideas conflict, the lower number loses to the higher priority (1 beats 4).

### 1. Speed is money

Faster delivery means a visibly bigger tip. The tip curve is shown on screen during the flight (a tip meter that drains), and the payout is shown as a number counting up on delivery. The player should always know what going faster is worth.

### 2. Power-ups are routes

Warp drives, gravity shifters and wormholes are not simple speed boosts. Each one opens a different shortcut through the level, so using them well means choosing a route. Levels are built around spots where a power-up creates a shortcut, and different power-ups serve different routes.

### 3. Look cool doing it

Upgrades make the ship feel faster and handle better. Cosmetics (paint, decals, trails, toppers) make it look better. Everything the player buys must be visible in motion: on the ship, in its trail or in its effects.

### 4. Lovably terrible

Peppy Plorzod's is a running joke told with affection: bad management, worse pizza, absurd customers. The comedy never blocks play. Jokes live in the UI, the radio chatter, customers' reactions and the world, and the failure state (a late pizza) is funny, never punishing.

### Changes from the draft pillars (for Director and Nate)

- Pillar 2: added "shortcuts through the level" as the test of a good power-up, and the rule that levels are built around power-up shortcuts. The draft was correct but gave no guidance for building levels.
- Pillar 3: added "must be visible in motion". It keeps the cosmetics economy honest (no invisible upgrades) and helps the Concept Artist and 3D Artist.
- Pillar 4: added "never blocks play, never punishing". It protects the other three from the comedy.
- Pillar 1: added the on-screen tip meter, since the pillar is only true if the player can read it.
- Added a priority order. No pillar was added or removed.

# Core Loop

Moment to moment (2 to 4 minutes per order):
- Get the order: Auto-Plorzod calls in the next order on the radio. An order card names the pickup shop (a Peppy Plorzod's branch in the zone), the customer and the pizza, and shows the par time. The shop is marked on screen. The timer has not started.
- Pick up: the player flies to that shop and through its pickup hatch to grab the box. This is a fly-through grab, with no stop. The timer starts the moment the box is on board, and the marker swaps from the shop to the customer.
- Fly: the player flies the loaded ship to the customer through hazards, picking up and using power-ups to cut the route. The timer and tip meter are draining.
- Deliver: the player reaches the customer's drop zone (a fly-through "toss" with a short animation) and the timer stops.
- Tip: the customer reacts, the tip is calculated from time remaining and paid in Cheddar. If the player was late, the customer gets the pizza free and there is no tip.
Session to session (12 to 18 minutes, one shift):
- A shift is 5 orders (3 for a short shift). Each order is a pickup then a delivery, and the next order is called in right after each drop. At the end the shift report shows total Cheddar, best delivery, quick pickups and the manager's rating.
- Spend: the player visits the hub shop and spends Cheddar on ship upgrades (stats), power-up charges and cosmetics.
- Harder orders: spending and good ratings unlock further zones and harder orders (longer routes, tighter timers, more hazards, pickier customers who tip more).
```
Get order > Fly to shop > Pick up (timer starts) > Fly to customer > Deliver > Tip > Spend > Harder orders > Get order
```
Why it loops: each delivery gives the player a reason to try a faster route, and each purchase makes the next route faster or cooler. The player is always one upgrade or one shortcut away from a better time. The pickup leg adds a second route to read on every order (the way to the shop, then the way from the shop), and it sends the player across the whole zone instead of straight from a dock to a customer. See Systems, Order pickup at Plorzod's.

# Player Character

### The courier

The player is a new hire at Peppy Plorzod's: an underpaid, over-caffeinated delivery pilot. The default name is Pip Calzoni (rename allowed in the first menu). The courier is never seen in a cutscene closeup in v1; they appear as a small figure in the cockpit and in the hub, and on the shift report. Appearance (suit colour, visor, headset, mascot hat) is customisable. Personality and voice are in the Story Bible. The courier does not speak in v1 (the comedy comes from the radio, Plorzod and the customers).

### The ship

The ship is a Plorzod's Delivery Pod, nicknamed "the Crust Bucket": a small, slightly dented flying saucer with a clear glass dome over the cockpit, so the courier is always visible inside, and a Peppy Plorzod's topper (a lit-up company sign, like a delivery car's roof sign) mounted on top of the dome. (Ship shape per Nate, 2026-11-22.) One chassis for v1 and M2; extra chassis are a post-launch stretch.
Ship stats (all upgradeable, see Systems):
- Top speed (the throttle top speed, held with Accelerate)
- Boost (speed, meter size and refill; see Boost, Extra Crispy and Pepperoni Rings)
- Handling (turn rate and drift grip)
- Brakes (how strong the autobrake is when Accelerate is released)
- Magnet (pickup range for power-ups and Cheddar)
- Power-up slots (how many charges the ship can carry: 1 at start, up to 3)
The ship has no health bar. Hitting hazards costs time (a bounce and a speed loss), not lives. Ship feel target: forgiving, bouncy, slightly floaty, with a clear sense of speed (FOV, trails, sound).

# Controls

Arcade flight, not a sim: no realistic inertia, no roll-pitch-yaw tedium. The ship has one speed control, Accelerate (T-039 playtest): hold it to fly at the throttle top speed, let go and the ship autobrakes to a stop and hovers. The player steers, boosts and uses thruster maneuvers to line up rings and shortcuts. Gamepad (DualSense or Xbox layout) is the primary scheme; keyboard and mouse is fully supported. All bindings are remappable. Movement is the heart of the loop (Nate, T-027 playtest), so the maneuvers below are core, not optional.
| Action | Gamepad | Keyboard and mouse |
| --- | --- | --- |
| Steer (pitch and yaw) | Left stick | Mouse, or W/S (pitch) and A/D (yaw) |
| Roll left / roll right | Left bumper (LB) / right bumper (RB) | Q (left) / E (right) |
| Thruster: barrel roll left / right | A + left stick left / right | Space + A / D |
| Boost (uses boost meter) | B (east face button) | Left Shift |
| Accelerate (hold to fly at top speed; release to autobrake) | Left trigger (L2 / LT) | Left Ctrl |
| Use power-up (selected slot) | Y (north face button) / Triangle | F |
| Cycle power-up slot | X (west face button) / Square | Mouse wheel |
| Camera pan (look around the ship) | Right stick | Hold right mouse button and move the mouse |
| Recentre camera | Left stick click (L3) | Middle mouse button |
| Look back (hold) | Right stick click (R3) | V |
| Level out (pitch and roll back to flat) | L3 + R3 pressed together | C |
| Honk (the pizza horn) | D-pad right | H |
| Right trigger (RT) | Reserved for future shooting, unbound | none |
| Pause | Start | Esc |
Binding decisions (T-034, Nate's scheme; replaces the T-031 bindings):
- Nate: "Let's bind all thruster movements to one button + a directional input." One thruster button (A on gamepad, Space on keyboard) does every thruster maneuver, and the direction held with it picks which one. This replaces the double-tap barrel roll and the D-pad thrust.
- Thruster with no direction held does nothing (T-039 playtest: thrust up was removed, see Thruster maneuvers). The thruster button with the stick (or A / D) pushed left or right is a barrel roll left or right. With the stick pushed up it also does nothing.
- Thrust down is cut for now. Nate will decide after playing. The thruster button with the stick pushed down does nothing until then (the slot is kept free for it).
- Direction is read from the left stick (or the keyboard A / D) at the moment the thruster button is pressed. The stick counts as left or right when its horizontal push is past 50 percent and larger than its vertical push (TUNE). On keyboard, W / S still pitch as normal and do not change what Space does.
- A barrel roll fires once per press (see Thruster maneuvers), so holding the button after a roll does not repeat it.
- RT is reserved for possible future shooting (Nate). It is deliberately left unbound; no feature may use it until he decides.
- Boost moves from RT to B. Use power-up is now Y / Triangle and Cycle power-up is X / Square (T-039 playtest: Use power-up moved to Y so it is easy to press while holding boost on B; it was X / Square in T-034). Keyboard is unchanged: F uses, the mouse wheel cycles. The old D-pad left/right and Tab cycle aliases are gone because D-pad right is now Honk.
- The right stick is camera pan. Look back moves to R3 (hold) and Recentre camera to L3 (a tap that snaps the camera back behind the ship). On keyboard, Look back stays on V, Recentre on the middle mouse button and Honk on H.
- Level out is L3 and R3 pressed together, because both clicks are used alone. To keep a Recentre tap or a Look back hold from firing first, each starts only after a 0.15 second delay (TUNE) in which the other click has not been pressed. Pressing both inside that window fires Level out instead.
- Accelerate (T-039 playtest): L2 / LT is Accelerate (it was the airbrake) and Left Ctrl is the keyboard key (the old airbrake key). The trigger counts as held past 30 percent pull (TUNE). It is digital: there is no analog throttle for now.
- Removed: double-tap barrel roll, D-pad up/down thrust, the R / F thrust keys, B look back, X honk and the Tab cycle key. R is only the restart key on the delivery payout screen, which is not in flight.
- The right mouse button is free (the mouse otherwise steers). While it is held, mouse movement pans the camera and does not steer; on release the camera eases back and steering returns to normal.
Flight model (updated after the M1 playtest, 2026-11-22, and the T-027 playtest):
- The ship flies the way it points. Pitch up or down and the ship keeps climbing or diving along that line. This is what makes the game feel three-dimensional.
- Pitch holds: the ship does NOT auto-level its pitch. When the player lets go of up/down, it keeps its current pitch and direction until the player steers again. There is no pitch limit (T-037, Nate: "when holding up or down to attempt a loop, the ship eventually flips over with respect to the camera and you can't execute the loop"). The old 70 degree limit is removed: holding up or down flies a full loop, over the top and back to level flight. The chase camera follows the ship's own up vector (see Camera), so the ship never flips relative to the camera mid-loop.
- No roll auto-level (T-039 playtest, Nate: "Now that the camera moves with the ship, it feels like the ship is doing something that you aren't controlling."): with no roll input the ship keeps its current roll, the same way pitch holds. Roll input (Q / E, bumpers) changes it. Level out is the only way the ship returns to flat. This replaces the old auto-level at 65 degrees per second.
- Q rolls the ship left and E rolls it right (the M1 build had them reversed). The left and right bumpers match.
- Nothing pulls the ship back toward a "flat" heading or roll on its own.
- Accelerate and autobrake (T-039 playtest): holding Accelerate takes the ship up to the throttle top speed, 5500 cm/s, at 4000 cm/s^2 (TUNE). Not holding Accelerate (and not boosting) autobrakes: the ship slows to a full stop at 4000 cm/s^2 (TUNE) and hovers. The ship can still steer, roll, pitch and barrel roll while slow or stopped. Boost works with or without Accelerate held. The Brakes upgrade makes the autobrake stronger.
- Level out (Nate, T-023; bindings T-034): pressing L3 and R3 together (C on keyboard) smoothly returns pitch and roll to flat at 120 degrees per second (TUNE), keeping the current heading. Any pitch input cancels it. It is never automatic, and since the roll auto-level was removed (T-039 playtest) it is the only way back to flat. It returns the ship to flat from any attitude, including upside down or mid-loop.
Thruster maneuvers (one button plus a direction, T-034):
- Barrel roll (thruster button with left or right): a 360 degree spin about the ship's long axis in 0.6 seconds (TUNE) that eases out (T-037, Nate: "barrel rolls look too jerky"): the spin is fastest at the start and slows as the ship comes level (ease-out cubic, TUNE), ending at zero spin speed with no snap. It also slides the ship sideways 30 m (TUNE) in the roll direction (distance unchanged by the new easing), relative to the ship, without changing heading, pitch or forward speed. Use it to dodge hazards and to line up a ring that is a little off the line. Cooldown 1.0 second after it ends (TUNE). It costs no boost and does not start, end or extend Extra Crispy. During the roll the hitbox is 30 percent smaller (TUNE), so tight gaps become passable. The Big Spender customer counts barrel rolls.
- Thrust up: removed (T-039 playtest, Nate: "It doesn't feel it adds anything."). The thruster button with no direction, or with up or down, does nothing. The burst, its cooldown and its tunables are gone. A ring that sits off the line is reached by steering or a barrel roll.
- Thrust down: still cut (Nate will decide after playing). The HUD strings for thrust up and down are kept in the Script in case a thrust returns.
- Visual lean (T-037, Nate: "the ship should lean into turns. When turning left, the left side of the ship should lower"): the ship model banks into turns in proportion to yaw rate, up to 35 degrees (TUNE) at full yaw. A left turn lowers the left side, a right turn lowers the right side. The lean is smoothed over about 0.15 seconds (TUNE). It is cosmetic only: it moves the mesh, not the flight model, steering or hitbox, and it is added on top of manual roll and barrel roll.
- All maneuvers work normally during boost and Extra Crispy. They are the fine steering for rings: rings are big enough to hit, but some are placed so a small sidestep or climb is needed.
Notes:
- Aim-assist style steering: gentle "magnet" help toward the active marker (the shop before pickup, the customer after) is a toggle in options (accessibility).
- Menus: standard navigation on the d-pad/stick and mouse.
- Accessibility: hold or toggle boost, adjustable camera shake and FOV effects, subtitles on (lines under 90 characters, see Script). Camera pan can be switched off. Barrel roll needs no double-tap, so the old "separate barrel roll buttons" option is dropped; all bindings stay remappable.

# Camera

Third-person chase camera behind and slightly above the ship.
- Default position: about 8 ship-lengths behind and 2 above, looking slightly ahead of the ship, not at it.
- Follows the ship's up vector (T-037): the chase camera takes its up direction from the ship, not the world, so in a full loop the camera swings over the top with the ship and the ship never appears to flip relative to the camera. It also follows manual roll (Q / E, bumpers). Camera pan still works on top of this.
- Barrel-roll camera (T-039 playtest, Nate: "Have the camera stay fixed relative to the ship for barrel rolls only."): during a barrel roll the camera ignores the roll's 360 degree spin and keeps the up vector it had when the roll started. Any manual pitch or roll during the roll still applies. When the roll ends the ship is back at its starting roll, so there is no snap. The cosmetic lean (see Controls) is mesh-only and never moves the camera.
- Lag and lead: the camera follows with a small lag on turns, and swings out slightly into the turn so the player can see where they are heading.
- Speed feel: the FOV stays at the cruise FOV (75 degrees) at and below the throttle top speed (5500 cm/s) and widens from there to the boost FOV (100 degrees) at boost speed (8250 cm/s), and holds at 100 in Extra Crispy. There is a subtle radial blur and a tiny shake on boost, each with an option to reduce. Motion blur is set to 0.2 project-wide (TUNE; it was the engine default of 0.5, T-039 playtest), and the reduce option stays in Accessibility.
- Special camera moments: a short pull-back on a warp, a wide swing on a wormhole entry, and a drop-in on delivery. All are quick (under 1.5 seconds) and never take control away for long.
- Look back: hold R3 / V to see behind the ship. Camera never clips into planets or hazards (spring arm with collision, and the arm shortens near obstacles).
- Camera pan (T-027 playtest): the right stick (or holding the right mouse button and moving the mouse) swings the camera around the ship on an orbit, up to 120 degrees left or right, 30 degrees down and 60 degrees up (TUNE), at the chase distance. It only moves the view and never steers the ship. 10 percent dead zone. On release the camera eases back behind the ship over 0.4 seconds (TUNE); L3 or the middle mouse button snaps it back at once. The collision spring arm still applies, so pan never clips into planets or hazards. Pan stays active during warp, boost and Extra Crispy, and can be switched off in options.
- Extra Crispy camera: the FOV stays at its maximum (100 degrees) while the state lasts and eases back to the cruise FOV as the ship slows.
- Lock-on helper: the active marker (the shop before pickup, the customer after) is always on screen as an edge arrow when off screen, with distance.
- No first-person view in v1 (an optional cockpit view is a stretch goal).

# Systems

All numbers are first-pass values to tune in the M1 prototype (marked TUNE).

### Delivery timer

- Each order has a par distance (the shortest safe route from the shop's pickup hatch to the customer's drop zone, measured in 3D) and a timer set from it.
- The timer starts at pickup, when the box is on board, not when the order is called in. The flight to the shop is untimed, so par time stays honest: it measures only the leg the timer covers.
- Timer = par distance / base speed x 1.0, plus a 10 second grace (TUNE). Base speed is the throttle top speed, 5500 cm/s (T-039 playtest; it was the old cruise speed, 3000 cm/s, which is no longer flown), so timers stay as tight as before relative to how fast the ship really flies. At base speed with no power-ups and a clean line, the player arrives with about 10 to 20 percent of time left. Using a shortcut, boost and upgrades brings that to 50 percent or more.
- Typical timers: Easy order 60 to 90 s; Medium 90 to 150 s; Hard 150 to 240 s. These cover the delivery leg only. The pickup leg adds about 20 to 40 s on top (see Order pickup at Plorzod's).
- The timer is always visible after pickup as a pizza-shaped clock that gets burnt-looking as time runs out. Before pickup it shows the par time, greyed out.
- The timer does not pause. Only the delivery drop (a short animation) stops it.

### Order pickup at Plorzod's

Every order starts at a Peppy Plorzod's branch. Each zone has several (3 to 5; the M2 zones have at least 3 each), placed at different heights and distances across the whole zone, so the player is always flying somewhere new. All numbers are TUNE.
- How orders are offered: Auto-Plorzod assigns the order with a radio call and an order card (shop, customer, pizza, fare, par time). The first call comes when the shift starts and each next call comes right after the previous drop. One order at a time (no stacking). Orders are authored as shop-and-customer pairs from the zone's pool, so the designer controls the route. The next shop is always 15 to 40 seconds of flying from the last drop, at a different height where possible. A choice of two offered orders (an order board) is a stretch idea for M3, not M2. Overlapping orders (a second order called in while one is still running, for urgency and stress) are an experiment for after the M2 playtest (Nate, T-023).
- Which shop: only the assigned shop is lit with a beacon. Flying into another branch's hatch does nothing except trigger a joke line ("That is not your shop. It is also ours.").
- Picking up: each shop has a pickup hatch (a drive-thru ring about 40 m wide). Fly through it at any speed. The box is grabbed in a half-second animation without stopping the ship, then the box appears on the ship's topper, the timer starts, the tip meter begins to drain, the shop marker swaps to the customer marker and the radio says so. Missing the ring or bumping the shop wall is an ordinary hazard (a bounce and speed loss), and the hatch stays open.
- Shop quirks (lovably terrible, never blocking): each branch has a comic fault that changes how it is approached. Examples: the hatch is on the underside, so the player must dive under and come up; a rotating sign sweeps across the hatch every few seconds; the hatch is at the end of a slow conveyor of identical boxes; a "BACK IN 5 MINUTES" sign slides across it in a cycle (a 2 to 3 second window); the shop is bolted to the inside of an asteroid. A quirk is always a puzzle in the flying, never a wait that costs time.
- Quick Pickup bonus: each order has a pickup par (the shortest safe route to the shop from where the order was called in). Reaching the hatch within pickup par earns a Quick Pickup bonus of +10% of the fare. A slow pickup just misses the bonus; it never costs anything. This keeps Pillar 1 alive on the first leg while the tip depends only on the timed leg. Cut the bonus first if the HUD gets too busy.
- Par and tips: tip tiers (Blazing, Hot, Warm, Lukewarm, Late) work exactly as before, as a share of the timer that started at pickup. Fare is set by the delivery leg's par, not by the pickup leg.
- Power-ups and shops: charges and shortcuts work on the pickup leg too. Each zone should have at least one shortcut on a shop approach, so the way to the shop is also a route (Pillar 2).
- Shifts: a 5-order shift is 5 pickups and 5 drops. The shift report adds a "Quick pickups" count. Lates and the manager's rating only count the timed leg.
- Customers: customer modifiers apply from pickup. The Critic counts collisions, and the Big Spender counts barrel rolls and power-up use, only between pickup and drop (bumps on the way to the shop are free). The Hangry Hordes and the Sleepy Hermit are good "short pickup" orders (a branch near their home). The Clock-Watcher and the Cheapskate are good "long pickup" orders (a shop on the far side of the zone). Customers do not change the shop itself.
- There is no timeout on the pickup leg and no fail state. If the player wanders, the marker's arrow and distance stay on screen (see Camera).

### HUD

Before pickup:
- Order card (top centre): "Pick Up At" with the shop name, then the customer and pizza. A radio line plays.
- Shop marker: a lit, pulsing pizza-box icon on the shop, with an edge arrow when off screen. Every marker (shop or customer) shows distance in metres and a height readout, for example "420 m, 80 m above" or "300 m, 150 m below", because the world is fully 3D.
- Timer and tip meter: idle (timer greyed out and showing the par time, tip meter full at "Blazing" and not draining), with the note "Timer starts at pickup".
- Quick Pickup bar: a thin bar by the shop marker that drains toward the pickup par. "Quick Pickup" flashes if the hatch is reached in time.
After pickup:
- The marker swaps to the customer (same distance and height readout), the timer and tip meter run, and the radio confirms.
Always:
- Boost meter: a bar near the bottom centre, beside the power-up slots, always visible so the player can tell when boost is available. Full and bright with "Boost Ready" when boost can be used; it drains while boosting (0.125 per second, 8 seconds from full); at empty it shows "Boost Empty", then "Recharging" until it refills to 25% (TUNE), when it flashes once and is usable again. It refills at 0.05 per second whenever the ship is not actually boosting, including while the player holds boost during Recharging (T-039 playtest, Nate: "Make the boost continue to recharge under the threshold even when the player holds the boost button"); if boost is still held when the meter reaches 25%, boost starts at once. Boost tank upgrades make the bar longer and faster to refill. A Pepperoni Ring pickup makes the bar pop with a "+10%" tick.
- Extra Crispy badge: while the held-speed state is active a flaming "Extra Crispy" badge sits above the boost bar with a ring that drains with the hold time left; during the ease-down it changes to "Cooling Down". A flame trail follows the ship (see Boost, Extra Crispy and Pepperoni Rings).
- Ring markers: Pepperoni Rings within 400 m show a small marker dot. No edge arrows.


### Boost, Extra Crispy and Pepperoni Rings

Movement is the core of the loop (Nate, T-027 playtest: "traversal/movement is key to making this gameplay loop feel fun"). In M1 the boost ran out too quickly, so the trip to the next pickup or delivery felt slow and empty. This section replaces that with a boost meter, a held-speed state and rings to chase. All numbers are TUNE.
Boost meter:
- Speeds (T-039 playtest): the throttle top speed is 5500 cm/s, held with Accelerate. Boost accelerates the ship to boost speed, 8250 cm/s (1.5 times the old 5500). Boost works with or without Accelerate held. There is no cruise speed any more; with Accelerate released the ship autobrakes (see Controls).
- The meter drains at 0.125 per second while boosting (8 seconds from full, was 4) and refills at 0.05 per second whenever the ship is not actually boosting (20 seconds from empty, was 10). The slow refill is always on, so the meter creeps back as the player flies, and it keeps refilling while the player holds boost in the Recharging lockout (T-039 playtest). The reuse threshold stays 25 percent.
- At empty the meter shows "Boost Empty", then "Recharging" until it refills to 25 percent, when it flashes once and is usable again (unchanged). Boost tank upgrades make the bar longer and faster to refill.
Extra Crispy (the held-speed state, Nate's T-027 idea):
- Entering: when the ship's speed reaches 95 percent of boost speed (7837.5 cm/s) while boosting, or when it flies through a Pepperoni Ring, the ship goes Extra Crispy.
- While Extra Crispy the ship holds boost speed (8250 cm/s) for 2.5 seconds, with or without boosting. If the player lets go of boost, the meter stops draining and the speed carries on for free. Releasing Accelerate during the hold does not end it or brake: the free speed is the reward.
- After the 2.5 seconds the ship eases over 1.5 seconds toward its normal target: the throttle top speed (5500 cm/s) if Accelerate is held, otherwise it then autobrakes to a stop. Then it flies normally.
- Boosting during the state still drains the meter but does not extend the hold. The best play is to enter, let go, and aim for the next ring.
- Re-entering: if the player boosts back up to 7837.5 cm/s while easing down, or flies through a ring, the state starts again with a fresh 2.5 second hold.
- Ending early: only a collision that costs speed ends the state at once, and the ship eases to its lower speed (there is no airbrake any more). Maneuvers (barrel roll, roll, level out) and releasing Accelerate do not end it.
- Feedback: the HUD shows an "Extra Crispy" badge with a ring that drains with the remaining hold time, then "Cooling Down" during the ease-down. The ship gets a long flame trail (the cosmetic trail colour is kept, at double length), the FOV stays at its maximum (100 degrees), with a strong whoosh and a short radial blur. Shake and blur follow the existing reduce options. The trail and FOV relax as the ship slows.
Pepperoni Rings:
- Large glowing hoops (about 40 m across, TUNE): pepperoni red with a melted-cheese glow, floating along the routes. Flying through the opening collects the ring.
- Each ring gives two things: +10 percent of the boost meter (capped at full) and an instant Extra Crispy.
- If the ship is already Extra Crispy, the ring instead adds 2.5 seconds to the remaining hold. The remaining hold is capped at 6 seconds.
- A ring taken during Recharging counts toward the 25 percent needed to unlock boost.
- A collected ring dims and respawns after 10 seconds (TUNE), so a route can be flown again within a shift.
- Placement: rings are part of route design. They run along the main route and the shortcut routes in all three height bands (low, middle, high); no band holds more than half of a zone's rings. Rings are laid in chains spaced so the hold from one just carries the ship to the next (2.5 seconds at 8250 cm/s is about 206 m, so the existing spacing of 90 to 130 m keeps the state alive more easily; the layout is unchanged for now, TUNE). A few rings sit slightly off the line so they need steering or a barrel roll. Rings are not power-ups and are not counted in the power-up placement rules.
- Rings show a small marker only within 400 m (TUNE) and never as edge arrows, so they do not compete with the shop and customer markers.
Why it works: the player boosts to enter the state, lets go, and uses the free speed to dive for the next ring, using steering and barrel rolls to hit it. The meter refills slowly in between and the rings feed it. A skilled player chains rings and stays Extra Crispy for a whole route.
Tuning notes: the timer formula uses the throttle top speed (5500 cm/s), so rings and Extra Crispy are what push the player from Hot toward Blazing. Expose every number above as a tunable.

### Tip curve

Fare is the order's base pay (Easy 100, Medium 200, Hard 400 Cheddar, TUNE). The tip is fare x a multiplier set by the share of timer remaining at the drop:
| Time remaining | Rating | Tip (share of fare) |
| --- | --- | --- |
| 70% or more | "Blazing" | 100% |
| 40% to 70% | "Hot" | 60% |
| 15% to 40% | "Warm" | 30% |
| 0% to 15% | "Lukewarm" | 10% |
| Past zero | "Late" | no tip, no fare, pizza is free |
- The tip meter is shown on the HUD as a drain bar with the current tier. It steps down at each threshold with a sound, so the player feels the cost of each mistake.
- The tip is modified by the customer's personality (see Story Bible): some are generous on fast deliveries, some tip less overall, some pay a bonus for a style (a barrel roll at drop, a power-up used on the route). The modifier is a multiplier of 0.5x to 1.5x on the tip only (TUNE).
- Combo bonus: delivering 3 in a row at "Hot" or better in a shift gives a "Hot Streak" bonus of +10% on the shift total.

### Late delivery

When the timer hits zero:
- The pizza is free: the customer gets it at no charge. The player's fare and tip for the order are zero.
- The player can keep flying and finish the delivery (to free up the order and to keep the shift going), but earns nothing.
- Comedic fallout (no fail state): a big "FREE PIZZA" stamp on the HUD; Plorzod's automatic apology; a customer reaction line (ranging from relieved to feral); and one ding on the shift rating. Three or more lates in a shift gives a rating of "Needs Improvement" and a funny performance note from the manager, but the shift always completes.
- A late delivery never takes away Cheddar the player already holds.

### Power-ups

Power-ups are charges carried in slots (1 slot at start, up to 3 with upgrades). They are used with one button. Each charge is single-use. Charges are bought at the pre-shift dispenser (price in Cheddar) and there are free charge pickups floating in zones (placed by hand, at shortcut entrances, not random).
Warp Drive (first to build)
- What it does: on use, the ship aims straight ahead and jumps forward in a fixed-length hyperspace burst (about 800 m in 1.2 seconds, TUNE). The ship is invulnerable and passes through small hazards during the burst. Steering is locked during the warp.
- How you get it: dispenser (starting price 50 Cheddar) and pickups.
- Route choice: it rewards committing to a straight line. The player has to line up before activating. Warp across a gap in an asteroid belt or through a traffic jam instead of weaving around it. It shortens a route that has a clear line but a long way round.
Gravity Shifter
- What it does: for 8 seconds (TUNE) the ship carries a gravity pulse that flips the pull of nearby massive objects (planets, moons, black holes, big asteroids). Wells that normally pull become repellers and the reverse. The player can also hold the button to flip back. Used well, the player falls into a planet's well to sling around it, or repels off a big mass to launch across a gap.
- How you get it: dispenser (starting price 80 Cheddar) and pickups, which appear near large masses.
- Route choice: it makes planets and moons into slingshot routes. The player chooses which mass to use and in which order, rather than flying around them. Great in ring systems and gravity pockets.
Wormhole
- What it does: opens a wormhole mouth at a designated Plorzod's Transit Anchor (fixed anchors in each zone). Flying into the mouth takes the ship to the paired anchor elsewhere in the zone. Anchors come in pairs; a zone has 2 to 4 pairs. The wormhole stays open for 6 seconds.
- How you get it: dispenser (starting price 120 Cheddar) and rare pickups. A charge is spent by opening an anchor, so the player may only open a limited number.
- Route choice: the wormhole is the largest shortcut, but only between fixed pairs. The player has to plan the route to pass an anchor, and decide which pair is worth a charge. Possible detours: a wormhole that goes the wrong way, an exit among hazards.
Build order: Warp Drive (M1), then Gravity Shifter (M2), then Wormhole (M2/M3, the most level-design work).

### Optional idea: pizza condition (scope question for Nate)

The pizza could have a condition meter (heat, sauce slosh, slices sliding) that drops with hard hits, adding a quality score on top of speed. It adds a second axis to the tip, which fights Pillar 1 (speed is money). It also adds UI, animation and tuning. Recommendation: out of scope for M1 and M2; revisit at M3 as a bonus ("Intact bonus", +10% tip for no bumps).

### Currency and the shop

- Currency: Cheddar. Earned from fare and tips. One currency only (no premium currency, no real-money store).
- Where it is spent: the Peppy Plorzod's Depot in the hub (see Levels). A single shop screen with 4 tabs: Upgrades, Power-ups, Paint & Parts (cosmetics) and Wardrobe (courier cosmetics).
- Prices are first-pass. A new player earns about 800 to 1,200 Cheddar in the first shift (TUNE). Power-up charges are cheap, upgrades mid, cosmetics span cheap to prestige.

### Ship upgrades (stats)

Each stat has 5 levels. Costs rise per level (TUNE: 150, 300, 600, 1,200, 2,400 Cheddar).
- Engine: throttle top speed (+6% per level).
- Boost tank: boost duration and refill rate.
- Steering: turn rate and drift grip.
- Brakes: stronger autobrake (faster deceleration when Accelerate is released).
- Magnet: pickup range.
- Cargo Rack: power-up slots (unlocks at levels 2 and 4, so max 3 slots).
Upgrades are also tied to the timer: harder orders assume the player has some upgrades.

### Cosmetics

Cosmetics have no stats; they are bought with Cheddar and show on the ship in the hub, in flight and in the shift report.
- Paint: colours and patterns (solid, stripes, flames, cheese-wedge, burnt-crust).
- Decals: stickers on the hull (fake sponsors, mascot faces, "How's My Driving?").
- Trails: the engine and boost trail (sparks, melted cheese, rainbow, confetti, pepperoni).
- Toppers: the rooftop sign (shapes and animated signs).
- Courier wardrobe (stretch): suit, visor, headset, hat.
Prices: 100 to 600 Cheddar for common, 1,000 to 3,000 for prestige items. Each purchase shows a preview on the ship.

### Progression

Zones unlock with a Cheddar milestone and a rating in the previous zone (the manager's rating). Ranks (Trainee, Courier, Senior Courier, Shift Lead, Employee of the Month) are cosmetic titles tied to total tips, with a small free item at each rank.

### Scope guardrails

- One ship chassis; one currency; no combat; no multiplayer; no procedural generation (levels are hand-built).
- Orders are authored per zone (a pool of order routes per zone) with random customers.

# Levels

### Structure

A hub plus four delivery zones. A shift is one trip from the hub: choose a zone, take up to 5 orders one after another (one at a time, each picked up at a Peppy Plorzod's branch in the zone and then delivered), and return to the hub for the shift report. Zones are open flying spaces (not tunnels) with authored order routes, and every zone is fully 3D (see Level design rules).

### The hub: Plorzod Station Prime

A small, cluttered space station orbiting a failing sun. The player flies the ship around the station and docks at menu points (no on-foot play):
- The Counter: take the shift and pick a zone.
- The Depot: shop (upgrades, power-up charges, cosmetics).
- The Garage: ship preview and paint.
- The Break Room: records, ranks and the "Employee of the Month" wall.
The hub is also the tutorial and the place for comedy (Plorzod's announcements).

### Delivery zones

Each zone has a theme, a set of hazards and at least one shortcut for each power-up.
1. Cheddar Reach (starter): suburban asteroid belt. Wide lanes, slow hazards. Teaches the tip curve and the warp drive. Orders 60 to 90 s.
2. Sauce Nebula: a red gas cloud with low visibility, pulses of gas and gravity pockets. Introduces the gravity shifter. Orders 90 to 150 s.
3. Pepperoni Rings: a ringed gas giant with many moons and a ring of debris. Slingshot country. Orders 90 to 180 s.
4. The Gorgonzola Gap: a stinky, busy interchange of traffic, a black hole and a wormhole network. The most complex zone. Orders 150 to 240 s.
Detail in the Story Bible.

### Shift structure

1. Clock in at the Counter (pick zone and shift length: 3 orders for a short shift, 5 for a standard shift).
2. Pre-shift: buy power-up charges at the dispenser.
3. Orders: Auto-Plorzod calls in an order and marks the shop. Fly to the shop and pick up (the timer starts), fly to the customer, deliver, tip. The next order is called in right after the drop.
4. Clock out: the shift report (Cheddar, best time, quick pickups, lates, rating, a note from the manager). Then the shop.
The game is not time-of-day based; a shift is the unit of progress.

### Level design rules

- Each zone has a "straight line" route, a "safe" route and shortcuts that each need a power-up.
- A shortcut should save 25 to 40 percent of the time and always have a risk (a tight window, hazard, or a charge cost).
- Place pickups at the entrances to shortcuts, not randomly.
- Greybox every zone first and test the tip curve in the greybox before art goes in.
- Every zone has 3 to 5 Peppy Plorzod's branches (pickup shops) placed across the whole zone. Each has a comic quirk (see Systems, Order pickup at Plorzod's).
Full 3D layout (added after the M1 playtest, when planets, warps and deliveries all sat at about the same height and the level felt flat):
- Build each zone as a volume with three height bands (low, middle, high) and use all of them. No band may hold more than half of the shops, customers, power-ups or hazards in a zone, and no band may be empty. Pepperoni Rings follow the same rule: chains run along the main route and shortcuts in every band, and no band holds more than half of a zone's rings (see Boost, Extra Crispy and Pepperoni Rings).
- Spread shops, customers, power-up pickups, warp lines, wormhole anchors and hazards across height and depth, not only left and right. Planets, moons and asteroid belts sit at different levels so that there is something above and something below the player almost everywhere.
- Every order needs a real height change between shop and customer: at least a quarter of the straight-line distance should be vertical, and the next shop should be at a different height from the last drop. No two legs in a row at the same height.
- Every zone has routes that need climbing or diving: a straight line blocked by a belt or a planet that is cleared by going over or under it, a gap in a layered ring or belt, a hatch on the underside of a shop. Shortcuts should use height (a warp line down through a ring's gap, a gravity slingshot up and over a moon).
- Layer hazards: belts, rings, traffic lanes and gas pockets stack at several heights, so no single flat lane is safe from end to end.
- The HUD markers show the height of the target ("80 m above"), and add landmarks at each height (a big moon above, a glowing nebula below) so the player can read up and down in motion.
- Because pitch holds (see Controls), place vertical lanes and open space so a player who dives or climbs and lets go is rewarded, not trapped. Pitch no longer has a limit (T-037), so a player can loop at any point: leave open space for a full loop (about 150 m across, TUNE) in vertical lanes and do not wall in a lane with a ceiling just above a shop or ring, so a dive or a loop is never a trap. The old 70 degree exit rule no longer applies.
- Greybox test: for each zone, fly from the lowest shop to the highest customer and from the highest shop to the lowest. Both must be fun, and both must be shorter with a power-up.

### Scope note

Zones 3 and 4 are the first to cut if production is behind; the game ships with 2 zones plus the hub as the minimum.

# Art Direction

Direction only. The look is being explored in parallel style frames, so this section will be updated once Nate picks a style; nothing here locks the look.
- Mood: bright, cartoony, saturated sci-fi. Chunky readable shapes. A clean silhouette for the ship, power-ups and hazards at high speed.
- Satire in the details: signs, packaging, uniforms and the chain's mascot are used as a visual joke (the cheerful chain logo on everything, mostly peeling).
- Readability first: the player moves fast, so the destination marker, hazards and pickups need strong colour and shape coding.
- Cosmetic-friendly: the ship is built from separate, swappable parts and a paint system (trails, decals, toppers) and these must read in motion.
- Technical aims for a small team: modular kit-based environments, simple stylised materials, few unique assets, and lots of effects (trails, warp, wormhole) to carry the spectacle.
- No real brands, logos or recognisable trade dress.

# Audio Direction

Music needs Nate's approval.
- Music: upbeat, funky, tongue-in-cheek. Think cheesy "fast-food jingle" meets arcade racer: a driving groove during flights, a cheerful elevator-style loop in the hub, and a short win sting after each delivery (bigger for higher tip tiers). Intensity layers rise as the timer drops.
- SFX: chunky and punchy; strong audio for every key moment: tip tier changes (the timer steps), warp, gravity shift, wormhole open and enter, a satisfying "drop" on delivery, a sad trombone-style "free pizza" on late delivery.
- Radio and voice: the dispatch radio with Plorzod's automated voice and customer lines; most spoken lines are short barks. Voice is a stretch goal (placeholder text-to-speech or text only in M1). All lines are in the Script doc.
- Mix priority: the timer and tip cues must stay audible over the music at all times.
- UI sounds: cheeky, like a till or a kitchen bell.

# Milestones

### M0 Pre-production (now, due 2026-12-06)

- Design Doc v1 and Story Bible v1 approved by Nate.
- Visual style chosen from the style frames.
- M1 plan written.

### M1 Playable prototype (greybox only)

Goal: prove that flying the ship is fun and that speed-for-tips works.
- Fly the ship: arcade flight, boost, Accelerate and autobrake, chase camera, gamepad and keyboard/mouse.
- One small greybox test zone with a hub-less start (spawn at the dock).
- One delivery: take an order, destination marker, timer, tip meter with the 5-tier tip curve, a delivery drop, a payout screen, a "Late" result.
- One power-up: Warp Drive (cheapest to build: a forward burst), placed pickups, and one shortcut in the test zone that needs it.
- Placeholder UI and text from the Script. No art pass, no shop, no cosmetics, no save.
- Exit test: at throttle top speed the warp route reaches "Hot" or better and the safe route does not (the shortcut saves 30 to 45 percent). Blazing needs warp plus boost (and later upgrades). (Director tuning, 2026-11-22: the original Blazing target conflicted with the timer formula.)

### M2 Vertical slice (outline)

- Hub with the Depot (shop), save game and Cheddar.
- Ship upgrades (6 stats) and basic cosmetics (paint, trails).
- Gravity Shifter, a second zone (Cheddar Reach plus Sauce Nebula) and a 5-order shift with a report.
- Order pickup loop: at least 3 Peppy Plorzod's branches per zone, each with a comic quirk; order call-in with a marked shop; timer starting at pickup; shop marker swapping to the customer marker; the Quick Pickup bonus; the shift report's quick pickup count.
- Fully 3D zone layouts: shops, customers, power-ups and hazards spread over three height bands, with climb and dive routes, height readouts on the HUD markers, and a greybox pass that checks the lowest-to-highest flights.
- Flight feel as set after the M1 playtest and the T-039 playtest: pitch holds (no limit since T-037, full loops), roll holds with no auto-level (Level out is the only way back to flat), Q rolls left and E rolls right, Accelerate (L2 / LT, Left Ctrl) with autobrake, and a barrel-roll camera that ignores the spin.
- HUD boost meter (Boost Ready, Boost Empty, Recharging).
- Movement pass (T-027 playtest): boost meter 8 seconds of boost (T-039 retune) with a slow refill that also runs while boost is held in lockout, the Extra Crispy held-speed state, Pepperoni Rings in all three height bands, thruster maneuvers on one button plus a direction (barrel roll left/right; thrust up removed after the T-039 playtest; thrust down cut), and camera pan (right stick or hold right mouse button), with the HUD badge and trail.
- Customer types and tip modifiers. First art pass in the chosen style. Placeholder music.

### M3 Content complete (outline)

- Wormhole, all four zones, the full shop (decals, toppers, wardrobe) and ranks.
- Full script and UI text, voice barks. Pizza-condition review.
- Real music and SFX pass.

### M4 Beta and polish (outline)

- Balancing the tip curve, timers and prices; accessibility options; bug fixing; performance; final art and audio.

### M5 Release (outline)

- Release candidate and shipping. Cut list if behind: zones 3 and 4, wardrobe, decals.
