# Option B plan: the mega city (T-153, rewrite of the T-151 proposal)

**Status: APPROVED by Nate, 2026-11-30 (applied to the Design Doc, Story Bible and style guide in T-155).** Where the text below disagrees with the decisions list, the decisions list wins. The sections stay as written for the record, with notes where a decision overrides them.

## Decisions (Nate, 2026-11-30)

Nate: "Option B is a go. I think we will redesign tunnels from the ground up for the city instead of reusing the ones we have now. We can say that M3 was a milestone for the movement and feel and art direction of the game. Use your recommendations for the rest of the options." A minimap and a full map the player can open are in scope.

1. **Go.** Option B, the mega city, is approved, with the grey-box prototype (M4) first and a go/no-go before the big art spend (question 1).
2. **M3.** M3 is recorded as the milestone for the movement, the feel and the art direction (question 2). No separate "finish the tunnel slice" step. The roadmap is M4 grey-box city prototype, M5 city vertical slice, M6 content complete, M7 beta, M8 release.
3. **Tunnels.** The three existing tunnels are retired as levels. Underground tunnels (the Understreet) are redesigned from scratch for the city. The tunnel tech, the look and the flight model carry over (question 12). Section 3's "current tunnels as underground connectors" table is superseded.
4. **Name.** The city is Gorgonzola Prime. The districts are named from the junction names (question 3).
5. **Night look.** Glow on neon and lights only. Vehicles stay the readable shapes (question 4). The style guide has a night variant.
6. **Collision.** Grazes slide, hits bounce and cost speed and pizza, head-on is a heavy hit, and only hull 0 or the clock ends a run (question 5).
7. **Guidance.** A minimap and a full openable map are in scope. The beacon and route trail are on by default. An expert mode comes later (question 6).
8. **Economy (first slice).** Orders, fare, tip, rating and the Garage only (question 7).
9. **Garage and menus.** Stay menu-based (question 8).
10. **No pedestrians** (question 9).
11. **Size and speed.** A 5 km by 5 km core with a 1.5 km ceiling (TUNE), and missions of about 1 to 1.5 minutes (TUNE) (question 10).
12. **Free roam.** Respawn is free. The free-roam Enforcer chase is on by default (question 11).
13. **Keep.** The T-150 and T-154 mechanics (Dodge Momentum, Slice gates, the mega laser, the pop-up rules) stay and now apply in the city.

Where the result lives: Design Doc (Pitch, Pillars, Core Loop, Systems, City structure, Art Direction, Audio Direction, Milestones), Story Bible (Gorgonzola Prime, the districts, the Understreet, destination customers), and `art/style/style_guide.md` (night city variant).

Source: Nate's T-151 comment: "Instead of designing each run as a unique level, let's design a huge, futuristic mega city that's fun to fly around and free roam in, built from the ground up around the current movement style. Boost gates, traffic, vehicles driving down every main avenue and alley. Tunnels going underground and connecting districts. Each mission would still start at a Peppys location, but could end at all kinds of locations (apartments, corporate skyscrapers, slums, etc). The pizza delivery job could still be the central theme; the game would be about making a living as a pizza delivery guy in the city."

Look direction (Nate, T-152 redo): night time, neon signs, large floodlights, very tall futuristic buildings, flying ships and Enforcers in the air with the saucer, and futuristic cars on the ground level.

How to read the numbers: every number is TUNE. Every cost and size is a **Writer estimate** from the Design Doc and the M3 plan. It is not a quote. The Programmer and the Artist must size each line before the Director commits to a schedule (section 10).

The city is original. It is inspired by the general idea of sci-fi megacities and a future Tokyo (stacked districts, vertical signs, elevated roads), and it copies no film, game, map or brand. All names, signs and glyphs here are invented.

## 1. The shift in one paragraph

Today every level is its own hand-built tunnel with a fixed route. Option B replaces "pick a tunnel" with "pick an order". The player takes an order at a Peppy Plorzod's, launches into one big night city, and picks their own way to the customer: down the avenues, through alleys, over roofs, under districts through tunnels, through boost-gate lines. The timer, the rating, the laser, the Warp and the Enforcers all stay. What goes is the single fixed route. What arrives is route choice, a place to learn, and a free-roam sandbox. The job fantasy is "making a living as a pizza courier in this city".

## 2. Draft pitch and pillars (marked for Nate)

### Draft pitch (replaces the current Pitch text if approved)

Pip Calzoni delivers pizza for Peppy Plorzod's across Gorgonzola Prime, a neon-lit mega city that never switches off. Take an order at any Plorzod's, then fly the Crust Bucket your own way through avenues, alleys, skyways and underground tunnels to the customer before the timer runs out. Every delivery earns a 1 to 5 star customer review from the speed of the delivery and the condition of the pizza, and your driver rating sets your pay. Between orders, roam the city, hunt for faster lines and shortcuts, and make a living.

One-line hook (draft): "Any customer. Any route. Late is free, but not for you."

The name Gorgonzola Prime is a working name (the Gorgonzola Gap Interchange is already named in the Story Bible). Nate to approve or rename. The title "Starcrust Express" is unchanged.

### Pillars: which survive

