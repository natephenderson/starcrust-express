# How to write lines

Dialogue: one line per paragraph, as  [SCENE_001_010] SPEAKER: Line text (optional context)
UI text: [UI_MENU_START] Start Game
IDs never change once used. Lines are exported to design/dialogue.csv and design/ui_text.csv for Unreal.

Script v2 (warp-tunnel redesign, T-062), updated for M2 round 7 (T-089). ID families:
- DSP_xxx: Auto-Plorzod dispatch. DSP_010 to DSP_140 are v1 (retired, kept at the end). PLZ_xxx: Peppy Plorzod on the radio.
- REV_xxx: customer review comments. Round 7 (T-089) picks comments by time and pizza condition only. The review card shows two lines: one time line and one pizza line.
- REV_TIME_FAST_, REV_TIME_OK_, REV_TIME_SLOW_: the time line (generic customer). FAST = at least FastTimeFraction of the timer left. SLOW = less than JustInTimeSeconds left. OK = in between.
- REV_PZ_PRISTINE_, REV_PZ_DINGED_, REV_PZ_SMASHED_: the pizza line (generic customer), by PizzaCondition. PRISTINE = 0.85 or more, DINGED = 0.40 to 0.85, SMASHED = under 0.40 (TUNE, the Programmer exposes the cut-offs).
- REV_<TYPE>_<BAND>_ (LO = 1 to 2 stars, MID = 3 stars, HI = 4 to 5 stars): per customer type, used only when a customer type is set (none in M2). Type codes: CLK Clock-Watcher, SPN Big Spender, HRD Hangry Hordes, HRM Sleepy Hermit, CHP Cheapskate, CRT Critic.
- REV_FAILBOOM_ and REV_FAILTIME_ are the generic fail pools (wrecked, out of time). REV_<TYPE>_FAIL_010 is wrecked and REV_<TYPE>_FAIL_030 is out of time for each type. Fail kind 020 (captured) and REV_FAILCAP_ are retired. REV_GEN1_ to REV_GEN5_ (the old star pools) are retired.
- BRK_xxx: Enforcer radio barks. BRK_H1, BRK_H2, BRK_H3 are now wave arrival, wave shooting and beam charging (the old heat levels). BRK_STK, BRK_STN, BRK_RBL, BRK_RMP are the four encounter entries (stakeout, police station, roadblock, on-ramp). BRK_LOCK is lockdown, BRK_PAR is a perfect parry, BRK_LOST is peeling away, BRK_HIT is laser hits and broken beams.
- MRT_xxx: Mort on the Route map.
- UI_xxx: UI text, grouped as UI_REVIEW_*, UI_BARK_*, UI_HUD_*, UI_ENC_* (encounter signs), UI_CTRL_* (control hints), UI_FAIL_*, UI_MENU_*, UI_ABILITY_*, UI_UPGRADE_*, UI_JUNCTION_*, UI_TUNNEL_*, UI_CUSTTYPE_*.
Review picking rule (for the Programmer): with no customer type, pick one line from the time pool and one from the pizza pool and show both. With a customer type, pick from REV_<TYPE>_<BAND>_ by star band. Fails use REV_<TYPE>_FAIL_ for the matching kind, else REV_FAILBOOM_ or REV_FAILTIME_.

# Scenes

## Dispatch: level start (Auto-Plorzod)

[DSP_200] AUTO-PLORZOD: New order! Deliver it before the timer. Or else. Sorry. (level start)
[DSP_210] AUTO-PLORZOD: Your pizza is loaded. Probably. Please enjoy the tunnel. (level start)
[DSP_220] AUTO-PLORZOD: This is a Plorzod's. So was the last one. (level start, junction gag)
[DSP_230] AUTO-PLORZOD: Pizza on board. Customer waiting. Courier sweating. Go! (level start)
[DSP_240] AUTO-PLORZOD: Speed limit: suggested. Please suggest faster. (level start)
[DSP_250] AUTO-PLORZOD: Reminder: Late Is Free. The pizza, not you. (level start)
[DSP_260] AUTO-PLORZOD: Your customer is waiting. They are also hungry. Good luck. (level start)

## Dispatch: countdown and launch

[DSP_300] AUTO-PLORZOD: Launching in three. (countdown)
[DSP_310] AUTO-PLORZOD: Two. (countdown)
[DSP_320] AUTO-PLORZOD: One. Please hold the box. (countdown)
[DSP_330] AUTO-PLORZOD: Go! Go! We are legally required to say go. (launch)

## Dispatch: low time

[DSP_400] AUTO-PLORZOD: Thirty seconds left. The pizza is getting nervous. (low time, 30s)
[DSP_410] AUTO-PLORZOD: Time is low. Time is also money. Hurry. (low time)
[DSP_420] AUTO-PLORZOD: Ten seconds. Please do not make us give it away. (low time, 10s)
[DSP_430] AUTO-PLORZOD: The pizza is cooling. So is our faith. (low time)
[DSP_440] AUTO-PLORZOD: Five seconds. Four. We are sorry in advance. (low time, 5s)
[DSP_450] AUTO-PLORZOD: Hurry! The customer has started staring at the door. (low time)

## Dispatch: progress

[DSP_500] AUTO-PLORZOD: Halfway there. The other half is also there. (halfway)
[DSP_510] AUTO-PLORZOD: Customer ahead. Please aim for the ring. Not the customer. (near drop)
[DSP_520] AUTO-PLORZOD: Boost gate collected. Plorzod's thanks you. (gate gag, rare)
[DSP_530] AUTO-PLORZOD: Scrap collected. The Scrap Chute thanks you. (scrap, rare)
[DSP_540] AUTO-PLORZOD: Pizza condition critical. It is now more of a soup. (low pizza condition)
[DSP_550] AUTO-PLORZOD: Enforcers ahead. They are here to help. Mostly. (encounter)

## Dispatch: delivery

[DSP_600] AUTO-PLORZOD: Delivered! The review is being typed. Please stand by. (delivery)
[DSP_610] AUTO-PLORZOD: Drop complete. The customer is chewing. Nobody knows what. (delivery)
[DSP_620] AUTO-PLORZOD: Delivered in one piece. Mostly. A good piece. (delivery, low pizza condition)
[DSP_630] AUTO-PLORZOD: Five stars! Management is crying. Happy crying. (delivery, 5 stars)
[DSP_640] AUTO-PLORZOD: Four stars. That is nearly five. It is not five. (delivery, 4 stars)
[DSP_650] AUTO-PLORZOD: Three stars. Elite. We say that to everyone. (delivery, 3 stars)
[DSP_660] AUTO-PLORZOD: Two stars. The pizza made it. Your dignity did not. (delivery, 2 stars)
[DSP_670] AUTO-PLORZOD: One star. We will frame it. For legal reasons. (delivery, 1 star)
[DSP_680] AUTO-PLORZOD: Your driver rating has gone up. Please enjoy it. (rating up)
[DSP_690] AUTO-PLORZOD: Your driver rating has gone down. Please enjoy it anyway. (rating down)

## Dispatch: fails

