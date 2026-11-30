"""T-126: screenshots of the placed junction, exit bay, set pieces and landmarks. Run through work/T-048/cap.py with CAP_MODE = t2|sauce|rings and CAP_SHOTS = comma list of shots (see below).
Shots (distances in metres along the tunnel):
  c:<d>                                  the game's chase camera, ship teleported to d
  v:<d>:<back>:<lat>:<up>:<tx>:<tlat>:<tup>   a free camera at the frame of distance d (back m behind, lat m right, up m above the centre line) looking at the point at distance tx (lat, up likewise)
  L                                      a free camera inside the tube at the point nearest the landmark, looking at the landmark
"""
import os
import unreal

MODE = os.environ.get("CAP_MODE", "t2")
MAPS = {"t2": "/Game/Maps/T2_TunnelGreybox", "sauce": "/Game/Maps/M3_SauceNebulaBypass", "rings": "/Game/Maps/M3_PepperoniRingsLoop"}
SHOTS = [s for s in os.environ.get("CAP_SHOTS", "c:300").split(",") if s]
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
les.load_level(MAPS[MODE])
track = [a for a in eas.get_all_level_actors() if isinstance(a, unreal.TunnelTrack)][0]


def frame(dm):
    c, f, r, u = track.get_frame_vectors_at(dm * 100.0)
    return c, f, r, u


def point(dm, lat, up):
    c, f, r, u = frame(max(dm, 0.0))
    if dm < 0.0:   # before the start: straight back along the first frame
        c = c + f * (dm * 100.0)
    return c + r * (lat * 100.0) + u * (up * 100.0)


def look(frm, to, up_hint):
    return unreal.MathLibrary.find_look_at_rotation(frm, to)


cams = {}
for i, s in enumerate(SHOTS):
    parts = s.split(":")
    if parts[0] == "c":
        continue
    if parts[0] == "v":
        d, back, lat, up, tx, tlat, tup = (float(x) for x in parts[1:8])
        c, f, r, u = frame(max(d, 0.0))
        pos = c + f * (-back * 100.0 + min(d, 0.0) * 100.0) + r * (lat * 100.0) + u * (up * 100.0)
        tgt = point(tx, tlat, tup)
        hint = u
    else:   # landmark
        lm = [a for a in eas.get_all_level_actors() if a.get_actor_label() == {"t2": "Landmark_Plorzod", "sauce": "Landmark_RedGas", "rings": "Landmark_RingedGiant"}[MODE]][0]
        tgt = lm.get_actor_location()
        dl = track.get_closest_distance_along_tunnel(tgt)
        c, f, r, u = frame(dl / 100.0)
        c, f, r, u = frame(dl / 100.0 - 60.0)   # 60 m back along the tube, up beside the wall nearest the landmark so the deck does not hide it
        side = 1.0 if (tgt - c).dot(r) > 0 else -1.0
        pos = c + r * (side * 4200.0) + u * 1500.0
        hint = u
    cam = eas.spawn_actor_from_class(unreal.CameraActor, pos, look(pos, tgt, hint))
    cam.set_actor_label(f"CapCam_{i}")
    cam.camera_component.set_editor_property("constrain_aspect_ratio", False)
    cam.camera_component.set_editor_property("field_of_view", 95.0)
    cams[i] = cam

les.editor_request_begin_play()
st = {"t": 0.0, "i": 0, "h": None}
STEPS = []
t = 2.5
for i, s in enumerate(SHOTS):
    STEPS += [(t, ("CAM", i, s)), (t + 0.7, "SHOT")]
    t += 1.6
STEPS.append((t + 0.5, "QUIT"))


def tick(dt):
    st["t"] += dt
    w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
    if w is None or st["i"] >= len(STEPS):
        return
    when, cmd = STEPS[st["i"]]
    if st["t"] < when:
        return
    st["i"] += 1
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    if cmd == "SHOT":
        unreal.SystemLibrary.execute_console_command(w, "HighResShot 1920x1080")
    elif cmd == "QUIT":
        unreal.unregister_slate_post_tick_callback(st["h"])
        unreal.SystemLibrary.execute_console_command(w, "QUIT_EDITOR")
    else:
        _tag, i, s = cmd
        if s.startswith("c:"):
            pawn = unreal.GameplayStatics.get_player_pawn(w, 0)
            unreal.log('T126 pawn %s' % pawn)
            pc.set_view_target_with_blend(pawn, 0.0)
            unreal.SystemLibrary.execute_console_command(w, "CbToTunnel %g" % float(s.split(":")[1]))
        else:
            label = "CapCam_%d" % i
            for a in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.CameraActor):
                if a.get_actor_label() == label:
                    pc.set_view_target_with_blend(a, 0.0)


st["h"] = unreal.register_slate_post_tick_callback(tick)
