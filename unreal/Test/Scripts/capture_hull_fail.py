"""Offscreen PIE screenshots of the T2 tunnel hull bar and fail panels (T-052). Game window only.
Run: python work/T-048/cap.py unreal/Test/Scripts/capture_hull_fail.py work/T-052 hit a      (hull bar, then blown-up panel)
     python work/T-048/cap.py unreal/Test/Scripts/capture_hull_fail.py work/T-052 time b     (out-of-time panel)
"""
import os
import unreal

MODE = os.environ.get("CAP_MODE", "a")
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
les.load_level("/Game/Maps/T2_TunnelGreybox")
les.editor_request_begin_play()
st = {"t": 0.0, "i": 0, "h": None}
if MODE == "a":
    STEPS = [
        (2.0, "CbToTunnel 1700"),
        (2.3, "CbHurt 35"),
        (3.0, "SHOT"),                 # hull bar at 65
        (4.0, "CbHurt 40"),
        (5.2, "CbHurt 25"),            # hull 0: blown up
        (5.9, "SHOT"),
        (6.5, "QUIT"),
    ]
else:
    STEPS = [
        (2.0, "CbToTunnel 1700"),
        (2.3, "CbSkipTime 400"),
        (3.0, "SHOT"),                 # out of time
        (3.6, "QUIT"),
    ]


def tick(dt):
    st["t"] += dt
    w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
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
    else:
        unreal.SystemLibrary.execute_console_command(w, cmd)


st["h"] = unreal.register_slate_post_tick_callback(tick)
