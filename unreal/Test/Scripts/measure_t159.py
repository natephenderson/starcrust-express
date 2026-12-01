"""T-159: measure the Crust Bucket's turning with the real flight model and scripted input (repeatable, no walls, no map needed).

Run:  python tools/unreal/run_python.py unreal/Test/Scripts/measure_t159.py
Writes work/T-159/measurements.json (raw numbers for work/T-159/analyse_t159.py).
The harness is the editor-only UShipMeasure library, which steps a default FShipFlightModel and integrates the position
exactly as the pawn does (Position += GetVelocity() * Dt). In an empty world nothing else moves the ship.
"""
import json
import math
import os
import unreal

DT = 1.0 / 60.0
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "..", "work", "T-159", "measurements.json")
OUT = os.path.abspath(OUT)
STRIDE = unreal.ShipMeasure.sample_stride()


def step(duration, sx=0.0, sy=0.0, roll=0.0, boost=False, brake=False, sl=False, sr=False, thr=False):
    s = unreal.ShipMeasureStep()
    s.duration = duration
    s.steer_x = sx
    s.steer_y = sy
    s.roll = roll
    s.boost = boost
    s.brake = brake
    s.sharp_left = sl
    s.sharp_right = sr
    s.thruster = thr
    return s


def sim(steps):
    flat = list(unreal.ShipMeasure.simulate(steps, DT))
    return [tuple(flat[i:i + STRIDE]) for i in range(0, len(flat), STRIDE)]
# sample: 0 t, 1-3 pos, 4-6 nose, 7-9 vel, 10 speed, 11 boost meter, 12 rolling, 13 pitch


MODES = {
    # name: (warm-up steps, kwargs held during the manoeuvre). The brake-in variant brakes only from the moment the turn starts.
    "cruise": ([step(1.0)], {}),
    "boost": ([step(1.0, boost=True)], {"boost": True}),
    "brake_steady": ([step(3.0, brake=True)], {"brake": True}),
    "brake_in": ([step(1.0)], {"brake": True}),
}


def heading_deg(s):
    return math.degrees(math.atan2(s[5], s[4]))


def corner(mode, sharp, hold, tail=3.5, sy_axis=False, sign=1.0):
    warm, kw = MODES[mode]
    kws = dict(kw)
    if sharp:
        kws["sr" if sign > 0 else "sl"] = True
    sx = 0.0 if sy_axis else sign
    sy = sign if sy_axis else 0.0
    steps = list(warm) + [step(hold, sx=sx, sy=sy, **kws), step(tail, **kw)]
    return sim(steps), sum(s.duration for s in warm)


def final_angle(samples, pitch=False):
    f = samples[-1]
    return math.degrees(math.atan2(f[6], f[4])) if pitch else heading_deg(f)


def solve_release(mode, sharp, target, pitch=False, sign=1.0):
    """Bisect the time the stick is held so that the nose ends exactly at the target heading or pitch (after the rate ramps down)."""
    lo, hi = 0.05, 1.7  # long enough for 90 degrees at any rate used here, short enough that the angle never wraps past 180
    for _ in range(30):
        mid = 0.5 * (lo + hi)
        smp, _ = corner(mode, sharp, mid, sy_axis=pitch, sign=sign)
        a = final_angle(smp, pitch)
        reached = a * sign >= target * sign
        if reached:
            hi = mid
        else:
            lo = mid
    return 0.5 * (lo + hi)


