"""Generate concept art with a local ComfyUI (runs headless on your GPU).

  python tools/concept/generate.py "<prompt>" --task T-012 --name hero_lantern [--count 4] [--size square|portrait|landscape|WxH]
                                    [--negative "..."] [--seed 123] [--steps 30] [--cfg 6.5]
  python tools/concept/generate.py "<prompt>" --name hero --profile character_sheet   use a named profile
  python tools/concept/generate.py status     is ComfyUI reachable, which checkpoints/LoRAs are installed, profiles
  python tools/concept/generate.py stop       close the ComfyUI this tool started

Images go to work/<task>/concept/<name>/<name>_<seed>_<n>.png (work/scratch/... without --task), each with a
.json sidecar recording the prompt, seed, model and workflow (provenance for licensing). With --task every batch
is also logged as iterations on the task in the Studio Tracker. work/ is not in git; the Director promotes picks. Settings live in game.json under "concept":
  comfyui_url     default http://127.0.0.1:8188
  comfyui_dir     folder of the ComfyUI portable build; if set, ComfyUI is started headless when needed
  workflow        API-format workflow with {{PROMPT}} {{NEGATIVE}} {{SEED}} {{WIDTH}} {{HEIGHT}} {{STEPS}}
                  {{CFG}} {{SAMPLER}} {{SCHEDULER}} {{BATCH}} {{CHECKPOINT}} {{PREFIX}} placeholders (default: SDXL text-to-image)
  checkpoint      model file name as ComfyUI lists it, e.g. sd_xl_base_1.0.safetensors
  sampler         ComfyUI sampler name (default dpmpp_2m); scheduler: default karras
  hires           optional hires fix for finer detail: {"scale": 1.5, "denoise": 0.4, "steps": 8}; --no-hires skips it
  style_prefix    text added in front of every prompt (the game's look)
  negative        default negative prompt
  loras           LoRAs applied to every image: [{"name": "file.safetensors", "strength": 0.8, "trigger": "words"}]
  profiles        named presets that override any of the above, chosen with --profile, e.g.
                  "character_sheet": {"checkpoint": "illustriousXL.safetensors", "loras": [...],
                                      "style_prefix": "...", "negative": "...", "size": "landscape",
                                      "steps": 28, "cfg": 5.5, "notes": "prompt with booru-style tags"}
A LoRA's trigger words are added to the prompt automatically.
"""
import argparse
import json
import random
import subprocess
import sys
import time
import urllib.parse
import urllib.request
import uuid
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from common import load_game  # noqa: E402

SIZES = {"square": (1024, 1024), "portrait": (832, 1216), "landscape": (1216, 832), "wide": (1344, 768)}
DEFAULT_NEG = "text, watermark, signature, logo, blurry, lowres, jpeg artifacts, deformed, extra limbs"
PID_FILE = ".comfyui.pid"


def settings(cfg, profile=None):
    c = dict(cfg.get("concept") or {})
    profiles = c.pop("profiles", {}) or {}
    if profile:
        if profile not in profiles:
            sys.exit(f"Unknown profile '{profile}'. Profiles in game.json: {', '.join(profiles) or 'none'}")
        c.update(profiles[profile])
    c["_profiles"] = profiles
    c.setdefault("comfyui_url", "http://127.0.0.1:8188")
    c.setdefault("workflow", "tools/concept/workflows/sdxl_txt2img.json")
    c.setdefault("checkpoint", "sd_xl_base_1.0.safetensors")
    c.setdefault("style_prefix", "")
    c.setdefault("negative", DEFAULT_NEG)
    c.setdefault("loras", [])
    c["comfyui_url"] = c["comfyui_url"].rstrip("/")
    return c


def http(url, data=None, timeout=30):
    req = urllib.request.Request(url, data=json.dumps(data).encode() if data is not None else None,
                                 headers={"Content-Type": "application/json"} if data is not None else {})
    with urllib.request.urlopen(req, timeout=timeout) as r:
        body = r.read()
    return body


def up(url) -> bool:
    try:
        http(url + "/system_stats", timeout=3)
        return True
    except Exception:
        return False


def run_dir(root: Path) -> Path:
    return root / "work" / ".comfyui"


