"""Record a crawl reel in game and encode it for the wall TVs (Arcade/DCCWallTV) (2026-12-03).

The TVs play every Content/Movies/TV/*.mp4 in turn. Windows screen capture records the game window black, so the reel is
recorded inside the engine: DCC.Record writes one PNG per frame while scripted DCC.Mountain / DCC.Peek jumps move the
camera, and -benchmark -fps=30 makes every frame 1/30 s of game time however slowly it renders.

    python Tools/make_tv_reel.py            # record (about 8 minutes) and encode
    python Tools/make_tv_reel.py --encode   # encode frames already recorded

Plays as Zoe's real profile (run_test.py does). The game must not already be running.
"""
import os
import shutil
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FRAMES = "D:/Temp/x/reel_frames"
FFMPEG = "D:/Tools/ffmpeg/ffmpeg.exe"
OUT = os.path.join(ROOT, "Content", "Movies", "TV", "CrawlReel_Floor1.mp4")
KEEP = 1640  # frames; the summit shot after this was flat and empty

TOUR = ",".join([
    f"DCC.Record {FRAMES} 64",
    "DCC.Mountain mine 1 4", "DCC.Mountain mine 5 12", "DCC.Mountain mine 16 20",
    "DCC.Mountain center 0 28", "DCC.Mountain center 3 38",
    "DCC.Peek 900 0 26230 180 -2 56",
])


def record():
    shutil.rmtree(FRAMES, ignore_errors=True)
    os.makedirs(FRAMES)
    env = dict(os.environ, DCC_TEST_URL="?Mountain=1?NoIntro=1", DCC_TEST_ARGS="-benchmark -fps=30 -deterministic")
    subprocess.run([sys.executable, os.path.join(ROOT, "Tools", "run_test.py"), "DCCClimbGameMode", TOUR,
                    "560", "1", "1", "crawlreel"], env=env, cwd=ROOT, check=True, timeout=900)


def encode():
    end = KEEP / 30 - 0.5
    subprocess.run([FFMPEG, "-y", "-loglevel", "error", "-framerate", "30", "-i", f"{FRAMES}/frame_%05d.png",
                    "-frames:v", str(KEEP),
                    "-vf", f"eq=gamma=1.25:saturation=1.1,scale=854:-2,fade=t=in:st=0:d=0.5,fade=t=out:st={end:.1f}:d=0.5",
                    "-an", "-c:v", "libx264", "-crf", "28", "-pix_fmt", "yuv420p", "-movflags", "+faststart", OUT],
                   check=True)
    print("wrote", OUT)


if __name__ == "__main__":
    if "--encode" not in sys.argv:
        record()
    encode()
