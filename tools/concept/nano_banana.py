"""Nano Banana Pro (Gemini 3 Pro Image) over plain HTTPS. Concept Artist tool, T-109 bake-off.
Promoted to tools/concept/ by the Director after the T-109 bake-off (Nate chose the hybrid pipeline).

  python tools/concept/nano_banana.py "<prompt>" --name tunnel [--ref a.png --ref b.png] [--count 2]
                                   [--aspect 16:9] [--size 1K|2K|4K] [--task T-109] [--max-images 12] [--dry-run]
  python tools/concept/nano_banana.py --jobs jobs.json [--dry-run]     several prompts in one run

jobs.json is a list of {"name": "...", "prompt": "...", "refs": ["path", ...], "aspect": "16:9", "count": 1}.

Safety rules (studio rules + Nate's T-109 conditions):
  * The API key is read at call time from secrets/gemini_api_key.txt and only ever placed in the
    x-goog-api-key HTTP header. It is never printed, logged, written to a sidecar or put on a command line,
    and any error text is scrubbed of it. --dry-run never opens the key file.
  * Hard cap on images per run: --max-images (default 12). A run that would exceed it is refused before any call.
    Every attempted call counts against the cap, failed or not (no silent retries).
  * Every call is appended to work/<task>/spend_log.csv with its estimated cost.
  * Up to 14 reference images per request (Google's limit for Nano Banana Pro).

Endpoint (Google docs, aistudio.google.com/docs/image-generation, checked 2026-11-29):
  POST https://generativelanguage.googleapis.com/v1/models/gemini-3-pro-image:generateContent
  header x-goog-api-key; body contents[].parts[] text + inline_data; generationConfig.imageConfig {aspectRatio, imageSize}.
  (Google also documents a newer /v1beta/interactions API; generateContent is used as the documented stable one.)
Pricing (same date): $0.134 per 1K/2K image, $0.24 per 4K image, image input $0.0011 per image,
text $2.00 in / $12.00 out per 1M tokens. The logged cost is an estimate; real billing is in Google AI Studio.
"""
import argparse
import base64
import csv
import json
import mimetypes
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
def _default_key_file():
    """Key location: $GEMINI_KEY_FILE, else the game repo's secrets/, else the studio-level secrets/ (two folders up)."""
    import os
    if os.environ.get("GEMINI_KEY_FILE"):
        return Path(os.environ["GEMINI_KEY_FILE"])
    for base in (ROOT, ROOT.parents[1]):
        p = base / "secrets" / "gemini_api_key.txt"
        if p.is_file():
            return p
    return ROOT.parents[1] / "secrets" / "gemini_api_key.txt"


KEY_FILE = _default_key_file()
MODEL = "gemini-3-pro-image"
API_BASE = "https://generativelanguage.googleapis.com"
API_VERSION = "v1"
MAX_REFS = 14
IMAGE_PRICE = {"1K": 0.134, "2K": 0.134, "4K": 0.24}
REF_PRICE = 0.0011
TEXT_IN_PER_TOKEN = 2.00 / 1_000_000
ASPECTS = {"1:1", "2:3", "3:2", "3:4", "4:3", "4:5", "5:4", "9:16", "16:9", "21:9"}
LOG_FIELDS = ["time", "task", "name", "model", "size", "aspect", "refs", "prompt_chars", "est_cost_usd",
              "status", "output"]


def estimate_cost(size, n_refs, prompt_chars):
    return round(IMAGE_PRICE[size] + n_refs * REF_PRICE + (prompt_chars / 4) * TEXT_IN_PER_TOKEN, 4)


def load_key():
    """Read the key at runtime. The value never leaves this function except into the request header."""
    if not KEY_FILE.is_file():
        sys.exit("No API key file yet (secrets/gemini_api_key.txt). Ask Nate to create it; this tool never prints it.")
    key = KEY_FILE.read_text(encoding="utf-8").strip()
    if not key:
        sys.exit("secrets/gemini_api_key.txt is empty.")
    return key


def scrub(text, key):
    return str(text).replace(key, "[key]") if key else str(text)