def ensure_running(c, root: Path):
    if up(c["comfyui_url"]):
        return
    d = (c.get("comfyui_dir") or "").strip()
    if not d:
        sys.exit(f"ComfyUI isn't answering at {c['comfyui_url']}. Start it, or set concept.comfyui_dir in game.json "
                 "so this tool can start it headless.")
    d = Path(d)
    py = d / "python_embeded" / "python.exe"
    main = d / "ComfyUI" / "main.py"
    if not (py.exists() and main.exists()):
        sys.exit(f"concept.comfyui_dir should be the ComfyUI portable folder (with python_embeded and ComfyUI\\main.py): {d}")
    port = urllib.parse.urlparse(c["comfyui_url"]).port or 8188
    cmd = [str(py), "-s", str(main), "--windows-standalone-build", "--disable-auto-launch",
           "--listen", "127.0.0.1", "--port", str(port)]
    flags = 0
    si = None
    if sys.platform == "win32":
        flags = subprocess.CREATE_NO_WINDOW | subprocess.CREATE_NEW_PROCESS_GROUP
    run_dir(root).mkdir(parents=True, exist_ok=True)
    log = open(run_dir(root) / "comfyui.log", "a", encoding="utf-8")
    p = subprocess.Popen(cmd, cwd=d, stdout=log, stderr=subprocess.STDOUT, creationflags=flags, startupinfo=si)
    (run_dir(root) / PID_FILE).write_text(str(p.pid))
    print("Starting ComfyUI headless ...")
    for _ in range(120):
        if up(c["comfyui_url"]):
            print("ComfyUI is up.")
            return
        if p.poll() is not None:
            sys.exit("ComfyUI exited during startup; see work/.comfyui/comfyui.log")
        time.sleep(2)
    sys.exit("Timed out waiting for ComfyUI; see work/.comfyui/comfyui.log")


def checkpoints(c):
    info = json.loads(http(c["comfyui_url"] + "/object_info/CheckpointLoaderSimple"))
    return info["CheckpointLoaderSimple"]["input"]["required"]["ckpt_name"][0]


def lora_files(c):
    info = json.loads(http(c["comfyui_url"] + "/object_info/LoraLoader"))
    return info["LoraLoader"]["input"]["required"]["lora_name"][0]


def add_loras(graph: dict, loras: list) -> dict:
    """Chain LoraLoader nodes after the checkpoint loader and rewire everything that used its MODEL/CLIP."""
    if not loras:
        return graph
    ckpt = next((k for k, n in graph.items() if n.get("class_type") == "CheckpointLoaderSimple"), None)
    if ckpt is None:
        sys.exit("The workflow has no CheckpointLoaderSimple node to attach LoRAs to.")
    model, clip = [ckpt, 0], [ckpt, 1]
    new_ids = []
    for i, l in enumerate(loras):
        nid = f"studio_lora_{i}"
        strength = float(l.get("strength", 1.0))
        graph[nid] = {"class_type": "LoraLoader", "inputs": {
            "lora_name": l["name"], "strength_model": strength,
            "strength_clip": float(l.get("strength_clip", strength)), "model": model, "clip": clip}}
        model, clip = [nid, 0], [nid, 1]
        new_ids.append(nid)
    for k, n in graph.items():
        if k in new_ids:
            continue
        for key, v in n.get("inputs", {}).items():
            if v == [ckpt, 0]:
                n["inputs"][key] = model
            elif v == [ckpt, 1]:
                n["inputs"][key] = clip
    return graph


def add_hires(graph: dict, hires: dict | None) -> dict:
    """Hires fix: upscale the finished image, then re-sample it at low denoise so small detail (eyes, hands) is redrawn."""
    if not hires:
        return graph
    ks = next((k for k, n in graph.items() if n.get("class_type") == "KSampler"), None)
    dec = next((k for k, n in graph.items() if n.get("class_type") == "VAEDecode"
                and n["inputs"].get("samples") == [ks, 0]), None)
    if ks is None or dec is None:
        sys.exit("The workflow has no KSampler -> VAEDecode pair to add the hires pass to.")
    vae = graph[dec]["inputs"]["vae"]
    first = graph[ks]["inputs"]
    graph["studio_hires_scale"] = {"class_type": "ImageScaleBy", "inputs": {
        "upscale_method": "lanczos", "scale_by": float(hires.get("scale", 1.5)), "image": [dec, 0]}}
    graph["studio_hires_encode"] = {"class_type": "VAEEncode", "inputs": {"pixels": ["studio_hires_scale", 0], "vae": vae}}
    graph["studio_hires_sample"] = {"class_type": "KSampler", "inputs": {
        **first, "steps": int(hires.get("steps", first["steps"])), "denoise": float(hires.get("denoise", 0.4)),
        "latent_image": ["studio_hires_encode", 0]}}
    graph["studio_hires_decode"] = {"class_type": "VAEDecode", "inputs": {"samples": ["studio_hires_sample", 0], "vae": vae}}
    for k, n in graph.items():
        if n.get("class_type") == "SaveImage" and n["inputs"].get("images") == [dec, 0]:
            n["inputs"]["images"] = ["studio_hires_decode", 0]
    return graph


