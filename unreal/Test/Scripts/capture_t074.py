"""Offscreen PIE screenshots of the laser (T-054) on T2_TunnelGreybox. Game window only.
Run: python work/T-048/cap.py unreal/Test/Scripts/capture_laser.py work/T-054 laser_<mode> <mode>
Modes: a = firing at a civilian ship (bolt and spark), b = the civilian popping, c = bolts sparking off a large asteroid, d = coil overheated.
"""
import os
import unreal

MODE = os.environ.get("CAP_MODE", "a")
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
les.load_level("/Game/Maps/T2_TunnelGreybox")
les.editor_request_begin_play()
st = {"t": 0.0, "i": 0, "h": None}
T0 = 2.0
if MODE == "a":
    # Reticle nudged right onto a civilian ship in the right lane: the lock bracket is closing in.
    STEPS = [(T0, "CbToTunnel 1700"), (T0 + 0.15, "CLEAR"), (T0 + 0.3, "CbSpawnTraffic 1 2 70 11000"),
             (T0 + 0.9, "SHOT"), (T0 + 1.0, "SHOT"), (T0 + 2.0, "QUIT")]
elif MODE == "b":
    STEPS = [(T0, "CbToTunnel 1700"), (T0 + 0.15, "CLEAR"), (T0 + 0.3, "CbSpawnTraffic 1 2 70 11000"),
             (T0 + 1.2, "CbFire 1"), (T0 + 1.3, "SHOT"), (T0 + 1.38, "SHOT"), (T0 + 1.8, "CbFire 0"), (T0 + 2.5, "QUIT")]
elif MODE == "c":
    # A cargo ship shot down: the cloud of little boxes at the wreck.
    STEPS = [(T0, "CbToTunnel 1700"), (T0 + 0.15, "CLEAR"), (T0 + 0.3, "CbSpawnTraffic 3 2 70 11000"),
             (T0 + 1.2, "CbFire 1"), (T0 + 2.15, "SHOT"), (T0 + 2.3, "SHOT"), (T0 + 2.5, "CbFire 0"), (T0 + 3.5, "QUIT")]
else:
    # Flying into a medium asteroid: speed lost.
    STEPS = [(T0, "CbToTunnel 1700"), (T0 + 0.15, "CLEAR"), (T0 + 0.3, "CbSpawnTraffic 2 0 80 0"), (T0 + 1.1, "SHOT"), (T0 + 1.2, "SHOT"), (T0 + 1.35, "SHOT"), (T0 + 2.5, "QUIT")]


def track(w):
    """Keeps the reticle stick on the spawned object (the greybox has no aiming input in headless PIE)."""
    import math
    ship = obj = None
    for a in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.Actor):
        n = a.get_class().get_name()
        if n == "CrustBucketPawn": ship = a
        elif "TrafficObject" in n: obj = a
    if not ship or not obj:
        return
    d = unreal.MathLibrary.inverse_transform_direction(ship.get_actor_transform(), obj.get_actor_location() - ship.get_actor_location())
    yaw = math.degrees(math.atan2(d.y, d.x))
    pitch = math.degrees(math.atan2(d.z, math.hypot(d.x, d.y)))
    sx, sy = max(-1.0, min(1.0, yaw / 12.0)), max(-1.0, min(1.0, pitch / 12.0))
    unreal.SystemLibrary.execute_console_command(w, "CbReticle %f %f" % (sx, sy))


def tick(dt):
    st["t"] += dt
    w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
    if w is not None and MODE in ("a", "b", "c") and T0 + 0.45 < st["t"] < T0 + 2.4:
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
        # The level's own traffic would clutter the shot: remove it, then the spawned objects are the only ones.
        for a in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.Actor):
            if "TrafficObject" in a.get_class().get_name():
                a.destroy_actor()
            elif a.get_class().get_name() == "TunnelTrack" and MODE != "d":
                a.set_editor_property("lane_offset_cm", 900.0)   # side lanes close to the nose line so the reticle nudge reaches them
    else:
        unreal.SystemLibrary.execute_console_command(w, cmd)


st["h"] = unreal.register_slate_post_tick_callback(tick)
