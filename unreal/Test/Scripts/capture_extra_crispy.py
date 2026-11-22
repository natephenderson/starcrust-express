"""Offscreen PIE screenshots for T-033: the HUD shop name, a Pepperoni Ring chain, and Extra Crispy with the badge.
Run through work/T-013/cap.py (it launches the editor offscreen and collects the shots).
The ship is placed on the first ring chain of leg 0 (Shop_Crater -> Cust_Pennant), flying along the leg."""
import os
import sys
import unreal

sys.path.insert(0, os.path.join(unreal.Paths.project_dir(), "Scripts"))
import m1_layout as L  # noqa: E402

les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
les.load_level("/Game/Maps/M1_Greybox")
les.editor_request_begin_play()

rings = [r for r in L.rings() if r[0].startswith("Ring_0_20")]
first = rings[0][1]
u = rings[0][2]
start = tuple(first[i] - u[i] * 4500.0 for i in range(3))
tp = "CbTeleport %.1f %.1f %.1f" % tuple(c / 100.0 for c in start)

st = {"t": 0.0, "i": 0, "h": None}
STEPS = [
    (2.5, "CbToShop"),
    (3.5, "SHOT"),            # the shop name in the HUD
    (4.0, tp),                # onto the ring chain, heading along the leg
    (4.6, "SHOT"),            # chain ahead, still at cruise
    (5.9, "SHOT"),            # through ring 1: badge and +10% notice
    (7.7, "SHOT"),            # through ring 2 while Extra Crispy: extended notice
    (8.5, "QUIT"),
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
