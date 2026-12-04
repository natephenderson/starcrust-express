"""T-163: PIE screenshots of /Game/Maps/M4_CityBlock with the new heights: chase views (the ship's own camera) down avenue A and the tight alley,
and a frame sequence of a graze along an alley wall. Run: python work/T-161/cap.py C:/studio-man-down/games/Test/unreal/Test/Scripts/capture_t163.py work/T-163/screens t163"""
import unreal

les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
les.load_level("/Game/Maps/M4_CityBlock")
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
cam0 = eas.spawn_actor_from_class(unreal.CameraActor, unreal.Vector(0, 0, 5000), unreal.Rotator())
cam0.set_actor_label("ChaseCam")
cam0.camera_component.set_editor_property("constrain_aspect_ratio", False)
cam0.camera_component.set_editor_property("field_of_view", 85.0)
st = {"t": 0.0, "i": 0, "h": None, "follow": False}
STEPS = []
t = 3.0
STEPS.append((t, "CbBrake 1", None))
for name, place in [("avenue_A", "CbPlace 140 250 40 0 0"), ("tight_alley", "CbPlace 85 420 40 90 0"), ("alley_195", "CbPlace 195 420 40 90 0")]:
    STEPS.append((t + 0.3, place, None))
    STEPS.append((t + 1.2, "SHOT", "chase_" + name))
    t += 1.6
STEPS.append((t, "CbBrake 0", None))
STEPS.append((t + 0.05, "CbPlace 98 300 60 78 0", None))     # alley x=85 (55 m wide), heading 12 degrees into the east wall
for k in range(9):
    STEPS.append((t + 0.15 + 0.12 * k, "SHOT", "graze_%d" % k))
STEPS.append((t + 2.0, "QUIT", None))
les.editor_request_begin_play()


def tick(dt):
    st["t"] += dt
    w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
    if w is None:
        return
    pw = unreal.GameplayStatics.get_player_pawn(w, 0)
    if pw is not None:
        for a in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.CameraActor):
            if a.get_actor_label() == "ChaseCam":
                if not st["follow"]:
                    unreal.GameplayStatics.get_player_controller(w, 0).set_view_target_with_blend(a, 0.0)
                    st["follow"] = True
                f = pw.get_actor_forward_vector()
                p = pw.get_actor_location()
                a.set_actor_location(p - f * 3200 + unreal.Vector(0, 0, 900), False, True)
                a.set_actor_rotation((p + f * 2000 - a.get_actor_location()).rotator(), False)
    if st["i"] >= len(STEPS):
        return
    when, cmd, arg = STEPS[st["i"]]
    if st["t"] < when:
        return
    st["i"] += 1
    if cmd == "SHOT":
        unreal.SystemLibrary.execute_console_command(w, "HighResShot 1280x720")
        pw = unreal.GameplayStatics.get_player_pawn(w, 0)
        unreal.log("CAPTURE %s at %.2f pawn %s v %s" % (arg, st["t"], pw.get_actor_location() if pw else None, pw.get_velocity() if pw else None))
    elif cmd == "QUIT":
        unreal.unregister_slate_post_tick_callback(st["h"])
        unreal.SystemLibrary.execute_console_command(w, "QUIT_EDITOR")
    else:
        unreal.SystemLibrary.execute_console_command(w, cmd)


st["h"] = unreal.register_slate_post_tick_callback(tick)
