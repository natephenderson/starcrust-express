"""Shared helpers for studio tools. Run tools from the game root (where game.json lives)."""
import glob
import json
import os
import re
import subprocess
import sys
from pathlib import Path


def game_root() -> Path:
    here = Path.cwd()
    for p in [here, *here.parents]:
        if (p / "game.json").exists():
            return p
    sys.exit("game.json not found. Run this from inside a game folder.")


def load_game() -> dict:
    root = game_root()
    with open(root / "game.json", encoding="utf-8-sig") as f:
        cfg = json.load(f)
    cfg["_root"] = root
    return cfg


def git(*args: str, check: bool = True, cwd: Path | None = None) -> str:
    r = subprocess.run(["git", *args], cwd=cwd or game_root(), capture_output=True, text=True)
    if check and r.returncode != 0:
        sys.exit(f"git {' '.join(args)} failed:\n{r.stderr.strip()}")
    return r.stdout.rstrip()


def _version_key(path: str):
    return [int(n) for n in re.findall(r"\d+", path)] or [0]


def blender_exe(cfg: dict) -> str:
    """game.json "blender_exe", else the newest Blender under Program Files, else 'blender' on PATH."""
    exe = (cfg.get("blender_exe") or "").strip()
    if exe:
        if not Path(exe).exists():
            sys.exit(f"blender_exe in game.json not found: {exe}")
        return exe
    roots = [os.environ.get("ProgramFiles", r"C:\Program Files"), os.environ.get("ProgramFiles(x86)", "")]
    found = []
    for r in filter(None, roots):
        found += glob.glob(os.path.join(r, "Blender Foundation", "*", "blender.exe"))
    found += glob.glob(os.path.join(os.environ.get("LOCALAPPDATA", ""), "Programs", "Blender*", "blender.exe"))
    if found:
        return sorted(found, key=_version_key)[-1]
    return "blender"


def uproject(cfg: dict) -> Path:
    p = (cfg["_root"] / cfg["unreal"]["uproject"]).resolve()
    if not p.exists():
        sys.exit(f"Unreal project not found: {p}. Check unreal.uproject in game.json.")
    return p


def engine_dir(cfg: dict) -> Path:
    """game.json unreal.engine_dir if it exists, else the install matching the project's engine version."""
    configured = Path(cfg["unreal"].get("engine_dir") or "")
    if str(configured) not in ("", ".") and (configured / "Engine").exists():
        return configured
    version = ""
    try:
        version = json.loads(uproject(cfg).read_text(encoding="utf-8-sig")).get("EngineAssociation", "")
    except SystemExit:
        pass
    base = Path(os.environ.get("ProgramFiles", r"C:\Program Files")) / "Epic Games"
    candidates = sorted(glob.glob(str(base / "UE_5*")), key=_version_key)
    for c in reversed(candidates):
        if version and Path(c).name == f"UE_{version}":
            return Path(c)
    if candidates:
        return Path(candidates[-1])
    sys.exit("Unreal Engine not found. Set unreal.engine_dir in game.json, e.g. C:/Program Files/Epic Games/UE_5.8")