[DSP_700] AUTO-PLORZOD: Your ship has become toppings. Your pod is on its way. (blown up)
[DSP_710] AUTO-PLORZOD: Boom. We will deduct the boom from your pay. (blown up)
[DSP_740] AUTO-PLORZOD: Time is up. The pizza is free. Congratulations. (out of time)
[DSP_750] AUTO-PLORZOD: Late! Free pizza! For them. Not for you. Sorry! (out of time)
[DSP_760] AUTO-PLORZOD: Retry? The junction is right there. It is always right there. (fail, retry prompt)

## Dispatch: junction announcements

[DSP_800] AUTO-PLORZOD: Welcome to Crust Junction. It is also a Plorzod's. (junction)
[DSP_810] AUTO-PLORZOD: Welcome to Mozzarella Merge. It is also a Plorzod's. (junction)
[DSP_820] AUTO-PLORZOD: Welcome to Stuffed Crust Roundabout. A Plorzod's. Again. (junction)
[DSP_830] AUTO-PLORZOD: Welcome to the Gorgonzola Gap. Please do not sniff. (junction)

## Peppy Plorzod: radio

[PLZ_010] PLORZOD: Team! A new route! Think of it as a bonus free pizza opportunity! (level start)
[PLZ_020] PLORZOD: Remember, there is no I in Plorzod's! There IS a Z! (level start)
[PLZ_030] PLORZOD: That's what I call HOT service, team! (good delivery)
[PLZ_040] PLORZOD: A one-star review? That is just a five-star with ambition! (bad review)
[PLZ_050] PLORZOD: You blew up? Wonderful! We love a dramatic exit! (blown up)
[PLZ_070] PLORZOD: Late? We prefer: deliverationally flexible! (out of time)
[PLZ_080] PLORZOD: Scrap? That is just toppings with ambition, team! (scrap)
[PLZ_090] PLORZOD: A squashed pizza is a pizza with character! (low pizza condition)

## Enforcer radio: wave arrival (courtesy, was heat 1)

[BRK_H1_010] ENFORCER UNIT 7: Please slow down. Please. (wave arrival)
[BRK_H1_020] ENFORCER UNIT 7: Pull over when convenient. It is not convenient. Pull over. (wave arrival)
[BRK_H1_030] ENFORCER UNIT 7-AND-A-HALF: We saw that. We are not mad. (wave arrival)
[BRK_H1_040] ENFORCER UNIT 12: Hello! It is my first day! Could you stop? (wave arrival)
[BRK_H1_060] ENFORCER UNIT 7: Citation: Driving While Hungry. Please sign here. (wave arrival)
[BRK_H1_070] ENFORCER UNIT 12: Dispatch, is it bad to shoot a pod? Asking for me. (wave arrival)
[BRK_H1_080] ENFORCER UNIT 7: Citation: Excessive Sauce. We are going to need that sauce. (wave arrival)

## Enforcer radio: wave shooting (formal, was heat 2)

[BRK_H2_010] ENFORCER UNIT 7: This is your second courtesy warning. (wave shooting)
[BRK_H2_020] ENFORCER UNIT 7-AND-A-HALF: We are permitted to shoot at you. We are sorry. (wave shooting)
[BRK_H2_030] ENFORCER UNIT 12: I have been told to fire. Please stand still for it. (wave shooting)
[BRK_H2_040] ENFORCER UNIT 7: Courier, you are being a problem. Politely. (wave shooting)
[BRK_H2_050] ENFORCER UNIT 7: Pizza deliveries do not outrank traffic law. Sadly. (wave shooting)
[BRK_H2_060] ENFORCER UNIT 7-AND-A-HALF: Please stop. Our paperwork is getting long. (wave shooting)
[BRK_H2_070] ENFORCER UNIT 12: Sorry about the shot! Is that a shot? That was a shot! (wave shooting, shot hit)
[BRK_H2_080] ENFORCER UNIT 7: Citation: Reckless Delivery in a Delivery Zone. (wave shooting)

## Enforcer radio: beam charging (was heat 3)

[BRK_H3_010] ENFORCER UNIT 7: We are going to need you to stop being a problem. (beam)
[BRK_H3_020] ENFORCER UNIT 7-AND-A-HALF: Tractor beam engaged. Please enjoy it. (beam)
[BRK_H3_030] ENFORCER UNIT 12: Beam on! I did it! Did you see me do it? (beam)
[BRK_H3_040] ENFORCER UNIT 7: All units, the pizza courier. All of them. All units. (beam)
[BRK_H3_050] ENFORCER UNIT 7: Please hold still. The beam arrives in three seconds. (beam charging)
[BRK_H3_060] ENFORCER UNIT 7-AND-A-HALF: Your cooperation is not optional. It is thanked. (beam)
[BRK_H3_080] ENFORCER UNIT 7: Our cruisers are sturdy. Twelve hits sturdy. Please do not count. (beam)

## Enforcer radio: encounters

[BRK_STK_010] ENFORCER UNIT 7: This is not a stakeout. We are simply parked. (stakeout)
[BRK_STK_020] ENFORCER UNIT 12: Lights on! Lights on! Oh. They saw us. Hello! (stakeout, lights on)
[BRK_STK_030] ENFORCER UNIT 7-AND-A-HALF: We were here first. Pulling out now. (stakeout, launch)
[BRK_STN_010] ENFORCER UNIT 7: Welcome to the station. You were told to slow down. (police station)
[BRK_STN_020] ENFORCER UNIT 12: The sign says SLOW DOWN. I painted it. Please look. (police station)
[BRK_STN_030] ENFORCER UNIT 7-AND-A-HALF: All units out. Snack break postponed. (police station)
[BRK_STN_040] ENFORCER UNIT 7: Cruiser one, you are first out. Mind the sign. (police station, cruiser)
[BRK_RBL_010] ENFORCER UNIT 7: Roadblock ahead. There is a gap. It is a polite gap. (roadblock)
[BRK_RBL_020] ENFORCER UNIT 12: Cruisers, start the beams! Politely! (roadblock, beams charging)
[BRK_RBL_030] ENFORCER UNIT 7-AND-A-HALF: Thread the gap or shoot us. Either is paperwork. (roadblock)
[BRK_RMP_010] ENFORCER UNIT 7: Merging from the ramp. We have right of way. We always do. (on-ramp)
[BRK_RMP_020] ENFORCER UNIT 12: Merging! Is this the merge? This is the merge! (on-ramp)
[BRK_RMP_030] ENFORCER UNIT 7-AND-A-HALF: Patrol joining on your left. Or right. We will see. (on-ramp)

## Enforcer radio: lockdown and parry

[BRK_LOCK_010] ENFORCER UNIT 7: Beam connected. Please enjoy the stillness. (lockdown)
[BRK_LOCK_020] ENFORCER UNIT 12: I got one! It is holding still! Unit 7, it is holding still! (lockdown)
[BRK_LOCK_030] ENFORCER UNIT 7-AND-A-HALF: Please stop pressing that button. It is noisy. (lockdown, mashing)
[BRK_LOCK_040] ENFORCER UNIT 7: The beam is wearing on your pizza. We regret that. (lockdown)
[BRK_LOCK_050] ENFORCER UNIT 12: It broke free! The beam is broken. That is a fine for me. (break free)
[BRK_PAR_010] ENFORCER UNIT 12: Why is my beam coming back? At me? Why at me? (perfect parry)
[BRK_PAR_020] ENFORCER UNIT 7: Unit 12 has been reflected. We will file it as a lesson. (perfect parry)
[BRK_PAR_030] ENFORCER UNIT 7-AND-A-HALF: A parry. Very rude. Very well timed. (perfect parry)