def fill(node, values):
    if isinstance(node, dict):
        return {k: fill(v, values) for k, v in node.items()}
    if isinstance(node, list):
        return [fill(v, values) for v in node]
    if isinstance(node, str) and node.startswith("{{") and node.endswith("}}") and node[2:-2] in values:
        return values[node[2:-2]]
    return node


def generate(a, cfg, c):
    root = cfg["_root"]
    ensure_running(c, root)
    installed = checkpoints(c)
    if c["checkpoint"] not in installed:
        sys.exit(f"Checkpoint '{c['checkpoint']}' isn't installed in ComfyUI. Installed: {', '.join(installed) or 'none'}.\n"
                 "Set concept.checkpoint in game.json to one of these.")
    loras = c.get("loras") or []
    if loras:
        have = lora_files(c)
        missing = [l["name"] for l in loras if l["name"] not in have]
        if missing:
            sys.exit(f"LoRA file(s) not found in ComfyUI\\models\\loras: {', '.join(missing)}. Installed: {', '.join(have) or 'none'}.")
    size = a.size or c.get("size") or "square"
    w, h = SIZES.get(size) or tuple(int(x) for x in size.lower().split("x"))
    steps = a.steps or int(c.get("steps", 30))
    cfg_scale = a.cfg or float(c.get("cfg", 6.5))
    seed = a.seed if a.seed is not None else random.randint(1, 2**31 - 1)
    triggers = ", ".join(l["trigger"].strip() for l in loras if l.get("trigger", "").strip())
    prompt = ", ".join(p for p in (triggers, c["style_prefix"].strip(), a.prompt.strip()) if p)
    negative = a.negative if a.negative is not None else c["negative"]
    out_dir = root / "work" / (a.task or "scratch") / "concept" / a.name
    out_dir.mkdir(parents=True, exist_ok=True)
    workflow_path = root / c["workflow"]
    workflow = json.loads(workflow_path.read_text(encoding="utf-8"))
    values = {"PROMPT": prompt, "NEGATIVE": negative, "SEED": seed, "WIDTH": w, "HEIGHT": h, "STEPS": steps,
              "CFG": cfg_scale, "SAMPLER": c.get("sampler", "dpmpp_2m"),
              "SCHEDULER": c.get("scheduler", "karras"), "BATCH": a.count, "CHECKPOINT": c["checkpoint"], "PREFIX": f"studio/{a.name}"}
    hires = None if a.no_hires else c.get("hires")
    graph = add_hires(add_loras(fill(workflow, values), loras), hires)
    resp = json.loads(http(c["comfyui_url"] + "/prompt", {"prompt": graph, "client_id": str(uuid.uuid4())}))
    if "prompt_id" not in resp:
        sys.exit(f"ComfyUI rejected the workflow: {resp}")
    pid = resp["prompt_id"]
    print(f"Generating {a.count} image(s) at {w}x{h}" + (f", upscaled x{hires.get('scale', 1.5)}" if hires else "")
          + f", seed {seed} ...")
    deadline = time.time() + 30 * 60
    while time.time() < deadline:
        hist = json.loads(http(c["comfyui_url"] + f"/history/{pid}"))
        if pid in hist:
            entry = hist[pid]
            status = entry.get("status", {})
            if status.get("status_str") == "error":
                sys.exit(f"ComfyUI error: {json.dumps(status.get('messages', []))[:1500]}")
            images = [img for out in entry.get("outputs", {}).values() for img in out.get("images", [])
                      if img.get("type") == "output"]
            if images or status.get("completed"):
                break
        time.sleep(2)
    else:
        sys.exit("Timed out waiting for ComfyUI.")
    saved = []
    for i, img in enumerate(images, 1):
        q = urllib.parse.urlencode({"filename": img["filename"], "subfolder": img.get("subfolder", ""), "type": "output"})
        data = http(c["comfyui_url"] + "/view?" + q, timeout=120)
        dest = out_dir / f"{a.name}_{seed}_{i}.png"
        n = 2
        while dest.exists() or dest.with_suffix(".json").exists():  # never overwrite an earlier image or its sidecar
            dest = out_dir / f"{a.name}_{seed}_{i}_v{n}.png"
            n += 1
        dest.write_bytes(data)
        dest.with_suffix(".json").write_text(json.dumps({
            "prompt": prompt, "negative": negative, "seed": seed, "index": i, "size": [w, h], "steps": steps,
            "cfg": cfg_scale, "sampler": c.get("sampler", "dpmpp_2m"),
            "scheduler": c.get("scheduler", "karras"), "checkpoint": c["checkpoint"], "loras": loras, "hires": hires, "profile": a.profile,
            "workflow": c["workflow"], "generator": "ComfyUI (local)",
            "created": time.strftime("%Y-%m-%d %H:%M:%S"),
        }, indent=2), encoding="utf-8")
        saved.append(dest)
    for p in saved:
        print("saved", p.relative_to(root).as_posix())
    if a.task and saved:
        log_iterations(root, cfg, a.task, [p.relative_to(root).as_posix() for p in saved], prompt, seed)
    if not saved:
        sys.exit("ComfyUI finished but returned no images.")


