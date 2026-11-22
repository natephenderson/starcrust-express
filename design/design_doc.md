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
- Target session: a delivery takes 1 to 3 minutes; a shift (5 deliveries) takes about 10 to 15 minutes.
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

Moment to moment (1 to 3 minutes):
- Take order: the player picks up a pizza box at the Peppy Plorzod's dock and the order appears with a customer, a destination marker, a timer and a tip meter.
- Fly: the player flies the ship to the customer through hazards, picking up and using power-ups to cut the route.
- Deliver: the player reaches the customer's drop zone (a fly-through "toss" with a short animation) and the timer stops.
- Tip: the customer reacts, the tip is calculated from time remaining and paid in Cheddar. If the player was late, the customer gets the pizza free and there is no tip.
Session to session (10 to 15 minutes, one shift):
- A shift is 5 orders. At the end the shift report shows total Cheddar, best delivery and the manager's rating.
- Spend: the player visits the hub shop and spends Cheddar on ship upgrades (stats), power-up charges and cosmetics.
- Harder orders: spending and good ratings unlock further zones and harder orders (longer routes, tighter timers, more hazards, pickier customers who tip more).
```
Take order > Fly > Deliver > Tip > Spend (upgrades / cosmetics / charges) > Harder orders > Take order
```
Why it loops: each delivery gives the player a reason to try a faster route, and each purchase makes the next route faster or cooler. The player is always one upgrade or one shortcut away from a better time.

# Player Character

### The courier

The player is a new hire at Peppy Plorzod's: an underpaid, over-caffeinated delivery pilot. The default name is Pip Calzoni (rename allowed in the first menu). The courier is never seen in a cutscene closeup in v1; they appear as a small figure in the cockpit and in the hub, and on the shift report. Appearance (suit colour, visor, headset, mascot hat) is customisable. Personality and voice are in the Story Bible. The courier does not speak in v1 (the comedy comes from the radio, Plorzod and the customers).

### The ship