## Enforcer radio: lost them

[BRK_LOST_010] ENFORCER UNIT 7: Unit 12, where did the courier go? (lost them)
[BRK_LOST_020] ENFORCER UNIT 12: I did not see! I was filling in a form! (lost them)
[BRK_LOST_030] ENFORCER UNIT 7-AND-A-HALF: We lost them. We will say we let them go. (lost them)
[BRK_LOST_040] ENFORCER UNIT 7: Suspect no longer visible. Case closed. Case reopened. (lost them)
[BRK_LOST_050] ENFORCER UNIT 7: All is calm. We hate that. Please keep an eye out. (lost them)
[BRK_LOST_060] ENFORCER UNIT 12: They are gone! Unit 7, is that good? (lost them)

## Enforcer radio: laser hits and broken beams

[BRK_HIT_010] ENFORCER UNIT 7: Please stop that. (laser hit an Enforcer)
[BRK_HIT_020] ENFORCER UNIT 12: Ow! That is a thing you can do? (laser hit an Enforcer)
[BRK_HIT_030] ENFORCER UNIT 7-AND-A-HALF: We are armoured, thank you. Mostly. (laser hit an Enforcer)
[BRK_HIT_040] ENFORCER UNIT 7: The beam is broken. That is a fine. (beam broken)
[BRK_HIT_050] ENFORCER UNIT 12: Where did they go? They went there? Okay! (warp)

## Review pool: time (generic customer)

[REV_TIME_FAST_010] CUSTOMER: It arrived before I finished ordering. Never slow down. (time: fast)
[REV_TIME_FAST_020] CUSTOMER: I blinked and it was on my doorstep. I blinked again. Still there. (time: fast)
[REV_TIME_FAST_030] CUSTOMER: So fast the cheese was still deciding what shape to be. (time: fast)
[REV_TIME_FAST_040] CUSTOMER: Faster than the napkin algorithm promised. Suspicious. Delicious. (time: fast)
[REV_TIME_FAST_050] CUSTOMER: Quick as a sneeze. Warmer than a sneeze. Probably. (time: fast)
[REV_TIME_FAST_060] CUSTOMER: I clapped. My dog clapped. We do not know how. (time: fast)
[REV_TIME_OK_010] CUSTOMER: On time. No notes. No joy. Just pizza. (time: ok)
[REV_TIME_OK_020] CUSTOMER: It came. I ate. It might have been a Tuesday. (time: ok)
[REV_TIME_OK_030] CUSTOMER: A reasonable speed. Reasonable for a Plorzod's. (time: ok)
[REV_TIME_OK_040] CUSTOMER: Right on the Guarantee. I almost wanted the free pizza. (time: ok)
[REV_TIME_OK_050] CUSTOMER: Neither early nor late. Like a clock in a waiting room. (time: ok)
[REV_TIME_OK_060] CUSTOMER: Fast enough. I was only a bit hungry. Then a lot. (time: ok)
[REV_TIME_SLOW_010] CUSTOMER: Arrived with seconds to spare. My heart did not. (time: slow)
[REV_TIME_SLOW_020] CUSTOMER: The courier arrived as I reached for the phone. Rude. Lucky. (time: slow)
[REV_TIME_SLOW_030] CUSTOMER: I watched the free pizza leave. It turned around. Phew. (time: slow)
[REV_TIME_SLOW_040] CUSTOMER: Late-ish, but technically on time. Bureaucracy wins again. (time: slow)
[REV_TIME_SLOW_050] CUSTOMER: I aged a little waiting. The pizza aged a lot. (time: slow)
[REV_TIME_SLOW_060] CUSTOMER: I started the complaint. The doorbell rang. Complaint saved. (time: slow)

## Review pool: pizza condition (generic customer)

[REV_PZ_PRISTINE_010] CUSTOMER: Perfect pizza. Cheese on the pizza. I cried a little. (pizza: pristine)
[REV_PZ_PRISTINE_020] CUSTOMER: Every pepperoni in its place. Where is the catch? (pizza: pristine)
[REV_PZ_PRISTINE_030] CUSTOMER: The box had no dents. I checked twice. With a ruler. (pizza: pristine)
[REV_PZ_PRISTINE_040] CUSTOMER: Still hot-ish. Still round-ish. Still pizza. Amazing. (pizza: pristine)
[REV_PZ_PRISTINE_050] CUSTOMER: Not one topping out of line. Did the courier fly or float? (pizza: pristine)
[REV_PZ_PRISTINE_060] CUSTOMER: Arrived like it left the oven. Which nobody checked. (pizza: pristine)
[REV_PZ_DINGED_010] CUSTOMER: The cheese slid to one side. It had a point of view. (pizza: dinged)
[REV_PZ_DINGED_020] CUSTOMER: A few pepperonis relocated. They are fine. They are in the box. (pizza: dinged)
[REV_PZ_DINGED_030] CUSTOMER: The box was dented. So was the pizza. Both tasty. (pizza: dinged)
[REV_PZ_DINGED_040] CUSTOMER: Slightly shaken. Not stirred. The pizza, I mean. (pizza: dinged)
[REV_PZ_DINGED_050] CUSTOMER: One slice looked scared. The others were brave. (pizza: dinged)
[REV_PZ_DINGED_060] CUSTOMER: Some toppings landed on the wrong slice. We worked it out. (pizza: dinged)
[REV_PZ_SMASHED_010] CUSTOMER: The pizza was folded in half. I did not order a calzone. (pizza: smashed)
[REV_PZ_SMASHED_020] CUSTOMER: The pepperoni is in the box lid. The cheese is in a corner. (pizza: smashed)
[REV_PZ_SMASHED_030] CUSTOMER: Soggy, squashed and somehow still warm. I used a spoon. (pizza: smashed)
[REV_PZ_SMASHED_040] CUSTOMER: The box arrived. The pizza did not. There was a smear. (pizza: smashed)
[REV_PZ_SMASHED_050] CUSTOMER: My pizza has been through something. Eat it anyway. (pizza: smashed)
[REV_PZ_SMASHED_060] CUSTOMER: Pizza soup. Warm pizza soup. I asked for pizza. (pizza: smashed)
[REV_PZ_SMASHED_070] CUSTOMER: I think the cheese is on the outside of the box. How? (pizza: smashed)

## Review pool: Clock-Watcher

