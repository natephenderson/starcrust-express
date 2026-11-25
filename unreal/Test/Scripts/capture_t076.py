"""Offscreen PIE screenshots of the Enforcer rework (T-076) on T2_TunnelGreybox. Game window only.
Run: python work/T-076/cap.py unreal/Test/Scripts/capture_t076.py work/T-076 t076_<mode> <mode>
Modes: a = heat 1, Enforcers on station ahead; b = heat 2, a bolt coming at the camera; c = an Enforcer being shot down;
       d = heat 3, the beam charge countdown; e = the escape window prompt; f = the Captured fail.
"""
import math
import os
import unreal

MODE = os.environ.get("CAP_MODE", "a")
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
les.load_level("/Game/Maps/T2_TunnelGreybox")
les.editor_request_begin_play()
st = {"t": 0.0, "i": 0, "h": None}
T0 = 2.0
BASE = [(T0, "CbToTunnel 1700"), (T0 + 0.15, "CLEAR"), (T0 + 0.2, "CbAuto 1 0")]


def shots(start, n, step):
    return [(start + step * k, "SHOT") for k in range(n)]


if MODE == "a":
    STEPS = BASE + [(T0 + 0.3, "CbHeat 1")] + shots(T0 + 7.0, 2, 0.5) + [(T0 + 8.0, "QUIT")]
elif MODE == "b":
    STEPS = BASE + [(T0 + 0.3, "CbHeat 2")] + shots(T0 + 2.2, 24, 0.1) + [(T0 + 5.0, "QUIT")]
elif MODE == "c":
    STEPS = [(T0, "CbToTunnel 1700"), (T0 + 0.15, "CLEAR"), (T0 + 0.3, "CbHeat 1"), (T0 + 4.5, "CbFire 1")] + shots(T0 + 5.9, 14, 0.1) + [(T0 + 8.0, "CbFire 0"), (T0 + 8.5, "QUIT")]
elif MODE == "d":
    STEPS = BASE + [(T0 + 0.3, "CbHeat 3")] + shots(float(os.environ.get("CAP_AT", "6.5")) + T0, 3, 0.4) + [(T0 + 10.0, "QUIT")]
elif MODE == "e":
    STEPS = BASE + [(T0 + 0.3, "CbHeat 3"), (float(os.environ.get("CAP_SLOMO", "8.0")) + T0, "slomo 0.1")] + shots(float(os.environ.get("CAP_AT", "8.2")) + T0, 6, 0.25) + [(T0 + 22.0, "QUIT")]
else:
    STEPS = BASE + [(T0 + 0.3, "CbHeat 3")] + shots(float(os.environ.get("CAP_AT", "10.0")) + T0, 3, 0.5) + [(T0 + 14.0, "QUIT")]


def track(w):
    """Keeps the reticle stick on the nearest Enforcer (the greybox has no aiming input in headless PIE)."""
    ship = best = None
    bd = 1e12
    for a in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.Actor):
        n = a.get_class().get_name()
        if n == "CrustBucketPawn":
            ship = a
    if not ship:
        return
    for a in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.Actor):
        if a.get_class().get_name() == "EnforcerShip":
            d = (a.get_actor_location() - ship.get_actor_location()).length()
            if d < bd:
                bd, best = d, a
    if not best:
        return
    d = unreal.MathLibrary.inverse_transform_direction(ship.get_actor_transform(), best.get_actor_location() - ship.get_actor_location())
    yaw = math.degrees(math.atan2(d.y, d.x))
    pitch = math.degrees(math.atan2(d.z, math.hypot(d.x, d.y)))
    sx, sy = max(-1.0, min(1.0, yaw / 12.0)), max(-1.0, min(1.0, pitch / 12.0))
    unreal.SystemLibrary.execute_console_command(w, "CbReticle %f %f" % (sx, sy))
    # Steer the ship round so the Enforcer sits on the nose (it stands 60 to 90 m ahead, off the centre line).
    ex, ey = max(-1.0, min(1.0, yaw / 8.0)), max(-1.0, min(1.0, pitch / 8.0))
    unreal.SystemLibrary.execute_console_command(w, "CbSteer %f %f" % (ex, ey))


def tick(dt):
    st["t"] += dt
    w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
    if w is not None and MODE == "c" and T0 + 3.0 < st["t"] < T0 + 9.0:
        track(w)
    if w is None or st["i"] >= len(STEPS):
        return
    when, cmd = STEPS[st["i"]]
    if st["t"] < when:
        return
    st["i"] += 1
    if cmd == "SHOT":
        unreal.SystemLibrary.execute_console_command(w, "HighResShot 1920x1080")
    elif cmd == "QUIT":
        unreal.unregister_slate_post_tick_callback(st["h"])
        unreal.SystemLibrary.execute_console_command(w, "QUIT_EDITOR")
    elif cmd == "CLEAR":
        for a in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.Actor):
            if "TrafficObject" in a.get_class().get_name():
                a.destroy_actor()
    else:
        unreal.SystemLibrary.execute_console_command(w, cmd)


st["h"] = unreal.register_slate_post_tick_callback(tick)
