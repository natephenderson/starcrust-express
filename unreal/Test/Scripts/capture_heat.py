"""Offscreen PIE screenshots of heat and Enforcers (T-056) on T2_TunnelGreybox. Game window only.
Run: python work/T-056/cap.py unreal/Test/Scripts/capture_heat.py work/T-056 heat_<mode> <mode>
Modes: a = heat 1, chasers behind (camera panned), b = heat 2 shots and rams, c = heat 3 tractor beam with the capture ring part filled, d = Captured fail panel.
"""
import os
import unreal

MODE = os.environ.get("CAP_MODE", "a")
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
les.load_level("/Game/Maps/T2_TunnelGreybox")
les.editor_request_begin_play()
st = {"t": 0.0, "i": 0, "h": None}
T0 = 2.0
BASE = [(T0, "CbToTunnel 1700")]
if MODE == "a":
    STEPS = BASE + [(T0 + 0.3, "CbHeat 1"), (T0 + 0.5, "CbReticle 1 0.1"), (T0 + 4.0, "SHOT"), (T0 + 4.5, "SHOT"), (T0 + 5.0, "QUIT")]
elif MODE == "b":
    STEPS = BASE + [(T0 + 0.3, "CbHeat 2"), (T0 + 0.5, "CbReticle 0.9 0.1")] + [(T0 + 2.0 + 0.35 * k, "SHOT") for k in range(8)] + [(T0 + 6.0, "QUIT")]
elif MODE == "c":
    STEPS = BASE + [(T0 + 0.3, "CbHeat 3"), (T0 + 0.5, "CbReticle 0.9 0.15"), (T0 + 2.4, "SHOT"), (T0 + 2.8, "SHOT"), (T0 + 3.2, "QUIT")]
else:
    STEPS = BASE + [(T0 + 0.3, "CbHeat 3"), (T0 + 0.5, "CbReticle 0.9 0.15"), (T0 + 5.5, "SHOT"), (T0 + 6.0, "QUIT")]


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
