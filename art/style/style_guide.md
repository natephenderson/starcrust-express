# T-109 Style guide: "faded street cel" (working name)

Direction from Nate: keep cel-shading, move toward early-2000s cel-shaded street games. Inspiration only. We never recreate any existing game's city, characters, logos, signs or text, and never use its screenshots as references or img2img inputs. The only image reference allowed is our own ship (`art/reference/crust_bucket/r2_toon_hero_2093208215_1.png`), for design only.

## The look in words
A sun-bleached, lived-in sci-fi street scene built from low-poly, flat-shaded buildings and hand-painted flat textures, like a game from 2001 running at full tilt. Surfaces are flat colour with no gradients and no photo textures; grime, stains, tape, stickers and paint-over patches are painted on as flat shapes. Ink lines (T-141, T-143, approved by Nate): vehicles and characters (our ship, traffic, Enforcers) keep the bold near-black outline. The environment now has ink lines too, but thinner and in a dark olive, and thin crease lines run inside models (panel edges, rims, facets). Vehicles keep the boldest lines, so they still pop off the busy muted background. Colour is muted and sun-faded (olive, sage, teal, dusty green) so that signs in red, orange and yellow are the loudest things in the frame. Signage is everywhere: stacked, overlapping, crooked, half-peeling. The sky is painterly, with a few flat cloud shapes. Mood: cheerful, scruffy and a little neglected ("everything is slightly broken and nobody minds", Story Bible).

In our world: Peppy Plorzod's pizza chain (cheerful round mascot sign, peeling, on everything), alien-script shop signs, warp-tunnel highways (transparent tube, lane markings, galaxy outside), junctions with a drive-through launch ramp Plorzod's.

## Palette
Environment (muted, 70% of the frame):
| Role | Hex |
| --- | --- |
| Olive | `#6E6F3C` |
| Sage | `#9DAA86` |
| Teal | `#3F7F7A` |
| Dusty green | `#78996F` |
| Faded cream (walls, clouds) | `#E4D9B2` |
| Dirt brown (grime, road) | `#6B5A44` |
| Road / shadow slate | `#3E4B4C` |
| Sky (painterly, dusty) | `#7FAEB0` top, flat cloud `#EEE6CB` |

Signs and accents (loud, under 15% of the frame):
| Role | Hex |
| --- | --- |
| Sign red | `#D6392B` |
| Sign orange | `#EE7B22` |
| Sign yellow | `#F2C230` |
| Neon alien teal-pink pop (rare) | `#E8497A` |

Vehicles (kept from the approved Crust Bucket, they must stay the most saturated things on screen):
| Role | Hex |
| --- | --- |
| Crust Bucket hull orange | `#F39A1E` (shade `#E97C1B`) |
| Dome glass blue | `#91DCEF` |
| Topper yellow | `#FACB2C` |
| Enforcer stripe red / white | `#D6392B` / `#F4F1E8` |
| Outline (vehicles and characters, bold) | `#1A1020` (near-black) |
| Ink line (environment and inner creases, thin) | dark olive, as set in the T-141 post-process (not pure black) |

## Do
- Flat fills, 2 to 3 hard shade steps at most, hand-painted look, visible brush-edge shapes.
- Vehicles and characters (the ship, traffic, Enforcers, Pip): thick, near-black, consistent outline. Environment: thinner dark-olive ink lines on edges, plus thin crease lines inside models. Never let environment lines get as heavy as a vehicle outline.
- Cram the walls with signs: layered, crooked, different sizes, plenty of alien script (invented glyphs, not words).
- Make the Plorzod's mascot sign a recurring cheerful round shape (peeling, faded).
- Keep silhouettes of vehicles chunky and clear against the muted background; the player must read ship vs traffic vs Enforcer at speed.
- Chase camera: our ship is large in the lower centre of the frame, tunnel vanishes to a point ahead.
- Grime as flat painted patches (stains, scuffs, tape), not noise textures.

