# Core Loop and Player Character

Part of the Design Doc (index: `design/design_doc.md`). Moved here unchanged from the single doc in T-167.

# Core Loop

One order (about 1 to 1.5 minutes at cruise, TUNE), flown in the open city:
- Order: at a Peppy Plorzod's the order board offers 3 orders. Each card shows the customer type, the destination and district, the fare, the par and the star-goal hints. The player picks one.
- Launch: the ship starts on the Plorzod's launch ramp with the box already loaded. There is no pickup leg. The timer starts at the launch.
- Fly: the route is the player's. The destination beacon and a HUD marker show where the customer is; the route trail, the minimap and the city map help. Weave, boost through gate lines, shoot a way clear, cut through an alley or drop into an Understreet tunnel. Timer, pizza condition, scrap and the style meter are on screen.
- Handle trouble: collisions cost speed and pizza condition (a graze slides, a hit bounces, a head-on is heavy). Enforcer patrols form ahead of the player's heading from a nearby precinct: blast them for scrap, parry their tractor beams, break free if one locks you down, or Warp away. A full style meter banks a Warp.
- Deliver: fly through the drop ring at the destination (a window, balcony, hatch or pad). A short drop-in animation hands over the box and stops the timer.
- Review: the customer leaves a 1 to 5 star review with a line of text. Time left and pizza condition set the score, the score sets the stars, stars set the tip, and the driver rating sets the pay multiplier. Cheddar is paid. The scrap you salvaged goes into the ship's hold, and the Garage buys it.
- Back to the city: after the card the player is back in the city at a Plorzod's (the one they started at, or the nearest open one, TUNE). They take the next order, roam, or open the Garage, Profile and city map.
- Fail: wrecked (hull gone) or out of time. The customer leaves a funny 1-star review and the player retries at once (one button) from the launch ramp. Only hull 0 or the clock ends a run.

Free roam (no order, no timer, no review) is the mode for learning the city: gate lines and time trials, style spots, shortcut hunting, scrap, Enforcer patrols and discovery. It is entered from the title, from the city map, or after a delivery. See City structure (`design/doc/city_structure.md`), Free roam.

Between orders (menu screens):
- Spend Cheddar in the Garage (upgrades, cosmetics, and scrap sold, see Currency and the Garage (`design/doc/meta_and_economy.md`)), read the Profile (driver rating and reviews), and pick the next order on the order board or the city map.
```
City map or Plorzod's > Order board > Launch > Fly (weave, blast, boost, shortcut) > Deliver > Review > Pay > City
                                                       \> Fail (hull, time) > Instant retry
Free roam (any time): city > gate lines, shortcuts, scrap, Enforcers > city
```
Why it loops: every order is short and replayable, and the city never changes under the player's feet. The player can always find a faster or stylisher line for a higher star count, and knowing the city (Pillar 5) is its own progression. A better driver rating pays more, and Cheddar makes the ship faster, tougher or cooler.

# Player Character

### The courier

The player is a new hire at Peppy Plorzod's: an underpaid, over-caffeinated delivery pilot. The default name is Pip Calzoni (rename allowed in the first menu). The courier appears as a small figure in the cockpit, on the Profile screen and on review cards, never in a cutscene closeup in v1. Appearance (suit colour, visor, headset, mascot hat) is customisable. Personality and voice are in the Story Bible. The courier does not speak in v1 (the comedy comes from the radio, Plorzod, the Enforcers and the customers' reviews).
Pip keeps a driver rating, the average of the stars from the last 20 reviews (see Rating and reviews (`design/doc/meta_and_economy.md`)).

### The ship

The ship is a Plorzod's Delivery Pod, nicknamed "the Crust Bucket": a small, slightly dented flying saucer with a clear glass dome over the cockpit, so the courier is always visible inside, and a Peppy Plorzod's topper (a lit-up company sign) mounted on top of the dome. (Ship shape per Nate, 2026-11-22.) The laser fires from the topper (Writer proposal, art to confirm). One chassis for v1; extra chassis are a post-launch stretch.
Ship stats (all upgradeable, see Currency and the Garage (`design/doc/meta_and_economy.md`)):
- Top speed (the cruise speed the ship accelerates to by itself)
- Boost (speed, meter size and refill; see Boost, Extra Crispy and Boost gates (`design/doc/flight_and_controls.md`))
- Handling (turn rate and slip grip)
- Brakes (how strong the brake is)
- Hull (maximum hull)
- Laser (damage and cooling)
- Scrap magnet (Writer proposal, replaces the Heat sink: how far scrap is pulled in)
- Style capacitor (how big each style gain is, Writer proposal)
The ship has a hull bar, shown to the player as the pizza's condition (see Hull and fail states (`design/doc/combat_and_enforcers.md`)). Ship feel target (Nate, T-069 playtest): high-octane and weighty. A very fast ship with real momentum, hard to throw around in traffic, with a clear sense of speed (FOV, trails, sound).