[REV_CLK_HI_010] CLOCK-WATCHER: Early. By the clock, which is correct. Four stars. (4 to 5 stars)
[REV_CLK_HI_020] CLOCK-WATCHER: Eleven seconds early. Acceptable. Very acceptable. (4 to 5 stars)
[REV_CLK_HI_030] CLOCK-WATCHER: Punctual. I may cry. I will not. Five stars. (4 to 5 stars)
[REV_CLK_MID_010] CLOCK-WATCHER: On time. Barely. I am watching you. (3 stars)
[REV_CLK_MID_020] CLOCK-WATCHER: Two seconds spare. That is a gamble. Three stars. (3 stars)
[REV_CLK_LO_010] CLOCK-WATCHER: One second left. I counted it twice. Two stars. (1 to 2 stars)
[REV_CLK_LO_020] CLOCK-WATCHER: You arrived. The clock disagreed. Do not explain. (1 to 2 stars)
[REV_CLK_FAIL_010] CLOCK-WATCHER: You exploded at 0:41. Not a reason. One star. (fail, blown up)
[REV_CLK_FAIL_030] CLOCK-WATCHER: Late. Do not explain. I have the stopwatch. (fail, out of time)

## Review pool: Big Spender

[REV_SPN_HI_010] BIG SPENDER: Bravo, bravo! Do it again! Five stars! (4 to 5 stars)
[REV_SPN_HI_020] BIG SPENDER: You sailed through that tunnel like silk. Darling. (4 to 5 stars)
[REV_SPN_HI_030] BIG SPENDER: A performance! I tipped in applause. And Cheddar. (4 to 5 stars)
[REV_SPN_MID_010] BIG SPENDER: Competent. Dull. I wanted a sprint and a sparkle. Three stars. (3 stars)
[REV_SPN_MID_020] BIG SPENDER: The pace was fine. The sparkle was missing. (3 stars)
[REV_SPN_MID_030] BIG SPENDER: Prompt. Polite. I wanted a sprint. Three stars. (3 stars)
[REV_SPN_LO_010] BIG SPENDER: Slowly. In my tunnel. I could have walked. Two stars. (1 to 2 stars)
[REV_SPN_LO_020] BIG SPENDER: No hurry at all. I have seen more speed in a lift. (1 to 2 stars)
[REV_SPN_LO_030] BIG SPENDER: Slow. In my tunnel. I felt every minute. Two stars. (1 to 2 stars)
[REV_SPN_LO_040] BIG SPENDER: A dented box! I tip for speed and sparkle. Two stars. (1 to 2 stars)
[REV_SPN_FAIL_010] BIG SPENDER: A spectacular explosion. I clapped. One star. (fail, blown up)
[REV_SPN_FAIL_030] BIG SPENDER: Late. Unforgivable. Though it was an entrance. One star. (fail, out of time)

## Review pool: Hangry Hordes

[REV_HRD_HI_010] HANGRY HORDES: PIZZA! PIZZA! PIZZA! FIVE STARS!!! (4 to 5 stars)
[REV_HRD_HI_020] HANGRY HORDES: AGAIN! AGAIN! GO POP THE SHIPS AGAIN! (4 to 5 stars)
[REV_HRD_HI_030] HANGRY HORDES: BEST DAY! BEST DAY! BEST DAY! (4 to 5 stars)
[REV_HRD_MID_010] HANGRY HORDES: Pizza is here! Three stars! One for each of us! (3 stars)
[REV_HRD_MID_020] HANGRY HORDES: Yum! Where is the pop? Three stars! (3 stars)
[REV_HRD_LO_010] HANGRY HORDES: Too slow! TOO SLOW! TWO STARS! (1 to 2 stars)
[REV_HRD_LO_020] HANGRY HORDES: No pop. No fast. No fun. Two stars. Sniff. (1 to 2 stars)
[REV_HRD_FAIL_010] HANGRY HORDES: BOOM! BOOM! AGAIN! One star! (fail, blown up)
[REV_HRD_FAIL_030] HANGRY HORDES: WAAAAAH! PIZZA! WAAAAAH! One star! (fail, out of time)

## Review pool: Sleepy Hermit

[REV_HRM_HI_010] SLEEPY HERMIT: Oh, is it Tuesday? Lovely. Five stars, dear. (4 to 5 stars)
[REV_HRM_HI_020] SLEEPY HERMIT: Thank you, dear. Take a mint. Take two. (4 to 5 stars)
[REV_HRM_HI_030] SLEEPY HERMIT: I do not remember ordering. I remember loving it. (4 to 5 stars)
[REV_HRM_MID_010] SLEEPY HERMIT: Hm? Oh, hello. Three stars. Nice flying. (3 stars)
[REV_HRM_MID_020] SLEEPY HERMIT: Nice and quiet. I only woke up a bit. (3 stars)
[REV_HRM_LO_010] SLEEPY HERMIT: Oh my. So loud. Two stars. Thank you anyway. (1 to 2 stars)
[REV_HRM_LO_020] SLEEPY HERMIT: A bit of a bump, dear. Lovely pizza, though. (1 to 2 stars)
[REV_HRM_FAIL_010] SLEEPY HERMIT: Oh dear, you went pop. One star. The system makes me. (fail, blown up)
[REV_HRM_FAIL_030] SLEEPY HERMIT: You are late? I only just woke. One star. Thank you. (fail, out of time)

## Review pool: Cheapskate

[REV_CHP_HI_010] CHEAPSKATE: Ugh. Five stars. Do not tell anyone I said that. (4 to 5 stars)
[REV_CHP_HI_020] CHEAPSKATE: Four stars. I am sulking. It was good. (4 to 5 stars)
[REV_CHP_HI_030] CHEAPSKATE: It was perfect. I hate that. Still four stars. (4 to 5 stars)
[REV_CHP_MID_010] CHEAPSKATE: Hmm. Three pepperonis. I paid for four. Three stars. (3 stars)
[REV_CHP_MID_020] CHEAPSKATE: On time, so no free pizza. Three stars. Disappointed. (3 stars)
[REV_CHP_LO_010] CHEAPSKATE: A scratch on the box! I want a discount. Two stars. (1 to 2 stars)
[REV_CHP_LO_020] CHEAPSKATE: I counted the cheese. It is short. One star. (1 to 2 stars)
[REV_CHP_FAIL_010] CHEAPSKATE: Oh no. What a shame. Free pizza? Hooray! One star. (fail, blown up)
[REV_CHP_FAIL_030] CHEAPSKATE: Late! Free! I have photos! One star, with joy. (fail, out of time)

## Review pool: Critic

[REV_CRT_HI_010] CRITIC: A bold landing, if reckless. Four stars. Bravo. (4 to 5 stars)
[REV_CRT_HI_020] CRITIC: Poetry in pepperoni. The courier danced. Five stars. (4 to 5 stars)
[REV_CRT_HI_030] CRITIC: A taut, tidy flight. The pizza was a footnote. Five. (4 to 5 stars)
[REV_CRT_MID_010] CRITIC: Competent. Safe. Forgettable, like the pizza. Three stars. (3 stars)
[REV_CRT_MID_020] CRITIC: The first act soared. The third act dented. Three stars. (3 stars)
[REV_CRT_LO_010] CRITIC: I give it two stars. One for the speed. (1 to 2 stars)
[REV_CRT_LO_020] CRITIC: A sloppy, scattershot flight. The hull wept. Two stars. (1 to 2 stars)
[REV_CRT_FAIL_010] CRITIC: A short run. A loud ending. One star. Do not clap. (fail, blown up)
[REV_CRT_FAIL_030] CRITIC: Never arrived. A tragedy in one minute. One star. (fail, out of time)

