"""Start or stop the Unreal Editor for tasks that need Unreal MCP. Director only.

  python tools/unreal/editor.py start     launch minimised, wait until MCP answers on port 8000
  python tools/unreal/editor.py status
  python tools/unreal/editor.py stop      ask the editor to close (it must have no unsaved changes)
  python tools/unreal/editor.py stop --force   kill it, losing unsaved changes

Start the editor BEFORE delegating an MCP task: an agent connects to Unreal MCP when it starts,
so an agent launched while the editor was closed has no Unreal tools for that run.
"""
import socket
import subprocess
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "ci"))
from common import engine_dir, load_game, uproject  # noqa: E402
import unreal_ci  # noqa: E402

HOST, PORT = "127.0.0.1", 8000
START_TIMEOUT = 15 * 60  # first launch can compile shaders for a long time


def mcp_up() -> bool:
    try:
        with socket.create_connection((HOST, PORT), timeout=2):
            return True
    except OSError:
        return False


def start(cfg):
    if mcp_up():
        print("Editor already running and Unreal MCP is answering.")
        return
    if unreal_ci.editor_running():
        print("Editor process found but MCP isn't answering yet; waiting ...")
    else:
        exe = engine_dir(cfg) / "Engine/Binaries/Win64/UnrealEditor.exe"
        if not exe.exists():
            sys.exit(f"Not found: {exe}. Set unreal.engine_dir in game.json.")
        si = subprocess.STARTUPINFO()
        si.dwFlags |= subprocess.STARTF_USESHOWWINDOW
        si.wShowWindow = 7  # SW_SHOWMINNOACTIVE: minimised, doesn't steal focus
        subprocess.Popen([str(exe), str(uproject(cfg)), "-nosplash"], startupinfo=si,
                         creationflags=subprocess.DETACHED_PROCESS | subprocess.CREATE_NEW_PROCESS_GROUP,
                         close_fds=True)
        print("Launching Unreal Editor (minimised) ...")
    deadline = time.time() + START_TIMEOUT
    while time.time() < deadline:
        if mcp_up():
            print("Unreal MCP is answering on port 8000. Now start the agent that needs it.")
            return
        time.sleep(5)
    sys.exit("Timed out waiting for Unreal MCP. Check the Unreal MCP plugin is enabled with Auto Start Server on.")


def stop(force: bool):
    if not unreal_ci.editor_running():
        print("Editor is not running.")
        return
    subprocess.run(["taskkill", "/IM", "UnrealEditor.exe"] + (["/F"] if force else []), capture_output=True)
    for _ in range(60):
        if not unreal_ci.editor_running():
            print("Editor closed.")
            return
        time.sleep(2)
    sys.exit("The editor didn't close, probably because a 'save changes?' dialog is open.\n"
             "Have the agent save everything through Unreal MCP, then stop again, or use --force to discard.")


def main(argv):
    if not argv or argv[0] not in ("start", "stop", "status"):
        sys.exit(__doc__)
    if sys.platform != "win32":
        sys.exit("editor.py runs on Windows only.")
    cfg = load_game()
    if argv[0] == "start":
        start(cfg)
    elif argv[0] == "stop":
        stop("--force" in argv)
    else:
        print(f"Editor running: {unreal_ci.editor_running()}   Unreal MCP answering: {mcp_up()}")


if __name__ == "__main__":
    main(sys.argv[1:])
