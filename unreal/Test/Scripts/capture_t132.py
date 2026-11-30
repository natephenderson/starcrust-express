"""T-132: PIE screenshots of the techline HUD. CAP_MODE = t2|sauce|rings|states|ratio. Run through work/T-132/cap.py (copies the shots to work/T-132/screens).
  chase shots per tunnel (t2/sauce/rings); states = overheat, low pizza, boost empty, parry cue (t2); ratio = a chase shot at 1920x1200 (set RESX/RESY).
"""
import os
import unreal

MODE = os.environ.get("CAP_MODE", "t2")
MAPS = {"t2": "/Game/Maps/T2_TunnelGreybox", "sauce": "/Game/Maps/M3_SauceNebulaBypass", "rings": "/Game/Maps/M3_PepperoniRingsLoop", "states": "/Game/Maps/T2_TunnelGreybox", "ratio": "/Game/Maps/T2_TunnelGreybox"}
RES = "%sx%s" % (os.environ.get("RESX", "1920"), os.environ.get("RESY", "1080"))
SHOT = "Shot ShowUI"
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
les.load_level(MAPS[MODE])
les.editor_request_begin_play()
st = {"t": 0.0, "i": 0, "h": None}
if MODE in ("t2", "sauce", "rings"):
    STEPS = [(2.0, "CbToTunnel 300"), (3.5, "CbStyle 0.5"), (4.2, SHOT), (4.8, "QUIT")]
elif MODE == "ratio":
    STEPS = [(2.0, "CbToTunnel 300"), (3.5, "CbStyle 0.5"), (4.2, SHOT), (4.8, "QUIT")]
else:
    STEPS = [
        (2.0, "CbToTunnel 300"),
        (2.5, "CbFire 1"),
        (7.0, SHOT), (7.4, "CbFire 0"),                       # overheat (laser held until it locks out)
        (8.0, "CbHurt 78"),
        (9.0, SHOT),                                          # low pizza
        (9.4, "CbBoost 1"),
        (16.0, SHOT), (16.4, "CbBoost 0"),                    # boost empty
        (17.0, "CbParry"), (17.02, SHOT),                     # parry cue
        (18.0, "QUIT"),
    ]


def tick(dt):
    st["t"] += dt
    w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
    if w is None or st["i"] >= len(STEPS):
        return
    while st["i"] < len(STEPS) and st["t"] >= STEPS[st["i"]][0]:
        cmd = STEPS[st["i"]][1]
        st["i"] += 1
        if cmd == "QUIT":
            unreal.unregister_slate_post_tick_callback(st["h"])
            unreal.SystemLibrary.execute_console_command(w, "QUIT_EDITOR")
            return
        unreal.SystemLibrary.execute_console_command(w, cmd)


st["h"] = unreal.register_slate_post_tick_callback(tick)
