"""T-121: chase-camera screenshots of a dressed tunnel at the distances (metres) in env CAP_DIST (comma list). Run through work/T-048/cap.py with CAP_MODE = t2|sauce|rings."""
import os
import unreal

MODE = os.environ.get("CAP_MODE", "t2")
MAPS = {"t2": "/Game/Maps/T2_TunnelGreybox", "sauce": "/Game/Maps/M3_SauceNebulaBypass", "rings": "/Game/Maps/M3_PepperoniRingsLoop"}
DIST = [float(x) for x in os.environ.get("CAP_DIST", "300,1000,3000").split(",")]
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
les.load_level(MAPS[MODE])
les.editor_request_begin_play()
st = {"t": 0.0, "i": 0, "h": None}
STEPS = []
t = 2.5
for d in DIST:
    STEPS += [(t, "CbToTunnel %g" % d), (t + 0.5, "SHOT")]
    t += 1.0
STEPS.append((t + 0.5, "QUIT"))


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