## Don't
- (Day variant. The night city variant allows glow on neon signs and lights only, see the section at the end.) No gradients, glows, bloom, soft shading, ambient occlusion, realistic textures, photo detail, depth-of-field blur.
- No heavy outlines on buildings, tunnel walls, signs or ground: only the thin ink lines above. No black halo around signs.
- No legible text (image models garble it; use alien glyph shapes and mascot icons; the 3D Artist fixes lettering).
- Do not copy any existing game's city, characters, logos, signs, text layouts or screenshots. No real brands.
- Do not mute the vehicles. Muted environment, loud vehicles.
- Red-and-white stripes are for Enforcer hulls only. Avoid-only hazards (large asteroids, star cruisers) use yellow-and-black hazard chevrons with a flashing yellow beacon (T-111).
- No gore, no wreckage with people in it, no realistic fire.

## Prompt blocks

### FLUX.2 [klein] 4B (local, ComfyUI)
Klein uses a Qwen3 text encoder: write plain descriptive sentences, subject first. It is distilled: 4 steps, CFG 1, no negative prompt (so say what you want, not what to avoid).

Style block (append to every prompt):
```
Style: early-2000s cel-shaded video game art. Low-poly flat-shaded buildings with hand-painted flat textures and no gradients, no gloss, no soft shading. Bold thick dark outlines on the vehicles, with thinner dark-olive ink lines on buildings, walls and ground and thin crease lines inside models. Muted sun-faded palette of olive, sage, teal and dusty green, with small bright red, orange and yellow signs as the accents. Dense cluttered signage with invented alien glyphs instead of readable words. Slightly grungy, lived-in painted surfaces with flat stains and scuffs. Painterly sky with flat cloud shapes. Clean readable shapes, game concept art.
```

### Nano Banana Pro (Gemini API)
Gemini follows instructions well and can take reference images. Write it as a direction, say what the references are for, and state exclusions explicitly.

Style block (append to every prompt):
```
Art direction: early-2000s cel-shaded street-racing video game look. Low-poly, flat-shaded environment with hand-painted flat textures, no gradients, no gloss, no soft lighting. Bold thick near-black outlines on vehicles; the environment (walls, buildings, signs, ground) has thinner dark-olive ink lines and models have thin crease lines. Muted sun-faded palette: olive, sage, teal, dusty green, cream. Red, orange and yellow appear mainly on signs. Dense, cluttered signage in invented alien script (no readable English words, no real logos). Slightly grungy, lived-in surfaces as flat painted stains and scuffs. Painterly sky with flat cloud shapes. Vehicles are the most saturated, most readable thing in the frame. Do not copy any existing game or brand.
```

Ship reference line (both tools): "The orange saucer delivery ship follows the design of the reference image (dented orange hull, light-blue glass dome, yellow and red lit delivery-sign topper on top, two thrusters at the back), but restyled in this art direction: flat colours, bold outline, no gradients."

## Readability rules (unchanged)
Ship, traffic, Enforcers, gates and the exit keep strong colour and shape coding. Environment stays quieter than any vehicle. This holds in the night variant too: the environment may glow only on signs and lights, and the vehicles stay the readable shapes.

## Night city variant (T-155, Nate approved the Director recommendations, 2026-11-30)
Gorgonzola Prime is a night city (Design Doc, Art Direction and City structure). This variant is used for the city and applies to the key locations in the approved frames in `art/reference/city/` (`r2_avenue_canyon.jpg`, `r2_alley_turn.jpg`, `r2_vertical_climb.jpg`). The day "faded street cel" look above stays the base: flat fills, hand-painted shapes, no photo detail, invented glyphs, the same vehicle designs. The night rules below override the day rules where they differ (mainly the no-glow rule). The Understreet tunnels use this variant too, with the same neon and light limits.

### What changes, in words
A dark, low-saturation street under a deep blue night sky with a few stars and flat cloud shapes. The towers are very tall and mostly dark slate, with rows of small lit windows. **The glow comes only from neon signs and lights**: neon signs, floodlight cones, window and street lights, the destination beacon, and the gameplay glows (boost gates, scrap, laser). Nothing else glows. Vehicles keep their bold near-black outline and gain a thin light rim from the nearest light, so they stay the most readable shapes in the frame. The thin dark ink lines on the environment stay (T-141, T-143, T-149).

### Night palette (Writer proposal; the Concept Artist checks the hexes against the approved frames and adjusts)
Street and buildings (dark, low saturation, about 70 percent of the frame):
| Role | Hex |
| --- | --- |
| Night sky top | `#1B1F3F` |
| Night sky low (behind towers) | `#33406B` |
| Tower slate | `#2A3946` |
| Tower slate, lit face | `#3E5260` |
| Street and road | `#1F2A33` |
| Grime and shadow | `#161C26` |
| Ink line (environment, thin) | dark blue-olive, as set in the T-141 post-process (not pure black) |

