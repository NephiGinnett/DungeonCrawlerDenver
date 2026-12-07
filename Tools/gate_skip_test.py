"""
The Floor One gate, played with real keys (2026-12-06, Zoe: "1 or 2 players joining fort tiner via the gate and trying to
skip through the cut scene... make sure they both have control of their characters post scene and don't use console
commands to skip").

    python Tools/gate_skip_test.py <players 1|2> <out dir> [skipper host|guest|both]

The host starts in the Safe Room (windowed, left half of the screen); with 2 players a guest joins 127.0.0.1 as CJ (right
half). The ONE console command is setup: DCC.TpAll stands everyone 700 units short of the gold door, facing it. From there
it is all real Windows key presses into each game window (SendInput, the window brought to the front first):
  1. W for 2.5 s in each window: everyone walks onto the gold door, and the door's countdown takes the party to the Mountain.
  2. Once Hiss's intro is running, ENTER held for 1.6 s in the skipper's window (the game wants 1 s).
  3. After the intro: a picture, W held 2 s in each window, another picture. The two pictures differ only if that player can
     move. The script measures how much each window's picture changed and prints it.

Pictures: <out>/<h|g><nn>_<label>.png. Logs: Saved/Logs/gs_host.log, gs_guest.log. Both copies write real profiles (Zoe, CJ).
The game windows take keyboard focus while it runs: do not type elsewhere meanwhile.
"""
import ctypes
import ctypes.wintypes as wt
import os
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(r"C:/Users/kmett/Documents/Unreal Projects/DungeonCrawlerDenver")
ENGINE = r"D:/UE/UE_5.8/Engine/Binaries/Win64/UnrealEditor.exe"
LOGS = ROOT / "Saved" / "Logs"
NET = "-ini:Engine:[/Script/OnlineSubsystemUtils.IpNetDriver]:ConnectionTimeout=300,[/Script/OnlineSubsystemUtils.IpNetDriver]:InitialConnectTimeout=300"

user32 = ctypes.WinDLL("user32", use_last_error=True)
VK = {"W": 0x57, "ENTER": 0x0D, "ALT": 0x12}
SCAN = {"W": 0x11, "ENTER": 0x1C}


class KEYBDINPUT(ctypes.Structure):
    _fields_ = [("wVk", wt.WORD), ("wScan", wt.WORD), ("dwFlags", wt.DWORD), ("time", wt.DWORD), ("dwExtraInfo", ctypes.c_size_t)]


class _U(ctypes.Union):
    _fields_ = [("ki", KEYBDINPUT), ("pad", ctypes.c_byte * 32)]


class INPUT(ctypes.Structure):
    _fields_ = [("type", wt.DWORD), ("u", _U)]


def send_key(name, up):
    inp = INPUT(type=1)
    inp.u.ki = KEYBDINPUT(VK[name], SCAN.get(name, 0), 0x0002 if up else 0, 0, 0)
    user32.SendInput(1, ctypes.byref(inp), ctypes.sizeof(INPUT))


def window_of(pid):
    found = []

    @ctypes.WINFUNCTYPE(wt.BOOL, wt.HWND, wt.LPARAM)
    def cb(hwnd, _):
        owner = wt.DWORD()
        user32.GetWindowThreadProcessId(hwnd, ctypes.byref(owner))
        if owner.value == pid and user32.IsWindowVisible(hwnd):
            r = wt.RECT()
            user32.GetWindowRect(hwnd, ctypes.byref(r))
            if r.right - r.left > 400:
                found.append(hwnd)
        return True

    user32.EnumWindows(cb, 0)
    return found[0] if found else None


def focus(pid):
    hwnd = window_of(pid)
    if not hwnd:
        print("  no window for", pid, flush=True)
        return False
    for _ in range(5):
        # A tap of ALT first: Windows lets a process take the foreground after a key event.
        send_key("ALT", False)
        send_key("ALT", True)
        user32.ShowWindow(hwnd, 9)
        user32.SetForegroundWindow(hwnd)
        time.sleep(0.4)
        if user32.GetForegroundWindow() == hwnd:
            return True
    print("  could not bring", pid, "to the front", flush=True)
    return False


def hold(pid, key, seconds):
    if not focus(pid):
        return False
    send_key(key, False)
    time.sleep(seconds)
    send_key(key, True)
    time.sleep(0.2)
    return True


def log_text(name):
    p = LOGS / name
    return p.read_text(encoding="utf-8", errors="ignore") if p.exists() else ""


def wait_log(name, text, limit):
    t = time.time()
    while time.time() - t < limit:
        if text in log_text(name):
            return True
        time.sleep(0.5)
    return False


def shoot(out, procs, label, n):
    before = set(out.glob("*.png"))
    subprocess.run([sys.executable, str(ROOT / "Tools" / "editor_ctl.py"), "shot", str(out)], capture_output=True, text=True)
    got = {}
    for p in set(out.glob("*.png")) - before:
        tag = next((t for t, proc in procs.items() if f"_{proc.pid}_" in p.name), None)
        if tag:
            dst = out / f"{tag}{n:02d}_{label}.png"
            os.replace(p, dst)
            got[tag] = dst
        else:
            p.unlink()
    return got


