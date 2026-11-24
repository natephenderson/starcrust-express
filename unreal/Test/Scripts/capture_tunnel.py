"""Offscreen PIE screenshots inside /Game/Maps/T2_TunnelGreybox (T-048): straight at the start and a bend. Game window only (HighResShot).
Run with work/T-048/cap.py: python work/T-048/cap.py unreal/Test/Scripts/capture_tunnel.py work/T-048 tunnel
"""
import unreal

les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
les.load_level("/Game/Maps/T2_TunnelGreybox")
les.editor_request_begin_play()
st = {"t": 0.0, "i": 0, "h": None}
STEPS = [
    (2.5, "SHOT"),                 # straight, start stretch
    (3.0, "CbToTunnel 1100"),      # the middle of the first left bend (110 degrees)
    (3.05, "CbSteer -0.14 0"),     # steer left along the bend
    (4.0, "SHOT"),
    (4.2, "CbToTunnel 4000"),      # the middle of the 160 degree left bend
    (4.25, "CbSteer -0.16 0"),
    (5.2, "SHOT"),
    (6.0, "QUIT"),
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
        unreal.log("CAPTURE at %.2f" % st["t"])
    elif cmd == "QUIT":
        unreal.unregister_slate_post_tick_callback(st["h"])
        unreal.SystemLibrary.execute_console_command(w, "QUIT_EDITOR")
    else:
        unreal.SystemLibrary.execute_console_command(w, cmd)


st["h"] = unreal.register_slate_post_tick_callback(tick)
