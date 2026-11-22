"""Offscreen PIE screenshots of the 3D M1_Greybox (T-027): low, middle and high bands, shop marker and boost meter.
Run with work/T-013/cap.py: python work/T-013/cap.py <this script> <outdir> <prefix>.
Old notes:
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

# (time, console command, unused)
STEPS = [
    (2.5, "SHOT", None),            # A: dock, shop marker (distance + height), idle timer, boost meter
    (3.0, "CbToShop", None),
    (5.0, "SHOT", None),            # B: low band, approaching the lit shop hatch
    (11.4, "SHOT", None),           # C: just through the hatch: Picked Up / Quick Pickup notice
    (12.0, "CbTeleport 2000 80 250", None),
    (14.0, "SHOT", None),           # D: high band, customer marker
    (14.5, "CbToCustomer", None),
    (15.5, "SHOT", None),           # E: payout card with the Quick Pickup bonus
    (19.0, "CbToShop", None),
    (21.0, "SHOT", None),           # F: middle band, approaching the next shop
    (22.0, "QUIT", None),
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
