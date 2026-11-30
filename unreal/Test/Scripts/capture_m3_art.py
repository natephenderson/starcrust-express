"""T-119: offscreen PIE chase-camera screenshots of a tunnel with the new-look art (vehicles with outlines, tunnel kit, gates). Game window only.
Run: python work/T-048/cap.py unreal/Test/Scripts/capture_m3_art.py work/T-119/screens <prefix> <t2|sauce|rings>
"""
import os
import unreal

MODE = os.environ.get("CAP_MODE", "t2")
MAPS = {"enf": "/Game/Maps/T2_TunnelGreybox", "t2": "/Game/Maps/T2_TunnelGreybox", "sauce": "/Game/Maps/M3_SauceNebulaBypass", "rings": "/Game/Maps/M3_PepperoniRingsLoop"}
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
les.load_level(MAPS[MODE])
les.editor_request_begin_play()
st = {"t": 0.0, "i": 0, "h": None}
CRUISE = 11000
STEPS = [
    (2.5, "SHOT"),                                     # the start, whatever the map placed ahead
    (2.6, "CbSpawnTraffic 1 1 55 %d" % CRUISE),        # a civilian, left lane
    (2.65, "CbSpawnTraffic 3 2 75 %d" % CRUISE),       # a cargo hauler, right lane
    (2.7, "CbSpawnTraffic 5 0 160 %d" % CRUISE),       # a star cruiser, ahead
    (3.3, "SHOT"),
    (3.6, "SHOT"),
    (3.7, "CbToTunnel 600"),                           # further in: the map's own traffic and gates
    (4.6, "SHOT"),
    (4.7, "CbToTunnel 1500"),
    (5.6, "SHOT"),
    (6.0, "QUIT"),
]


if MODE == "enf":   # the T2 STATION wave (3 saucers and a cruiser) at 40 percent of the tunnel: shots while they arrive, charge and fire
    STEPS = [(2.5, "CbToTunnel 2930"), (5.0, "SHOT"), (6.5, "SHOT"), (8.0, "SHOT"), (9.5, "SHOT"), (11.0, "SHOT"), (12.0, "QUIT")]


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
