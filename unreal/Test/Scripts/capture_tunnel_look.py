"""Offscreen PIE screenshots of the warp tunnel look (T-068): start, tight bend, hugging the wall, boost. Game window only.
Run: python work/T-048/cap.py unreal/Test/Scripts/capture_tunnel_look.py work/T-068 look
"""
import unreal

les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
les.load_level("/Game/Maps/T2_TunnelGreybox")
les.editor_request_begin_play()
st = {"t": 0.0, "i": 0, "h": None}
STEPS = [
    (3.0, "SHOT"),                # 0 start of the tunnel
    (3.1, "CbGiveWarp"),
    (3.2, "CbWarp"),
    (3.6, "SHOT"),               # 1 warp boost speed on the straight
    (5.5, "CbToTunnel 3850"),     # middle of the 160 degree left bend
    (6.05, "CbSteer -0.16 0"),
    (7.2, "SHOT"),               # 2 tight bend
    (7.3, "CbToTunnel 3850"),
    (7.35, "CbSteer 0.6 0"),      # out to the outer wall
    (8.6, "SHOT"),               # 3 hugging the wall
    (9.5, "QUIT"),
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
