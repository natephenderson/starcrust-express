# Warp tunnel look (T-063, approved by Nate 2026-11-24)

Nate: "Keep the lane deck for now." The approved look is the ribbed glowing tube from round 1 frame C with frame D's galaxy sky. The frames in this folder are the r2_* picks below. The work/ paths further down are the Concept Artist's working files and are not in the repo.

# T-063 round 2: ribbed tunnel with D's galaxy sky, plus junction start

Brief: mix of frame C (dense glowing ribbed tube, lanes on floor) and frame D's sky palette; one frame in a bend; redo the Plorzod's junction start (several glowing tunnels meeting, Crust Bucket launching into a tunnel mouth, no cars or town).

## How these were made (important)
SDXL txt2img kept drawing open roads and town streets instead of tubes (6 batches, see work/T-063/concept/r2_*). So I built the tube geometry procedurally (true perspective rings, so bends are correct) and used SDXL only for the galaxy skies (r2_sky). Files: work/T-063/round2/tube.py and junction.py. The tube frames therefore double as a rib/lane layout reference for the 3D build. Ship is the approved Crust Bucket rear view, cut out, sign blanked.

## Picks (all in work/T-063/round2/)
1. r2_frame1_straight.png: straight tube. Pink ribs with an orange major rib every 3rd, cream hot core line, cyan edge strips, pink lane dashes, nebula and teal/cream planets between the ribs.
2. r2_frame2_bend.png: sharp left bend. The key readability test: ribs keep wrapping the full circle, the far end of the tube shows its curve, and the next section of tube is seen through the glass. Reads as a tube.
3. r2_frame3_sbend.png: S-bend (right then left), different sky (teal ringed planet, dark starfield band). Shows winding.
4. r2_frame4_junction.png: junction start. Plorzod's on the left with a pizza slice sign, launch ramp with chevrons, Crust Bucket on the ramp, big orange hub ring with the launch tunnel mouth, four more ribbed tunnels branching off the hub into the nebula. No cars, no street.

## Notes for 3D / materials
Scale: tube inner radius = 1.0 R. Deck (floor) sits 0.58 R below centre, 1.62 R wide, 4 lanes.
- Rib spacing: one rib every 0.5 R along the tube (about 2 ribs per tube radius). Every 6th rib (3 R) is a bigger "major" rib in orange.
- Minor rib: radial thickness 0.07 R, depth along tube 0.06 R. Major rib: thickness 0.12 R, depth 0.10 R.
- Rib colours: minor face #FF4FA8, minor shade #C42882. Major face #FF8A2A, major shade #D65C18. Hot core line (emissive, thin line on the inner face) #FFF0C8. Outline #1A1020. Rib emissive glow: pink #FF50BE, orange #FF963C; soft bloom about 14 px at 1080p.
- Glass shell (between ribs): nearly clear, faint violet tint #8C78E6 at about 25% opacity (matches ShellOpacity 0.25); thin longitudinal rails every 60 degrees in the same violet (#8C78E6 to #967DE6).
- Distance haze: ribs and floor blend toward #FFBEDC by up to 55% at 40+ R.
- Lanes: deck base #3A1F5C with alternate lanes #4A2870; edge glow strips cyan #27E6D6 (0.14 R wide); lane dividers dashed pink #FF4FA8 (0.05 R wide, dash = 0.75 R, gap = 0.75 R). Underside of deck #241238.
- Sky (sampled from the r2_sky plates): magenta nebula #D9399D, deep magenta #972274, plum #5D1853, pink #E361B0 and #B73693, light pink #EEB3C4, pale cream planet #EAC6B9 / #B6C5CA, teal planet #6CB8BA (brighter teal #27E6D6 for accents), dark starfield bands #130A20 to #20132E, stars white #FFFFFF.
- Junction: hub ring orange #FF8A2A on shade #D65C18 with cream stripe #FFF0C8 and pale yellow studs #FFEC8C; ramp deck as the lane colours, chevrons #FF4FA8, ramp edge strips cyan; shop body hull orange #F39A1E, shade #E97C1B, window glow #FFEC8C, roof purple #87379A, pizza slice sign #FACB2C with red pepperoni #C84226 and crust #DE663B.

## Known flaws
- These are composed from procedural geometry plus SDXL sky plates, not a single painted image, so the sky has a little painterly softness next to the flat tube shapes; the 3D cel shader will unify it.
- Ship is a flat cutout (rear view, slightly banked in bends), with a simple blob shadow and thruster glows. A faint scar remains on the blanked sign. The 3D Artist should leave the topper sign blank or use the approved topper.
- Distant tube sections in the bend frames end abruptly (render limit); the in-game tube continues.
- Junction shop is simplified flat shapes (dome, window band, pizza slice sign), placeholder for the approved Plorzod's design; side tubes read a bit like coils because their ribs overlap when seen end-on. SDXL cannot give the sky, tubes and shop together without drawing a town, so the frame shows layout and colour only.
- The sky plates contain no text; the pizza sign is blank by design.

## Prompts and seeds
- Sky plates (r2_sky seed 1639334503 images 1, 3, 4): "deep space sky only, magenta and pink nebula clouds, teal planets and pale cream planets with rings, dark starfield bands between the clouds, no ground, no road, no buildings, no horizon, wide empty space background". Frame1 uses image 3, frame2 image 1, frame3 image 4, junction image 1 (all cropped to the top 62-68%).
- Rejected txt2img attempts: r2_straight (1569010462), r2_tubeA (759231595), r2_bend (855866267), r2_junction (783583667), r2_shop (1706310856); kept only as record.
