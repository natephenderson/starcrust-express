"""Offscreen PIE screenshots of M1_Greybox. Run with work/T-013/cap.py (sets CAP_MODE).
  CAP_MODE=a : flying (HUD on time), close chase view with Pip, mid-warp, payout screen after an on-time delivery
  CAP_MODE=b : HUD late with the stamp
"""
import os
import unreal

MODE = os.environ.get("CAP_MODE", "a")
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
les.load_level("/Game/Maps/M1_Greybox")
les.editor_request_begin_play()
st = {"t": 0.0, "i": 0, "h": None, "armlen": None}

# (time, console command or None, take a shot after this step)
if MODE == "a":
    STEPS = [
        (3.0, "SHOT", None),
        (3.6, "CLOSE", None),
        (4.0, "FAR", None),
        (4.5, "CbGiveWarp", None),
        (4.6, "CbWarp", None),
        (5.3, "SHOT", None),
        (7.0, "CbToDropZone", None),
        (7.6, "SHOT", None),
        (8.5, "QUIT", None),
    ]
else:
    STEPS = [
        (3.0, "CbSkipTime 75", None),
        (3.6, "SHOT", None),
        (4.5, "QUIT", None),
    ]


def tick(dt):
    st["t"] += dt
    w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
    if w is None or st["i"] >= len(STEPS):
        return
    when, cmd, _ = STEPS[st["i"]]
    if st["t"] < when:
        return
    st["i"] += 1
    pawn = unreal.GameplayStatics.get_player_pawn(w, 0)
    arm = pawn.get_component_by_class(unreal.SpringArmComponent) if pawn else None
    if cmd == "SHOT":
        unreal.SystemLibrary.execute_console_command(w, "HighResShot 1920x1080")
        unreal.log("CAPTURE at %.2f" % st["t"])
    elif cmd == "CLOSE" and arm:
        st["armlen"] = arm.get_editor_property("target_arm_length")
        arm.set_editor_property("target_arm_length", 560.0)
        arm.set_editor_property("enable_camera_lag", False)
        unreal.SystemLibrary.execute_console_command(w, "HighResShot 1920x1080")
        unreal.log("CAPTURE close at %.2f" % st["t"])
    elif cmd == "FAR" and arm:
        arm.set_editor_property("target_arm_length", st["armlen"] or 1100.0)
    elif cmd == "QUIT":
        unreal.unregister_slate_post_tick_callback(st["h"])
        unreal.SystemLibrary.execute_console_command(w, "QUIT_EDITOR")
    else:
        unreal.SystemLibrary.execute_console_command(w, cmd)


st["h"] = unreal.register_slate_post_tick_callback(tick)