The ship is a Plorzod's Delivery Pod, nicknamed "the Crust Bucket": a small, slightly dented flying saucer with a clear glass dome over the cockpit, so the courier is always visible inside, and a Peppy Plorzod's topper (a lit-up company sign, like a delivery car's roof sign) mounted on top of the dome. (Ship shape per Nate, 2026-11-22.) One chassis for v1 and M2; extra chassis are a post-launch stretch.
Ship stats (all upgradeable, see Systems):
- Top speed (cruise)
- Boost (speed and duration of the boost meter)
- Handling (turn rate and drift grip)
- Brakes / airbrake (how fast the ship sheds speed)
- Magnet (pickup range for power-ups and Cheddar)
- Power-up slots (how many charges the ship can carry: 1 at start, up to 3)
The ship has no health bar. Hitting hazards costs time (a bounce and a speed loss), not lives. Ship feel target: forgiving, bouncy, slightly floaty, with a clear sense of speed (FOV, trails, sound).

# Controls

Arcade flight, not a sim: no realistic inertia, no manual throttle management, no roll-pitch-yaw tedium. The ship always moves forward at cruise speed, and the player steers and boosts. Gamepad is the primary scheme; keyboard and mouse is fully supported. All bindings are remappable.
| Action | Gamepad | Keyboard and mouse |
| --- | --- | --- |
| Steer (pitch and yaw) | Left stick | Mouse, or W/S (pitch) and A/D (yaw) |
| Roll / strafe lean | Left bumper, right bumper | Q, E |
| Boost (uses boost meter) | Right trigger | Left Shift |
| Airbrake (slow and tighten turns) | Left trigger | Left Ctrl |
| Use power-up (selected slot) | A (south face button) | Space |
| Cycle power-up slot | Y (north face button) or D-pad left/right | Tab or mouse wheel |
| Look back / honk (the pizza horn) | Right stick click | H |
| Pause | Start | Esc |
Notes:
- Barrel roll: double-tap a roll button for a quick dodge roll through narrow gaps (cosmetic spin plus a small hitbox shrink). This is optional for M1.
- Aim-assist style steering: gentle "magnet" help toward the delivery marker is a toggle in options (accessibility).
- Menus: standard navigation on the d-pad/stick and mouse.
- Accessibility: hold or toggle boost, adjustable camera shake and FOV effects, subtitles on (lines under 90 characters, see Script).

# Camera

Third-person chase camera behind and slightly above the ship.
- Default position: about 8 ship-lengths behind and 2 above, looking slightly ahead of the ship, not at it.
- Lag and lead: the camera follows with a small lag on turns, and swings out slightly into the turn so the player can see where they are heading.
- Speed feel: FOV widens with speed and boost (from about 75 to 100 degrees), with a subtle radial blur and a tiny shake on boost, each with an option to reduce.
- Special camera moments: a short pull-back on a warp, a wide swing on a wormhole entry, and a drop-in on delivery. All are quick (under 1.5 seconds) and never take control away for long.
- Look back: hold to see behind the ship. Camera never clips into planets or hazards (spring arm with collision, and the arm shortens near obstacles).
- Lock-on helper: the destination marker is always on screen as an edge arrow when off screen, with distance.
- No first-person view in v1 (an optional cockpit view is a stretch goal).

# Systems

All numbers are first-pass values to tune in the M1 prototype (marked TUNE).

### Delivery timer

- Each order has a par distance (the shortest safe route to the customer) and a timer set from it.
- Timer = par distance / base cruise speed x 1.0, plus a 10 second grace (TUNE). At base speed with no power-ups and a clean line, the player arrives with about 10 to 20 percent of time left. Using a shortcut, boost and upgrades brings that to 50 percent or more.
- Typical timers: Easy order 60 to 90 s; Medium 90 to 150 s; Hard 150 to 240 s.
- The timer is always visible as a pizza-shaped clock that gets burnt-looking as time runs out.
- The timer does not pause. Only the delivery drop (a short animation) stops it.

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
- Engine: top cruise speed (+6% per level).
- Boost tank: boost duration and refill rate.
- Steering: turn rate and drift grip.
- Airbrake: faster deceleration.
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

A hub plus four delivery zones. A shift is one trip from the hub: choose a zone, take up to 5 orders one after another (one at a time), and return to the hub for the shift report. Zones are open flying spaces (not tunnels) with authored order routes.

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
3. Deliveries: take an order, fly, deliver, tip. The next order appears right after the drop.
4. Clock out: the shift report (Cheddar, best time, lates, rating, a note from the manager). Then the shop.
The game is not time-of-day based; a shift is the unit of progress.

### Level design rules

- Each zone has a "straight line" route, a "safe" route and shortcuts that each need a power-up.
- A shortcut should save 25 to 40 percent of the time and always have a risk (a tight window, hazard, or a charge cost).
- Place pickups at the entrances to shortcuts, not randomly.
- Greybox every zone first and test the tip curve in the greybox before art goes in.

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
- Fly the ship: arcade flight, boost, airbrake, chase camera, gamepad and keyboard/mouse.
- One small greybox test zone with a hub-less start (spawn at the dock).
- One delivery: take an order, destination marker, timer, tip meter with the 5-tier tip curve, a delivery drop, a payout screen, a "Late" result.
- One power-up: Warp Drive (cheapest to build: a forward burst), placed pickups, and one shortcut in the test zone that needs it.
- Placeholder UI and text from the Script. No art pass, no shop, no cosmetics, no save.
- Exit test: at cruise speed the warp route reaches "Hot" or better and the safe route does not (the shortcut saves 30 to 45 percent). Blazing needs warp plus boost (and later upgrades). (Director tuning, 2026-11-22: the original Blazing target conflicted with the timer formula.)

### M2 Vertical slice (outline)

- Hub with the Depot (shop), save game and Cheddar.
- Ship upgrades (6 stats) and basic cosmetics (paint, trails).
- Gravity Shifter, a second zone (Cheddar Reach plus Sauce Nebula) and a 5-order shift with a report.
- Customer types and tip modifiers. First art pass in the chosen style. Placeholder music.

### M3 Content complete (outline)

- Wormhole, all four zones, the full shop (decals, toppers, wardrobe) and ranks.
- Full script and UI text, voice barks. Pizza-condition review.
- Real music and SFX pass.

### M4 Beta and polish (outline)

- Balancing the tip curve, timers and prices; accessibility options; bug fixing; performance; final art and audio.

### M5 Release (outline)

- Release candidate and shipping. Cut list if behind: zones 3 and 4, wardrobe, decals.
