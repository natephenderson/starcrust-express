#!/usr/bin/env python
"""Packaged-build smoke check (Windows only).

usage: python smoke_packaged.py <build_dir> <out_dir>

<build_dir> is the packaged output folder that holds Windows/StarcrustExpress.exe.
<out_dir> receives, per tunnel N (1..3): tunnelN.log, tunnelN_hud.png (before steering),
tunnelN_steering.png (while D is held), and summary.md.

For every tunnel one fresh process is launched with
  -log -windowed -ResX=1280 -ResY=720 -ExecCmds="TlScript ..."
and driven through the menu with TlMenu (start, submit profile, unlockall, select, launch).
Once the first in-tunnel TlReport appears in the log, real keystrokes (keybd_event) hold D
for about 1 s while a second TlReport runs mid-hold. The log is then parsed.

Exit code 0 = PASS, 1 = FAIL.
"""
import ctypes
import ctypes.wintypes as wt
import os
import re
import shutil
import struct
import subprocess
import sys
import time
import zlib

TUNNELS = [0, 1, 2, 3]  # 3 = city mode
VK_D = 0x44
HOLD_SECONDS = 1.2

# Menu steps, then 7 s in the tunnel, then a report, a second report 0.8 s later (mid-hold),
# then two more later reports for context.
CITY = 3  # run index for the city mode (T-166): launch tunnel 0, then CbCity opens M4_CityBlock

def tl_script(tunnel):
    if tunnel == CITY:
        return ("wait 5|TlMenu start|wait 1|TlMenu submit Nate|wait 1|TlMenu unlockall|"
                "TlMenu select 0|wait 1|TlMenu launch|wait 7|CbCity|wait 9|TlReport|wait 1.0|TlReport|"
                "wait 2.5|TlReport")
    return ("wait 5|TlMenu start|wait 1|TlMenu submit Nate|wait 1|TlMenu unlockall|"
            f"TlMenu select {tunnel}|wait 1|TlMenu launch|wait 7|TlReport|wait 1.0|TlReport|"
            "wait 2.5|TlReport")

user32 = ctypes.windll.user32
gdi32 = ctypes.windll.gdi32
user32.SetProcessDPIAware()


def game_pids():
    out = subprocess.run(["tasklist", "/FI", "IMAGENAME eq StarcrustExpress.exe", "/FO", "CSV", "/NH"],
                         capture_output=True, text=True).stdout
    return {int(m) for m in re.findall(r'"StarcrustExpress[^"]*","(\d+)"', out)}


def find_window(_unused=None):
    pids = game_pids()
    found = []
    cb_t = ctypes.WINFUNCTYPE(ctypes.c_bool, wt.HWND, wt.LPARAM)

    def cb(hwnd, _):
        p = wt.DWORD()
        user32.GetWindowThreadProcessId(hwnd, ctypes.byref(p))
        if p.value in pids and user32.IsWindowVisible(hwnd):
            n = user32.GetWindowTextLengthW(hwnd)
            if n > 0:
                found.append(hwnd)
        return True
    user32.EnumWindows(cb_t(cb), 0)
    return found[0] if found else None


def focus_window(hwnd):
    user32.ShowWindow(hwnd, 9)
    user32.SetForegroundWindow(hwnd)
    user32.SetWindowPos(hwnd, 0, 0, 0, 0, 0, 0x0041)  # move to 0,0, keep size
    time.sleep(0.3)


def key(vk, down):
    user32.keybd_event(vk, 0, 0 if down else 2, 0)


def save_png(path, w, h, bgra):
    rows = []
    for y in range(h):
        row = bgra[y * w * 4:(y + 1) * w * 4]
        rgb = bytearray(w * 3)
        rgb[0::3] = row[2::4]
        rgb[1::3] = row[1::4]
        rgb[2::3] = row[0::4]
        rows.append(b"\x00" + bytes(rgb))
    raw = b"".join(rows)

    def chunk(t, d):
        c = struct.pack(">I", len(d)) + t + d
        return c + struct.pack(">I", zlib.crc32(t + d) & 0xFFFFFFFF)
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)) \
        + chunk(b"IDAT", zlib.compress(raw, 6)) + chunk(b"IEND", b"")
    with open(path, "wb") as f:
        f.write(png)


