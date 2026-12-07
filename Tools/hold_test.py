"""
F2's HOLD FOR REJOIN with a real crash (2026-12-06).

    python Tools/hold_test.py <out dir>

Host (Zoe) in the Safe Room, guest (CJ) joins. Then: CJ's copy is killed (a crash), the host presses F2 for real and is
pictured (the menu should list CJ as not back), DCC.Hold through the console, two host pictures 3 s apart (nothing should
move), CJ's copy starts again and rejoins while held (pictured: GAME HELD on both), the host's F2 menu again (CJ: back),
DCC.Resume, and W held in CJ's window (CJ should move).

Uses the key helpers in Tools/gate_skip_test.py. Logs: Saved/Logs/gs_host.log, gs_guest.log, gs_guest2.log.
"""
import subprocess
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import gate_skip_test as g  # noqa: E402

ROOT, ENGINE, LOGS, NET = g.ROOT, g.ENGINE, g.LOGS, g.NET


def console(pid, text):
    """Types a console command into a game window (setup and the hold itself)."""
    import ctypes
    kb = ctypes.WinDLL("user32").keybd_event
    if not g.focus(pid):
        return False
    kb(0xC0, 0x29, 0, 0); kb(0xC0, 0x29, 2, 0)
    time.sleep(0.6)
    for ch in text:
        vk = g.user32.VkKeyScanW(ord(ch))
        shift = (vk >> 8) & 1
        if shift: kb(0x10, 0x2A, 0, 0)
        kb(vk & 0xFF, 0, 0, 0); kb(vk & 0xFF, 0, 2, 0)
        if shift: kb(0x10, 0x2A, 2, 0)
        time.sleep(0.03)
    kb(0x0D, 0x1C, 0, 0); kb(0x0D, 0x1C, 2, 0)
    time.sleep(0.4)
    kb(0x1B, 0x01, 0, 0); kb(0x1B, 0x01, 2, 0)
    time.sleep(0.4)
    return True


def press(pid, vk, scan):
    import ctypes
    kb = ctypes.WinDLL("user32").keybd_event
    if g.focus(pid):
        kb(vk, scan, 0, 0); time.sleep(0.1); kb(vk, scan, 2, 0); time.sleep(0.6)


def guest(log):
    return subprocess.Popen([ENGINE, str(ROOT / "DungeonCrawlerDenver.uproject"), "127.0.0.1?Crawler=CJ?Name=CJ",
        "-game", "-windowed", "-ResX=960", "-ResY=540", "-WinX=960", "-WinY=60", f"-log={log}", NET,
        "-ExecCmds=stat none, scalability 0"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)


def main():
    out = Path(sys.argv[1])
    out.mkdir(parents=True, exist_ok=True)
    for f in out.glob("*.png"):
        f.unlink()
    for n in ("gs_host.log", "gs_guest.log", "gs_guest2.log"):
        if (LOGS / n).exists():
            (LOGS / n).unlink()
    procs = {}
    procs["h"] = subprocess.Popen([ENGINE, str(ROOT / "DungeonCrawlerDenver.uproject"),
        "/Engine/Maps/Entry?game=/Script/DungeonCrawlerDenver.DCCLobbyGameMode", "-game", "-windowed", "-ResX=960", "-ResY=540",
        "-WinX=0", "-WinY=60", "-log=gs_host.log", NET, "-ExecCmds=stat none, DCC.Host 2"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    n = 0

    def shot(label):
        nonlocal n
        got = g.shoot(out, procs, label, n)
        n += 1
        return got

    try:
        if not g.wait_log("gs_host.log", "Bringing up level for play", 300):
            print("host never came up"); return 2
        time.sleep(8)
        procs["g"] = guest("gs_guest.log")
        if not g.wait_log("gs_guest.log", "Welcomed by server", 240):
            print("guest never joined"); return 3
        print("guest in", flush=True)
        time.sleep(15)
        shot("both_in")

        # The crash.
        subprocess.run(["taskkill", "/PID", str(procs["g"].pid), "/F"], capture_output=True)
        del procs["g"]
        print("guest killed", flush=True)
        if not g.wait_log("gs_host.log", "[DCC Hold] CJ left", 90):
            print("the host never noticed CJ leave"); return 4
        print("host saw CJ leave", flush=True)
        press(procs["h"].pid, 0x71, 0x3C)   # F2, for real
        shot("f2_cj_missing")
        press(procs["h"].pid, 0x71, 0x3C)   # close it again
        console(procs["h"].pid, "DCC.Hold")
        held = g.wait_log("gs_host.log", "[DCC Hold] held", 5)
        print("held:", held, flush=True)
        a = shot("held_a")
        time.sleep(3)
        b = shot("held_b")
        if "h" in a and "h" in b:
            print("host picture change over 3 s while held (near 0 = frozen):", g.changed(a["h"], b["h"]), flush=True)
        press(procs["h"].pid, 0x71, 0x3C)   # F2 opens while paused?
        shot("f2_while_held")
        press(procs["h"].pid, 0x71, 0x3C)

        # The rejoin, while held.
        procs["g"] = guest("gs_guest2.log")
        joined = g.wait_log("gs_guest2.log", "Welcomed by server", 720)
        print("rejoined while held:", joined, flush=True)
        time.sleep(20)
        shot("rejoined_held")
        press(procs["h"].pid, 0x71, 0x3C)
        shot("f2_cj_back")
        press(procs["h"].pid, 0x71, 0x3C)

        console(procs["h"].pid, "DCC.Resume")
        print("resumed:", g.wait_log("gs_host.log", "[DCC Hold] resumed", 5), flush=True)
        time.sleep(3)
        a = shot("resumed")
        g.hold(procs["g"].pid, "W", 2.0)
        time.sleep(0.6)
        b = shot("cj_walked")
        print("CJ picture change while holding W after resume:", {t: g.changed(a[t], b[t]) for t in a if t in b}, flush=True)
        for line in g.log_text("gs_host.log").splitlines():
            if "[DCC Hold]" in line:
                print(" ", line.split("LogTemp: ")[-1])
    finally:
        for p in procs.values():
            subprocess.run(["taskkill", "/PID", str(p.pid), "/F"], capture_output=True)
    print("done", out)
    return 0


if __name__ == "__main__":
    sys.exit(main())
