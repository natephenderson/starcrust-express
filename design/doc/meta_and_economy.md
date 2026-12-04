# Rating, Pay, Garage, Save and Menus

Part of the Design Doc (index: `design/design_doc.md`). Moved here unchanged from the single doc in T-167.

### Rating and reviews

Round 7 (Nate, T-069 build 6 playtest: "The only things that should affect your driver score are speed of the delivery and damage your ship has taken on the job (in-universe reason could be the pizzas get messed up if your ship is taking a beating)."). Every finished level ends with a customer review. The level's score sets the stars.
- Score = TimeLeftSec x TimePointsPerSec (6) + PizzaCondition x ConditionPoints (300). PizzaCondition is 1 minus (hull damage taken this run divided by max hull), clamped to 0..1 (see Hull and fail states (`design/doc/combat_and_enforcers.md`)). Style, heat, civilians and kills are not in the score. Example: 15 s left with a clean pizza is 90 + 300 = 390. The same run at 50 percent damage is 90 + 150 = 240.
- Stars: each tunnel has score thresholds for 1 to 5 stars. All thresholds are TUNE and are calibrated with the autopilot (CbAuto), and the Programmer reports the measured scores and the thresholds chosen. Calibration targets: a clean, average cruise run (about 15 s left, no damage) is 3 stars; the same with 50 percent damage is 2 stars; the best line with boost and gates, under 10 percent damage, is 5 stars.
- City par (T-155): par is the time to fly the shortest flyable route between the launch and the drop ring at cruise (see City structure (`design/doc/city_structure.md`), Par time and orders), so the thresholds scale from each order's par instead of being calibrated per tunnel. The autopilot calibrates by route. The review lines add the destination type.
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

### Currency and the Garage

M3 doc pass (T-095). Everything below is first-pass and marked TUNE where it is a number. Items for the Director or Nate are marked "Director to confirm".

