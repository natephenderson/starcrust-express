"""Offscreen PIE screenshots of the T-061 level on T2_TunnelGreybox. Game window only.
Run (rendering needed, so not run_python.py):
  python work/T-048/cap.py unreal/Test/Scripts/capture_t061.py work/T-061 run run      (autopilot flies the whole tunnel: start, dense stretch, gate chain, bend, review card)
  python work/T-048/cap.py unreal/Test/Scripts/capture_t061.py work/T-061 aim aim      (crosshair on targets, laser)
  python work/T-048/cap.py unreal/Test/Scripts/capture_t061.py work/T-061 heat heat    (heat 3 chase)
  python work/T-048/cap.py unreal/Test/Scripts/capture_t061.py work/T-061 fx fx        (Blink flash, tractor beam)
cap.py copies the screenshots as <prefix>_<n>.png; "run" shots are listed in SHOTS below in order.
"""
import os
import unreal

MODE = os.environ.get("CAP_MODE", "run")
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
les.load_level("/Game/Maps/T2_TunnelGreybox")
les.editor_request_begin_play()
st = {"t": 0.0, "i": 0, "h": None}

if MODE == "run":
    # Game-time steps (the autopilot weaves and hunts gates at cruise; see sim numbers in work/T-061/handoff.md).
    G = [(0.3, "SHOT"), (0.8, "SHOT"),                                   # start junction
         (47.5, "SHOT"), (49.5, "SHOT"), (51.5, "SHOT"),                # dense stretch (F2, 2.9 to 3.3 km)
         (56.0, "SHOT"), (57.5, "SHOT"), (59.0, "SHOT"),                # gate chain (3.4 km)
         (62.0, "SHOT"), (64.5, "SHOT"), (67.0, "SHOT"),                # tight bend (3.6 to 4.8 km)
         (102.0, "SHOT"), (104.0, "SHOT"), (106.0, "SHOT"), (108.0, "SHOT"),   # the finale gauntlet
         (119.0, "SHOT"), (121.0, "SHOT"), (123.0, "SHOT"), (125.0, "SHOT"), (127.0, "SHOT"), (128.0, "QUIT")]   # review card
    PRE = [(1.0, "slomo 2"), (1.1, "CbAuto 3 0")]
elif MODE == "card":
    # Same autopilot run, only the review card at the end (the rendered run is a few seconds slower than the headless one).
    G = [(129.0, "SHOT"), (131.0, "SHOT"), (133.0, "SHOT"), (135.0, "SHOT"), (137.0, "SHOT"), (139.0, "QUIT")]
    PRE = [(1.0, "slomo 2"), (1.1, "CbAuto 3 0")]
elif MODE == "aim":
    G = []
    PRE = [(1.0, "CbToTunnel 100"), (1.1, "CbSpawnTraffic 1 0 170 0"), (2.2, "SHOT"), (2.5, "SHOT"), (2.6, "CbFire 1"), (2.85, "SHOT"), (3.15, "SHOT"),
           (3.4, "CbFire 0"), (3.5, "CbSpawnTraffic 0 0 120 0"), (4.2, "SHOT"), (4.5, "QUIT")]
elif MODE == "heat":
    G = []
    PRE = [(1.0, "CbToTunnel 5300"), (1.2, "CbHeat 3"), (3.0, "SHOT"), (3.6, "SHOT"), (3.7, "CbReticle 0.9 0.15"), (4.2, "SHOT"), (4.7, "SHOT"), (5.3, "SHOT"), (5.8, "QUIT")]
else:
    G = []
    PRE = [(1.0, "CbToTunnel 1010"), (1.2, "CbStyleSelect 0"), (1.3, "CbStyleFire"), (1.36, "SHOT"), (1.5, "SHOT"), (1.7, "SHOT"),
           (2.5, "CbToTunnel 5300"), (2.6, "CbHeat 3"), (3.8, "CbReticle 0.9 0.15"), (4.6, "SHOT"), (5.1, "SHOT"), (5.6, "SHOT"), (6.0, "QUIT")]


def tick(dt):
    st["t"] += dt
    w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
    if w is None:
        return
    if st["i"] < len(PRE):
        when, cmd = PRE[st["i"]]
        if st["t"] < when:
            return
        st["i"] += 1
    else:
        gi = st["i"] - len(PRE)
        if gi >= len(G):
            return
        when, cmd = G[gi]
        if unreal.GameplayStatics.get_time_seconds(w) < when:
            return
        st["i"] += 1
    if cmd == "SHOT":
        unreal.SystemLibrary.execute_console_command(w, "HighResShot 1920x1080")
    elif cmd == "QUIT":
        unreal.unregister_slate_post_tick_callback(st["h"])
        unreal.SystemLibrary.execute_console_command(w, "QUIT_EDITOR")
    else:
        unreal.SystemLibrary.execute_console_command(w, cmd)


st["h"] = unreal.register_slate_post_tick_callback(tick)