def screenshot(hwnd, path):
    r = wt.RECT()
    user32.GetWindowRect(hwnd, ctypes.byref(r))
    w, h = r.right - r.left, r.bottom - r.top
    hdc = user32.GetDC(0)
    mdc = gdi32.CreateCompatibleDC(hdc)
    bmp = gdi32.CreateCompatibleBitmap(hdc, w, h)
    gdi32.SelectObject(mdc, bmp)
    gdi32.BitBlt(mdc, 0, 0, w, h, hdc, r.left, r.top, 0x00CC0020 | 0x40000000)  # SRCCOPY|CAPTUREBLT

    class BMI(ctypes.Structure):
        _fields_ = [("biSize", wt.DWORD), ("biWidth", wt.LONG), ("biHeight", wt.LONG),
                    ("biPlanes", wt.WORD), ("biBitCount", wt.WORD), ("biCompression", wt.DWORD),
                    ("biSizeImage", wt.DWORD), ("x", wt.LONG), ("y", wt.LONG),
                    ("c", wt.DWORD), ("i", wt.DWORD)]
    bmi = BMI(ctypes.sizeof(BMI), w, -h, 1, 32, 0, 0, 0, 0, 0, 0)
    buf = ctypes.create_string_buffer(w * h * 4)
    gdi32.GetDIBits(mdc, bmp, 0, h, buf, ctypes.byref(bmi), 0)
    gdi32.DeleteObject(bmp)
    gdi32.DeleteDC(mdc)
    user32.ReleaseDC(0, hdc)
    save_png(path, w, h, buf.raw)


def kill_game():
    subprocess.run(["taskkill", "/F", "/IM", "StarcrustExpress.exe"],
                   capture_output=True)
    time.sleep(1.5)


def read(path):
    try:
        with open(path, "r", encoding="utf-8", errors="replace") as f:
            return f.read()
    except OSError:
        return ""


def run_tunnel(exe, logdir, out_dir, n):
    """Returns (log_text, notes)."""
    notes = []
    kill_game()
    shutil.rmtree(os.path.join(os.path.dirname(logdir), "SaveGames"), ignore_errors=True)
    for f in os.listdir(logdir) if os.path.isdir(logdir) else []:
        try:
            os.remove(os.path.join(logdir, f))
        except OSError:
            pass
    live_log = os.path.join(logdir, "Test.log")
    cmd = [exe, "-log", "-windowed", "-ResX=1280", "-ResY=720",
           f"-ExecCmds=TlScript {tl_script(TUNNELS[n - 1])}"]
    subprocess.Popen(cmd, cwd=os.path.dirname(exe))
    try:
        # wait for the menu launch, then focus the window and take the HUD shot just before
        # the first in-tunnel report (menu launch + 7 s)
        hwnd = None
        t0 = time.time()
        while time.time() - t0 < 120:
            if "TlMenu launch ->" in read(live_log):
                break
            time.sleep(0.1)
        else:
            notes.append("timed out waiting for menu launch")
        time.sleep(5.6 + (9.0 if TUNNELS[n - 1] == CITY else 0.0))
        hwnd = find_window()
        if hwnd:
            focus_window(hwnd)
            fg = user32.GetForegroundWindow()
            if fg != hwnd:
                buf = ctypes.create_unicode_buffer(256)
                user32.GetWindowTextW(fg, buf, 256)
                notes.append(f"game window is not foreground (foreground is '{buf.value}'); "
                             "keystrokes will not reach the game. Dismiss any OS dialog "
                             "(e.g. firewall prompt) and rerun")
            screenshot(hwnd, os.path.join(out_dir, f"tunnel{n}_hud.png"))
        t1 = time.time()
        while time.time() - t1 < 30 and "TlReport:" not in read(live_log):
            time.sleep(0.05)
        if hwnd and game_pids():
            key(VK_D, True)
            time.sleep(HOLD_SECONDS * 0.7)
            screenshot(hwnd, os.path.join(out_dir, f"tunnel{n}_steering.png"))
            time.sleep(HOLD_SECONDS * 0.3)
            key(VK_D, False)
            # let the remaining scripted report run
            t1 = time.time()
            while time.time() - t1 < 12:
                if read(live_log).count("TlReport:") >= 3:
                    break
                time.sleep(0.2)
            time.sleep(0.5)
        else:
            notes.append("no game window found for input/screenshots")
    finally:
        kill_game()
        time.sleep(1.0)
    dest = os.path.join(out_dir, f"tunnel{n}.log")
    if os.path.exists(live_log):
        shutil.copyfile(live_log, dest)
    return read(dest), notes