def read_ref(path):
    p = Path(path)
    p = (p if p.is_absolute() else ROOT / p).resolve()
    if any(s.resolve() in p.parents for s in (ROOT / "secrets", ROOT.parents[1] / "secrets")):
        sys.exit("Refusing to use anything under secrets/ as a reference image.")
    if not p.is_file():
        sys.exit(f"Reference image not found: {path}")
    mime = mimetypes.guess_type(p.name)[0]
    if mime not in ("image/png", "image/jpeg", "image/webp"):
        sys.exit(f"Reference must be png, jpg or webp: {path}")
    return {"inline_data": {"mime_type": mime, "data": base64.b64encode(p.read_bytes()).decode("ascii")}}


def build_body(prompt, refs, aspect, size):
    return {"contents": [{"parts": [{"text": prompt}] + refs}],
            "generationConfig": {"responseModalities": ["TEXT", "IMAGE"],
                                 "imageConfig": {"aspectRatio": aspect, "imageSize": size}}}


def log_call(task, row):
    path = ROOT / "work" / task / "spend_log.csv"
    path.parent.mkdir(parents=True, exist_ok=True)
    new = not path.exists()
    with open(path, "a", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, fieldnames=LOG_FIELDS)
        if new:
            w.writeheader()
        w.writerow(row)


def post(url, body, key):
    import requests  # installed; no Google SDK needed
    return requests.post(url, json=body, headers={"x-goog-api-key": key, "Content-Type": "application/json"},
                         timeout=300)


