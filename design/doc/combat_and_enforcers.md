# Combat, Enforcers and Heat

Part of the Design Doc (index: `design/design_doc.md`). Moved here unchanged from the single doc in T-167.

### Hull and fail states

- Hull starts at 100 each level and does not regenerate inside the level. The Hull upgrade raises it.
- Pizza condition (round 7, Nate, T-069 build 6 playtest: "the pizzas get messed up if your ship is taking a beating"): the hull bar is the pizza's condition in the HUD and on the review card. PizzaCondition = 1 minus (hull damage taken this run divided by max hull), clamped to 0..1. A higher Hull upgrade makes the same hit a smaller share of the pizza.
- Damage: see Traffic and obstacles (`design/doc/city_structure.md`). In the Understreet a hard wall hit costs 5 (Writer proposal, TUNE). In the city the wall rules are graze, hit and head-on (see World collision (`design/doc/collision_and_camera.md`)). Enforcer shots cost hull too, 5 per hit (TUNE), and a tractor lockdown drains hull over time (see Enforcers and encounters).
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
- Input: see Controls (`design/doc/flight_and_controls.md`) (recommended D-pad up on the gamepad, G or middle mouse on keyboard and mouse, alternatives in the open questions). A tap fires it, and it needs a full meter. It runs to the end and cannot be cancelled.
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
- A note on the brief: the older wording called these "red-and-white can't-shoot objects". Since T-111 the can't-shoot hazards are yellow-and-black, and red-and-white stripes are Enforcers only (Art Direction (`design/doc/art_direction.md`)). The rule is the same with the new colours.
- Boost gates, scrap chunks and the exit drop ring are not destroyed (gates cannot be shot, and the ring is the delivery).
- Level rule that stays: every stretch still leaves at least one lane clear of avoid-only objects (Level design rules). The mega is never required, and a hazard wall can always be weaved.

Enforcers, lockdown, heat and scoring (decisions, TUNE):
- Enforcers: saucers and cruisers die to the beam at once, drop their normal scrap and count as destroyed for the wave. A cruiser that dies while charging a tractor beam cancels the charge, as with the regular laser. A wave that is wiped out ends early, as today. The beam does not change the triggers: waves still start on the spline, and the speed-bonus saucer rule is unchanged.
- Tractor lockdown: the mega cannot be fired during a lockdown (all inputs are disabled, as for the regular laser). A lockdown that starts during the beam (a cruiser outside the beam connects) ends the beam on the spot, and the charge is not refunded. Open question: should a banked mega also break a lockdown, like the Warp? Default no, so that mashing, the parry and the Warp stay the answers.
- Parry: unchanged and still available during the beam. A perfect parry that kills a cruiser pays its scrap as usual and does not charge the mega.
- Heat (the laser coil): the beam adds no heat and is not blocked by "Overheated". The regular laser is off during the beam, so the coil cools as normal for 2.5 s. It does not reset the coil: the mega is a coil break, not a coil reset.
- Scoring: nothing changes. The score is still time left plus pizza condition (see Rating and reviews (`design/doc/meta_and_economy.md`)), with no kill, style or mega term. The mega helps the score only through the run it makes: a clear lane with no collisions keeps the pizza clean and the speed up. Vaporised objects pay their normal scrap. The boost refill from kills (see Laser) does not apply to mega kills (TUNE), so the mega cannot refill the whole boost meter. No style is earned or lost, and firing it does not break the style chain. Open question: any direct mega reward.
- Perfect Dodge and near misses: objects destroyed by the beam do not count as dodged and give no style. Perfect Dodges still work against anything outside the beam.

Feedback: a thick, bright beam in the laser colour with a white core, a cartoon pop on everything it hits (confetti and a flash, no gore), a camera push (FOV +5 degrees for the duration, TUNE, with the reduce option), a deep hum, a bigger scrap burst, and the HUD meter draining over the duration (see HUD (`design/doc/wayfinding_and_hud.md`)). The art rule holds: saturated glow is for gameplay signals, and the beam is one.

Level design (Writer proposal): the mega is a power fantasy, so give it targets. Keep a dense stretch of destructible clutter about every 25 to 30 percent of a tunnel, and put at least one hazard wall in Sauce Nebula Bypass and Pepperoni Rings Loop where a beam opens a shortcut. Cheddar Reach Run needs no change.

### Scrap

Round 7, Nate (T-069 build 6 playtest): "destroying things drops scraps that can be sold for more money to upgrade your ship." Shooting is rewarded. All numbers are TUNE and exposed as tunables.
- Drops: every destroyed ship or Enforcer drops scrap. Civilian ship 5, cargo ship 15 (its cargo cloud stays), Enforcer saucer 25, Enforcer cruiser 60, medium asteroid and debris 1 each. Large asteroids and star cruisers cannot be destroyed and drop nothing.
- Pickup: scrap pops out as glowing chunks. They fly to the ship once it is within ScrapMagnetRadiusCm = 2500 cm. Chunks that fall more than ScrapMissBehindCm = 3000 cm behind the ship are lost. A direct kill with the ship close enough collects almost everything. Kills far ahead are collected as the ship flies through them.
- HUD: a scrap counter with a pop on each pickup (see HUD (`design/doc/wayfinding_and_hud.md`)).
- Review card: "Scrap salvaged: N" and its sale value. ScrapToCheddar = 1 Cheddar per scrap. In M3 the scrap is banked into the ship's hold on delivery and saved, and sold in the Garage (Sell Scrap tab) at 1 Cheddar each; a failed run keeps its scrap too (Pillar 2: blasting always pays, see Payout and driver rating (M3) (`design/doc/meta_and_economy.md`)). In M2 the total was only shown and logged per run.
- No penalties: destroying anything never lowers the score, rating or review.
- Unchanged: laser kill boost refills (debris +4, medium asteroid +6, civilian ship +8, cargo ship +12 percent) and collision speed loss (ships 50 percent, debris 75 percent).
- Scale check (Writer estimate): destroying every Enforcer in the retired Cheddar Reach Run layout (see City structure (`design/doc/city_structure.md`), Retired: the M3 tunnel levels) is about 465 scrap (50 + 135 + 110 + 170), plus the speed-bonus saucers and traffic. At 1 Cheddar each that is the size of a Medium fare, so blasting is a real second income and not a rounding error.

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
- Perfect parry: a tractor beam connects while the shield is up. The beam reflects back along its line and that cruiser is destroyed, dropping its scrap. The parry gives the style gain (+30, chain-scaled, see Style drive and Warp (`design/doc/flight_and_controls.md`)), and a short bullet-time flash (the Perfect Dodge slow motion: 0.3 for 0.4 s real time). There is no "PERFECT PARRY!" HUD pop (T-154: the reflected beam and the destroyed cruiser already show it). A perfect parry costs nothing.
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
| A reckless crash: a head-on or hard wall hit (see World collision (`design/doc/collision_and_camera.md`)), or a crash into a Plorzod's or a landmark | +6 |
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
