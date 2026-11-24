"""Offscreen PIE screenshots of the T2 tunnel traffic (T-050): traffic ahead on a straight, a boost gate chain, an avoid-only star cruiser. Game window only.
Run: python work/T-048/cap.py unreal/Test/Scripts/capture_traffic.py work/T-050 traffic
"""
import unreal

les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
les.load_level("/Game/Maps/T2_TunnelGreybox")
les.editor_request_begin_play()
st = {"t": 0.0, "i": 0, "h": None}
STEPS = [
    (2.0, "CbToTunnel 1620"),
    (2.4, "SHOT"),               # traffic ahead on the straight
    (2.6, "CbToTunnel 1950"),
    (3.3, "SHOT"),               # the gate chain at 2000 m
    (3.5, "CbToTunnel 1830"),
    (4.6, "SHOT"),               # star cruiser (striped) ahead on the left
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