def changed(a, b):
    """Mean absolute pixel difference between two pictures (0 = identical), ignoring the top and bottom 15% (the HUD)."""
    from PIL import Image, ImageChops, ImageStat
    ia, ib = Image.open(a).convert("L"), Image.open(b).convert("L")
    w, h = ia.size
    box = (0, int(h * 0.15), w, int(h * 0.85))
    return round(ImageStat.Stat(ImageChops.difference(ia.crop(box), ib.resize(ia.size).crop(box))).mean[0], 2)


def main():
    players = int(sys.argv[1])
    out = Path(sys.argv[2])
    skipper = sys.argv[3] if len(sys.argv) > 3 else ("guest" if players == 2 else "host")
    out.mkdir(parents=True, exist_ok=True)
    for f in out.glob("*.png"):
        f.unlink()
    for n in ("gs_host.log", "gs_guest.log"):
        if (LOGS / n).exists():
            (LOGS / n).unlink()

    host_cmds = "stat none" + (", DCC.Host 2" if players == 2 else "")
    procs = {}
    procs["h"] = subprocess.Popen([ENGINE, str(ROOT / "DungeonCrawlerDenver.uproject"),
        "/Engine/Maps/Entry?game=/Script/DungeonCrawlerDenver.DCCLobbyGameMode", "-game", "-windowed", "-ResX=960", "-ResY=540",
        "-WinX=0", "-WinY=60", "-log=gs_host.log", NET, f"-ExecCmds={host_cmds}"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    try:
        if not wait_log("gs_host.log", "Bringing up level for play", 300):
            print("host never came up"); return 2
        print("host up", flush=True)
        if players == 2:
            time.sleep(8)
            procs["g"] = subprocess.Popen([ENGINE, str(ROOT / "DungeonCrawlerDenver.uproject"), "127.0.0.1?Crawler=CJ?Name=CJ",
                "-game", "-windowed", "-ResX=960", "-ResY=540", "-WinX=960", "-WinY=60", "-log=gs_guest.log", NET,
                "-ExecCmds=stat none, scalability 0"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            if not wait_log("gs_guest.log", "Welcomed by server", 240):
                print("guest never joined"); return 3
            print("guest in", flush=True)
        time.sleep(15)  # let pawns, saves and the starter-kit window settle

        # Setup (the one console command): stand everyone short of the gold door, facing it. Typed into the host's console.
        if not focus(procs["h"].pid):
            return 4
        send_key_text = ctypes.WinDLL("user32").keybd_event
        send_key_text(0xC0, 0x29, 0, 0); send_key_text(0xC0, 0x29, 2, 0)  # ` opens the console
        time.sleep(0.6)
        for ch in "DCC.TpAll 0 200 150 90":
            vk = user32.VkKeyScanW(ord(ch))
            shift = (vk >> 8) & 1
            if shift: send_key_text(0x10, 0x2A, 0, 0)
            send_key_text(vk & 0xFF, 0, 0, 0); send_key_text(vk & 0xFF, 0, 2, 0)
            if shift: send_key_text(0x10, 0x2A, 2, 0)
            time.sleep(0.03)
        send_key_text(0x0D, 0x1C, 0, 0); send_key_text(0x0D, 0x1C, 2, 0)
        time.sleep(0.4)
        send_key_text(0x1B, 0x01, 0, 0); send_key_text(0x1B, 0x01, 2, 0)  # Esc closes it (a second ` only grows it)
        time.sleep(0.4)
        if not wait_log("gs_host.log", "[DCC TpAll] moved", 10):
            print("TpAll did not run"); return 5
        time.sleep(2.0)
        n = 0
        shoot(out, procs, "before_door", n); n += 1

        # 1. Walk onto the gold door, every player with their own W key.
        for tag in ("g", "h"):
            if tag in procs:
                hold(procs[tag].pid, "W", 2.5)
        shoot(out, procs, "on_door", n); n += 1
        if not wait_log("gs_host.log", "[DCC Intro] starts", 90):
            print("the party never reached the Mountain intro"); return 6
        print("intro started", flush=True)
        time.sleep(7)
        shoot(out, procs, "intro", n); n += 1

        # 2. Hold ENTER to skip.
        order = {"host": ["h"], "guest": ["g"], "both": ["g", "h"]}[skipper]
        for tag in order:
            print("skipping from", tag, flush=True)
            hold(procs[tag].pid, "ENTER", 1.6)
        skipped = wait_log("gs_host.log", "[DCC Intro] skipped", 10)
        print("skipped:", skipped, flush=True)
        time.sleep(4)

        # 3. Control after the intro.
        results = {}
        for tag in procs:
            a = shoot(out, procs, f"{tag}_before_walk", n); n += 1
            hold(procs[tag].pid, "W", 2.0)
            time.sleep(0.6)
            b = shoot(out, procs, f"{tag}_after_walk", n); n += 1
            # The window that walked, and (with two players) the one nobody touched over the same seconds, for comparison.
            results[tag] = {t: changed(a[t], b[t]) for t in a if t in b}
        print("picture change while each player held W (walker vs. the untouched window):", results, flush=True)
        host_log = log_text("gs_host.log")
        for line in host_log.splitlines():
            if "[DCC Intro]" in line:
                print(" ", line.split("LogTemp: ")[-1])
        time.sleep(1)
    finally:
        for p in procs.values():
            subprocess.run(["taskkill", "/PID", str(p.pid), "/F"], capture_output=True)
    print("done", out)
    return 0


if __name__ == "__main__":
    sys.exit(main())
