"""Offscreen PIE screenshots of the style drive (T-058) on T2_TunnelGreybox. Game window only.
Run: python work/T-056/cap.py unreal/Test/Scripts/capture_style.py work/T-058 style_<mode> <mode>
Modes: a = near miss pop text with the meter partly charged, b = meter full (ready, selected ability), c = Crust Shield active, d = Blink mid-effect, e = Warp mid-jump.
"""
import os
import unreal

MODE = os.environ.get("CAP_MODE", "a")
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
les.load_level("/Game/Maps/T2_TunnelGreybox")
les.editor_request_begin_play()
st = {"t": 0.0, "i": 0, "h": None}
T0 = 2.0
BASE = [(T0, "CbToTunnel 1700"), (T0 + 0.1, "CbSteer 0 0")]
if MODE == "a":
    STEPS = BASE + [(T0 + 0.3, "CbStyle 30"), (T0 + 0.4, "CbSpawnNearMiss 30"), (T0 + 1.3, "SHOT"), (T0 + 1.6, "SHOT"), (T0 + 2.0, "QUIT")]
elif MODE == "b":
    STEPS = BASE + [(T0 + 0.3, "CbStyle 100"), (T0 + 0.8, "SHOT"), (T0 + 1.2, "QUIT")]
elif MODE == "c":
    STEPS = BASE + [(T0 + 0.3, "CbStyleSelect 1"), (T0 + 0.4, "CbStyleFire"), (T0 + 1.5, "SHOT"), (T0 + 2.0, "SHOT"), (T0 + 2.5, "QUIT")]
elif MODE == "d":
    STEPS = BASE + [(T0 + 0.3, "CbStyleSelect 0"), (T0 + 0.4, "CbStyleFire"), (T0 + 0.5, "SHOT"), (T0 + 0.6, "SHOT"), (T0 + 1.0, "QUIT")]
else:
    STEPS = BASE + [(T0 + 0.3, "CbStyleSelect 2"), (T0 + 0.4, "CbStyleFire"), (T0 + 0.5, "SHOT"), (T0 + 0.6, "SHOT"), (T0 + 1.0, "QUIT")]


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
