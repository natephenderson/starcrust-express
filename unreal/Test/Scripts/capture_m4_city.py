"""T-161: offscreen PIE screenshots of /Game/Maps/M4_CityBlock (HighResShot) from fixed cameras, with the ship placed in frame (CbPlace): top-down overview, a chase down avenue A,
the tight alley, the shaft from below, the tunnel mouth, the plaza, the sky bridge.
Run with work/T-161/cap.py: python work/T-161/cap.py C:/studio-man-down/games/Test/unreal/Test/Scripts/capture_m4_city.py work/T-161/screens city"""
import unreal

les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
les.load_level("/Game/Maps/M4_CityBlock")
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
st = {"t": 0.0, "i": 0, "h": None}

# (time, kind, args). SHOT views: (ship x y z yaw pitch, camera x y z yaw pitch, fov), metres and degrees.
VIEWS = [
    ("overview",  None,                          (500, 500, 1300, 90, -90, 90)),
    ("avenue_A",  (140, 250, 30, 0, 0),          (112, 250, 37, 0, -4, 80)),
    ("tight_alley", (85, 420, 30, 90, 0),        (85, 392, 37, 90, -4, 80)),
    ("shaft_below", None,                        (820, 345, 6, 90, 78, 90)),
    ("tunnel_mouth", (500, 890, 32, 90, 0),      (500, 862, 40, 90, -6, 80)),
    ("plaza", (500, 640, 45, 90, 0),             (500, 600, 55, 90, -8, 85)),
    ("sky_bridge", (500, 330, 40, 90, 0),        (500, 295, 52, 90, 2, 85)),
]
for i, (name, ship, cam) in enumerate(VIEWS):   # free cameras in the (unsaved) editor level; PIE copies them
    x, y, z, yaw, pitch, fov = cam
    c = eas.spawn_actor_from_class(unreal.CameraActor, unreal.Vector(x * 100, y * 100, z * 100), unreal.Rotator(roll=0, pitch=pitch, yaw=yaw))
    c.set_actor_label("CapCam_%d" % i)
    c.camera_component.set_editor_property("constrain_aspect_ratio", False)
    c.camera_component.set_editor_property("field_of_view", float(fov))
les.editor_request_begin_play()
STEPS = []
t = 3.0
STEPS.append((2.5, "CbBrake 1", None))
for name, ship, cam in VIEWS:
    if ship:
        STEPS.append((t, "CbPlace %g %g %g %g %g" % ship, None))
    else:
        STEPS.append((t, "CbPlace 900 900 900 0 0", None))
    STEPS.append((t + 0.05, "CAM", VIEWS.index((name, ship, cam))))
    if ship:
        STEPS.append((t + 0.25, "CbPlace %g %g %g %g %g" % ship, None))
    STEPS.append((t + 0.45, "SHOT", name))
    t += 0.8
STEPS.append((t + 0.3, "QUIT", None))


def tick(dt):
    st["t"] += dt
    w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
    if w is None or st["i"] >= len(STEPS):
        return
    when, cmd, arg = STEPS[st["i"]]
    if st["t"] < when:
        return
    st["i"] += 1
    if cmd == "CAM":
        pc = unreal.GameplayStatics.get_player_controller(w, 0)
        for a in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.CameraActor):
            if a.get_actor_label() == "CapCam_%d" % arg:
                pc.set_view_target_with_blend(a, 0.0)
    elif cmd == "SHOT":
        unreal.SystemLibrary.execute_console_command(w, "HighResShot 1920x1080")
        unreal.log("CAPTURE %s at %.2f" % (arg, st["t"]))
    elif cmd == "QUIT":
        unreal.unregister_slate_post_tick_callback(st["h"])
        unreal.SystemLibrary.execute_console_command(w, "QUIT_EDITOR")
    else:
        unreal.SystemLibrary.execute_console_command(w, cmd)


st["h"] = unreal.register_slate_post_tick_callback(tick)
