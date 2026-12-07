"""
Two copies on this PC: a headless host in the Den (listen, -nullrhi) and a guest joining 127.0.0.1 as CJ. Shoots the
guest's window. Read Docs/multiplayer-pitfalls.md (Testing) first.

    python Tools/two_copy_test.py <out dir> "<host commands>" <shot times, guest-relative, comma list> <total seconds>

    python Tools/two_copy_test.py Saved/TestShots/cage "DCC.Later 60 DCC.GoTo Crawler, DCC.Later 240 DCC.Mountain summitall, DCC.Later 246 DCC.Mountain cage" 250,262,274 320

Host commands run at startup, so delay them with DCC.Later (real time, survives level changes). GUEST_CMDS=", DCC.Later 50 DCC.AnimReport"
adds commands to the guest. Logs: Saved/Logs/tc_host.log and tc_guest.log (TC_TAG=x makes them tc_hostx.log and tc_guestx.log, for when a
stuck copy still holds the old ones). Both copies write real profiles (Zoe, CJ).
"""
import os, subprocess, sys, time
from pathlib import Path

ROOT = Path(r"C:/Users/kmett/Documents/Unreal Projects/DungeonCrawlerDenver")
ENGINE = r"D:/UE/UE_5.8/Engine/Binaries/Win64/UnrealEditor.exe"
LOGS = ROOT / "Saved" / "Logs"
OUT = Path(sys.argv[1])
HOST_CMDS = sys.argv[2]
SHOTS = [float(x) for x in sys.argv[3].split(",")]  # seconds after the guest is in
TOTAL = float(sys.argv[4])
OUT.mkdir(parents=True, exist_ok=True)
TAG = os.environ.get("TC_TAG", "")
HOST_LOG, GUEST_LOG = f"tc_host{TAG}.log", f"tc_guest{TAG}.log"
for f in OUT.glob("*.png"):
    f.unlink()
for n in (HOST_LOG, GUEST_LOG):
    if (LOGS / n).exists():
        (LOGS / n).unlink()

def up(log):
    return log.exists() and "Bringing up level for play" in log.read_text(encoding="utf-8", errors="ignore")

host = subprocess.Popen([ENGINE, str(ROOT / "DungeonCrawlerDenver.uproject"),
    "/Engine/Maps/Entry?game=/Script/DungeonCrawlerDenver.DCCLobbyGameMode",
    "-game", "-nullrhi", f"-log={HOST_LOG}", "-ini:Engine:[/Script/OnlineSubsystemUtils.IpNetDriver]:ConnectionTimeout=300,[/Script/OnlineSubsystemUtils.IpNetDriver]:InitialConnectTimeout=300",
    f"-ExecCmds=stat none, DCC.Host 2, {HOST_CMDS}"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
guest = None
try:
    t0 = time.time()
    while not up(LOGS / HOST_LOG) and time.time() - t0 < 300:
        time.sleep(1)
    print("host up", round(time.time() - t0), flush=True)
    time.sleep(8)
    guest = subprocess.Popen([ENGINE, str(ROOT / "DungeonCrawlerDenver.uproject"), "127.0.0.1?Crawler=CJ?Name=CJ",
        "-game", "-windowed", "-ResX=1280", "-ResY=720", "-WinX=640", "-WinY=300", f"-log={GUEST_LOG}", "-ini:Engine:[/Script/OnlineSubsystemUtils.IpNetDriver]:ConnectionTimeout=300,[/Script/OnlineSubsystemUtils.IpNetDriver]:InitialConnectTimeout=300", "-ExecCmds=stat none, scalability 0" + os.environ.get("GUEST_CMDS", "")],
        stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    g0 = time.time()
    while time.time() - g0 < 240:
        txt = (LOGS / GUEST_LOG).read_text(encoding="utf-8", errors="ignore") if (LOGS / GUEST_LOG).exists() else ""
        if "Welcomed by server" in txt:
            break
        time.sleep(1)
    gin = time.time()
    print("guest in", round(gin - g0), flush=True)
    for i, at in enumerate(SHOTS):
        while time.time() - gin < at:
            time.sleep(0.2)
        before = set(OUT.glob("*.png"))
        subprocess.run([sys.executable, str(ROOT / "Tools" / "editor_ctl.py"), "shot", str(OUT)], capture_output=True, text=True)
        for p in set(OUT.glob("*.png")) - before:
            tag = "g" if f"_{guest.pid}_" in p.name else ("h" if f"_{host.pid}_" in p.name else None)
            if tag:
                os.replace(p, OUT / f"{tag}{i:02d}_{int(at)}.png")
            else:
                p.unlink()
    while time.time() - gin < TOTAL:
        time.sleep(1)
finally:
    for p in (guest, host):
        if p:
            subprocess.run(["taskkill", "/PID", str(p.pid), "/F"], capture_output=True)
print("done", OUT)
