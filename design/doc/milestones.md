Part of the Design Doc (index: `design/design_doc.md`). Moved here unchanged from the single doc in T-167.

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
1. Pillars: Pillar 2 and Pillar 3 reworded (see Pillars (`design/design_doc.md`)). Heat is removed.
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

What carries into the city: everything except the three tunnel maps and the tube clamp. The flight model, the camera (with a collision-aware arm added), the HUD (with a destination marker and a minimap added), the menus (the Route map becomes the city map), the Garage, the save, the payout and rating, the Enforcers, the gates and Slice gates, the laser and the mega laser, scrap, the Warp and the ink-line look all carry over. The tunnel tech and the tube look carry over into the Understreet. The three tunnel maps are retired as levels (see City structure (`design/doc/city_structure.md`)).

The M3 exit test (kept for the record): a new player goes from the title screen through all three tunnels, buys an upgrade and a cosmetic, quits, and the save loads back (Continue shows the same Cheddar, upgrades, cosmetics, best stars and rating). The M3 tracks (meta systems, menus, content, art pass, audio) and the Garage scope (7 upgrades, 12 cosmetics, three tabs) are described in Currency and the Garage, Screens and flow and Save game (`design/doc/meta_and_economy.md`) and in git history.

Out of M3 and still open: the Wardrobe, the Style capacitor, rank rewards, real music and SFX, and more than one save slot.

### M4 Grey-box city prototype

Goal: prove flight, collision, camera and frame rate in streets, cheaply, before any art spend. The Programmer starts it as soon as the Director schedules it. All sizes are Writer estimates (see `design/proposals/mega_city.md`, section 10), and the Programmer and Artist must size them.

Contents:
- A 1 km by 1 km grey-box block: 3 avenues, a grid of alleys, 2 mega-towers with a shaft, a rooftop, one plaza and one tunnel mouth into a new grey-box Understreet tunnel (the tunnel tech reused, the map new).
- Placeholder ground cars and air ships, one Plorzod's ramp and 3 test destinations. **No art and no new menus.**
- World collision (see World collision (`design/doc/collision_and_camera.md`)), a collision-aware camera, a destination beacon and route trail, a minimap if the cost is small, a frame-time overlay, and a streaming test across a bigger empty box at boost speed.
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
