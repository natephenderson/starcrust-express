"""Offscreen PIE screenshots of the round-2 retune (T-077) on T2_TunnelGreybox. Game window only.
Run: python work/T-048/cap.py <abs path>/unreal/Test/Scripts/capture_t077.py work/T-077/shots <prefix> <mode>
Modes: start, dense (autopilot weaves a dense stretch at cruise), blast (centre line, laser, boost, lock-on), gates (offset gate chain), bend (tight bend at boost),
       enf (heat 1, Enforcers on station), beam (heat 3, countdown), card (clean run, review card).
Distance-triggered shots use the pawn's CbShotAt (works while the autopilot flies); the others are timed.
"""
import os
import unreal

MODE = os.environ.get("CAP_MODE", "start")
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
les.load_level("/Game/Maps/T2_TunnelGreybox")
les.editor_request_begin_play()
st = {"t": 0.0, "i": 0, "h": None}
T0 = 1.5


def at(m, *k):
    return [(T0 + 0.1 + 0.01 * j, f"CbShotAt {m + d}") for j, d in enumerate(k)]


if MODE == "start":
    STEPS = [(1.0, "SHOT"), (1.6, "SHOT"), (2.2, "QUIT")]
elif MODE == "dense":
    STEPS = [(T0, "CbAuto 2 0")] + at(0, 1650, 1700, 1750) + [(120.0, "QUIT")]
elif MODE == "blast":
    STEPS = [(T0, "CbAuto 1 3")] + at(0, 2950, 2985, 3015) + [(120.0, "QUIT")]
elif MODE == "gates":
    STEPS = [(T0, "CbAuto 3 1")] + at(0, 3360, 3395, 3430) + [(120.0, "QUIT")]
elif MODE == "bend":
    STEPS = [(T0, "CbAuto 3 1")] + at(0, 3950, 4100, 4300) + [(120.0, "QUIT")]
elif MODE == "enf":
    STEPS = [(T0, "CbToTunnel 1700"), (T0 + 0.15, "CLEAR"), (T0 + 0.2, "CbAuto 1 0"), (T0 + 0.3, "CbHeat 1"), (T0 + 7.0, "SHOT"), (T0 + 7.5, "SHOT"), (T0 + 8.5, "QUIT")]
elif MODE == "beam":
    STEPS = [(T0, "CbToTunnel 1700"), (T0 + 0.15, "CLEAR"), (T0 + 0.2, "CbAuto 1 0"), (T0 + 0.3, "CbHeat 3")] + [(T0 + float(os.environ.get("CAP_AT", "7.0")) + 0.4 * k, "SHOT") for k in range(4)] + [(T0 + 14.0, "QUIT")]
else:
    STEPS = [(T0, "CbAuto 2 144"), (170.0, "QUIT")]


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
    elif cmd == "CLEAR":
        for a in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.Actor):
            if "TrafficObject" in a.get_class().get_name():
                a.destroy_actor()
    else:
        unreal.SystemLibrary.execute_console_command(w, cmd)


st["h"] = unreal.register_slate_post_tick_callback(tick)
