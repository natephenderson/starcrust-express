"""FLUX.2 [klein] 4B in the local ComfyUI: text-to-image and multi-reference editing (T-109).

  python tools/concept/klein.py --name tunnel --subject tunnel [--ref path.png ...] [--count 2] [--seed N] [--size WxH]
  python tools/concept/klein.py --export-workflows      writes the two API workflows to tools/concept/workflows/
  python tools/concept/klein.py --export-jobs           writes work/T-109/nano_jobs_*.json with the SAME subject prompts

Workflow: UNETLoader (flux-2-klein-4b, fp8 weights on load) + CLIPLoader (qwen_3_4b, type flux2) + VAELoader (flux2-vae)
-> CLIPTextEncode -> [for each reference: LoadImage -> ImageScaleToTotalPixels -> VAEEncode -> ReferenceLatent on the
conditioning] -> CFGGuider (cfg 1, distilled model, negative = zeroed conditioning) -> SamplerCustomAdvanced
(euler, Flux2Scheduler, 4 steps) -> VAEDecode -> SaveImage.
"""
import argparse
import json
import random
import sys
import time
import uuid
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT / "tools" / "concept"))
sys.path.insert(0, str(ROOT / "tools"))
import generate as g  # noqa: E402  (reuse the studio's ComfyUI start/stop/http helpers)

SHIP_REF = "art/reference/crust_bucket/r2_toon_hero_2093208215_1.png"

STYLE_KLEIN = {
    "scene": ("Style: early-2000s cel-shaded video game art. Low-poly flat-shaded buildings with hand-painted flat "
              "textures and no gradients, no gloss, no soft shading. Bold thick dark outlines on the vehicles only; "
              "buildings, walls and ground have no outlines at all. Muted sun-faded palette of olive, sage, teal and "
              "dusty green, with small bright red, orange and yellow signs as the accents. Dense cluttered signage "
              "with invented alien glyphs instead of readable words. Slightly grungy, lived-in painted surfaces with "
              "flat stains and scuffs. Painterly sky with flat cloud shapes. Clean readable shapes, game concept art."),
    "vehicle": ("Style: early-2000s cel-shaded video game art. Low-poly flat-shaded vehicle with hand-painted flat "
                "textures and no gradients, no gloss, no soft shading. Bold thick near-black outline around the whole "
                "vehicle. Slightly grungy, lived-in painted surfaces with flat scuffs and a few stickers. Plain flat "
                "muted sage green background with no scenery. Clean readable shapes, game concept art."),
}
STYLE_NANO = {
    "scene": ("Art direction: early-2000s cel-shaded street-racing video game look. Low-poly, flat-shaded environment "
              "with hand-painted flat textures, no gradients, no gloss, no soft lighting. Bold thick near-black "
              "outlines on vehicles ONLY; the environment (walls, buildings, signs, ground) has no outlines. Muted "
              "sun-faded palette: olive, sage, teal, dusty green, cream. Red, orange and yellow appear mainly on "
              "signs. Dense, cluttered signage in invented alien script (no readable English words, no real logos). "
              "Slightly grungy, lived-in surfaces as flat painted stains and scuffs. Painterly sky with flat cloud "
              "shapes. Vehicles are the most saturated, most readable thing in the frame. Do not copy any existing "
              "game or brand."),
    "vehicle": ("Art direction: early-2000s cel-shaded video game look. Low-poly flat-shaded vehicle, hand-painted flat "
                "textures, no gradients, no gloss, no soft lighting. Bold thick near-black outline around the whole "
                "vehicle. Slightly grungy, lived-in painted surfaces as flat scuffs and a few stickers. Plain flat "
                "muted sage green background, no scenery. Do not copy any existing game or brand."),
}
SHIP_LINE = ("The orange saucer delivery ship follows the design of the reference image (dented orange hull, "
             "light-blue glass dome, a yellow and red lit delivery-sign topper on top, two thrusters at the back), "
             "restyled in this art direction: flat colours, bold outline, no gradients.")

