# T-109 Style guide: "faded street cel" (working name)

Direction from Nate: keep cel-shading, move toward early-2000s cel-shaded street games. Inspiration only. We never recreate any existing game's city, characters, logos, signs or text, and never use its screenshots as references or img2img inputs. The only image reference allowed is our own ship (`art/reference/crust_bucket/r2_toon_hero_2093208215_1.png`), for design only.

## The look in words
A sun-bleached, lived-in sci-fi street scene built from low-poly, flat-shaded buildings and hand-painted flat textures, like a game from 2001 running at full tilt. Surfaces are flat colour with no gradients and no photo textures; grime, stains, tape, stickers and paint-over patches are painted on as flat shapes. The environment has NO outlines. Characters and vehicles (our ship, traffic, Enforcers) get a bold dark outline, so they pop off the busy muted background. Colour is muted and sun-faded (olive, sage, teal, dusty green) so that signs in red, orange and yellow are the loudest things in the frame. Signage is everywhere: stacked, overlapping, crooked, half-peeling. The sky is painterly, with a few flat cloud shapes. Mood: cheerful, scruffy and a little neglected ("everything is slightly broken and nobody minds", Story Bible).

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
| Outline | `#1A1020` (near-black) |

## Do
- Flat fills, 2 to 3 hard shade steps at most, hand-painted look, visible brush-edge shapes.
- Outline ONLY the ship, traffic and Enforcers. Thick, near-black, consistent weight.
- Cram the walls with signs: layered, crooked, different sizes, plenty of alien script (invented glyphs, not words).
- Make the Plorzod's mascot sign a recurring cheerful round shape (peeling, faded).
- Keep silhouettes of vehicles chunky and clear against the muted background; the player must read ship vs traffic vs Enforcer at speed.
- Chase camera: our ship is large in the lower centre of the frame, tunnel vanishes to a point ahead.
- Grime as flat painted patches (stains, scuffs, tape), not noise textures.

## Don't
- No gradients, glows, bloom, soft shading, ambient occlusion, realistic textures, photo detail, depth-of-field blur.
- No outlines on buildings, tunnel walls, signs or ground.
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
Style: early-2000s cel-shaded video game art. Low-poly flat-shaded buildings with hand-painted flat textures and no gradients, no gloss, no soft shading. Bold thick dark outlines on the vehicles only; buildings, walls and ground have no outlines at all. Muted sun-faded palette of olive, sage, teal and dusty green, with small bright red, orange and yellow signs as the accents. Dense cluttered signage with invented alien glyphs instead of readable words. Slightly grungy, lived-in painted surfaces with flat stains and scuffs. Painterly sky with flat cloud shapes. Clean readable shapes, game concept art.
```

### Nano Banana Pro (Gemini API)
Gemini follows instructions well and can take reference images. Write it as a direction, say what the references are for, and state exclusions explicitly.

Style block (append to every prompt):
```
Art direction: early-2000s cel-shaded street-racing video game look. Low-poly, flat-shaded environment with hand-painted flat textures, no gradients, no gloss, no soft lighting. Bold thick near-black outlines on vehicles ONLY; the environment (walls, buildings, signs, ground) has no outlines. Muted sun-faded palette: olive, sage, teal, dusty green, cream. Red, orange and yellow appear mainly on signs. Dense, cluttered signage in invented alien script (no readable English words, no real logos). Slightly grungy, lived-in surfaces as flat painted stains and scuffs. Painterly sky with flat cloud shapes. Vehicles are the most saturated, most readable thing in the frame. Do not copy any existing game or brand.
```

Ship reference line (both tools): "The orange saucer delivery ship follows the design of the reference image (dented orange hull, light-blue glass dome, yellow and red lit delivery-sign topper on top, two thrusters at the back), but restyled in this art direction: flat colours, bold outline, no gradients."

## Readability rules (unchanged)
Ship, traffic, Enforcers, gates and the exit keep strong colour and shape coding. Environment stays quieter than any vehicle.