## Review pool: fails, blown up

[REV_FAILBOOM_010] CUSTOMER: Never arrived. Courier exploded. Would not recommend. Was entertaining. (fail)
[REV_FAILBOOM_020] CUSTOMER: A cloud of toppings drifted past my window. One star. (fail)
[REV_FAILBOOM_030] CUSTOMER: The pod landed on my lawn waving a sign. REVIEW ME. (fail)
[REV_FAILBOOM_040] CUSTOMER: There was a bang. Then pepperoni rain. Not pizza. (fail)
[REV_FAILBOOM_050] CUSTOMER: The courier waved from a pizza-box pod. One star. Brave. (fail)
[REV_FAILBOOM_060] CUSTOMER: I ordered a pizza. I got a firework. One star. (fail)
[REV_FAILBOOM_070] CUSTOMER: A box arrived. Inside: confetti. Possibly pizza. One star. (fail)
[REV_FAILBOOM_080] CUSTOMER: Delivered in several pieces, none of them pizza-shaped. (fail)

## Review pool: fails, out of time

[REV_FAILTIME_010] CUSTOMER: Late. Free pizza. Still no pizza. One star. (fail)
[REV_FAILTIME_020] CUSTOMER: Eventually, nothing. One star. (fail)
[REV_FAILTIME_030] CUSTOMER: I waited. The door waited. Nobody came. (fail)
[REV_FAILTIME_040] CUSTOMER: The timer ran out. So did my patience. One star. (fail)
[REV_FAILTIME_050] CUSTOMER: Plorzod's Guarantee: Late Is Free. I am still hungry. (fail)
[REV_FAILTIME_060] CUSTOMER: The courier was in a tunnel for ever. One star. (fail)

## Route map: Mort

[MRT_010] MORT: Pick a tunnel. Sign the sheet. The sheet is full. (route map open)
[MRT_020] MORT: Four tunnels. All of them tunnels. (route map open)
[MRT_030] MORT: Your rating is up. I do not care. Well done. (rating up)
[MRT_040] MORT: Another route. I will log it. The log is also full. (route selected)

# UI Text

## HUD: timer and progress

[UI_HUD_TIMER] Time
[UI_HUD_DISTANCE] Distance
[UI_HUD_DISTANCE_UNIT] m
[UI_HUD_PROGRESS] Route
[UI_HUD_DROP_RING] Drop Ring
[UI_HUD_TIMER_LOW] Hurry Up!
[UI_HUD_COUNTDOWN_3] 3
[UI_HUD_COUNTDOWN_2] 2
[UI_HUD_COUNTDOWN_1] 1
[UI_HUD_COUNTDOWN_GO] Go!

## HUD: pizza condition, scrap and laser coil

[UI_HUD_HULL] Pizza condition
[UI_HUD_HULL_CRITICAL] Pizza Critical
[UI_HUD_PIZZA_DMG_1] Cheese Slid!
[UI_HUD_PIZZA_DMG_2] Toppings Everywhere!
[UI_HUD_PIZZA_DMG_3] Folded in Half!
[UI_HUD_SCRAP] Scrap
[UI_HUD_SCRAP_POP] Scrap!
[UI_HUD_LASER_COIL] Laser Coil
[UI_HUD_LASER_OVERHEATED] Overheated
[UI_HUD_LASER_COOLED] Coil Cool
[UI_HUD_HIT_SPARK] Hit!

## HUD: Enforcers, beams, parry and lockdown

[UI_HUD_CAPTURE_BROKEN] Beam Broken
[UI_HUD_BEAM_CHARGING] Beam Charging
[UI_HUD_BEAM_INCOMING] Tractor Beam Incoming!
[UI_HUD_BEAM_TIME_PARRY] PARRY... NOW!
[UI_HUD_PERFECT_PARRY] PERFECT PARRY!
[UI_HUD_PARRY_MISS] Parry Missed
[UI_HUD_LOCKDOWN] Tractor Lockdown!
[UI_HUD_MASH_BOOST] MASH BOOST!
[UI_HUD_OR_WARP] or WARP (X)
[UI_HUD_BREAK_FREE] Break Free
[UI_HUD_BEAM_SNAPPED] Beam Snapped!
[UI_HUD_ENFORCER_KILL] Enforcer Down!
[UI_HUD_ENCOUNTER_AHEAD] Enforcers Ahead!
[UI_HUD_ENFORCER_NEAR] Enforcer
[UI_HUD_OFF_LIMITS] Not shootable. Sorry.

## HUD: Enforcer encounter signs

[UI_ENC_SIGN_SLOW_DOWN] SLOW DOWN
[UI_ENC_SIGN_HELP] WE ARE HERE TO HELP
[UI_ENC_SIGN_STAKEOUT] NOT A STAKEOUT
[UI_ENC_SIGN_STATION] Tunnel Enforcement Station
[UI_ENC_SIGN_ROADBLOCK] Roadblock: please enjoy the gap
[UI_ENC_SIGN_RAMP] Patrol merging. Please enjoy it.

## HUD: reticle and lock-on

[UI_HUD_LOCK_ON] Lock-On
[UI_HUD_LOCKED] Locked!
[UI_HUD_LOCK_LOST] Lock Lost
[UI_HUD_BOOST_REFILL] Boost Refill!
[UI_HUD_SPEED_LOST] Slowed Down!
[UI_OPT_RETICLE_NUDGE] Reticle Nudge
[UI_OPT_SLOWMO] Bullet Time

## HUD: style drive and Warp

[UI_HUD_STYLE] Style Drive
[UI_HUD_STYLE_READY] Ready
[UI_HUD_STYLE_CHARGING] Charging
[UI_HUD_NEAR_MISS] Near Miss!
[UI_HUD_CHAIN] Chain
[UI_HUD_PERFECT_DODGE] Perfect Dodge!
[UI_HUD_NO_BOOST] Not Enough Boost!
[UI_HUD_STYLE_LOST] Style Lost!
[UI_HUD_WARP_BANKED] Warp Charged! (X)
[UI_HUD_STYLE_FULL] Warp Banked
[UI_ABILITY_WARP_NAME] Warp
[UI_ABILITY_WARP_DESC] Jump ahead along the tunnel. Do not look down.

## Control hints

[UI_CTRL_WARP] Warp (X / F)
[UI_CTRL_PARRY] Parry (Y / R)
[UI_CTRL_RETRY] Retry (Back / Backspace)
[UI_CTRL_MASH_BOOST] Mash Boost (B / Left Shift)
[UI_OPT_MASH_ASSIST] Hold to Break Free

## HUD: boost and flight (live in v2)

