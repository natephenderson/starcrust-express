"""Offscreen PIE screenshots for T-072 on T2_TunnelGreybox (game window only): cruise at 11000, boost at 16500 with Extra Crispy, mid-turn drifting wide.
Run: python work/T-048/cap.py unreal/Test/Scripts/capture_t072.py work/T-072 t072
"""
import unreal

les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
les.load_level("/Game/Maps/T2_TunnelGreybox")
les.editor_request_begin_play()
st = {"t": 0.0, "i": 0, "h": None}
STEPS = [
    (1.0, "CbToTunnel 1700"),
    (2.2, "SHOT"),                # cruise at 11000
    (2.3, "CbBoost 1"),
    (4.0, "SHOT"),                # boost, Extra Crispy
    (4.1, "CbBoost 0"),
    (4.2, "CbToTunnel 2600"),
    (4.3, "CbSteer 0.8 0"),       # hold right: the nose swings, the ship slides wide
    (4.9, "SHOT"),
    (5.1, "SHOT"),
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