# The shared subject prompts: both tools get exactly this text, plus their own style block.
SUBJECTS = {
    "tunnel": {
        "style": "scene", "ship": True, "size": "1344x768", "aspect": "16:9",
        "text": ("Chase camera view from just behind and above the pizza delivery saucer as it flies down the middle "
                 "of a long, curving warp-tunnel highway toward a vanishing point. The saucer is large in the lower "
                 "centre of the frame. The tunnel is a transparent tube with painted lane markings on the floor and "
                 "glowing rails. The walls are packed with oversized, peeling billboards of a cheerful round pizza "
                 "mascot with a huge grin, plus crooked alien shop signs in red, orange and yellow, hanging, stacked "
                 "and overlapping. Through the transparent tube roof, a painterly dusty teal sky with a ringed "
                 "planet and flat cream cloud shapes.")},
    "junction": {
        "style": "scene", "ship": True, "size": "1344x768", "aspect": "16:9",
        "text": ("The Peppy Plorzod's pizza chain junction start, seen from a chase camera behind the saucer. A "
                 "squat, low-poly drive-through pizza restaurant is built into the middle of a roundabout of "
                 "tunnel lanes ringed by lights. It has a huge cheerful round pizza mascot sign on a pole, peeling "
                 "and faded, a broken menu board, a stack of crooked alien shop signs in red, orange and yellow, "
                 "and a hatch at the back. In front of it a launch ramp points into the mouth of a warp tunnel. The "
                 "pizza delivery saucer sits on the ramp, ready to launch. Painterly dusty sky and flat clouds "
                 "above, tunnel entrances around the ring.")},
    "enforcer_34": {
        "style": "vehicle", "ship": False, "size": "1152x896", "aspect": "4:3",
        "text": ("An Enforcer patrol saucer, a police flying saucer with a chunky round hull painted in red and "
                 "white diagonal stripes, a flat red and blue siren dome on top, a small blank sign panel with alien "
                 "glyphs on the front, two round headlights and two thrusters at the back. Front three-quarter "
                 "view, slightly from above, the whole saucer in frame.")},
    "enforcer_side": {
        "style": "vehicle", "ship": False, "size": "1152x896", "aspect": "4:3",
        "ref_prev": True,
        "text": ("Move the camera to the level of the saucer's rim: show the same Enforcer patrol saucer from a "
                 "strict side profile, seen edge-on at eye level so the hull looks like a thin lens shape with the "
                 "siren dome and cockpit dome rising on top and the two rear thrusters visible at the back end on "
                 "one side. Keep exactly the same design: red and white diagonal stripes, red base ring, blue siren "
                 "dome, dark cockpit canopy, round headlights, small stickers, and the alien-glyph sign panel on the "
                 "front.")},
}


def compose(subject, tool):
    s = SUBJECTS[subject]
    style = (STYLE_KLEIN if tool == "klein" else STYLE_NANO)[s["style"]]
    parts = [s["text"]]
    if s["ship"]:
        parts.append(SHIP_LINE if tool == "nano" else SHIP_LINE.replace("the reference image", "the reference image"))
    parts.append(style)
    return " ".join(parts)


def build_graph(prompt, seed, w, h, n_refs, steps=4, prefix="T109/klein"):
    gph = {
        "unet": {"class_type": "UNETLoader", "inputs": {"unet_name": "flux-2-klein-4b.safetensors",
                                                         "weight_dtype": "fp8_e4m3fn"}},
        "clip": {"class_type": "CLIPLoader", "inputs": {"clip_name": "qwen_3_4b.safetensors", "type": "flux2",
                                                         "device": "default"}},
        "vae": {"class_type": "VAELoader", "inputs": {"vae_name": "flux2-vae.safetensors"}},
        "pos": {"class_type": "CLIPTextEncode", "inputs": {"text": prompt, "clip": ["clip", 0]}},
    }
    pos = ["pos", 0]
    for i in range(n_refs):
        gph[f"ref_img_{i}"] = {"class_type": "LoadImage", "inputs": {"image": f"{{{{REF{i}}}}}"}}
        gph[f"ref_scale_{i}"] = {"class_type": "ImageScaleToTotalPixels", "inputs": {
            "image": [f"ref_img_{i}", 0], "upscale_method": "lanczos", "megapixels": 1.0, "resolution_steps": 1}}
        gph[f"ref_enc_{i}"] = {"class_type": "VAEEncode", "inputs": {"pixels": [f"ref_scale_{i}", 0], "vae": ["vae", 0]}}
        gph[f"ref_lat_{i}"] = {"class_type": "ReferenceLatent", "inputs": {"conditioning": pos,
                                                                           "latent": [f"ref_enc_{i}", 0]}}
        pos = [f"ref_lat_{i}", 0]
    gph.update({
        "neg": {"class_type": "ConditioningZeroOut", "inputs": {"conditioning": ["pos", 0]}},
        "guider": {"class_type": "CFGGuider", "inputs": {"model": ["unet", 0], "positive": pos,
                                                         "negative": ["neg", 0], "cfg": 1.0}},
        "ksel": {"class_type": "KSamplerSelect", "inputs": {"sampler_name": "euler"}},
        "sched": {"class_type": "Flux2Scheduler", "inputs": {"steps": steps, "width": w, "height": h}},
        "noise": {"class_type": "RandomNoise", "inputs": {"noise_seed": seed}},
        "latent": {"class_type": "EmptyFlux2LatentImage", "inputs": {"width": w, "height": h, "batch_size": 1}},
        "sample": {"class_type": "SamplerCustomAdvanced", "inputs": {
            "noise": ["noise", 0], "guider": ["guider", 0], "sampler": ["ksel", 0], "sigmas": ["sched", 0],
            "latent_image": ["latent", 0]}},
        "decode": {"class_type": "VAEDecode", "inputs": {"samples": ["sample", 0], "vae": ["vae", 0]}},
        "save": {"class_type": "SaveImage", "inputs": {"images": ["decode", 0], "filename_prefix": prefix}},
    })
    return gph


