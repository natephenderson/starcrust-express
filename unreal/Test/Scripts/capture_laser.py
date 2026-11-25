"""Offscreen PIE screenshots of the laser (T-054) on T2_TunnelGreybox. Game window only.
Run: python work/T-048/cap.py unreal/Test/Scripts/capture_laser.py work/T-054 laser_<mode> <mode>
Modes: a = firing at a civilian ship (bolt and spark), b = the civilian popping, c = bolts sparking off a large asteroid, d = coil overheated.
"""
import os
import unreal

MODE = os.environ.get("CAP_MODE", "a")
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
les.load_level("/Game/Maps/T2_TunnelGreybox")
les.editor_request_begin_play()
st = {"t": 0.0, "i": 0, "h": None}
T0 = 2.0
if MODE in ("a", "b"):
    # The camera is panned to the side so the nose line is visible. Civilian ship 40 m ahead, same speed as the ship. Bolt 1 on the press, the kill bolt 0.2 s later.
    STEPS = [(T0, "CbToTunnel 1700"), (T0 + 0.3, "CbSpawnTraffic 1 0 40 5500"), (T0 + 0.4, "CbReticle 0.3 0.08")]
    if MODE == "a":
        STEPS += [(T0 + 1.5, "CbFire 1"), (T0 + 1.52, "SHOT"), (T0 + 1.8, "CbFire 0")]
    else:
        STEPS += [(T0 + 1.5, "CbFire 1"), (T0 + 1.7, "CbFire 0"), (T0 + 1.85, "SHOT"), (T0 + 2.0, "SHOT")]
    STEPS += [(T0 + 3.0, "QUIT")]
elif MODE == "c":
    STEPS = [(T0, "CbToTunnel 1700"), (T0 + 0.3, "CbSpawnTraffic 4 0 60 5500"), (T0 + 0.4, "CbReticle 0.3 0.08"), (T0 + 1.5, "CbFire 1"), (T0 + 1.9, "SHOT"),
             (T0 + 2.1, "CbFire 0"), (T0 + 3.0, "QUIT")]
else:
    STEPS = [(T0, "CbToTunnel 1700"), (T0 + 0.3, "CbFire 1"), (T0 + 4.6, "SHOT"), (T0 + 5.0, "CbFire 0"), (T0 + 5.5, "QUIT")]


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