def log_iterations(root, cfg, task, paths, prompt, seed):
    """Record the batch on the task in the Studio Tracker (best effort)."""
    try:
        sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tracker"))
        import db
        con = db.connect()
        t = db.get_task(con, cfg["name"], task)
        if t is None:
            print(f"(Not logged: no task {task} in the tracker.)")
            return
        rnd = t["round"] + 1 if t["status"] != "Ready for review" else t["round"]
        for path in paths:
            con.execute("INSERT INTO attachments (game, task, path, label, kind, round, actor, created) VALUES (?,?,?,?,?,?,?,?)",
                        (cfg["name"], t["key"], path, f"seed {seed}", "iteration", rnd, "concept-artist", db.now()))
        db.log(con, cfg["name"], t["key"], "concept-artist", "note", f"Generated {len(paths)} image(s), seed {seed}: {prompt[:200]}")
    except Exception as ex:  # the images are saved either way
        print(f"(Couldn't log to the tracker: {ex})")


def stop(cfg):
    pid_file = run_dir(cfg["_root"]) / PID_FILE
    if not pid_file.exists():
        print("No ComfyUI started by this tool is recorded.")
        return
    pid = pid_file.read_text().strip()
    if sys.platform == "win32":
        subprocess.run(["taskkill", "/PID", pid, "/T", "/F"], capture_output=True)
    else:
        subprocess.run(["kill", pid], capture_output=True)
    pid_file.unlink()
    print("ComfyUI stopped.")


def main(argv):
    cfg = load_game()
    profile = None
    if "--profile" in argv:
        i = argv.index("--profile")
        profile = argv[i + 1] if i + 1 < len(argv) else None
    c = settings(cfg, profile)
    if argv[:1] == ["status"]:
        if not up(c["comfyui_url"]):
            print(f"ComfyUI not answering at {c['comfyui_url']}" + ("" if c.get("comfyui_dir") else
                  " (and concept.comfyui_dir isn't set, so it can't be auto-started)"))
            return
        print("ComfyUI is up. Checkpoints:", ", ".join(checkpoints(c)) or "none")
        print("LoRAs:", ", ".join(lora_files(c)) or "none")
        print("Default checkpoint:", c["checkpoint"])
        for name, p in c["_profiles"].items():
            print(f"Profile '{name}': checkpoint {p.get('checkpoint', c['checkpoint'])}, "
                  f"LoRAs {[l['name'] for l in p.get('loras', [])]}" + (f" - {p['notes']}" if p.get("notes") else ""))
        return
    if argv[:1] == ["stop"]:
        stop(cfg)
        return
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("prompt")
    ap.add_argument("--name", required=True, help="subject slug, e.g. hero_lantern (folder name)")
    ap.add_argument("--task", help="task ID, e.g. T-012: images go to work/<task>/ and are logged in the tracker")
    ap.add_argument("--count", type=int, default=4)
    ap.add_argument("--size")
    ap.add_argument("--profile")
    ap.add_argument("--no-hires", action="store_true", help="skip the hires pass (faster drafts)")
    ap.add_argument("--negative")
    ap.add_argument("--seed", type=int)
    ap.add_argument("--steps", type=int)
    ap.add_argument("--cfg", type=float)
    a = ap.parse_args(argv)
    if not a.name.replace("_", "").replace("-", "").isalnum():
        sys.exit("--name may only use letters, digits, _ and -")
    if a.task:
        a.task = a.task.upper()
        if not a.task.replace("-", "").isalnum():
            sys.exit("--task should look like T-012")
    if not 1 <= a.count <= 8:
        sys.exit("--count must be 1 to 8")
    generate(a, cfg, c)


if __name__ == "__main__":
    main(sys.argv[1:])
