"""Offscreen: PIE in M1_FlightTest; HighResShot of the chase camera, then a 3/4 view and a rear-quarter view."""
import unreal

les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
les.load_level("/Game/Maps/M1_FlightTest")
les.editor_request_begin_play()
st = {"t": 0.0, "i": 0, "h": None}


def world():
    return unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()


def tick(dt):
    st["t"] += dt
    w = world()
    if w is None:
        return
    pawn = unreal.GameplayStatics.get_player_pawn(w, 0)
    if pawn is None:
        return
    arm = pawn.get_component_by_class(unreal.SpringArmComponent)
    t = st["t"]
    shots = [(2.0, None), (3.0, (-35.0, -18.0, 800.0)), (4.0, (-150.0, -15.0, 800.0)), (5.0, (90.0, -10.0, 700.0))]
    if st["i"] < len(shots) and t >= shots[st["i"]][0]:
        view = shots[st["i"]][1]
        if view and not st.get("set%d" % st["i"]):
            st["set%d" % st["i"]] = t
            arm.set_editor_property("enable_camera_rotation_lag", False)
            arm.set_editor_property("enable_camera_lag", False)
            arm.set_editor_property("target_arm_length", view[2])
            arm.set_relative_rotation(unreal.Rotator(0, view[1], view[0]), False, False)
        if view is None or t >= st["set%d" % st["i"]] + 0.4:
            unreal.SystemLibrary.execute_console_command(w, "HighResShot 1920x1080")
            unreal.log("CAPTURE %d" % st["i"])
            st["i"] += 1
    elif st["i"] >= len(shots) and t > shots[-1][0] + 2.5:
        unreal.unregister_slate_post_tick_callback(st["h"])
        unreal.SystemLibrary.execute_console_command(w, "QUIT_EDITOR")


st["h"] = unreal.register_slate_post_tick_callback(tick)
