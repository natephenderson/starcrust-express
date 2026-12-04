# Wayfinding, Minimap and HUD

Part of the Design Doc (index: `design/design_doc.md`). Moved here unchanged from the single doc in T-167.

### Wayfinding, minimap and the city map

The tube told the player where to go. The city does it with light, signs, a route aid and maps. The aim: a first-time player finds the destination without opening the map, and an expert can ignore every aid. Decided by Nate on 2026-11-30: the minimap and the full map are both **in scope**, and the beacon and the route trail are **on by default**.
1. **Destination beacon (always on).** The drop ring is marked by a tall vertical light beam in the order's colour that stands above the skyline at night, plus a HUD marker with distance. When the target is hidden behind towers, a faint flat marker stays on the HUD.
2. **Route trail (on by default, Options toggle).** A short ribbon of light arrows on the recommended route (the shortest flyable route on the route graph), shown about 3 seconds ahead, never the whole path. It teaches avenues and gate lines. It is not the fastest line, so a player who finds a shortcut beats it.
3. **Minimap (in scope).** On the HUD: the nearby streets, the destination direction, the route, and nearby gates and Enforcers. An Options toggle can hide it. See HUD.
4. **City map (in scope).** A full map the player can open at any time (its own button, and from the Pause menu and the order board). It shows districts, open Plorzod's, the destination, the route and discovered shortcuts. It replaces the old Route map (see Screens and flow (`design/doc/meta_and_economy.md`)). **The city map never pauses the game (Nate, T-158, decided).** Opening it with its button in flight leaves traffic, Enforcers and the delivery timer running, so it is a translucent overlay the player can leave at once. The pause menu still freezes the game, and the map opened from the pause menu is frozen with it. At a Plorzod's the order board is not a flight state, so it is not live.
5. **The Guide's voice.** Auto-Plorzod gives short spoken turn calls as comedy ("Turn left at the Plorzod's. Then right at the other Plorzod's."). Subtitles only, and no pop-up text (T-154).
6. **Expert mode (later, not in the first slice).** No trail, no beacon, no minimap, only the address (district, tower name and a shape code on the sign) and a pay bonus. It rewards Pillar 5.

The city itself helps:
- **District colour.** Each district has its own neon colour and floodlight colour, so the skyline tells the player where they are.
- **Landmarks.** Each district has one unmistakable landmark (a tower, a giant rooftop Plorzod's sign, a crane).
- **Gate lines** run along the main avenues and show where the fast roads are.
- **Signs are legible in shape, not text.** The glyphs stay invented and unreadable (art rule), so the address on a destination is a **shape code** (colour plus symbol), not a word.
- **Risk:** at night, signs and the beacon compete with the Crust Bucket and the Enforcers for attention. The readability rules in Art Direction (`design/doc/art_direction.md`) apply and the M4 wayfinding test checks them.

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
- Heat bar (T-158, free roam): a thin techline bar above the laser coil bar, no text. See Free-roam heat (`design/doc/combat_and_enforcers.md`).
- Minimap (T-155, in scope): a small map on the HUD with the nearby streets, the destination direction, the route, and nearby gates and Enforcers. A toggle in Options hides it. The full city map opens with its own button and from the pause menu (see Screens and flow (`design/doc/meta_and_economy.md`)).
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
- Review card, stars, time left, pizza condition, "Scrap salvaged: N" and its sale value, two review lines, tags, Cheddar payout and driver rating change. Back (Backspace on keyboard) restarts at once. See Rating and reviews (`design/doc/meta_and_economy.md`).
