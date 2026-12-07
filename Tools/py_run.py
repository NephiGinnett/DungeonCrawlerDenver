"""
Runs Python in the editor through Tools/py_bridge.py and prints the result (2026-12-06).

    python Tools/py_run.py script.py [timeout_s]
    python Tools/py_run.py -c "result['n'] = len(unreal.EditorLevelLibrary.get_all_level_actors())"
"""
import os
import sys
import time
import uuid
from pathlib import Path

BRIDGE = Path(__file__).resolve().parent.parent / "Saved" / "PyBridge"


def run(code, timeout=1800):
    BRIDGE.mkdir(parents=True, exist_ok=True)
    name = f"job_{uuid.uuid4().hex[:8]}"
    tmp = BRIDGE / f"{name}.tmp"
    tmp.write_text(code, encoding="utf-8")
    os.replace(tmp, BRIDGE / f"{name}.py")
    out = BRIDGE / f"{name}.out"
    end = time.time() + timeout
    while time.time() < end:
        if out.exists():
            time.sleep(0.2)
            return out.read_text(encoding="utf-8")
        time.sleep(0.5)
    return "TIMEOUT (is the editor running with py_bridge.py?)"


if __name__ == "__main__":
    if sys.argv[1] == "-c":
        code, timeout = sys.argv[2], float(sys.argv[3]) if len(sys.argv) > 3 else 600
    else:
        code, timeout = Path(sys.argv[1]).read_text(encoding="utf-8"), float(sys.argv[2]) if len(sys.argv) > 2 else 1800
    text = run(code, timeout)
    print(text)
    sys.exit(0 if text.startswith("OK") else 1)