[UI_HUD_BOOST] Boost
[UI_HUD_BOOST_READY] Boost Ready
[UI_HUD_BOOST_EMPTY] Boost Empty
[UI_HUD_BOOST_RECHARGING] Recharging
[UI_HUD_EXTRA_CRISPY] Extra Crispy!
[UI_HUD_EXTRA_CRISPY_EXTENDED] Extra Crispy +1.5s
[UI_HUD_COOLING_DOWN] Cooling Down
[UI_HUD_RING_BOOST] +10% Boost
[UI_HUD_RING] Pepperoni Ring
[UI_HUD_GATE] Boost Gate
[UI_HUD_THRUST_UP] Thrust Up
[UI_HUD_THRUST_DOWN] Thrust Down
[UI_CTRL_THRUST_UP] Thrust Up (hold)
[UI_CTRL_THRUST_DOWN] Thrust Down (hold)
[UI_HUD_BARREL_ROLL] Barrel Roll!
[UI_HUD_ALT_ABOVE] above
[UI_HUD_ALT_BELOW] below
[UI_HUD_ALT_LEVEL] level

## HUD: radio subtitle speakers

[UI_BARK_SPEAKER_AUTO] Auto-Plorzod
[UI_BARK_SPEAKER_PLORZOD] Peppy Plorzod
[UI_BARK_SPEAKER_ENFORCER] Enforcer
[UI_BARK_SPEAKER_MORT] Mort

## Order card

[UI_ORDER_TITLE] New Order
[UI_ORDER_CUSTOMER] Customer
[UI_ORDER_PIZZA] Pizza
[UI_ORDER_DESTINATION] Destination
[UI_ORDER_ROUTE] Route
[UI_ORDER_FARE] Fare
[UI_ORDER_TIME_LIMIT] Time Limit
[UI_ORDER_LAUNCH] Launch

## Fail screens

[UI_FAIL_TITLE_BOOM] Blown Up
[UI_FAIL_TITLE_TIME] Out of Time
[UI_FAIL_SUB_BOOM] Your pod ejected. It waved. Nobody saw.
[UI_FAIL_SUB_TIME] Late Is Free. The pizza is free. You are not.
[UI_FAIL_RETRY] Retry
[UI_FAIL_QUIT] Route Map
[UI_FAIL_RETRY_HINT_V2] Press Back or Backspace to retry
[UI_FAIL_STAMP] FREE PIZZA

## Review card

[UI_REVIEW_TITLE] Customer Review
[UI_REVIEW_BY] Reviewed by
[UI_REVIEW_STARS] Stars
[UI_REVIEW_TAGS] Tags
[UI_REVIEW_SCORE] Score
[UI_REVIEW_TIME_LEFT] Time Left
[UI_REVIEW_PIZZA_CONDITION] Pizza condition
[UI_REVIEW_SCRAP] Scrap Salvaged
[UI_REVIEW_SCRAP_VALUE] Sale Value (Cheddar)
[UI_REVIEW_SCRAP_NOTE] Selling opens at the Garage.
[UI_REVIEW_DRIVER_RATING] Driver Rating
[UI_REVIEW_RATING_UP] Rating Up
[UI_REVIEW_RATING_DOWN] Rating Down
[UI_REVIEW_BEST] Best Review Yet!
[UI_REVIEW_CONTINUE] Continue
[UI_REVIEW_TAG_FAST] Fast
[UI_REVIEW_TAG_CLEAN] Clean flying
[UI_REVIEW_TAG_PEPPERONI] Smelled of pepperoni
[UI_REVIEW_TAG_DENTED] Dented box
[UI_REVIEW_TAG_EXPLODED] Exploded
[UI_REVIEW_TAG_LATE] Late
[UI_REVIEW_TAG_JUST_IN_TIME] Just in time
[UI_REVIEW_TAG_TOASTY] Still warm
[UI_REVIEW_TAG_PRISTINE] Perfect pie
[UI_REVIEW_TAG_SOGGY] Soggy
[UI_REVIEW_TAG_FOLDED] Folded in half

## Payout screen

[UI_PAYOUT_TITLE] Delivery Report
[UI_PAYOUT_FARE] Fare
[UI_PAYOUT_TIP] Tip
[UI_PAYOUT_MULTIPLIER] Driver Rating Bonus
[UI_PAYOUT_TOTAL] Total
[UI_PAYOUT_CURRENCY] Cheddar
[UI_PAYOUT_FAIL_NOTE] Failed: no fare, no tip.
[UI_PAYOUT_LATE_NOTE] Late: no fare, no tip.
[UI_PAYOUT_RESTART_V2] Press Back or Backspace to restart

## Menus: general

[UI_MENU_START] Start Game
[UI_MENU_BACK] Back
[UI_MENU_LAUNCH] Launch
[UI_MENU_SELECT] Select
[UI_MENU_QUIT] Quit

## Menus: Profile

[UI_MENU_PROFILE] Profile
[UI_MENU_PROFILE_RATING] Courier Excellence Index
[UI_MENU_PROFILE_ELITE] Elite*
[UI_MENU_PROFILE_ELITE_NOTE] *Anything over 3.0 is elite.
[UI_MENU_PROFILE_HISTORY] Recent Reviews
[UI_MENU_PROFILE_BEST] Best Review
[UI_MENU_PROFILE_WORST] Worst Review
[UI_MENU_PROFILE_TREND] Trend
[UI_MENU_PROFILE_NAME] Courier Name
[UI_MENU_PROFILE_RANK] Rank
[UI_MENU_PROFILE_TOP_RATED] Top Rated*

## Menus: Garage

[UI_MENU_GARAGE] Garage
[UI_MENU_GARAGE_UPGRADES] Upgrades
[UI_MENU_GARAGE_PAINT] Paint and Parts
[UI_MENU_GARAGE_WARDROBE] Wardrobe
[UI_MENU_GARAGE_BUY] Buy
[UI_MENU_GARAGE_OWNED] Owned
[UI_MENU_GARAGE_EQUIP] Equip
[UI_MENU_GARAGE_EQUIPPED] Equipped
[UI_MENU_GARAGE_BROKE] Not enough Cheddar
[UI_MENU_GARAGE_SCRAP] Sell Scrap
[UI_MENU_GARAGE_SCRAP_SELL] Sell All Scrap
[UI_MENU_GARAGE_SCRAP_HAVE] Scrap in the hold
[UI_MENU_GARAGE_WRENCH] Wrench-Wrench says nothing. Both of them.
[UI_UPGRADE_ENGINE] Engine
[UI_UPGRADE_BOOST] Boost Tank
[UI_UPGRADE_STEERING] Steering
[UI_UPGRADE_BRAKES] Brakes
[UI_UPGRADE_HULL] Hull Plating
[UI_UPGRADE_LASER_COIL] Laser Coil
[UI_UPGRADE_STYLE_CAP] Style Capacitor
[UI_UPGRADE_SCRAP_MAGNET] Scrap Magnet

## Menus: Route map

