"""
Lets Claude run full editor Python in a running editor (2026-12-06). The MCP ProgrammaticToolset only runs a sandbox
without the `unreal` module, which cannot build a level.

Start the editor with it:

    UnrealEditor.exe <project>.uproject -ExecutePythonScript="<project>/Tools/py_bridge.py" -ExecCmds=ModelContextProtocol.StartServer

Then drop a .py file into Saved/PyBridge/. Each tick the bridge runs the oldest one (exec, with `unreal` imported) and
writes <name>.out next to it: "OK" or the traceback, plus anything the script put in the dict `result`.
The script is renamed to <name>.done, so it never runs twice. Only files on this PC can reach it.
"""
import json
import os
import traceback

import unreal

BRIDGE = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "PyBridge")
os.makedirs(BRIDGE, exist_ok=True)
_busy = [False]


def _tick(_delta):
    if _busy[0]:
        return
    try:
        jobs = sorted((f for f in os.listdir(BRIDGE) if f.endswith(".py")),
                      key=lambda f: os.path.getmtime(os.path.join(BRIDGE, f)))
    except OSError:
        return
    if not jobs:
        return
    _busy[0] = True
    job = os.path.join(BRIDGE, jobs[0])
    out = job[:-3] + ".out"
    done = job[:-3] + ".done"
    try:
        with open(job, encoding="utf-8") as f:
            code = f.read()
        if os.path.exists(done):
            os.remove(done)
        os.rename(job, done)
        scope = {"unreal": unreal, "result": {}, "__name__": "__bridge__"}
        try:
            exec(compile(code, job, "exec"), scope)
            text = "OK\n" + json.dumps(scope.get("result", {}), indent=1, default=str)
        except Exception:
            text = "ERROR\n" + traceback.format_exc()
        with open(out, "w", encoding="utf-8") as f:
            f.write(text)
    finally:
        _busy[0] = False


unreal.register_slate_post_tick_callback(_tick)
unreal.log(f"[PyBridge] watching {BRIDGE}")
