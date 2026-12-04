# Topic files

The Design Doc is split by topic (T-167). This file is the index: the pitch, the pillars and the decisions. Read only the topic file you need. Each file keeps the original section headings; cross-references name the file.

| File | What is in it |
| --- | --- |
| `design/doc/core_loop.md` | The core loop (order, fly, deliver, review, pay) and the player character (the courier, the ship, ship stats). |
| `design/doc/flight_and_controls.md` | Controls for gamepad and keyboard, the flight model, thrusters, barrel roll and parry, Style drive and the Warp, boost, Extra Crispy, Boost gates and Slice gates. |
| `design/doc/combat_and_enforcers.md` | Hull and fail states, laser, mega laser, scrap, Enforcers and encounters, free-roam heat, and the T-154 decisions on the T-150 questions. |
| `design/doc/city_structure.md` | The city (scale, layers, grid, districts, Plorzod's locations, destination types, par time, free roam, design rules), the Understreet tunnels, and traffic and obstacles. |
| `design/doc/collision_and_camera.md` | The camera (spring arm, look-ahead, alley rule) and world collision (graze, hit, head-on, cushion, airspace). |
| `design/doc/wayfinding_and_hud.md` | Wayfinding (beacon, route trail, minimap, city map) and the HUD. |
| `design/doc/meta_and_economy.md` | Rating and reviews, currency, the Garage, upgrades and cosmetics, payout and driver rating, screens and flow, save game, progression. |
| `design/doc/systems_overview.md` | The Systems intro and city note, the table of how each system carries over, retired v1 and v2 features, scope guardrails. |
| `design/doc/art_direction.md` | Art direction and the night-city look. |
| `design/doc/audio_direction.md` | Audio direction. |
| `design/doc/milestones.md` | M0 to M8, including the M2 rounds and the M3 vertical slice record. |

# Pitch

**Direction approved by Nate (T-155, 2026-11-30): Option B, the mega city.** Design Doc v3 replaces the one-tunnel-per-level racer with a night city to fly around, free roam in and deliver across. The full plan and the decisions list are in `design/proposals/mega_city.md` (status: approved). The v2 pitch ("Rainbow Road, but enclosed") is kept in git history. M3 stays on record as the milestone that proved the movement, the feel and the art direction (see Milestones (`design/doc/milestones.md`)). Items marked "Writer proposal" still need a Director check.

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
1. **Flight:** free flight (A). Walls scrape and bounce, and the camera keeps following the ship. *T-155: in the city the tunnel's soft wall becomes world collision (see World collision (`design/doc/collision_and_camera.md`)), and the tube clamp stays only inside the Understreet.*
2. **Late equals fail:** yes. The order fails and the player retries at once.
3. **Style ability button:** Y (F on keyboard). Round 7 (T-089) moved the Warp to X (F) and made Y the Parry (R), see Controls (`design/doc/flight_and_controls.md`).
4. **Comedic destruction:** civilians eject in escape pods; nobody visibly dies.
5. **Meta screens:** menu-based Profile, Garage and map, not a flyable hub. *T-155: the Route map becomes the city map (see Screens and flow (`design/doc/meta_and_economy.md`)), and the Garage and menus stay menu-based (Nate, 2026-11-30: Director recommendation).*

Other old open questions are closed: one order at a time, Cheddar stays as the currency, PC first (gamepad and keyboard/mouse), the courier is a fixed default (Pip Calzoni) with a customisable look, and upgrades are permanent purchases. Pizza condition came back in round 7 (T-089) as the in-universe face of the hull, and it drives half of the rating (see Rating and reviews (`design/doc/meta_and_economy.md`)).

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
