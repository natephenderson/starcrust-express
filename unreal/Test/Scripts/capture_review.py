"""Offscreen PIE screenshots of the tunnel timer and the review card (T-060) on T2_TunnelGreybox. Game window only.
Run: python work/T-048/cap.py unreal/Test/Scripts/capture_review.py work/T-060 timer a   (timer mid-run, then low-time warning)
     python work/T-048/cap.py unreal/Test/Scripts/capture_review.py work/T-060 good b    (review card after a clean, early delivery)
     python work/T-048/cap.py unreal/Test/Scripts/capture_review.py work/T-060 poor c    (reckless: heat 2, hull 40, late)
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
        (4.0, "SHOT"),                 # timer mid-run
        (4.3, "CbSkipTime 120"),
        (5.5, "SHOT"),                 # low-time warning
        (6.2, "QUIT"),
    ]
elif MODE == "b":
    STEPS = [
        (2.0, "CbToTunnel 6540"),      # 70 m before the ring: a very early delivery, nothing touched
        (12.5, "SHOT"),
        (13.5, "SHOT"),
        (14.2, "QUIT"),
    ]
else:
    STEPS = [
        (2.0, "CbToTunnel 6540"),
        (2.1, "CbHeat 2"),
        (2.2, "CbHurt 60"),
        (2.3, "CbSkipTime 120"),
        (12.5, "SHOT"),
        (13.5, "SHOT"),
        (14.2, "QUIT"),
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