- Currency: Cheddar. Earned from fare and tip, and from selling scrap (1 Cheddar per scrap). One currency only (no premium currency, no real-money store). The pay maths is in Payout and driver rating (M3) below.
- Where it is spent: the Garage, a menu screen with 3 tabs in M3: Upgrades, Paint and Parts (cosmetics) and Sell Scrap. There is no abilities tab, because the Warp is the only ability and it is earned, not bought. The Wardrobe (courier cosmetics) and the Style capacitor upgrade are deferred past M3 (stretch). The Garage is a menu, not a flyable hub (open question 5). The mechanic who runs it is Wrench-Wrench (see Story Bible).
- Other menu screens: the Profile (driver rating, review history), the city map (districts, Plorzod's and shortcuts, see City structure (`design/doc/city_structure.md`)) and Options. The flow between all of them is in Screens and flow (M3).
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
Title > City (at a Plorzod's) > Order board > Countdown > Flight > Review card > Payout > City
City > Garage > City        City > Profile > City        City > City map > City        Title > Options > Title
Flight or free roam > Pause > Resume | Retry | City map | Options | Quit to the city
Flight > Fail screen > Retry (instant) | City
```

Screens:
- Title: the game title "Starcrust Express" over the Crust Junction forecourt, with Peppy's sign flickering. Buttons: Continue (only when a save exists, loads it and opens the Route map), Start Game (no save: asks for the courier name, default Pip Calzoni, then opens the Route map), New Game (replaces Start Game when a save exists; asks to confirm because it erases the save), Options and Quit. The first launch ever goes Title, name, Route map with Cheddar Reach Run marked "New!".
- City map (T-155, replaces the Route map): the screen is run by Mort the counter clerk (Story Bible). It is the full map of Gorgonzola Prime that the player can open at any time (its own button, the pause menu and the order board). It shows the districts, the open and undiscovered Plorzod's, the destination and the recommended route of the current order, the Understreet mouths and discovered shortcuts, and the player's position. A header shows the courier name and rank, the Cheddar balance, the scrap in the hold and the driver rating. From a Plorzod's the same screen opens as the order board with 3 orders. Locked districts show their unlock rule. Buttons: Garage, Profile, Options, Back. A scrap reminder shows when the hold is not empty. M3 as built showed three tunnel cards (Cheddar Reach Run, Sauce Nebula Bypass, Pepperoni Rings Loop) with a fourth, Gorgonzola Gap Interchange, as "Coming Soon"; those cards are retired with the tunnels.
- Order board and order card: at a Plorzod's, 3 orders, each with the customer name and type, the type's quirk in one line, the destination type and district, the fare, the par and the time limit, and Launch. The type shows here so the quirk is a choice of risk and not a surprise.
- Countdown and flight: the Plorzod's launch ramp, the Auto-Plorzod countdown and the launch. The route is the player's.
- Review card, then Payout: see Payout and driver rating (M3). A delivery always shows both, in that order, and then returns to the city. A fail shows the Fail screen (Blown Up or Out of Time, the 1-star review, Retry or Route Map) and not the payout.
- Garage: three tabs (Upgrades, Paint and Parts, Sell Scrap). Back returns to the city. Details in Currency and the Garage.
- Profile: the courier name (rename allowed), rank, the driver rating ("Courier Excellence Index") with its trend, the Recent Reviews list (last 20, stars, customer, comment and tags), the Best and Worst reviews, per-tunnel bests (best stars, best time) and the total Cheddar earned. A "Top Rated*" badge shows at a rating of 4.5 or more (TUNE), and a free paper hat message shows below 2.0 (Story Bible, Customer reviews and the driver rating).
- Pause menu (Start / Esc during a run or in free roam): freezes the game, including the timer and the Enforcers. The in-flight city map button does not pause (T-158). Buttons: Resume, Retry (restarts the run at once, same as Back or Backspace), Options and Quit to the city. Quit asks for a confirm: the run is abandoned with no review, no pay and no scrap. There is no Quit Game in the pause menu; Quit lives on the Title.
- Options: Music Volume and Effects Volume (sliders), Invert Y (aim), Reticle Nudge, Bullet Time, Reduce Shake and Reduce Blur (Hold to Break Free joins in M5). All of them are saved in the save file (see Save game). The same screen opens from the Title, the Route map and the pause menu.
- Messages: a short toast at the top of the screen says "Saved" when an autosave finishes and "Game Loaded" after Continue. If the save file cannot be read the Title offers to start a new game and keeps the bad file as a backup (see Save game).

Rules:
- Back (B / Esc) always steps back one screen. Nothing on a menu screen is timed.
- The Garage and Profile are reachable from the city map and at a Plorzod's, not from the pause menu during an order (the pause menu is for the run). Director to confirm.
- Retry stays instant (under 3 seconds, TUNE): Retry from the Fail screen, the pause menu or Back / Backspace restarts at the junction with no loading screen.

### Save game (M3)

What the game remembers between sessions. One save slot per install (TUNE; more slots are not needed for the slice). The save is one file written by the game (Unreal SaveGame). It has a version number so later builds can read it.

What the save holds:
- Courier: the name (default Pip Calzoni), the rank (derived) and the total Cheddar ever earned (used for the rank).
- Wallet: the Cheddar balance and the scrap in the hold (scrap is banked until sold, see Payout and driver rating).
- Tunnels, one record each (Cheddar Reach Run, Sauce Nebula Bypass, Pepperoni Rings Loop): whether it is unlocked, the best stars, the best score, the best time (the fastest delivered run, in seconds), the number of deliveries and the number of fails.
- City (T-155, small additions): the Plorzod's the player has opened, the shortcuts and tunnel mouths found, the last Plorzod's visited, the best time on each gate line (time trial) and the guidance options (trail, minimap, beacon). The per-tunnel records above are replaced by per-order and per-gate-line bests in the city.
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
- Continue loads the save and puts the player at their last Plorzod's in the city. A save that cannot be read is renamed to a backup file, the Title says so ("Your save could not be read. It was backed up. Start a new game?"), and nothing is deleted.
- A save from a newer game version is not loaded (it tells the player) so it is not damaged by an older build.
- The save is written to a temporary file first and swapped in when finished, so a crash in the middle of a save cannot break the old one.
- A stable "slot 0" save path is used (Saved/SaveGames), so QA can read and write saves in tests.

### Progression

**City progression (T-155).** In the city the player moves through districts and ranks instead of three tunnels. Writer proposal, Director to confirm, all TUNE: Crust Junction is open from the start. Other districts open as the rank rises (a locked district is "restricted airspace" with heavy Enforcers rather than a hard wall), and each new Plorzod's found is an order board and a respawn point. Total stars, the unlock rules and the per-tunnel bests below describe the M3 tunnel slice as built and are kept for the rank thresholds and the customer rules. The economy stays orders, fare, tip, rating and the Garage (Nate, 2026-11-30).

How the player moved through the three M3 tunnels (as built). Numbers are TUNE.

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
- First session: a new player should reach the Route map, deliver Cheddar Reach Run, unlock Sauce Nebula Bypass, buy something in the Garage and be on the third tunnel within 20 to 30 minutes (TUNE). That is the M3 exit test (see Milestones (`design/doc/milestones.md`)).