| Current pillar | Fate | Draft wording for the city |
| --- | --- | --- |
| 1. Faster is better | **Survives, and gets stronger.** | The timer is always on screen and every second counts. In a free route, "faster" is also a question the player answers: the best line is something to find, not something authored. |
| 2. Any means necessary | **Survives, and gets stronger.** | Weave, blast, boost, or find a shortcut. Route choice is the new "weave or blast": the long safe avenue, the risky alley, the tunnel under the district. Neither is "the correct one". |
| 3. Style pays | **Survives unchanged.** | Near misses, perfect dodges and perfect parries charge the Warp. Alleys, gaps and tight corners give them a home. |
| 4. Lovably terrible | **Survives unchanged.** | Comedy in reviews, Enforcer chatter, customers and exploding cargo. Failing is funny and instant to retry. Nobody visibly dies. |
| 5. Know the city (new, lowest priority) | **New, draft.** | Knowing the city is the player's progression as much as the Garage: the shortcut, the tunnel mouth, the gate line, the Plorzod's with the quick launch. Replaces the old "Rainbow Road, but enclosed" idea of a level you learn lap by lap. |

Priority order stays: when two ideas conflict, the lower number wins. Pillar 5 is lowest because it is the only one that can be sacrificed to keep the other four.

What is lost: the tube as a visual identity ("Rainbow Road, but completely enclosed"), the transparent shell showing the galaxy, and one-level-one-delivery authoring. The Story Bible's "tunnel network of the Spiral" shrinks from a whole galaxy of routes to the city's underground. A galaxy of city-worlds could return later (out of scope).

## 3. The city

> Decision 3: the "current tunnels as underground connectors" table below is **superseded**. The Understreet tunnels are designed from scratch.

### Design principle: the movement draws the map

The city is built around the ship, not the other way round. The ship's numbers set the grid. Cruise is 110 m/s (11000 cm/s) and boost is 165 m/s. At cruise the ship covers 6.6 km in a minute. The first prototype task measures the ship's real minimum turn radius at cruise and at boost, with and without the sharp turn (LB / RB), and the avenue width, alley width and corner radius are drawn from those measured numbers. If an alley needs a perfect line to survive at cruise, the alley is too narrow.

### Scale (estimate, TUNE)

- A mission should still take about 1 to 1.5 minutes at cruise (the current target), so routes are about 6 to 10 km of flight, more if the player winds, less with gates, boost and tunnels.
- The flyable core is about 5 km by 5 km (25 square km) with a ceiling of about 1.5 km. Beyond it is a non-flyable skyline ring of impostor towers. That is **huge for the art** (see risks), so it is built from a modular kit and built district by district.
- The tunnels are the distance trick: a 3 to 4 km underground express crossing takes about 30 seconds at cruise. The existing tunnels are 7 to 10 km long; as connectors they are cut or looped to fit (the tunnel builder works on splines, so trimming is not a rebuild).

### Layers (what the player flies through)

| Layer | Height (TUNE) | What it is | Who is there |
| --- | --- | --- | --- |
| Underground (the Understreet) | below 0 | The tunnel network linking districts. Reuses the tube kit and the tube rules. | Cargo, civilians, Enforcer roadblocks |
| Street | 0 to 30 m | Avenues and alleys at ground level, kerbs, awnings, street signs | **Futuristic cars on the ground** in lanes, with their own street traffic |
| Low air | 30 to 150 m | Between the towers: the alleys' upper level, sky-bridges, balconies, billboards | Delivery drones, window-washer rigs, couriers |
| Skyways | 150 to 500 m | Elevated avenues, stacked air lanes between districts | **Flying ships**, tour pods, cargo, Enforcer patrols in saucers |
| Spire level | 500 m to 1.5 km | The very tall towers' upper floors, rooftops, floodlight crowns, corporate pads | Corporate shuttles, Enforcer precincts, floodlights |

The ground is a real layer: cars below, ships above, the player in between and free to use all of it.

### The grid: avenues and alleys

- **Main avenues:** 120 to 200 m wide, 3 to 5 lanes of traffic, long sight lines, boost-gate chains down the middle. These are the fast lines.
- **Cross streets and alleys:** 40 to 60 m wide (to be proved by the prototype), 1 to 2 lanes. Slower, denser, full of near misses, Slice gates and shortcuts.
- **Plazas and roundabouts:** open volumes where lines meet. A good place for an Enforcer roadblock or a gate cluster.
- **Sharp 60 to 90 degree corners** at junctions and at tower corners: the sharp-turn mechanic and the barrel roll as a sidestep finally have a job.
- **Shafts:** vertical gaps between mega-towers, for drops and climbs. Thrust up and down and no pitch limit already allow this.
- **Everything has a route:** there is no dead alley without something in it (a gate, a shortcut, a customer, a patrol). The M1 open zone felt "slow and empty" (Design Doc, Milestones). The city fixes that with density, so every alley carries traffic and an event.

### Districts (working names, all from the Story Bible junction names, so the city feels like part of the same world)

