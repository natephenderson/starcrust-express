# City Structure, Understreet and Traffic

Part of the Design Doc (index: `design/design_doc.md`). Moved here unchanged from the single doc in T-167.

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
| **The Understreet** | The underground tunnel network | Tube rules (see The Understreet tunnels) | Connectors and shortcuts |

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

- **Par** is the time to fly the **shortest flyable route** between the launch and the drop ring on the route graph (the tool that places roads and gates) at cruise with no boost, plus a margin (TUNE). Timer = par + 15 seconds (TUNE). Shortcuts and boost beat par (Pillar 1). Star thresholds scale from par as they do now (see Rating and reviews (`design/doc/meta_and_economy.md`)).
- The first orders are authored. Later ones are drawn from a pool of start and destination pairs, with a fare from the distance and the difficulty (Writer proposal).
- The order board offers 3 orders (destination type, district, fare, par and star-goal hints).

### Free roam

Free roam is the mode with no order and no timer. It is where players learn the city (Pillar 5) and the cheapest way to make the city fun before the mission layer exists, so it comes first in the roadmap.
- **No fail state.** Pizza condition still shows damage, but there is no timer and no review. **A wrecked ship respawns at the nearest open Plorzod's for free** (Nate, 2026-11-30).
- **Gate lines.** Boost-gate chains down every main avenue, with branches through alleys. A line can be run as a time trial (a ghost and a best time, TUNE).
- **Style spots.** Tight alleys and gaps tagged on the map where near misses and perfect dodges are likely.
- **Shortcut hunting.** Hidden tunnel mouths, half-built walkways, a gap between two towers. Finding one puts it on the map and may pay a scrap cache.
- **Scrap.** Destroyed clutter drops scrap, and scrap sells in the Garage. Salvage yards are scrap-rich areas.
- **Enforcers and heat (T-158).** Patrol packs roam their precinct districts and ignore a peaceful player. Attacking ships or Enforcers, reckless crashes and restricted airspace raise heat, and Enforcers engage as heat rises (see Free-roam heat (`design/doc/combat_and_enforcers.md`)). Heat falls when the player disengages, breaks line of sight, hides in an alley or the Understreet, or escapes. Nate: no Options toggle. The player can avoid the patrols or fight for scrap (Pillar 2). Deliveries always have Enforcers.
- **Discovery.** Every Plorzod's and shortcut found goes on the map and into the save.

### City design rules

- Fit the ship: every avenue, alley and corner is sized from the measured turn radius (see the principle above).
- Density, not distance: every alley carries traffic and an event (Pillar 4 and the "slow and empty" lesson).
- Every district has at least one **gate line** that is the obvious fast way, and at least one hidden shortcut that beats it (Pillar 5).
- Every order must be reachable by a pure weave (a route with no avoid-only objects blocking it) and fast by blasting (Pillar 2). The M3 greybox test carries over: fly each order weave only, blast only and the best line. The best line must be fastest, blast-only should beat weave-only by 10 to 20 percent, and weave-only must earn near misses and perfect dodges.
- Avoid-only objects (large clutter, star cruisers, security barriers) are marked with yellow-and-black hazard chevrons. They are never the last thing before a tight corner and never in the first 10 seconds.
- Drop rings face a street approach, so a straight line over the rooftops cannot skip the city. The last 150 m before a ring is clear of traffic.
- Enforcer precincts have a station (a tower) that sends patrols. A wave forms ahead of the player's heading and gives up when the player outruns it or turns away (see Enforcers and encounters (`design/doc/combat_and_enforcers.md`)).
- Neon is limited to signs and lights. The street is dark and low in saturation (see Art Direction (`design/doc/art_direction.md`)).
- Retry is instant from the launch ramp, and nothing in the city may add a loading screen to it.

### Retired: the M3 tunnel levels

The three M3 tunnels were built to prove the movement, the feel and the art direction, and they did that job (see Milestones (`design/doc/milestones.md`), M3). They are **retired as levels** (Nate, T-155). Their layouts, briefs, encounter tables and star calibration are in git history and the M3 handoff notes and are not carried into the city. Kept for the record:

| Retired tunnel | Fare, par | What it taught |
| --- | --- | --- |
| Cheddar Reach Run (starter) | 40, 53 s | laser, scrap, gates, the four Enforcer encounters |
| Sauce Nebula Bypass | 70, 68 s | near misses, the Warp, the first cruiser beam |
| Pepperoni Rings Loop | 110, 83 s | Enforcer pressure, parry, long gate chains |

The customer roster and star calibration approach carry over. Their names stay as place names in the Story Bible's history. New Understreet connectors are designed for the city from scratch (see The Understreet tunnels).

### Scope note

M5 is the first vertical slice (two districts, one Understreet connector). Districts and destination types beyond it are the first to cut if production is behind. The M4 prototype decides whether the plan is reachable before the art spend, and the fallback is in Milestones.

### The Understreet tunnels

The Understreet is the city's underground tunnel network (see City structure and the Story Bible). It is **redesigned from scratch for the city**: the three M3 tunnels (Cheddar Reach Run, Sauce Nebula Bypass, Pepperoni Rings Loop) are retired as levels (Nate, T-155). The tunnel tech, the look and the flight model carry over. The tube rules below apply only inside the Understreet. Everywhere else the ship flies under world collision (see World collision (`design/doc/collision_and_camera.md`)).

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
- Enforcers: authored encounters along the spline (never in the first 10 seconds, last 150 m clear, one wave at a time, as in Enforcers and encounters (`design/doc/combat_and_enforcers.md`)). Every encounter must be beatable by blasting, by threading and by Warping away.
- Mouths: each end is a lit tunnel mouth in a district, easy to spot from the air and from the map. The ship is handed from world collision to the tube clamp at the mouth and back at the far end, with a short blend and no hitch (the hand-over is tested early in M4). A mouth is also a shortcut the player can find (Pillar 5), and some mouths are hidden.
- Exits: any Understreet exit can double as a delivery. An "underground diner" order ends with a tunnel-side hatch (see City structure, Destination types).
- Retry is instant: a fail restarts from the launch ramp in under 3 seconds (TUNE). There are no checkpoints inside a tunnel or the city.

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
| Enforcer saucer | 6 hits | 20 (Writer proposal) | 25 | Wave member, see Enforcers and encounters (`design/doc/combat_and_enforcers.md`) |
| Enforcer cruiser | 12 hits | 40 | 60 | Tractor-beam ship, see Enforcers and encounters (`design/doc/combat_and_enforcers.md`) |
- Civilian and cargo ships drive along their lane, mostly in the same direction as the player and slower than cruise, so the player overtakes. All traffic lane speeds doubled with the T-069 speed change. Some oncoming lanes appear in harder tunnels (TUNE).
- Debris and asteroids can be static or drifting across a lane.
- Avoid-only objects (large asteroids and star cruisers) are marked with yellow-and-black hazard chevrons and a flashing yellow beacon so they read at speed. This is part of the "avoid" language: yellow-and-black means "do not shoot". Red and white stripes belong to Enforcers only (Art Direction (`design/doc/art_direction.md`), Director decision T-111).
- Damage numbers are the Director's defaults (Debris 10, ship collision 20, large asteroid or cruiser 40). Toughness and the per-ship values in the table follow the plan's laser defaults.
- Destroyed objects do not block the lane for long: debris cleans up after 3 seconds.
- Destroying anything is free and pays scrap (see Scrap (`design/doc/combat_and_enforcers.md`)). Destroying anything never lowers the score, rating or review: round 7 removed the civilian penalty, the heat penalty and every kill-based deduction. A collision still costs hull and speed, and now costs style (see Style drive and Warp (`design/doc/flight_and_controls.md`)).
- Collision speed loss (Nate, T-069 playtest: "There's no real reason to use the laser right now... There needs to be a better risk/reward for going in gun's blazing"; TUNE, Director numbers): a collision now costs speed as well as hull. A ship collision (civilian, cargo, Enforcer) drops the ship to 50 percent of cruise speed, and debris to 75 percent. The ship then accelerates back as normal, and Extra Crispy ends. Asteroids and star cruisers: Writer proposal, same as a ship (50 percent). Clearing the lane with the laser is now the fast line.