def footprint(mode, sharp, pitch=False, target=90.0, sign=1.0, settle_deg=2.0, hold=None):
    if hold is None:
        hold = solve_release(mode, sharp, target * sign, pitch=pitch, sign=sign)
        # the model steps at fixed frames, so the hold is quantised: take the neighbouring frame count whose final nose is closest to the target
        best = None
        for d in (-2, -1, 0, 1, 2):
            h = hold + d * DT
            smp_try, _ = corner(mode, sharp, h, sy_axis=pitch, sign=sign)
            err = abs(final_angle(smp_try, pitch) * sign - target)
            if best is None or err < best[0]:
                best = (err, h)
        hold = best[1]
    smp, warm_t = corner(mode, sharp, hold, sy_axis=pitch, sign=sign)
    # the turn starts at the first frame after the warm-up
    i0 = int(round(warm_t / DT))
    p0 = smp[i0 - 1][1:4]
    final_nose = final_angle(smp, pitch)
    # settle: the first frame after the stick is released at which the velocity direction is within settle_deg of the final nose
    t_rel = warm_t + hold
    path = []
    settle = None
    settle_fine = None
    for k in range(i0, len(smp)):
        s = smp[k]
        v = s[7:10]
        sp = math.sqrt(v[0] ** 2 + v[1] ** 2 + v[2] ** 2)
        if pitch:
            vang = math.degrees(math.atan2(v[2], v[0]))
        else:
            vang = math.degrees(math.atan2(v[1], v[0]))
        path.append((s[0] - warm_t, (s[1] - p0[0]) / 100.0, (s[2] - p0[1]) / 100.0, (s[3] - p0[2]) / 100.0, sp / 100.0, vang))
        if settle is None and s[0] >= t_rel and abs(vang - final_nose) <= settle_deg:
            settle = len(path) - 1
        if settle_fine is None and s[0] >= t_rel and abs(vang - final_nose) <= 0.5:
            settle_fine = len(path) - 1
    pt = path[settle]
    pf = path[settle_fine]
    # path samples kept for the grid fit (every 3rd frame up to the settle point, metres, relative to the start of the turn)
    keep = [(round(p[1], 3), round(p[3] if pitch else p[2], 3)) for p in path[:settle_fine + 1:3]]
    maxlat = max(abs(p[2]) for p in path[:settle + 1]) if not pitch else max(abs(p[3]) for p in path[:settle + 1])
    fwd = pt[1]
    side = pt[3] if pitch else pt[2]
    return {
        "mode": mode, "sharp": sharp, "stick_hold_s": round(hold, 3), "final_nose_deg": round(final_nose, 2),
        "forward_m": round(fwd, 1), "sideways_m": round(abs(side), 1), "time_to_settle_s": round(pt[0], 2),
        "speed_at_start_mps": round(path[0][4], 1), "speed_at_settle_mps": round(pt[4], 1),
        "max_forward_m": round(max(p[1] for p in path[:settle + 1]), 1), "path": keep, "pitch": pitch, "exit_heading_deg": round(pf[5], 2), "fine_settle_s": round(pf[0], 2),
    }


def circle(mode, sharp, turn_s=9.0):
    """Sustained full-input turn: the steady radius is path length / heading change between 90 and 360+ degrees of velocity heading."""
    warm, kw = MODES[mode]
    kws = dict(kw)
    if sharp:
        kws["sr"] = True
    steps = list(warm) + [step(turn_s, sx=1.0, **kws)]
    smp = sim(steps)
    warm_t = sum(s.duration for s in warm)
    i0 = int(round(warm_t / DT))
    acc = 0.0
    prev = None
    rows = []
    for k in range(i0, len(smp)):
        s = smp[k]
        v = s[7:10]
        ang = math.atan2(v[1], v[0])
        if prev is not None:
            d = ang - prev[0]
            while d > math.pi:
                d -= 2 * math.pi
            while d < -math.pi:
                d += 2 * math.pi
            acc += d
            L = math.sqrt((s[1] - prev[1]) ** 2 + (s[2] - prev[2]) ** 2)
            rows.append((s[0] - warm_t, acc, L, math.sqrt(v[0] ** 2 + v[1] ** 2) / 100.0))
        prev = (ang, s[1], s[2])
    # steady window: from the time the yaw rate has fully ramped (0.35 s + the 0.3 s lag), while speed holds within 3 percent of its value there
    t_start = 1.0
    sel = [r for r in rows if r[0] >= t_start]
    v_ref = sel[0][3]
    sel = [r for r in sel if abs(r[3] - v_ref) <= 0.03 * v_ref]
    # stop at the first speed excursion
    win = []
    for r in rows:
        if r[0] < t_start:
            continue
        if abs(r[3] - v_ref) > 0.03 * v_ref:
            break
        win.append(r)
    dtheta = win[-1][1] - win[0][1]
    L = sum(r[2] for r in win[1:])
    rate = math.degrees(dtheta) / (win[-1][0] - win[0][0])
    return {
        "mode": mode, "sharp": sharp, "steady_speed_mps": round(v_ref, 1), "turn_rate_deg_s": round(rate, 1),
        "radius_m": round(L / dtheta / 100.0, 1), "window_s": round(win[-1][0] - win[0][0], 2), "window_deg": round(math.degrees(dtheta)),
        "time_to_full_rate_s": None,
    }


def baseline(mode, secs):
    warm, kw = MODES[mode]
    return sim(list(warm) + [step(secs, **kw)]), sum(s.duration for s in warm)


