# How to write lines

Dialogue: one line per paragraph, as  [SCENE_001_010] SPEAKER: Line text (optional context)
UI text: [UI_MENU_START] Start Game
IDs never change once used. Lines are exported to design/dialogue.csv for Unreal.

# Scenes

## Dispatch (Auto-Plorzod, M1 text only)

[DSP_010] AUTO-PLORZOD: New order! Please deliver it. Quickly. Sorry. (order start)
[DSP_020] AUTO-PLORZOD: Your pizza is ready. Probably. Fly now. (order start, alt)
[DSP_030] AUTO-PLORZOD: Tip has dropped a tier. We are sorry for you. (tier drop)
[DSP_040] AUTO-PLORZOD: Hot is now Warm. Warm is not Hot. (tier drop, alt)
[DSP_050] AUTO-PLORZOD: You are late. The pizza is free. Congratulations. (late)
[DSP_060] AUTO-PLORZOD: Free pizza! For them. Not for you. Sorry! (late, alt)
[DSP_070] AUTO-PLORZOD: Delivered. Thank you for flying Plorzod's. (delivered)
[DSP_080] AUTO-PLORZOD: Blazing! That is a real word. Well done. (delivered at Blazing tier)
[DSP_090] AUTO-PLORZOD: New order! Collect it at the marked shop. Then deliver it. Sorry. (order offered, pickup leg)
[DSP_100] AUTO-PLORZOD: Another order! The shop is marked. The shop is also sorry. (order offered, alt)
[DSP_110] AUTO-PLORZOD: Pizza collected. The clock starts now. Good luck. (pickup, timer starts)
[DSP_120] AUTO-PLORZOD: You have the pizza. Please do not eat it. Fly! (pickup, alt)
[DSP_130] AUTO-PLORZOD: That is not your shop. It is also ours. Sorry. (wrong shop)
[DSP_140] AUTO-PLORZOD: Quick pickup! The kitchen is astonished. Bonus! (quick pickup)

# UI Text

## M1 HUD: tip tiers

[UI_TIER_BLAZING] Blazing
[UI_TIER_HOT] Hot
[UI_TIER_WARM] Warm
[UI_TIER_LUKEWARM] Lukewarm
[UI_TIER_LATE] Late
[UI_STAMP_FREE_PIZZA] FREE PIZZA

## M1 HUD: labels

[UI_HUD_TIMER] Time
[UI_HUD_TIP] Tip
[UI_HUD_DISTANCE] Distance
[UI_HUD_DISTANCE_UNIT] m
[UI_HUD_WARP] Warp Charge
[UI_HUD_WARP_READY] Warp Ready
[UI_HUD_WARP_EMPTY] No Charge

## M1 order card

[UI_ORDER_TITLE] New Order
[UI_ORDER_CUSTOMER] Customer
[UI_ORDER_PIZZA] Pizza
[UI_ORDER_DESTINATION] Destination

## M1 payout screen

[UI_PAYOUT_TITLE] Delivery Report
[UI_PAYOUT_FARE] Fare
[UI_PAYOUT_TIP] Tip
[UI_PAYOUT_TOTAL] Total
[UI_PAYOUT_CURRENCY] Cheddar
[UI_PAYOUT_LATE_NOTE] Late: no fare, no tip.
[UI_PAYOUT_RESTART] Press R to restart

## M2 HUD: pickup and markers

[UI_HUD_PICKUP] Pick Up
[UI_HUD_DELIVER] Deliver
[UI_HUD_TIMER_IDLE] Timer starts at pickup
[UI_HUD_PAR] Par
[UI_HUD_QUICK_PICKUP] Quick Pickup!
[UI_HUD_PICKED_UP] Picked Up!
[UI_HUD_WRONG_SHOP] Wrong shop
[UI_HUD_ALT_ABOVE] above
[UI_HUD_ALT_BELOW] below
[UI_HUD_ALT_LEVEL] level

## M2 HUD: boost meter

[UI_HUD_BOOST] Boost
[UI_HUD_BOOST_READY] Boost Ready
[UI_HUD_BOOST_EMPTY] Boost Empty
[UI_HUD_BOOST_RECHARGING] Recharging

## M2 order card: pickup

[UI_ORDER_PICKUP] Pick Up At

## M2 payout screen: pickup

[UI_PAYOUT_QUICK] Quick Pickup Bonus
[UI_REPORT_QUICK_PICKUPS] Quick Pickups

## M2 greybox: shop names

[UI_SHOP_CRATER_NAME] Crater Rim Branch
[UI_SHOP_CRATER_DESC] Bolted into a crater floor. Dive past the rim to find the hatch.
[UI_SHOP_ORBIT_NAME] Hover Hut
[UI_SHOP_ORBIT_DESC] Floats mid-sky, hatch facing the wrong way. Swing wide, then line up.
[UI_SHOP_SKYLINE_NAME] Skyline Slice
[UI_SHOP_SKYLINE_DESC] Perched on the tallest rock in town. Climb high, then drop through.
[UI_SHOP_CELLAR_NAME] The Cellar
[UI_SHOP_CELLAR_DESC] The hatch is on the underside. Dive under it, then pull up through.

## M2 greybox: customer names

[UI_CUST_PENNANT_NAME] The Pennant Family
[UI_CUST_PENNANT_DESC] Live on top of a flagpole. They wave a pizza box like a flag.
[UI_CUST_BASIN_NAME] Madame Snoozle
[UI_CUST_BASIN_DESC] Dozes at the bottom of a deep basin. Dive in quietly. Take a mint.
[UI_CUST_GULLY_NAME] The Blorp Triplets
[UI_CUST_GULLY_DESC] Three small aliens in a gully, chanting PIZZA! PIZZA! PIZZA!
[UI_CUST_SPIRE_NAME] Mr. Nix Dobbins
[UI_CUST_SPIRE_DESC] Counts pepperonis from a tall spire. Secretly hopes you are late.

## M2 HUD: Extra Crispy and rings

[UI_HUD_EXTRA_CRISPY] Extra Crispy!
[UI_HUD_EXTRA_CRISPY_EXTENDED] Extra Crispy +2.5s
[UI_HUD_COOLING_DOWN] Cooling Down
[UI_HUD_RING_BOOST] +10% Boost
[UI_HUD_RING] Pepperoni Ring
[UI_HUD_THRUST_UP] Thrust Up
[UI_HUD_THRUST_DOWN] Thrust Down
[UI_HUD_BARREL_ROLL] Barrel Roll!
[UI_OPT_CAMERA_PAN] Camera Pan
[UI_OPT_BARREL_ROLL_BUTTONS] Separate Barrel Roll Buttons
