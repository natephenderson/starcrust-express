"""Headless balance run of T2_TunnelGreybox (T-061): PIE with the pawn's autopilot (CbAuto) flying the whole tunnel, results in the log as "T061SIM" lines.
Env: SIM_MAP (map path, default the Cheddar Reach Run), SIM_MODE (0 off, 1 centre line, 2 weave, 3 weave + gates), SIM_FLAGS (1 boost, 2 laser all, 4 laser free targets, 8 ability, 16 quit when done: always set), SIM_PRE (console commands, ';' separated,
run once at the start), SIM_SLOMO (time dilation).
Run: python work/T-061/sim.py <mode> <flags> [pre-commands]
"""
import os
import unreal

MODE = os.environ.get("SIM_MODE", "2")
FLAGS = int(os.environ.get("SIM_FLAGS", "0")) | 16
PRE = [c for c in os.environ.get("SIM_PRE", "").split(";") if c.strip()]
SLOMO = os.environ.get("SIM_SLOMO", "1")
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
MAP = os.environ.get("SIM_MAP", "/Game/Maps/T2_TunnelGreybox")
les.load_level(MAP)
CUST = os.environ.get("SIM_CUSTOMER", "")
if CUST:
    for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors():
        if isinstance(a, unreal.TunnelTrack):
            a.set_editor_property("pick_customer_from_roster", False)
            a.set_editor_property("customer_type", getattr(unreal.CustomerType, CUST))
les.editor_request_begin_play()
st = {"t": 0.0, "i": 0, "h": None}
STEPS = [(1.0, c) for c in PRE] + [(1.2, f"slomo {SLOMO}"), (1.3, f"CbAuto {MODE} {FLAGS}")]


def tick(dt):
    st["t"] += dt
    w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
    if w is None or st["i"] >= len(STEPS):
        return
    when, cmd = STEPS[st["i"]]
    if st["t"] < when:
        return
    st["i"] += 1
    unreal.SystemLibrary.execute_console_command(w, cmd)


st["h"] = unreal.register_slate_post_tick_callback(tick)