def run_job(job, a, key, index, total):
    prompt, name = job["prompt"], job["name"]
    aspect, size = job.get("aspect") or a.aspect, a.size
    refs = [read_ref(p) for p in job.get("refs", [])]
    body = build_body(prompt, refs, aspect, size)
    est = estimate_cost(size, len(refs), len(prompt))
    out_dir = ROOT / "work" / a.task / "nano_banana" / name
    ref_names = [str(p) for p in job.get("refs", [])]
    url = f"{API_BASE}/{API_VERSION}/models/{a.model}:generateContent"
    tag = f"[{index}/{total}] {name}"
    row = {"time": time.strftime("%Y-%m-%d %H:%M:%S"), "task": a.task, "name": name, "model": a.model, "size": size,
           "aspect": aspect, "refs": len(refs), "prompt_chars": len(prompt), "est_cost_usd": 0, "status": "",
           "output": ""}
    if a.dry_run:
        shown = json.loads(json.dumps(body))
        for part in shown["contents"][0]["parts"]:
            if "inline_data" in part:
                part["inline_data"]["data"] = f"<{len(part['inline_data']['data'])} base64 chars>"
        print(f"{tag}  POST {url}\n  header x-goog-api-key: <read from secrets file at call time, not shown>\n"
              f"  est cost ${est}  refs {ref_names}\n  body {json.dumps(shown)[:600]}")
        return est
    try:
        r = post(url, body, key)
    except Exception as ex:
        row["status"] = "error: " + type(ex).__name__
        log_call(a.task, row)
        print(f"{tag}: request failed ({row['status']})")
        return 0
    if r.status_code != 200:
        row["status"] = f"http {r.status_code}"
        log_call(a.task, row)
        print(f"{tag}: HTTP {r.status_code}: {scrub(r.text[:400], key)}")
        return 0
    data = r.json()
    cand = (data.get("candidates") or [{}])[0]
    texts, images = [], []
    for part in (cand.get("content") or {}).get("parts", []):
        inline = part.get("inlineData") or part.get("inline_data")
        if inline and inline.get("data"):
            images.append((inline.get("mimeType") or inline.get("mime_type") or "image/png", inline["data"]))
        elif part.get("text") and not part.get("thought"):
            texts.append(part["text"])
    if not images:
        row["status"] = f"no image ({cand.get('finishReason', 'unknown')})"
        row["est_cost_usd"] = round(len(prompt) / 4 * TEXT_IN_PER_TOKEN, 5)
        log_call(a.task, row)
        print(f"{tag}: no image returned. finish={cand.get('finishReason')} {scrub(' '.join(texts)[:300], key)}")
        return row["est_cost_usd"]
    out_dir.mkdir(parents=True, exist_ok=True)
    mime, b64 = images[0]
    ext = {"image/jpeg": ".jpg", "image/webp": ".webp"}.get(mime, ".png")
    n = 1
    while (out_dir / f"{name}_{n}{ext}").exists():
        n += 1
    dest = out_dir / f"{name}_{n}{ext}"
    dest.write_bytes(base64.b64decode(b64))
    dest.with_suffix(".json").write_text(json.dumps({
        "prompt": prompt, "refs": ref_names, "aspect": aspect, "size": size, "model": a.model,
        "endpoint": f"{API_VERSION}/models/{a.model}:generateContent", "generator": "Nano Banana Pro (Gemini API)",
        "usage": data.get("usageMetadata") or {}, "est_cost_usd": est, "model_text": " ".join(texts)[:1000],
        "created": time.strftime("%Y-%m-%d %H:%M:%S")}, indent=2), encoding="utf-8")
    row.update(status="ok", est_cost_usd=est, output=dest.relative_to(ROOT).as_posix())
    log_call(a.task, row)
    print(f"{tag}: saved {row['output']}  (est ${est})")
    return est


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("prompt", nargs="?")
    ap.add_argument("--name", help="subject slug (folder name)")
    ap.add_argument("--jobs", help="JSON file with a list of jobs")
    ap.add_argument("--ref", action="append", default=[], help="reference image (repeat, up to 14)")
    ap.add_argument("--count", type=int, default=1, help="images for the single-prompt form")
    ap.add_argument("--aspect", default="16:9")
    ap.add_argument("--size", default="1K", choices=["1K", "2K", "4K"])
    ap.add_argument("--task", required=True)
    ap.add_argument("--model", default=MODEL)
    ap.add_argument("--max-images", type=int, default=12, help="hard cap of images (calls) per run")
    ap.add_argument("--dry-run", action="store_true", help="print the requests and cost, call nothing, read no key")
    ap.add_argument("--key-file", help="path of the key file (default: $GEMINI_KEY_FILE, else secrets/ in the game "
                                       "repo or the studio folder); only the path is used, never printed with the key")
    a = ap.parse_args(argv)
    if a.key_file:
        global KEY_FILE
        KEY_FILE = Path(a.key_file)
    a.task = a.task.upper()
    if a.jobs:
        jobs = json.loads(Path(a.jobs).read_text(encoding="utf-8"))
    elif a.prompt and a.name:
        jobs = [{"name": a.name, "prompt": a.prompt, "refs": a.ref, "count": a.count}]
    else:
        ap.error("give a prompt and --name, or --jobs")
    plan = []
    for j in jobs:
        if not str(j["name"]).replace("_", "").replace("-", "").isalnum():
            sys.exit("job names may only use letters, digits, _ and -")
        if len(j.get("refs", [])) > MAX_REFS:
            sys.exit(f"{j['name']}: at most {MAX_REFS} reference images per request.")
        if (j.get("aspect") or a.aspect) not in ASPECTS:
            sys.exit(f"{j['name']}: aspect must be one of {sorted(ASPECTS)}")
        plan += [j] * int(j.get("count", 1))
    if len(plan) > a.max_images:
        sys.exit(f"Refusing: this run would make {len(plan)} images, over the cap of {a.max_images} "
                 "(--max-images). Nothing was called.")
    key = None if a.dry_run else load_key()
    total = 0.0
    for i, j in enumerate(plan, 1):
        total += run_job(j, a, key, i, len(plan))
        if not a.dry_run and i < len(plan):
            time.sleep(2)
    if a.dry_run:
        print(f"DRY RUN, nothing called. {len(plan)} image(s), estimated ${total:.3f}, cap {a.max_images}. "
              f"Key file present: {KEY_FILE.is_file()} (not opened).")
    else:
        print(f"Done: {len(plan)} call(s), estimated ${total:.3f}. Log: work/{a.task}/spend_log.csv")


if __name__ == "__main__":
    main(sys.argv[1:])
