"""Offscreen PIE screenshots of every M3 menu screen (T-106): title, name, route map, order card, garage, profile, options, countdown, pause, payout.
Run: python work/T-048/cap.py C:/studio-man-down/games/Test/unreal/Test/Scripts/capture_m3_menus.py work/T-106/screens s
(back up Saved/SaveGames first: the run plays on the real save slot.)
"""
import unreal

les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
les.load_level("/Game/Maps/M3_Title")
les.editor_request_begin_play()
st = {"t": 0.0, "i": 0, "h": None}
M = "MENU "
STEPS = [
    (4.0, "SHOT"),                       # title
    (4.5, M + "start"), (5.5, "SHOT"),   # name prompt
    (6.0, M + "submit"), (7.0, "SHOT"),  # route map (fresh)
    (7.2, M + "grant 2000"), (7.4, M + "garage"), (8.4, "SHOT"),    # garage upgrades
    (8.6, M + "buyupgrade 0"), (9.6, "SHOT"),                        # confirm
    (9.8, M + "back"), (10.0, M + "tab 1"), (11.0, "SHOT"),          # paint and parts
    (11.2, M + "tab 2"), (12.2, "SHOT"),                             # sell scrap
    (12.4, M + "back"), (12.6, M + "profile"), (13.6, "SHOT"),       # profile
    (13.8, M + "back"), (14.0, M + "options"), (15.0, "SHOT"),       # options
    (15.2, M + "back"), (15.4, M + "select 0"), (16.4, "SHOT"),      # order card
    (16.6, M + "launch"), (20.0, "SHOT"),                            # countdown (the map load takes a few seconds)
    (24.0, M + "pause"), (25.0, "SHOT"),                             # pause
    (25.2, M + "back"), (26.0, "CbToTunnel 6540"), (37.0, "SHOT"),   # review card (HUD)
    (37.5, M + "advance"), (38.3, "SHOT"), (41.0, "SHOT"),           # payout (reveal, then full)
    (41.5, "QUIT"),
]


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
        unreal.SystemLibrary.execute_console_command(w, "Shot ShowUI")
    elif cmd == "QUIT":
        unreal.unregister_slate_post_tick_callback(st["h"])
        unreal.SystemLibrary.execute_console_command(w, "QUIT_EDITOR")
    elif cmd.startswith(M):
        print("MENUCMD", unreal.MenuDebugLibrary.menu_command(w, cmd[len(M):]))
    else:
        unreal.SystemLibrary.execute_console_command(w, cmd)


st["h"] = unreal.register_slate_post_tick_callback(tick)
