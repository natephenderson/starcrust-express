"""T-149: before/after captures. CAP_MODE = still|speed|wall. CAP_BEFORE=1 puts the old behaviour back at runtime (TSR, no vehicle depth test / distance limit, no env thinning).
Consecutive HighResShots, one per frame. Run through work/T-132/cap.py."""
import os
import unreal

MODE = os.environ.get("CAP_MODE", "still")
BEFORE = os.environ.get("CAP_BEFORE", "0") == "1"
MAP = {"still": "/Game/Maps/T2_TunnelGreybox", "speed": "/Game/Maps/T2_TunnelGreybox", "wall": "/Game/Maps/T2_TunnelGreybox"}[MODE]
DIST = os.environ.get("CAP_DIST", "300")
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
les.load_level(MAP)
MEL = unreal.MaterialEditingLibrary
mi = unreal.load_asset("/Game/Art/M3/MI_PP_Ink")
if BEFORE:
    MEL.set_material_instance_scalar_parameter_value(mi, "VehicleOcclusion", 0.0)
    MEL.set_material_instance_scalar_parameter_value(mi, "VehicleMaxDistance", 100000000.0)
    MEL.set_material_instance_scalar_parameter_value(mi, "VehicleFadeStart", 99999999.0)
    MEL.set_material_instance_scalar_parameter_value(mi, "EnvThinFactor", 1.0)
elif MODE == "wall":
    # isolate the depth test: keep the distance fade out of the way (the allowed maximum is 150 m)
    MEL.set_material_instance_scalar_parameter_value(mi, "VehicleMaxDistance", 14900.0)
    MEL.set_material_instance_scalar_parameter_value(mi, "VehicleFadeStart", 14000.0)
POSE = os.environ.get("CAP_POSE")
les.editor_request_begin_play()
st = {"t": 0.0, "i": 0, "h": None, "shots": 0, "enf": None}
T0 = 3.0


def spawn(w):
    t = unreal.Transform()
    a = unreal.GameplayStatics.begin_deferred_actor_spawn_from_class(w, unreal.StaticMeshActor, t)
    return unreal.GameplayStatics.finish_spawning_actor(a, t)


def tick(dt):
    st["t"] += dt
    w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
    if w is None:
        return
    x = unreal.SystemLibrary.execute_console_command
    if st["i"] == 0 and st["t"] > 1.5:
        st["i"] = 1
        x(w, "t.MaxFPS 60"); x(w, "r.VSync 0")
        if BEFORE:
            x(w, "r.AntiAliasingMethod 4")
        x(w, "CbToTunnel " + DIST)
        if MODE == "speed":
            x(w, "CbAuto 1 0")
        if MODE == "wall":
            x(w, "slomo 0.0001")
            x(w, "summon StaticMeshActor"); x(w, "summon StaticMeshActor")
            st["i"] = 5
    if st["i"] == 5 and st["t"] > 1.8:
        pawn = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.load_class(None, "/Script/Test.CrustBucketPawn"))[0]
        P = pawn.get_actor_location(); F = pawn.get_actor_forward_vector(); U = pawn.get_actor_up_vector()
        acts = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.StaticMeshActor)
        unreal.log("WALLTEST static mesh actors in game world: %d" % len(acts))
        mine = acts[-2:]
        for a, mesh, at, sc, stencil in [(mine[0], "/Engine/BasicShapes/Cube", P + U * -900000, unreal.Vector(1, 1, 1), False),
                                         (mine[1], "/Game/Art/M3/SM_Enforcer_Patrol", P + F * float(os.environ.get("CAP_FWD", "6500")) + unreal.Vector(0, 1, 0) * float(os.environ.get("CAP_RIGHT", "8500")), unreal.Vector(3, 3, 3), True)]:
            c = a.static_mesh_component
            c.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)
            c.set_static_mesh(unreal.load_asset(mesh))
            a.set_actor_location(at, False, False); a.set_actor_rotation(pawn.get_actor_rotation(), False); a.set_actor_scale3d(sc)
            if not stencil:
                c.set_material(0, unreal.load_asset("/Game/Art/T2/M_TunnelLit"))
            if stencil:
                c.set_render_custom_depth(True); c.set_custom_depth_stencil_value(1)
        st["i"] = 1
    if st["i"] == 1 and st["t"] > 1.6:
        pawn = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.load_class(None, "/Script/Test.CrustBucketPawn"))[0]
        if MODE in ("still", "wall") and st["t"] > 2.0 and st["i"] == 1:
            x(w, "slomo 0.0001"); st["i"] = 2
        elif MODE != "still":
            st["i"] = 2
    if st["i"] == 2 and st["t"] > T0 and st["shots"] < 6:
        x(w, "HighResShot 1280x720"); st["shots"] += 1
    if st["shots"] >= 6 and st["t"] > T0 + 2.5:
        unreal.unregister_slate_post_tick_callback(st["h"])
        x(w, "QUIT_EDITOR")


st["h"] = unreal.register_slate_post_tick_callback(tick)