def upload(url, path):
    import requests
    p = (ROOT / path) if not Path(path).is_absolute() else Path(path)
    with open(p, "rb") as f:
        r = requests.post(url + "/upload/image", files={"image": (f"t109_{p.name}", f, "image/png")},
                          data={"overwrite": "true"}, timeout=60)
    r.raise_for_status()
    return r.json()["name"]


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--name")
    ap.add_argument("--subject", choices=list(SUBJECTS))
    ap.add_argument("--prompt", help="override the subject prompt (full text, no style block added)")
    ap.add_argument("--ref", action="append", default=[], help="reference image(s) for multi-reference editing")
    ap.add_argument("--count", type=int, default=1)
    ap.add_argument("--seed", type=int)
    ap.add_argument("--size")
    ap.add_argument("--steps", type=int, default=4)
    ap.add_argument("--task", required=True, help="tracker task id; images go to work/<task>/klein/<name>/")
    ap.add_argument("--export-workflows", action="store_true")
    ap.add_argument("--export-jobs", action="store_true")
    a = ap.parse_args(argv)
    if a.export_workflows:
        d = HERE / "workflows"
        d.mkdir(exist_ok=True)
        (d / "klein_txt2img.api.json").write_text(json.dumps(build_graph("{{PROMPT}}", 0, 1344, 768, 0), indent=2))
        (d / "klein_multiref_edit.api.json").write_text(json.dumps(build_graph("{{PROMPT}}", 0, 1344, 768, 2), indent=2))
        print("wrote", d)
        return
    if a.export_jobs:
        for tag, names in (("main", ["tunnel", "junction", "enforcer_34"]), ("side", ["enforcer_side"])):
            jobs = []
            for n in names:
                s = SUBJECTS[n]
                jobs.append({"name": n, "prompt": compose(n, "nano"), "aspect": s["aspect"], "count": 2 if s["ship"] else 1,
                             "refs": [SHIP_REF] if s["ship"] else []})
            (HERE / f"nano_jobs_{tag}.json").write_text(json.dumps(jobs, indent=2))
        print("wrote nano_jobs_main.json and nano_jobs_side.json")
        return
    if not (a.name and (a.subject or a.prompt)):
        ap.error("--name and --subject (or --prompt) are required")
    cfg = g.load_game()
    c = g.settings(cfg)
    g.ensure_running(c, ROOT)
    s = SUBJECTS.get(a.subject or "", {})
    prompt = a.prompt or compose(a.subject, "klein")
    w, h = (int(x) for x in (a.size or s.get("size", "1024x1024")).split("x"))
    refs = list(a.ref)
    if s.get("ship") and not refs:
        refs = [SHIP_REF]
    names = [upload(c["comfyui_url"], r) for r in refs]
    out_dir = ROOT / "work" / a.task / "klein" / a.name
    out_dir.mkdir(parents=True, exist_ok=True)
    for k in range(a.count):
        seed = (a.seed + k) if a.seed is not None else random.randint(1, 2**31 - 1)
        gph = build_graph(prompt, seed, w, h, len(names), a.steps, prefix=f"{a.task.replace('-', '')}/{a.name}")
        for i, n in enumerate(names):
            gph[f"ref_img_{i}"]["inputs"]["image"] = n
        t0 = time.time()
        resp = json.loads(g.http(c["comfyui_url"] + "/prompt", {"prompt": gph, "client_id": str(uuid.uuid4())}))
        if "prompt_id" not in resp:
            sys.exit(f"ComfyUI rejected the workflow: {resp}")
        pid = resp["prompt_id"]
        while True:
            hist = json.loads(g.http(c["comfyui_url"] + f"/history/{pid}"))
            if pid in hist:
                break
            time.sleep(1.5)
        e = hist[pid]
        if e.get("status", {}).get("status_str") == "error":
            sys.exit("ComfyUI error: " + json.dumps(e["status"].get("messages", []))[-1500:])
        img = [i for o in e["outputs"].values() for i in o.get("images", [])][0]
        import urllib.parse
        q = urllib.parse.urlencode({"filename": img["filename"], "subfolder": img.get("subfolder", ""), "type": "output"})
        dest = out_dir / f"{a.name}_{seed}.png"
        dest.write_bytes(g.http(c["comfyui_url"] + "/view?" + q, timeout=120))
        dest.with_suffix(".json").write_text(json.dumps({
            "prompt": prompt, "seed": seed, "size": [w, h], "steps": a.steps, "cfg": 1.0, "sampler": "euler",
            "scheduler": "Flux2Scheduler", "model": "flux-2-klein-4b.safetensors (FLUX.2 [klein] 4B, Apache-2.0)",
            "text_encoder": "qwen_3_4b.safetensors", "vae": "flux2-vae.safetensors", "refs": refs,
            "generator": "ComfyUI (local)", "seconds": round(time.time() - t0, 1),
            "created": time.strftime("%Y-%m-%d %H:%M:%S")}, indent=2), encoding="utf-8")
        print("saved", dest.relative_to(ROOT).as_posix(), f"({time.time() - t0:.0f}s)")


if __name__ == "__main__":
    main(sys.argv[1:])
