"""T-141: look-dev captures + frame time. CAP_MODE = t2|sauce|rings|close. CAP_DIST = tunnel metres for the chase shot (default 300).
Writes HighResShot (clean, no HUD) and Shot ShowUI (with HUD) and logs 'FRAMEMS <avg ms>' over a 2 s window. Run through work/T-132/cap.py."""
import os
import unreal

MODE = os.environ.get("CAP_MODE", "t2")
DIST = os.environ.get("CAP_DIST", "300")
MAPS = {"t2": "/Game/Maps/T2_TunnelGreybox", "sauce": "/Game/Maps/M3_SauceNebulaBypass", "rings": "/Game/Maps/M3_PepperoniRingsLoop", "close": "/Game/Maps/T2_TunnelGreybox"}
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
les.load_level(MAPS[MODE])
les.editor_request_begin_play()
st = {"t": 0.0, "i": 0, "h": None, "acc": 0.0, "n": 0}
if MODE == "close":
    STEPS = [(2.0, "CbToTunnel " + DIST), (4.0, "HighResShot 1920x1080"), (5.0, "HighResShot 1920x1080"), (6.0, "HighResShot 1920x1080"), (7.0, "HighResShot 1920x1080"), (8.0, "HighResShot 1920x1080"), (9.0, "QUIT")]
else:
    STEPS = [(2.0, "t.MaxFPS 0"), (2.05, "r.VSync 0"), (2.07, "r.PostProcessing.DisableMaterials " + os.environ.get("CAP_NOPP", "0")), (2.1, "CbToTunnel " + DIST), (2.5, "r.ProfileGPU.ShowUI 0"), (3.0, "MEASURE"), (4.0, "ProfileGPU"), (4.5, "ProfileGPU"), (5.0, "ENDMEASURE"), (5.2, "HighResShot 1920x1080"), (5.8, "Shot ShowUI"), (6.6, "QUIT")]


def tick(dt):
    st["t"] += dt
    w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
    if w is None:
        return
    if st["acc"] >= 0.0 and st.get("meas"):
        st["acc"] += dt
        st["n"] += 1
    while st["i"] < len(STEPS) and st["t"] >= STEPS[st["i"]][0]:
        cmd = STEPS[st["i"]][1]
        st["i"] += 1
        if cmd == "MEASURE":
            st["meas"] = True; st["acc"] = 0.0; st["n"] = 0
        elif cmd == "ENDMEASURE":
            st["meas"] = False
            unreal.log("FRAMEMS %.2f over %d frames" % (1000.0 * st["acc"] / max(1, st["n"]), st["n"]))
        elif cmd == "QUIT":
            unreal.unregister_slate_post_tick_callback(st["h"])
            unreal.SystemLibrary.execute_console_command(w, "QUIT_EDITOR")
            return
        else:
            unreal.SystemLibrary.execute_console_command(w, cmd)


st["h"] = unreal.register_slate_post_tick_callback(tick)