Lights and neon (the only glowing things, under 15 percent of the frame):
| Role | Hex |
| --- | --- |
| Neon cyan | `#33E0D1` |
| Neon magenta-violet | `#8A4FD8` |
| Neon red | `#E0483A` |
| Neon amber and window light | `#F6B04A` |
| Floodlight cone (flat, semi-transparent) | `#EEF0C8` |
| Beacon (per district colour) | one of the neons above |

Vehicles (unchanged from the day palette, and the loudest solid shapes): Crust Bucket hull orange `#F39A1E`, dome `#91DCEF`, topper `#FACB2C`, Enforcer red and white `#D6392B` and `#F4F1E8`, outline `#1A1020`.

### Night rules
- **Glow is limited to signs and lights.** Allowed: neon signs, floodlights (as flat cone shapes and shafts), window and street lights, the destination beacon, the Plorzod's rooftop sign, Enforcer sirens, and the gameplay glows (boost and Slice gates, scrap, laser, mega laser, Warp). Not allowed: glowing buildings, a glowing street, glowing clouds or a glow on vehicle bodies.
- **Bloom** is a restrained effect on emissive signs and lights only. It never lifts the street, the buildings or the vehicles, and it never adds a haze that lowers contrast. The no-gradient rule stays except for the floodlight cone, which may fade at its far end. Real shadow-casting lights are kept to a small count (the performance budget in the Design Doc, Art Direction).
- **The street is dark and low in saturation.** Roads, walls and kerbs sit in the dark slate range. Colour comes from the signs, the vehicles and the beacons.
- **Vehicles are the readable shapes.** Bold near-black outlines (`#1A1020`) always, plus a thin rim light on the side facing the nearest light. Vehicles stay the most saturated solid colours in the frame. Neon behind a vehicle must differ from it in colour or brightness (a cyan or violet sign behind an orange ship, never an orange sign). Enforcers keep red-and-white stripes and flashing sirens, and nothing else in the environment uses red-and-white stripes. Yellow-and-black chevrons still mean "do not shoot", and nothing else in the environment uses them.
- **Each district has its own neon and floodlight colour** (cyan, magenta-violet, amber, red, and so on), so the skyline tells the player where they are. The Plorzod's mascot sign stays the biggest recurring neon in each district.
- **Signs are shapes, not text.** Invented glyphs only, and addresses are shape codes (a colour plus a symbol).
- **Gameplay glows rank above decoration.** If a sign competes with a boost gate, the destination beacon or an Enforcer, the sign is dimmed or moved.
- **Readability check:** at speed, the ship, traffic, Enforcers, gates and the beacon are the first things the eye finds. Squint test: blur the frame and the vehicles must still read as the brightest solid shapes.

### Night prompt blocks
FLUX.2 [klein] (append to every night-city prompt, with the day style block's first sentences):
```
Style: early-2000s cel-shaded video game art, at night. A dark, low-saturation street under a deep blue night sky with a few stars and flat cloud shapes. Very tall futuristic towers in dark slate with rows of small lit windows. Glowing neon signs in cyan, violet, red and amber, and large floodlights with flat pale cone beams, are the only glowing things. Bold near-black outlines on the vehicles with a thin light rim, thinner dark ink lines on buildings and the street. The orange saucer delivery ship, red-and-white Enforcer saucers and futuristic cars on the ground are the most readable shapes. Invented alien glyphs on every sign, no readable words, no real brands. Clean readable shapes, game concept art.
```
Nano Banana Pro (append to every night-city prompt):
```
Art direction: early-2000s cel-shaded video game look, at night. Dark, low-saturation street and towers with small lit windows under a deep blue starry sky. Glow only on neon signs, floodlights (flat pale cones) and lights, with no glow on buildings, the street or vehicle bodies. Bold near-black outlines and a thin rim light on all vehicles, which stay the most readable and saturated solid shapes. Thinner dark ink lines on the environment. Invented alien glyphs only, no readable words, no real logos. Futuristic cars on the ground and flying ships and Enforcer saucers in the air. Do not copy any existing game, film or brand.
```
