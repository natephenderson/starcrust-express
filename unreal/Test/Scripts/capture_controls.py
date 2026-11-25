"""Offscreen PIE screenshots for T-036: mid barrel roll (Barrel Roll! notice), thrust up (jet and Thrust Up notice), panned camera.
Run through work/T-013/cap.py (it launches the editor offscreen and collects the shots)."""
import unreal

les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
les.load_level("/Game/Maps/M1_Greybox")
les.editor_request_begin_play()

st = {"t": 0.0, "i": 0, "h": None}
STEPS = [
    (2.5, "CbToShop"),
    (3.5, "CbThruster 1 2"),   # barrel roll right
    (3.72, "SHOT"),            # mid roll
    (5.5, "CbThruster 0 70"),  # thrust up, held
    (5.95, "SHOT"),
    (7.8, "CbToShop"),
    (8.2, "CbReticle 1 0.3"),      # right stick pushed right and a little up
    (9.4, "SHOT"),
    (9.8, "QUIT"),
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