REPORT_RE = re.compile(r"TlReport: map=(\S+) ship=(\S+) loc=(.*?) rot=(R\([^)]*\)) possessed=(\d) "
                       r"inputMapped=(\d) cursor=(\d) viewportFocused=(\d) focusWidget=\S* camDistM=(\S+) camDot=(\S+)")


def check(log, notes, is_city=False):
    """Returns (list of (name, ok, detail))."""
    res = []
    reports = REPORT_RE.findall(log)
    res.append(("TlReport lines present (>=2)", len(reports) >= 2, f"{len(reports)} found"))
    if reports:
        post = reports[:]
        res.append(("possessed=1", all(r[4] == "1" for r in post), ""))
        res.append(("inputMapped=1", all(r[5] == "1" for r in post), ""))
        res.append(("viewportFocused=1", all(r[7] == "1" for r in post), ""))
    else:
        for n in ("possessed=1", "inputMapped=1", "viewportFocused=1"):
            res.append((n, False, "no reports"))
    if len(reports) >= 2:
        r0, r1 = reports[0][3], reports[1][3]
        res.append(("ship rotation changes while D held", r0 != r1, f"{r0} -> {r1}"))
    else:
        res.append(("ship rotation changes while D held", False, "need 2 reports"))
    if is_city:
        res.append(("city: every report is on M4_CityBlock", bool(reports) and all(r[0] == "M4_CityBlock" for r in reports), ", ".join(sorted({r[0] for r in reports}))))
        # T-169: the camera follows the ship (the city camera once sat 300 m away, facing away). Reports in the first seconds after a load may lag, so judge the last one.
        d, dot = float(reports[-1][8]), float(reports[-1][9])
        res.append(("camera near and facing the ship (last report, <=30 m, dot>0.8)", 0.0 <= d <= 30.0 and dot > 0.8, f"{d:.1f} m, dot {dot:.2f}"))
    audio = re.findall(r"LogTest: Audio: started (\S+) \(playing=1", log)
    flight = [a for a in audio if a.startswith("MX_FLIGHT")]
    res.append(("audio started (flight music)", bool(flight), ", ".join(audio) or "none"))
    bad_find = [l for l in log.splitlines() if "Failed to find object" in l and "/Game" in l]
    res.append(("no 'Failed to find object' for /Game", not bad_find, "; ".join(bad_find[:3])))
    bad_skip = [l for l in log.splitlines() if "SkipPackage" in l and "/Game" in l]
    res.append(("no 'SkipPackage' for /Game", not bad_skip, "; ".join(bad_skip[:3])))
    bad_err = [l for l in log.splitlines() if "LogTest: Error" in l]
    res.append(("no LogTest Error lines", not bad_err, "; ".join(bad_err[:3])))
    for n in notes:
        res.append(("run: " + n, False, ""))
    return res


def main():
    if len(sys.argv) != 3:
        print(__doc__)
        return 2
    build_dir, out_dir = (os.path.abspath(a) for a in sys.argv[1:3])
    exe = os.path.join(build_dir, "Windows", "StarcrustExpress.exe")
    if not os.path.isfile(exe):
        print(f"FAIL: {exe} not found")
        return 1
    logdir = os.path.join(build_dir, "Windows", "Test", "Saved", "Logs")
    os.makedirs(out_dir, exist_ok=True)

    overall = True
    lines = [f"# Packaged smoke: {build_dir}", ""]
    for n in (1, 2, 3, 4):
        print(f"--- run {n} ---", flush=True)
        log, notes = run_tunnel(exe, logdir, out_dir, n)
        results = check(log, notes, n == 4)
        ok = all(r[1] for r in results)
        overall &= ok
        lines.append(f"## {'City (M4_CityBlock)' if n == 4 else f'Tunnel {n}'}: {'PASS' if ok else 'FAIL'}")
        for name, good, detail in results:
            lines.append(f"- {'PASS' if good else 'FAIL'}  {name}" + (f"  ({detail})" if detail else ""))
        lines.append("")
        print("\n".join(lines[-(len(results) + 2):]), flush=True)
    lines.append(f"## OVERALL: {'PASS' if overall else 'FAIL'}")
    with open(os.path.join(out_dir, "summary.md"), "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")
    print(f"OVERALL: {'PASS' if overall else 'FAIL'}")
    return 0 if overall else 1


if __name__ == "__main__":
    sys.exit(main())
