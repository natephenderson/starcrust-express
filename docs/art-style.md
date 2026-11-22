# Art style guide (fill in per game; the Artist reads this every task)

- Overall look: Cartoon cel-shaded, comedic and chunky. Bold black outlines, flat saturated colour fills with 2-3 hard-edged shade steps, no soft gradients or realistic textures. Shapes are simple, rounded and readable at a glance. Crust Bucket: dented orange saucer hull, light-blue glass dome, yellow/red lit delivery-sign topper, two glowing thrusters at the back, Pip in an orange-and-red uniform with helmet and paper hat. Set against colourful purple space with stars.
- Reference images:
  - `art/reference/crust_bucket/` (Nate's approved pick `r2_toon_hero_2093208215_1.png` and the T-014 blockout renders).
  - Final approved concept (Nate, 2026-11-22): `art/reference/crust_bucket/crust_bucket_hero_A_d60_s31.png` (hero 3/4) and `art/reference/crust_bucket/crust_bucket_rear_A_d60_s32.png` (rear chase view).
  - Nate's note for the 3D model: Pip must clearly SIT inside the saucer, on a visible seat or with only his torso showing above a cockpit well. Never floating in mid-air.
- Image model prompt style: SDXL base, plain comma-separated descriptive phrases (not sentences), subject first, then colours, then setting. Proposed `concept.style_prefix`: "cartoon cel-shaded illustration, bold black outlines, flat saturated colours, bright colourful purple space with stars, comedic". For 3D-locked shots use img2img (LoadImage > VAEEncode > KSampler, denoise 0.55-0.60, 30 steps, CFG 7, dpmpp_2m karras) over a flat-colour-blocked blockout render (`work/T-015/toonprep.py`, `i2i.py`). Below 0.5 the result stays 3D-looking, above 0.65 the topper and pilot are lost. Text on signs always comes out garbled; the 3D Artist fixes it.
- Palette (sampled from the T-015 picks):
  - Hull orange `#F39A1E`, hull shade `#E97C1B`, deep orange `#DB570E`
  - Dome glass blue `#91DCEF`
  - Topper / sign yellow `#FACB2C`, thruster glow `#FAEAAF`
  - Pip uniform orange `#DE663B`, red `#C84226`
  - Outline dark brown-black `#2D2713` (use near-black `#1A1020` in game)
  - Space purple gradient `#4C2482` (top) to `#86379A` (bottom)
- Texel density: _(e.g. 512 px per metre)_
- Budgets:
  | Asset type | Triangles | Textures |
  | --- | --- | --- |
  | Small prop | 500–2,000 | 512² |
  | Large prop | 2,000–10,000 | 1024² |
  | Hero character | 30,000–60,000 | 2048² × 3 |
- Materials: Use a cel-shaded master material (stepped 2-3 band lighting via a Posterize or ramp on the diffuse term, unlit-looking flat base colours) with a post-process outline (Sobel on depth/normals, or an inverted-hull back-face mesh) in near-black, about 2-3 px at 1080p; keep glass as a flat translucent blue with a single hard highlight and emissive materials for the topper sign and thrusters.