[UI_MENU_ROUTE_MAP] Route Map
[UI_MENU_ROUTE_BEST] Best
[UI_MENU_ROUTE_NEW] New!
[UI_MENU_ROUTE_LOCKED] Locked
[UI_MENU_ROUTE_JUNCTION] Junction
[UI_MENU_ROUTE_ALSO] (also Plorzod's)

## Junction names

[UI_JUNCTION_CRUST_NAME] Crust Junction
[UI_JUNCTION_MOZZARELLA_NAME] Mozzarella Merge
[UI_JUNCTION_PINEAPPLE_NAME] Pineapple Fork
[UI_JUNCTION_PINEAPPLE_DESC] Disputed. Both sides say it is a Plorzod's.
[UI_JUNCTION_ANCHOVY_NAME] Anchovy Avenue
[UI_JUNCTION_ANCHOVY_DESC] Banned in four systems. Still open.
[UI_JUNCTION_STUFFED_NAME] Stuffed Crust Roundabout
[UI_JUNCTION_GORGONZOLA_NAME] Gorgonzola Gap Interchange
[UI_JUNCTION_SIGN_1] Plorzod's: Next Exit, Every Exit.
[UI_JUNCTION_SIGN_2] Turn left at the Plorzod's. Then the other Plorzod's.
[UI_JUNCTION_SIGN_3] Junction 8 (also Plorzod's)
[UI_JUNCTION_SIGN_4] Emergency exit (a painting of an exit)

## Tunnel names

[UI_TUNNEL_CHEDDAR_NAME] Cheddar Reach Run
[UI_TUNNEL_CHEDDAR_DESC] Wide and gentle. Waving lawns, loose gnomes. Start here.
[UI_TUNNEL_SAUCE_NAME] Sauce Nebula Bypass
[UI_TUNNEL_SAUCE_DESC] Red, steamy and winding. Heavier traffic, bigger cruisers.
[UI_TUNNEL_RINGS_NAME] Pepperoni Rings Loop
[UI_TUNNEL_RINGS_DESC] Coils around a ringed giant. Gate chains and angry Enforcers.
[UI_TUNNEL_GAP_NAME] Gorgonzola Gap Interchange
[UI_TUNNEL_GAP_DESC] The busiest tunnel. Oncoming lanes. Everyone tips. Everyone yells.

## Customer type names

[UI_CUSTTYPE_CLOCK] The Clock-Watcher
[UI_CUSTTYPE_SPENDER] The Big Spender
[UI_CUSTTYPE_HORDES] The Hangry Hordes
[UI_CUSTTYPE_HERMIT] The Sleepy Hermit
[UI_CUSTTYPE_CHEAP] The Cheapskate
[UI_CUSTTYPE_CRITIC] The Critic

# Retired (v1)

Superseded by the v2 redesign (T-062). Kept so IDs never change and existing code and tests keep working. Do not use these in new content.

## Retired: dispatch v1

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

## Retired: tip tiers and pickup HUD

[UI_TIER_BLAZING] Blazing
[UI_TIER_HOT] Hot
[UI_TIER_WARM] Warm
[UI_TIER_LUKEWARM] Lukewarm
[UI_TIER_LATE] Late
[UI_STAMP_FREE_PIZZA] FREE PIZZA
[UI_HUD_TIP] Tip
[UI_HUD_WARP] Warp Charge
[UI_HUD_WARP_READY] Warp Ready
[UI_HUD_WARP_EMPTY] No Charge
[UI_HUD_PICKUP] Pick Up
[UI_HUD_DELIVER] Deliver
[UI_HUD_TIMER_IDLE] Timer starts at pickup
[UI_HUD_PAR] Par
[UI_HUD_QUICK_PICKUP] Quick Pickup!
[UI_HUD_PICKED_UP] Picked Up!
[UI_HUD_WRONG_SHOP] Wrong shop
[UI_ORDER_PICKUP] Pick Up At
[UI_PAYOUT_QUICK] Quick Pickup Bonus
[UI_REPORT_QUICK_PICKUPS] Quick Pickups

## Retired: greybox shop names

[UI_SHOP_CRATER_NAME] Crater Rim Branch
[UI_SHOP_CRATER_DESC] Bolted into a crater floor. Dive past the rim to find the hatch.
[UI_SHOP_ORBIT_NAME] Hover Hut
[UI_SHOP_ORBIT_DESC] Floats mid-sky, hatch facing the wrong way. Swing wide, then line up.
[UI_SHOP_SKYLINE_NAME] Skyline Slice
[UI_SHOP_SKYLINE_DESC] Perched on the tallest rock in town. Climb high, then drop through.
[UI_SHOP_CELLAR_NAME] The Cellar
[UI_SHOP_CELLAR_DESC] The hatch is on the underside. Dive under it, then pull up through.

## Retired: greybox customer names

[UI_CUST_PENNANT_NAME] The Pennant Family
[UI_CUST_PENNANT_DESC] Live on top of a flagpole. They wave a pizza box like a flag.
[UI_CUST_BASIN_NAME] Madame Snoozle
[UI_CUST_BASIN_DESC] Dozes at the bottom of a deep basin. Dive in quietly. Take a mint.
[UI_CUST_GULLY_NAME] The Blorp Triplets
[UI_CUST_GULLY_DESC] Three small aliens in a gully, chanting PIZZA! PIZZA! PIZZA!
[UI_CUST_SPIRE_NAME] Mr. Nix Dobbins
[UI_CUST_SPIRE_DESC] Counts pepperonis from a tall spire. Secretly hopes you are late.

## Retired: M2 round 2 (T-069)

Replaced by the telegraphed tractor beam countdown and the removal of camera pan. Kept so IDs never change and existing code and tests keep working. Do not use these in new content.

[UI_HUD_CAPTURE_RING] Tractor Beam
[UI_HUD_CAPTURE_WARNING] Tractor Beam! Roll out!
[UI_OPT_CAMERA_PAN] Camera Pan

## Retired: M2 round 3 (T-069 build 2)

Replaced by the beam timing hint: the 0.5 second escape window after the beam fires is gone, so the evade has to happen before it fires. Kept so IDs never change and existing code and tests keep working. Do not use in new content.

[UI_HUD_BEAM_ESCAPE] Roll or Blink NOW!

## Retired: M2 round 7 (T-089)

Replaced by scrap, pizza condition, the lockdown, the parry and the Warp-only style meter. Kept so IDs never change and existing code and tests keep working. Do not use in new content. Dialogue lines in this group are also retired.

[UI_HUD_HEAT] Heat
[UI_HUD_HEAT_UP] Heat Up!
[UI_HUD_HEAT_DOWN] Cooling Off
[UI_HUD_HEAT_1] Courtesy Warning
[UI_HUD_HEAT_2] Official Concern
[UI_HUD_HEAT_3] Big Problem
[UI_HUD_BEAM_TIME_ROLL] Roll... NOW!
[UI_HUD_BEAM_DODGED] Beam Dodged!
[UI_HUD_ENFORCER_DOWN] Enforcer Down! Heat Up!
[UI_HUD_CARGO_CLOUD] Cargo Cloud! Style Up
[UI_HUD_GATE_STYLE] Boost Gate!
[UI_HUD_BARREL_ROLL_STYLE] Roll Through!
[UI_ABILITY_BLINK_NAME] Blink
[UI_ABILITY_BLINK_DESC] Pop through anything. Aim, then go.
[UI_ABILITY_CRUST_SHIELD_NAME] Crust Shield
[UI_ABILITY_CRUST_SHIELD_DESC] Crusty, fast and unbreakable for a few seconds.
[UI_FAIL_TITLE_CAPTURED] Captured
[UI_FAIL_SUB_CAPTURED] Your ticket is in the post. Sorry about the paperwork.
[UI_FAIL_RETRY_HINT] Press R or A to retry
[UI_REVIEW_STYLE] Style
[UI_REVIEW_HULL_LEFT] Hull Left
[UI_REVIEW_HEAT_PEAK] Heat Peak
[UI_REVIEW_CIVILIANS_HIT] Ships Hit
[UI_REVIEW_TAG_STYLISH] Stylish
[UI_REVIEW_TAG_RECKLESS] Reckless
[UI_REVIEW_TAG_COUSIN] Hit my cousin
[UI_REVIEW_TAG_TRIGGER] Trigger happy
[UI_REVIEW_TAG_PEACEFUL] Shot nobody
[UI_REVIEW_TAG_NO_FLAIR] No flair
[UI_REVIEW_TAG_ESCORT] Police escort
[UI_REVIEW_TAG_ARRESTED] Arrested
[UI_PAYOUT_RESTART] Press R to restart
[UI_MENU_GARAGE_ABILITIES] Style Abilities
[UI_UPGRADE_HEAT_SINK] Heat Sink
[UI_HUD_STYLE_LOCKED] Locked

[DSP_720] AUTO-PLORZOD: The Enforcers have you. We will say you are on a break. (captured)
[DSP_730] AUTO-PLORZOD: Captured. Please enjoy your ticket. It is laminated. (captured)
[PLZ_060] PLORZOD: Arrested? Free advertising! Wave at the cameras! (captured)
[BRK_H1_050] ENFORCER UNIT 7: That ship had a driver. A ticket is being written. (heat 1)
[BRK_H3_070] ENFORCER UNIT 12: Whatever you do, do not roll just as it fires. That would be hard for me. (heat 3, beam)
[BRK_CAP_010] ENFORCER UNIT 7: Got you. Thank you for your cooperation. (capture)
[BRK_CAP_020] ENFORCER UNIT 12: I caught one! Unit 7, I caught one! (capture)
[BRK_CAP_030] ENFORCER UNIT 7-AND-A-HALF: You are under arrest. The pizza may go. (capture)
[BRK_CAP_040] ENFORCER UNIT 7: Your ticket will be mailed. It is already in the mail. (capture)
[BRK_CAP_050] ENFORCER UNIT 7: We will take it from here. Please surrender the mint. (capture)
[REV_GEN1_010] CUSTOMER: One star. The courier hit my cousin. He is fine. He is angry. (1 star)
[REV_GEN1_020] CUSTOMER: Arrived in a bucket. One star. Do not ask. (1 star)
[REV_GEN1_030] CUSTOMER: One star. The pizza was hot. The courier was on fire. (1 star)
[REV_GEN1_040] CUSTOMER: Everything arrived. Nothing was right. (1 star)
[REV_GEN1_050] CUSTOMER: The trip summary says 47 ships shot. I want a refund. (1 star)
[REV_GEN1_060] CUSTOMER: One star. Wrong planet. Wrong pizza. Right to complain. (1 star)
[REV_GEN2_010] CUSTOMER: Two stars. The courier clipped a cruiser. I saw it. (2 stars)
[REV_GEN2_020] CUSTOMER: Arrived. Shaken. Not stirred. The pizza, I mean. (2 stars)
[REV_GEN2_030] CUSTOMER: Late-ish. Free-ish. Still not happy-ish. (2 stars)
[REV_GEN2_040] CUSTOMER: The Enforcers followed the courier to my door. Rude. (2 stars)
[REV_GEN2_050] CUSTOMER: Why is there a gnome in my box? (2 stars)
[REV_GEN2_060] CUSTOMER: The courier waved. I did not wave back. Two stars. (2 stars)
[REV_GEN3_010] CUSTOMER: Three stars. It was pizza. It was here. (3 stars)
[REV_GEN3_020] CUSTOMER: Fine. The box was dented. So was the courier. (3 stars)
[REV_GEN3_030] CUSTOMER: Average. Elite, by Plorzod's standards. (3 stars)
[REV_GEN3_040] CUSTOMER: On time. No notes. No joy. Three stars. (3 stars)
[REV_GEN3_050] CUSTOMER: It came. I ate. I felt something. Not sure what. (3 stars)
[REV_GEN3_060] CUSTOMER: Fast enough. Safe enough. Interesting enough. (3 stars)
[REV_GEN4_010] CUSTOMER: Four stars. Very fast. One slice looked scared. (4 stars)
[REV_GEN4_020] CUSTOMER: Good flying! The cheese slid but I did not mind. (4 stars)
[REV_GEN4_030] CUSTOMER: Nearly perfect. Knocked one star off for the noise. (4 stars)
[REV_GEN4_040] CUSTOMER: Quick and cheerful. Would order again, from a safe distance. (4 stars)
[REV_GEN4_050] CUSTOMER: Arrived with seconds to spare. My heart did not. (4 stars)
[REV_GEN4_060] CUSTOMER: Solid. A little reckless. I will allow it. (4 stars)
[REV_GEN5_010] CUSTOMER: Five stars. Still hot-ish! I will order again. Probably. (5 stars)
[REV_GEN5_020] CUSTOMER: Arrived before I knew I was hungry. Amazing. (5 stars)
[REV_GEN5_030] CUSTOMER: The courier flew through the sauce storm sideways. Wow. (5 stars)
[REV_GEN5_040] CUSTOMER: Perfect. Fast. Tidy. Where is the catch? (5 stars)
[REV_GEN5_050] CUSTOMER: Best Plorzod's delivery ever. Low bar. Still. (5 stars)
[REV_GEN5_060] CUSTOMER: I clapped. My dog clapped. We do not know how. (5 stars)
[REV_GEN5_070] CUSTOMER: The courier saved my evening and possibly a moon. (5 stars)
[REV_FAILCAP_010] CUSTOMER: The Enforcers have my pizza. I have a ticket. (fail)
[REV_FAILCAP_020] CUSTOMER: The courier was arrested for Driving While Hungry. One star. (fail)
[REV_FAILCAP_030] CUSTOMER: Never arrived. Courier in a tractor beam. Waved. (fail)
[REV_FAILCAP_040] CUSTOMER: The police ate it. I heard. One star. (fail)
[REV_FAILCAP_050] CUSTOMER: Do not blame the courier. Blame the 47 ships. One star. (fail)
[REV_FAILCAP_060] CUSTOMER: The Enforcers apologised. Politely. No pizza. One star. (fail)
[REV_CLK_FAIL_020] CLOCK-WATCHER: Arrested at 1:12. I timed the arrest. Slow. (fail, captured)
[REV_SPN_FAIL_020] BIG SPENDER: Arrested in a cape? Fabulous. No pizza. One star. (fail, captured)
[REV_HRD_FAIL_020] HANGRY HORDES: WHERE IS PIZZA? THE POLICE HAVE PIZZA! (fail, captured)
[REV_HRM_FAIL_020] SLEEPY HERMIT: The nice police have you. One star. I am sorry, dear. (fail, captured)
[REV_CHP_FAIL_020] CHEAPSKATE: Arrested? I mean, oh dear. I will keep the pizza. (fail, captured)
[REV_CRT_FAIL_020] CRITIC: Arrested in act two. The drama writes itself. One star. (fail, captured)
