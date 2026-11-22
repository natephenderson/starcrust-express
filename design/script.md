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
