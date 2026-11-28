"""T-082: a ring hit from drift, one frame every 0.1 s, to check the camera surge by eye. Run through work/T-013/cap.py."""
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
far = tuple(first[i] - u[i] * 30000.0 for i in range(3))
near = tuple(first[i] - u[i] * 350.0 for i in range(3))
tp_far = "CbTeleport %.1f %.1f %.1f" % tuple(c / 100.0 for c in far)
tp_near = "CbTeleport %.1f %.1f %.1f" % tuple(c / 100.0 for c in near)

st = {"t": 0.0, "i": 0, "h": None, "shot": 0, "next_shot": None}
STEPS = [
    (2.5, tp_far),
    (2.7, "CbBrake 1"),
    (5.0, tp_near),       # ship is at drift speed, ring 350 cm ahead
    (5.0, "CbBrake 0"),
]


def tick(dt):
    st["t"] += dt
    w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
    if w is None:
        return
    while st["i"] < len(STEPS) and st["t"] >= STEPS[st["i"]][0]:
        unreal.SystemLibrary.execute_console_command(w, STEPS[st["i"]][1])
        if STEPS[st["i"]][1].startswith("CbBrake 0"):
            st["next_shot"] = st["t"]
        st["i"] += 1
    if st["next_shot"] is not None and st["t"] >= st["next_shot"]:
        unreal.SystemLibrary.execute_console_command(w, "HighResShot 640x360")
        st["shot"] += 1
        st["next_shot"] += 0.1
        if st["shot"] >= 24:
            unreal.unregister_slate_post_tick_callback(st["h"])
            unreal.SystemLibrary.execute_console_command(w, "QUIT_EDITOR")


st["h"] = unreal.register_slate_post_tick_callback(tick)