| District | Character | Layout and flying | Mission role |
| --- | --- | --- | --- |
| **Crust Junction** (start) | Peppy Plorzod's HQ district: mid-rise shops, wide avenues, big floodlights | Wide, forgiving, the best place to learn | Tutorial orders, short fares, the first Peppy's |
| **Mozzarella Merge** | The transit district: stacked skyways, merging air lanes, big interchanges | Long straights, high speed, many gate lines | Medium fares, speed training |
| **Anchovy Avenue** | The slums ("banned in four systems"): tight crooked alleys, laundry lines, stacked tenements | Narrow, dense, low and winding | Low tips, hard flying, the best shortcuts |
| **Stuffed Crust Roundabout** | A ring of apartment towers around a giant plaza and a ring road | Round avenues, balcony drop-offs | Apartment orders, mid fares |
| **Pineapple Fork** | The disputed district: two halves of a market and a canal of air, with two competing sets of signs | Mixed, with forks and false turns | Comedy hub, market orders |
| **Gorgonzola Heights** | The corporate spires: the tallest towers, floodlight crowns, glass and neon, security airspace | Big climbs, shafts, strict Enforcers | High fares, hard orders, corporate skyscraper orders |
| **Gorgonzola Gap Interchange** | The central interchange: a giant vertical hub where the underground meets the skyways | Deep shafts, the busiest traffic, jams | The most lucrative orders, late-game |
| **The Understreet** | The underground tunnel network | Tube rules (see section 6) | Connectors and shortcuts |

Locked districts (Writer proposal, not required for the first slice): the city opens as the player ranks up. A locked district is "restricted airspace" with heavy Enforcers rather than a hard wall.

### The current tunnels as underground connectors

| Today | In the city |
| --- | --- |
| Cheddar Reach Run | The Understreet express from Crust Junction out to the rim. Keeps the open-sky look where it runs along the city edge (the transparent shell shows the galaxy). |
| Sauce Nebula Bypass | The express from Mozzarella Merge to the docks. Keeps its sauce-nebula outside view as a rim run. |
| Pepperoni Rings Loop | A loop under Stuffed Crust Roundabout. A hard connector with Slice gates, which suits its brief. |

Each one is a named, authored route with its gates, traffic and Enforcer encounters intact, entered through a lit tunnel mouth in a district. This is the main reuse of M3 content.

### Peppy's locations (mission starts)

- A Plorzod's is in every district (the Story Bible says every junction has one, and they are all identical). Each is a **launch ramp** the player starts from. The pizza box is already loaded and there is no pickup leg, same as today.
- Early on only Crust Junction's Plorzod's is open. Others are discovered by flying past them (each one found becomes an order board and a respawn and repair point). Writer proposal.
- Each Plorzod's is also the player's **order board**: a menu with 3 orders at that location (see section 4).
- Plorzod's rooftop signs are the biggest, most obvious neon in each district, so they double as landmarks (wayfinding, section 7).

### Destination types (varied ends)

| Type | Where | How the drop works | Flying flavour |
| --- | --- | --- | --- |
| Apartment | Stuffed Crust Roundabout, Pineapple Fork | A balcony or window drop ring | Tall repeated facades, many balconies that look alike, so the number on the sign matters |
| Corporate skyscraper | Gorgonzola Heights | A rooftop pad or an executive window | Big climbs, floodlit crowns, security Enforcers |
| Slum | Anchovy Avenue | A stoop, a laundry-line balcony, a hatch | Tight alleys, a drop ring in an alley |
| Market and street stall | Pineapple Fork | A stall hatch at street level | Crowded, low and slow, a lot of destructible clutter |
| Rooftop club or restaurant | Mozzarella Merge, Heights | A rooftop terrace | Loud neon, skyway approach |
| Dock and warehouse | The rim | A loading bay | Long industrial straights, cargo traffic |
| Underground diner | The Understreet | A tunnel-side hatch | Tube flying, then a short street exit |
| Rival (Orbital Oven Co.) office | Heights | A high window, the customer is a rival's employee | A comic order with extra Enforcers |

Each type has its own approach and its own review flavour (customer types come from the Story Bible and get a pass in the Script, section 11).

The drop itself stays arcade: pass through a **drop ring** at the destination (a window, balcony, hatch or pad), at any speed, from the approach the ring faces. Pillar 1 says there is no reason to slow down.

## 4. The mission loop and free roam

### Mission loop (one order at a time, as today)

1. **Order.** At a Plorzod's, the order board offers 3 orders (destination type, district, fare, par, and star-goal hints). The player picks one. The first orders are authored; later ones are drawn from a pool of start-and-destination pairs with a fare from the distance and the difficulty (Writer proposal).
2. **Launch.** The ship starts on the ramp, the timer starts at launch. The route is the player's.
3. **Route.** The player flies. The Guide (section 7) shows the destination. Traffic, gate lines, Enforcers and shortcuts shape the route. The timer, pizza condition, boost, laser coil, mega meter and style meter work as now.
4. **Delivery.** Fly through the drop ring. A short drop-in camera beat and the pizza goes to the customer.
5. **Review and pay.** The same review card: star rating from time left and pizza condition, two review lines, fare, tip, scrap sold. The driver rating (average of the last 20) sets the pay multiplier, as in the Design Doc.
6. **Back to the city.** After the card the player is back at the Plorzod's they started at, or at the destination's nearest open Plorzod's (to be decided). They can take the next order, roam, or open Garage, Profile and the order board.

