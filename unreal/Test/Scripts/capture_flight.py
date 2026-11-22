"""Run in the editor (offscreen): loads M1_FlightTest, starts PIE, takes HighResShots while the ship flies."""
import unreal

les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
les.load_level("/Game/Maps/M1_FlightTest")
les.editor_request_begin_play()

state = {"t": 0.0, "i": 0, "handle": None}
times = [2.0, 4.0, 5.5]

def tick(dt):
    state["t"] += dt
    w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
    if w is None:
        return
    if state["i"] < len(times) and state["t"] >= times[state["i"]]:
        unreal.SystemLibrary.execute_console_command(w, "HighResShot 1280x720")
        unreal.log(f"CAPTURE {state['i']} at {state['t']:.2f}")
        state["i"] += 1
    elif state["i"] >= len(times) and state["t"] > times[-1] + 3.0:
        unreal.unregister_slate_post_tick_callback(state["handle"])
        unreal.SystemLibrary.execute_console_command(w, "quit")

state["handle"] = unreal.register_slate_post_tick_callback(tick)
