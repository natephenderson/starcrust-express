"""Offscreen PIE screenshots in the tightest bend of /Game/Maps/T2_TunnelGreybox (T-067): at cruise, and hugging the outer wall. Game window only.
Run: python work/T-048/cap.py unreal/Test/Scripts/capture_tunnel_cam.py work/T-067 bend
"""
import unreal

les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
les.load_level("/Game/Maps/T2_TunnelGreybox")
les.editor_request_begin_play()
st = {"t": 0.0, "i": 0, "h": None}
STEPS = [
    (2.0, "CbToTunnel 3850"),     # just before the middle of the 160 degree left bend
    (2.05, "CbSteer -0.16 0"),    # follow the bend
    (3.2, "SHOT"),                # tightest bend at cruise
    (3.3, "CbToTunnel 3850"),
    (3.35, "CbSteer 0.6 0"),      # steer right: out to the outer wall of the left bend
    (4.6, "SHOT"),
    (4.8, "SHOT"),
    (5.5, "QUIT"),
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
