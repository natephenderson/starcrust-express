"""Publish a reviewed playtest build as a GitHub Release on the private studio repo.

Usage (from the game root):
    python tools/release_build.py <build_dir> <tag> "<title>" [--task T-xxx]

Example:
    python tools/release_build.py work/T-079/build m2-build3 "M2 playtest build 3" --task T-079

What it does:
1. Zips <build_dir> (skipping Unreal's Saved/ logs and crash dumps) into work/releases/<tag>.zip.
2. Creates the GitHub Release <tag> on the current main commit with the zip attached.
   The release notes are the build's README.txt (if present), so Nate sees controls and
   "what's new" on the Releases page.
3. Prints the release URL. The Director then puts it on Nate's list with
   `task.py review <task> nate "..."` and sends a push notification.

Only the Director runs this, and only for builds that passed review. Nothing else leaves the PC.
"""
import argparse
import shutil
import subprocess
import sys
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
GH = shutil.which("gh") or r"C:\Program Files\GitHub CLI\gh.exe"
SKIP_DIRS = {"Saved", "Crashes", "Logs"}


def zip_build(build: Path, out_zip: Path) -> int:
    out_zip.parent.mkdir(parents=True, exist_ok=True)
    count = 0
    with zipfile.ZipFile(out_zip, "w", zipfile.ZIP_DEFLATED, compresslevel=6) as z:
        for f in sorted(build.rglob("*")):
            if not f.is_file():
                continue
            rel = f.relative_to(build)
            if SKIP_DIRS.intersection(rel.parts):
                continue
            z.write(f, Path(build.name) / rel)
            count += 1
    return count


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("build_dir")
    ap.add_argument("tag")
    ap.add_argument("title")
    ap.add_argument("--task", default="")
    a = ap.parse_args()

    build = (ROOT / a.build_dir).resolve()
    if not build.is_dir():
        print(f"Build folder not found: {build}")
        return 1
    out_zip = ROOT / "work" / "releases" / f"{a.tag}.zip"
    n = zip_build(build, out_zip)
    print(f"Zipped {n} files -> {out_zip} ({out_zip.stat().st_size / 1048576:.0f} MB)")

    readme = build / "README.txt"
    notes = readme.read_text(encoding="utf-8", errors="replace") if readme.exists() else ""
    header = f"Playtest build for {a.task}.\n\n" if a.task else ""
    notes = header + "Download the zip below, unzip it, and run Play.bat.\n\n" + notes
    notes_file = out_zip.with_suffix(".notes.md")
    notes_file.write_text(notes, encoding="utf-8")

    # The release tag points at main's current commit, so main must be on GitHub first.
    push = subprocess.run(["git", "push", "origin", "main"], cwd=ROOT, capture_output=True, text=True)
    if push.returncode != 0:
        print("git push origin main failed:\n" + push.stderr)
        return push.returncode
    commit = subprocess.run(["git", "rev-parse", "main"], cwd=ROOT, capture_output=True, text=True).stdout.strip()
    cmd = [GH, "release", "create", a.tag, str(out_zip), "--title", a.title,
           "--notes-file", str(notes_file), "--target", commit]
    r = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True)
    print(r.stdout.strip() or r.stderr.strip())
    return r.returncode


if __name__ == "__main__":
    sys.exit(main())