def barrel_roll(mode, sign=1.0, secs=3.0):
    warm, kw = MODES[mode]
    steps = list(warm) + [step(DT, sx=sign, thr=True, **kw), step(secs, **kw)]
    smp = sim(steps)
    base, warm_t = baseline(mode, secs + DT)
    i0 = int(round(warm_t / DT))
    prof = []
    for k in range(i0, min(len(smp), len(base))):
        d = [(smp[k][j] - base[k][j]) / 100.0 for j in (1, 2, 3)]
        prof.append((smp[k][0] - warm_t, d))
    peak = max(prof, key=lambda p: abs(p[1][1]))
    fin = prof[-1]
    return {
        "mode": mode, "roll_dir": sign, "peak_lateral_m": round(abs(peak[1][1]), 1), "peak_at_s": round(peak[0], 2),
        "settled_lateral_m": round(abs(fin[1][1]), 1), "forward_loss_m_after_%ss" % secs: round(-fin[1][0], 1),
        "lateral_at_roll_end_0.6s_m": round(abs(prof[int(0.6 / DT)][1][1]), 1),
        "boost_after": round(smp[-1][11], 3),
    }


def thrust(mode, hold_s, sign=1.0, secs=1.5):
    warm, kw = MODES[mode]
    steps = list(warm) + [step(hold_s, sy=sign, thr=True, **kw), step(secs, **kw)]
    smp = sim(steps)
    base, warm_t = baseline(mode, hold_s + secs)
    i0 = int(round(warm_t / DT))
    k_end = i0 + int(round(hold_s / DT))
    dz = [(smp[k][3] - base[k][3]) / 100.0 for k in range(i0, min(len(smp), len(base)))]
    peak_v = max(abs(smp[k][9] - base[k][9]) for k in range(i0, min(len(smp), len(base)))) / 100.0
    return {"mode": mode, "hold_s": hold_s, "offset_at_release_m": round(abs(dz[k_end - i0 - 1]), 1), "offset_settled_m": round(abs(dz[-1]), 1), "peak_mps": round(peak_v, 1)}


def mesh_bounds():
    out = {}
    for name in ("SM_CrustBucket_Hull", "SM_CrustBucket_Dome", "SM_CrustBucket_Topper", "SM_Pip_Seated"):
        try:
            m = unreal.load_asset("/Game/Art/M3/%s.%s" % (name, name))
            b = m.get_bounds()
            e = b.box_extent
            out[name] = {"size_cm_xyz": [round(e.x * 2, 1), round(e.y * 2, 1), round(e.z * 2, 1)], "origin_cm": [round(b.origin.x, 1), round(b.origin.y, 1), round(b.origin.z, 1)]}
        except Exception as ex:  # noqa: BLE001
            out[name] = "unavailable: %s" % ex
    return out


def main():
    res = {"dt": DT, "defaults": {"TopSpeed_cms": 11000, "BoostSpeed_cms": 16500, "TurnRate_deg_s": 63, "TurnRampSec": 0.35, "VelocityLagSec": 0.3, "SharpTurnMultiplier": 1.75, "BrakeDriftSpeed_cms": 1600, "BrakeDecel": 8000, "Accel": 8000}}
    res["circle"] = []
    res["corner"] = []
    for mode in ("cruise", "boost", "brake_steady"):
        for sharp in (False, True):
            res["circle"].append(circle(mode, sharp))
    for mode in ("cruise", "boost", "brake_steady", "brake_in"):
        for sharp in (False, True):
            nominal = footprint(mode, sharp)
            res["corner"].append(nominal)
            # release errors of about 5 degrees of nose heading either side (a player who lets go a little early or late)
            rate = 110.0 if sharp else 63.0
            for tag, dh in (("early5", -5.0 / rate), ("late5", 5.0 / rate)):
                v = footprint(mode, sharp, hold=nominal["stick_hold_s"] + dh)
                v["variant"] = tag
                res["corner"].append(v)
            unreal.log("corner %s sharp=%s done" % (mode, sharp))
    res["pitch"] = []
    for target, label in ((90.0, "climb_to_vertical"), (-90.0, "dive_to_vertical")):
        r = footprint("cruise", False, pitch=True, target=abs(target), sign=1.0 if target > 0 else -1.0)
        r["label"] = label
        res["pitch"].append(r)
    # a 45 degree pitch change too (a ramp up into a street)
    res["roll"] = [barrel_roll(m) for m in ("cruise", "boost")]
    res["thrust"] = [thrust("cruise", h) for h in (0.25, 0.5, 1.0, 2.0)] + [thrust("boost", 1.0)]
    res["mesh_bounds"] = mesh_bounds()
    res["collision"] = {"sphere_radius_cm": 160.0, "roll_scale": 0.7, "roll_radius_cm": 112.0, "note": "ACrustBucketPawn::Collision, InitSphereRadius(160); BaseCollisionRadius copied at BeginPlay; scaled by FShipFlightModel::GetHitboxScale() during a barrel roll"}
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with open(OUT, "w") as f:
        json.dump(res, f, indent=1)
    unreal.log("T159 measurements written to %s" % OUT)


main()