Fail states stay: **out of time** and **wrecked** (hull 0) end the mission with a funny review and an instant retry (Back / Backspace restarts at the launch ramp). Nothing about instant retry changes.

**Par time.** Today par is the time to fly the main line at cruise. In a free route, par is computed from the **shortest flyable route** between the launch and the drop ring on the route graph (the tool that places roads and gates), plus a margin (TUNE). Shortcuts and boost beat par, which is Pillar 1. The star thresholds scale from par as they do now.

**"Making a living."** The central theme. The first slice delivers it as: orders, fares, rank, Garage upgrades and cosmetics, driver rating. Possible later layers, **not committed** and listed for Nate: a daily or weekly bill (rent, ship repairs, a Plorzod's uniform fee), a "shift" of 5 orders with a bonus, a district reputation. These are scope and need Nate's call (open question 7).

### Free roam

Free roam is the mode with no order and no timer, entered from the title, from the Route map (now the city map), or after a delivery. It is also where players learn the city.

- **No fail state.** Hull damage still shows on the pizza condition bar (it is a delivery game), but there is no timer and no review. If the ship is wrecked, it respawns at the nearest open Plorzod's with no loss (stricter rules are a choice for Nate).
- **Gate lines.** Boost-gate chains down every main avenue, and branches through alleys. A line is a "fast way" to learn. A line can be run as a **time trial** (ghost and best time, TUNE).
- **Style spots.** Tight alleys and gaps tagged on the map where near misses and perfect dodges are likely.
- **Shortcut hunting.** Hidden tunnel mouths, half-built walkways, a gap between two towers. Finding one is its own reward (a line on the map, a scrap cache).
- **Scrap.** Destroyed clutter drops scrap, scrap sells in the Garage, as now. Salvage yards are scrap-rich areas.
- **Enforcers.** Patrol packs roam their precinct districts, and a few fixed encounters (roadblocks, stakeouts, stations) stay. In free roam the player can choose to avoid them or fight for scrap (Pillar 2).
- **Discovery.** Every Plorzod's and shortcut found goes on the map.

Free roam is the cheapest way to make the city "fun to fly around" before the mission layer is done, so it comes first in the roadmap (section 9).

## 5. How each current system carries over

| System | Carries over? | Change needed (estimate of size in section 10) |
| --- | --- | --- |
| **Flight model** (auto-cruise, weighty turn, sharp turn, barrel roll, thrust, boost, brake, level out, Extra Crispy) | Yes, unchanged | None to the model. The prototype checks that the turn rate fits the corner radii. The grid is drawn from the ship, not the reverse. Camera and collision change (below). |
| **Tube clamp** ("the ship cannot leave the tube") | **Becomes world collision** | The big change. See section 6. The clamp stays only inside the Understreet tunnels. |
| **Camera** | Mostly | A chase camera that was tuned for a tube needs a collision-aware spring arm, look-ahead into corners and an alley rule. The most iteration of any new item. Barrel-roll camera and up-vector following stay. |
| **Traffic** | Yes, with a new source | Today, traffic follows lane splines through a tunnel and spawns and despawns in a window (live bound 80, T-143). In the city it follows a **road graph** with lanes per avenue and alley (cars on the ground, ships in the air). Density is local around the player. |
| **Air lanes** | New | Skyways with their own flows: tour pods, cargo ships, patrols. Needs a 3D lane network, not only road lanes. |
| **Enforcers and encounters** | Changes | Encounters today trigger at points along one spline and the wave holds station ahead. In a free route, a wave must form **ahead of the player's heading** from a nearby precinct tower. The four entry styles (stakeout, police station, roadblock, on-ramp) map well to city set pieces. Beams, parry, lockdown, mash boost and scrap all stay as they are. |
| **Boost gates and Slice gates** | Yes | They become **gate lines** placed on a graph (avenue lines, alley branches, skyway ribbons). A gate collected during a mission is used up and re-arms after a time (TUNE, about 30 s) so a line can be run repeatedly. Slice gates are placed where banking matters (sky-bridge gaps, narrow alleys). |
| **Laser** | Yes | Unchanged. More targets in the street: signs, stalls, awnings, cargo, drones. Buildings are never destructible (a laser that cuts the city is a physics problem and a safety one). |
| **Mega laser** | Yes | Unchanged rules (2.5 s beam, scrap as normal). The beam stops at buildings, vaporises traffic and clutter, and opens a lane through a jam. Mega kills in a city are still non-lethal comedy (escape pods). |
| **Scrap, Garage, Cheddar, upgrades, cosmetics** | Yes | Unchanged. The Garage stays a menu (T-046 decision 5). Opened at a Plorzod's or from the pause menu. |
| **Style meter, Warp, Perfect Dodge, Near miss, Dodge Momentum** | Yes, with one fix | The Warp today is a jump of about 800 m ahead along the tunnel curve. In the city it jumps forward along the ship's heading to the **last clear point within 800 m** (a ray test), and the ship is invulnerable during the jump. It cannot land in a wall. |
| **Rating, pay, driver rating, reviews** | Yes | Time uses the new par (section 4). Review lines add the destination type. |
| **Pizza condition, hull** | Yes | Collisions feed it as now (section 6). |
| **HUD** | Mostly | Progress bar (distance to the exit) becomes a **destination marker and distance**, plus a minimap or radar (section 7). Gate markers and Enforcer arrows stay. Pop-up rules from T-154 stay: no new text pop-ups. |
| **Menus** | Mostly | The Route map becomes the **city map** with the order board. Title, Garage, Profile, Options, pause stay. Save adds: open Plorzod's, found shortcuts, the last Plorzod's visited. |
| **Save game** | Yes | Small additions (above). |
| **Autopilot (CbAuto) and tests** | Changes | Today it flies a spline. Now it needs to fly a **route on the graph** (a path planner). A big test-tooling item (risk 11). |
| **Audio** | Extends | A district layer on the flight music and street, sky and tunnel ambience. Music is Nate's approval. |

### What does not carry over

- Authored one-off level briefs and star calibration per tunnel (replaced by par from the route graph and a mission pool).
- The progress bar's meaning, the tube shell, and the tunnel's single vanishing point (the reason the tunnels were readable).
- The assumption that the player is always facing "forward along the level". Enforcers, the Warp, encounters and the camera all used it.

## 6. The tube clamp becomes world collision

**Today.** The ship cannot leave the tube. The wall is soft: the ship scrapes and bounces (T-046 decision 1), and a ship collision costs speed and hull (Design Doc, Traffic and obstacles).

**City.** Buildings, the ground, bridges and signs are real obstacles. The ship collides with them. This is the biggest design risk in this plan, because an unforgiving wall at 110 to 165 m/s would break the "lovably terrible, instant to retry" loop. The rules below are a design for the prototype to prove. All numbers are TUNE.

1. **Sweep, don't teleport.** The ship's collision shape is swept along its movement each frame (continuous collision), so it cannot tunnel through a thin wall at boost speed. The collision shape is a sphere or capsule a little smaller than the visible ship (a generous hitbox, as the 30 percent smaller roll hitbox already is).
2. **Three outcomes, by angle (graze, hit, head-on).**
   - *Graze* (a shallow angle to the surface, under about 30 degrees): the ship **slides along the wall**, loses a little speed (about 10 to 15 percent), throws sparks and a scrape sound, and takes a small continuous pizza-condition cost. This keeps corners from being a stop sign.
   - *Hit* (about 30 to 70 degrees): a bounce, a collision speed loss and a hull and pizza cost in line with a ship collision today.
   - *Head-on* (steeper than about 70 degrees at speed): a hard bounce, the biggest speed loss, a large pizza cost and a camera shake. It does not end the run by itself. Only hull at 0 or the clock ends it, as today.
3. **No sticking.** A ship stuck against a surface for more than about 1 second is pushed out along the surface normal. Corners and the ground never become traps.
4. **A soft cushion.** A thin repulsion band (about 3 to 5 m) near walls turns a small touch into a graze and nudges the ship parallel to the wall. This is the "assist" that replaces the tube's forgiveness. It can be reduced or switched off in Options (an expert option).
5. **Simple collision geometry.** Buildings use box and convex hulls, not per-polygon meshes. Fast and predictable, and a graze slides smoothly along a flat face. Detail (balconies, signs) is visual-only unless it is a hazard.
6. **Edges of the world.** A soft **ceiling and a soft boundary** in the form of "restricted airspace": the Enforcers respond, and past a limit a push-back force turns the ship around. There is no fall (no gravity), so a "ground" is just another wall to graze.
7. **The tunnels keep the tube clamp.** The Understreet connectors use today's tube rules unchanged. A tunnel mouth hands the ship from world collision to the tube clamp and back. This is the cleanest reuse of the old system and a way to test the hand-over early.
8. **Props and traffic.** Ships and cars collide as now (a collision costs speed and hull, comic destruction, escape pods). Soft street clutter (stalls, awnings, signs, banners) breaks with the laser or by flying through it, for a small cost and a scrap drop.
9. **The Warp** uses a ray test so it never ends inside a wall (section 5).
10. **A fairness rule.** A graze never costs more than about one star of pizza condition in total over a long wall slide (TUNE).

**Considered and rejected.** An invisible **ghost corridor** (the old "ghost tunnel" idea from the T-151 proposal) kept every tube rule but removes route choice, which is the point of Option B. True **hard** walls with an instant fail would make alleys punishing. The rules above are between them. The prototype decides whether "hit" and "head-on" cost enough.

## 7. Wayfinding: finding the customer with no tube to follow

The tube told the player where to go. The city must do it with light, signs, a route aid and a map. The aim is that a first-time player can find the destination without reading a map, and an expert can ignore all aids.

**Layers of guidance (all optional but the first):**
1. **The destination beacon (always on).** The drop ring is marked by a tall vertical light beam in the order's colour that stands above the skyline at night, plus a HUD marker with distance. This is the "pizza on the roof" signal. It is visible from far, even through towers (a faint, flat marker on the HUD when occluded).
2. **The route trail (on by default, Options toggle).** A short ribbon of light arrows on the **recommended route** (the shortest flyable route on the route graph), shown 3 seconds ahead, never the entire path. It teaches avenues and gate lines. It is not the fastest line, so a player who finds a shortcut beats it.
3. **The Guide's voice.** Auto-Plorzod gives short spoken turn calls as comedy ("Turn left at the Plorzod's. Then right at the other Plorzod's.", already a Story Bible gag). Subtitles only, and no pop-up text (T-154).
4. **The full city map (in scope, Nate 2026-11-30).** The player can open it at any time (its own button, and from Pause and the order board). It shows districts, open Plorzod's, the destination, the route and discovered shortcuts.
5. **A minimap (in scope, Nate 2026-11-30)** on the HUD: the nearby streets, the destination direction, the route, and nearby gates and Enforcers.
6. **Expert mode (optional, later).** No trail, no beacon, only the address (district, tower name, and a number on the sign) and a pay bonus. This rewards Pillar 5.

**The city itself helps:**
- **District colour.** Each district has its own neon colour and floodlight colour (cyan, magenta, amber, and so on), so the skyline tells the player where they are.
- **Landmarks.** Each district has one unmistakable landmark (a tower, a giant rooftop Plorzod's sign, a crane). The player navigates by them.
- **Gate lines** run along the main avenues and show where the fast roads are.
- **Signs are legible in shape, not text.** The glyphs stay invented and unreadable (art rule), so the number or glyph on a destination is a **shape code** (colour plus symbol), not a word.

**Risk.** At night with neon everywhere, signs and the beacon fight with the Crust Bucket and the Enforcers for attention. The art rule "vehicles are the most readable thing in the frame" has to be re-checked (section 8, risk 5).

## 8. Honest tech risks

Ranked by how much they could hurt. "Prototype" means the grey-box city (milestone M4).

1. **Collision feel.** The make-or-break item. Free flight at 110 to 165 m/s next to walls can feel great or like a punishment. We have no data on turn radius against corners. Mitigation: the prototype's first goal; the rules in section 6 are a starting point; fail early (see the go/no-go list in section 9).
2. **Camera in tight places.** A chase camera on a spring arm clips or snaps in alleys and against tower corners. The tube had no equivalent. Mitigation: a corridor-aware camera, an alley minimum width, an expert-quality test route in the prototype. It may need a shorter arm in alleys and a different FOV.
3. **Frame rate and the look at night.** T-143 took the game to about 2.8 ms a frame in the tunnels, with Lumen, ray tracing and distance fields off. A mega city has far more visible geometry and many more lights than a tube with a vanishing point. Neon, floodlights and a night sky invite exactly the dynamic lights and bloom that we turned off. Mitigation: grey-box measurement first; emissive materials, baked or fake light cones (a floodlight is a cone mesh and a shaft), a small count of real shadow-casting lights, instancing, HLOD, impostor towers and a strict budget on the lowest preset. This is the biggest cost unknown.
4. **World size and streaming.** At 165 m/s the player crosses 1 km in about 6 s, so levels must stream in ahead by 2 to 3 km, with no hitch. Unreal's World Partition and streaming can do it, but hitches show up as a frame spike at speed, the worst case for feel. Needs a streaming test at boost speed in the prototype.
5. **Readability at night.** Neon fights the vehicles. The Art Direction says muted environment and loud vehicles, and the style guide forbids glow and bloom. Nate's night-and-neon direction **conflicts with both**. Needs a revised look (T-152 redo) and a rule that keeps ships and Enforcers readable (outlines, light rims, a darker non-neon street). Nate approves the look.
6. **Wayfinding.** Section 7 is a design, not a proven one. A player lost in a city at speed is a bad first hour. Mitigation: the beacon and the trail are on by default, and the prototype tests them with a fresh player.
7. **Traffic and AI scale.** "Vehicles on every avenue and alley" is hundreds of agents over a big area. Today's system is spline lanes and a window with a live bound of 80 (raised in T-143 from 40). A city needs a road graph with junction logic, local density, pooling, and air lanes in 3D. Cars at junctions may need simple rules (stop, yield) and not full AI. Mitigation: a hard live bound and a density budget per layer, tuned in the prototype.
8. **Enforcer encounters rework.** Waves now spawn at points along a spline and hold station ahead. A free route needs them to form ahead of the heading from a precinct tower, handle the player turning around, and give up. A real gameplay change, not a re-skin.
9. **Content volume.** A flyable 25 square km core plus skyline is far beyond three tunnels. Even modular, it needs a large kit, a sign atlas and a way to place thousands of pieces (a procedural layer, such as the engine's procedural placement, plus hand dressing at landmarks). Mitigation: build in districts, one at a time; accept that early districts have low variety.
10. **Free-route exploits.** Flying a straight line over the rooftops could skip the whole city. Mitigation: a ceiling with Enforcer response, drop rings that face a street approach, par computed from the shortest flyable route, and the mega laser stopping at buildings. The star thresholds and fares will need balancing without a fixed route.
11. **Autopilot and tests.** CbAuto flies a spline, and the star calibration and smoke runs use it. In a free route it needs a path planner and collision awareness. QA tooling is a sizeable and easy-to-forget cost.
12. **Authoring tools.** We need an editor workflow to lay out roads, lanes, gate lines, drop rings, Enforcer zones and mission pairs. Spline tools exist for tunnels; a graph tool does not.
13. **Empty-city risk.** The M1 open zone felt "slow and empty". A big city with no events will feel the same. Mitigation: density (traffic, gate lines, patrols, destructible clutter), and a free-roam activity layer (time trials, caches, shortcuts) from the start.
14. **Scope and team size.** One Programmer and one Artist (and the Concept Artist). This plan needs a lot of both. The prototype tests whether a vertical slice is reachable before the full plan is committed.
15. **Tone.** Crashes near towers and comedic destruction in a dense city must still read as harmless (escape pods, confetti, no visible deaths). Pedestrians are not shown (a rule to confirm, open question 9).

## 9. Milestone roadmap

> Decision 2: M3 is recorded as done (the movement, feel and art-direction milestone), so options (a) to (c) below are moot. The roadmap applied in the Design Doc is M4 to M8 as in the table (the M3 row is dropped).

### What happens to M3 (Director and Nate to decide)

M3 is the three-tunnel vertical slice due 2027-02-28 (proposed). Under Option B, most of what M3 builds **stays**: the flight model, the menus, the Garage, save, payout, rating, HUD, Enforcers, gates, scrap, the mega laser, the ink-line look and the three tunnels as the underground connectors.

Options:
- **(a) Finish M3 as the tunnel slice (recommended).** Finish the meta layer (save, payout, Garage, menus, review flow) and the three tunnels in their current form, ship them as a playable tunnel slice and a Nate playtest, and **freeze** tunnel-only polish. Skip or defer the work that does not carry into the city: the outside views for tunnel 3 and any tunnel-specific set-piece art, the Gorgonzola Gap Interchange level. The tunnel slice becomes the proof that the core loop and meta game work, and a fallback if the city fails the prototype. Cost: some of the remaining M3 effort goes into content that is reused only as connectors.
- **(b) Close M3 now as "tunnel slice, as built".** Close what exists and start the city immediately. Cost: the meta systems (menus, save, Garage, payout) are not finished or tested as a slice, and they are needed in the city anyway, so they would be built twice or late.
- **(c) Pause M3 and do the prototype first.** Quickest information, but leaves the project with no shippable slice for a while.

**Recommendation: (a), with the grey-box prototype (M4) started in parallel as soon as the Programmer is free of T-149.** A one-month overlap risks the Programmer's time, so the Director should decide whether the prototype waits for the M3 exit test or runs at the same time.

### Roadmap (milestones renumbered if approved; sizes are estimates for the Programmer and Artist)

| Milestone | Goal | Contents | Exit test (go/no-go) |
| --- | --- | --- | --- |
| **M3 Tunnel slice (close out)** | A playable tunnel game from title to review, save and Garage | The current M3 tracks, minus tunnel-only extras (see above) | The existing M3 exit test |
| **M4 Grey-box city prototype** | Prove flight, collision, camera and frame rate in streets | A 1 km by 1 km grey-box block: 3 avenues, a grid of alleys, 2 mega-towers with a shaft, a rooftop, one plaza, one tunnel mouth into a reused tunnel, placeholder ground cars and air ships, one Plorzod's ramp and 3 test destinations. **No art, no new menus.** World collision per section 6, a collision-aware camera, a destination beacon and trail, a frame-time overlay, a streaming test across a bigger empty box | See the list below |
| **M5 City vertical slice** | Two districts and a loop, with a first art pass | Crust Junction and one hard district (Anchovy Avenue or Gorgonzola Heights), one Understreet connector from the existing tunnels, 6 to 8 authored orders across 3 destination types, order board and city map, the road graph with traffic, air lanes, gate lines, Enforcer precinct and patrol, the city kit first pass (night look), free roam with time trials, a save of discovered Plorzod's, placeholder audio | A new player takes 5 orders, finds a shortcut, buys an upgrade and the save loads back |
| **M6 Content complete** | The whole city and the order pool | All districts, the full kit, more destination types, the order pool and fare table, rank unlocks, the full script (destination reviews and Enforcer barks), real music and SFX | Every district and destination type reachable and balanced |
| **M7 Beta and polish** | Balance, accessibility, performance, bugs | Star and fare balance, minimap and Options for guidance, performance on all presets | Release candidate |
| **M8 Release** | Shipping | | |

The old M4 to M6 outline (about 8 tunnels, all upgrades and cosmetics, polish, release) shifts to M6 to M8.

### M4 go/no-go (all measurable, proposed)

1. **Flight feel.** A fresh player and Nate can take 90 degree corners at cruise on avenues and alleys of the proposed widths without the sharp turn being required for every corner. The measured minimum turn radius is written down and the grid widths follow from it.
2. **Collision feel.** In 10 minutes of play, grazes are slides, not stops. Nobody calls the walls unfair. The "stuck" case never occurs.
3. **Camera.** No clipping through a wall in the test alley, and no snap in more than a few cases per 10 minutes.
4. **Frame rate.** Holds the 60 fps cap on the Medium preset with comfortable headroom (a target: at least 30 percent of the frame budget free), and the 144 Hz preset is measured and reported. A streaming test at boost speed shows no frame spike over a set limit.
5. **Wayfinding.** A fresh player finds three destinations in a row, using the beacon and trail, without opening the map.
6. **Traffic.** A dense street runs inside the traffic budget without a drop in frame rate.

If 1, 2 or 4 fails, we do not build M5. The fallback is the tunnel slice (M3) plus Option A from the T-151 proposal (one city route as a special level), and Nate decides.

## 10. Cost estimates (marked as estimates, for the Programmer and Artist to size)

These are the Writer's relative sizes: S is a few tasks, M about one milestone-sized chunk of M2 tasks, L is several, XL is more than the whole M3 art pass. They exist so the Director can ask for real numbers. **None of these has been sized by the people who will do the work.**

| Item | Who | Writer estimate | Notes |
| --- | --- | --- | --- |
| Grey-box city prototype (M4) | Programmer, with a few boxes from the Artist | M | The cheapest way to find out. About 8 to 12 M2-size tasks. |
| World collision and tube hand-over | Programmer | M | Section 6. Most of it is tuning. |
| Camera for alleys and corners | Programmer | M | Needs the most iteration. |
| Road graph, lanes, traffic and air lanes | Programmer | L | Replaces spline traffic in the open city. |
| Enforcer precinct and patrol rework | Programmer | M | Section 5. |
| Route graph tool, par, mission and order system | Programmer | L | Includes order board and drop rings. |
| Autopilot path planning and tests | Programmer, QA | M to L | Easy to forget. |
| Wayfinding (beacon, trail, minimap, openable full map) | Programmer, Artist (HUD) | M | The minimap and full map are in scope (Nate). |
| Streaming and performance work for the city | Programmer | L | Unknown until M4. |
| City kit: facades, towers, roofs, bridges, signs, floodlights, neon | Artist, Concept Artist | XL | The biggest line. Modular, flat painted, instanced. Concept first, Nate approves each key location. |
| Night look and lighting plan | Concept Artist, Artist | M | Needs a revised style guide (section 11). |
| Vehicles: ground cars and air ships, kit-bashed from the traffic we have | Artist | M | Existing traffic models work; new ones are optional. |
| Destination set pieces (drop rings, balconies, hatches) | Artist | M | |
| Script and UI text | Writer | M | District and customer reviews, Enforcer barks, order board text. |
| Audio: ambience, district layers | Composer | M | Nate approves the music. |

Time cannot be responsibly estimated by the Writer. The honest statement is that M4 is a small, bounded risk and M5 onward is a large commitment, so the plan puts the decision point at M4's exit.

## 11. What changes in the docs if Nate approves

- **Design Doc:** Pitch, Pillars, Core Loop, Levels (replaced by City structure), Systems (collision, traffic, Enforcers, Warp, HUD, Route map), Art Direction, Audio Direction, Milestones.
- **Story Bible:** Gorgonzola Prime as the city-world, the districts, how the warp tunnels become the Understreet, the shrink of the "galaxy tunnel network", destination customer types, Orbital Oven Co. as a district presence.
- **Script:** UI text for the order board, city map, free roam, destination types; new review pools by destination; Enforcer barks for patrols. No new pop-up text (T-154).
- **Art style guide:** the guide says muted sun-faded palette, no glow, no bloom and no gradients, with vehicles as the loudest things. A night city with neon signs and floodlights conflicts with these. The guide needs a night variant (Nate to approve): neon limited to signs and lights, a dark low-saturation street, vehicles with outlines and rim light as the readable shapes, no real bloom unless Nate allows it.

## 12. Open questions for Nate (all resolved, see Decisions at the top)

1. **Go.** Is Option B approved as a direction, with the grey-box prototype (M4) as the first step and a go/no-go before the big art spend?
2. **M3.** Finish it as a tunnel slice (recommended), close it now as built, or pause it for the prototype? And does the prototype start in parallel?
3. **The city's name and place in the story.** Is "Gorgonzola Prime" a city-world the tunnels lead into, and are the districts named from the junction names (Crust Junction, Mozzarella Merge, Anchovy Avenue and so on) OK?
4. **Night look.** Night with neon, floodlights and glow conflicts with the muted, no-glow style guide. Are glow and bloom allowed for neon and lights, with the vehicles still the readable shapes?
5. **Collision.** How hard should walls be? Default: grazes slide, hits bounce and cost speed and pizza, head-on is a heavy hit, and nothing ends a run except hull 0 or the clock.
6. **Guidance.** Decided (Nate, 2026-11-30): a minimap on the HUD and a full map the player can open are both in scope. The beacon and route trail are on by default. Still open: an expert mode with a bonus later.
7. **Making a living.** How far should the economy go? Default for the first slice: orders, fare, tip, rating and the Garage only. Candidates later: rent or bills, a shift of 5 orders, district reputation.
8. **Garage and menus.** Keep them menu-based (as decided in T-046), or make the Plorzod's a place the player can enter?
9. **Pedestrians.** Show none (recommended; keeps "nobody visibly dies"), or show distant tiny crowds on balconies and streets?
10. **Size and speed.** Is a 5 km by 5 km core with a 1.5 km ceiling the right order of size? Should the city's missions stay at 1 to 1.5 minutes?
11. **Free roam.** Should wrecked ships respawn free (default), or cost a small fee? Should free roam have the timer-free Enforcer chase at all?
12. **Tunnel reuse.** Are the three existing tunnels the right connectors, trimmed to 3 to 4 km, or should they stay at full length as the "long express" routes?
