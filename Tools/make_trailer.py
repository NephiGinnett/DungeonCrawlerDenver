"""Render an arcade ad: a 45-second camera cut, with a song, as an MP4.

    python Tools/make_trailer.py
    python Tools/make_trailer.py --start 20 --song "Content/Songs/Swept Away.mp3" --out D:/Builds/Fourteener_Trailer.mp4
    python Tools/make_trailer.py --rally
    python Tools/make_trailer.py --gacha            # F.I.A.T. (Friend In A Tube): Marcel at the gacha
    python Tools/make_trailer.py --encode-only      # re-cut the last frames with new music, title or timing

What it does:
  1. Runs the game in the round with the matching capture command (DCC.Trailer or DCC.RallyTrailer), fixed at
     30 fps of game time (-benchmark -fps=30), which writes every frame as a 1920x1080 PNG and quits.
     Rendering is slower than real time and that is fine: the timing comes from the frame count, not the clock.
  2. ffmpeg (D:/Tools/ffmpeg) turns the frames into video, adds cinema bars, a fade in from black, the title card
     fading in over the last shot, and the song from --start, faded in and out.

Needs the editor closed (it runs the game from the project's editor build).
"""

import argparse
import shutil
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ENGINE = Path(r"D:\UE\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe")
FFMPEG = Path(r"D:\Tools\ffmpeg\ffmpeg.exe")
FPS = 30

TITLE_FONT = r"C\:/Windows/Fonts/impact.ttf"
SUB_FONT = r"C\:/Windows/Fonts/segoeuib.ttf"
BAR = 120             # letterbox height in pixels (top and bottom)

# Fourteener is the default. --rally swaps the round, the capture command, the title and the song.
CLIMB = {
    "game": "/Script/DungeonCrawlerDenver.DCCClimbGameMode",
    "command": "DCC.Trailer",
    "frames": Path(r"D:\Builds\TrailerFrames"),
    "length": 45.0,
    "title": "DUNGEON CRAWLER DENVER",
    "subtitle": "FOURTEENER  -  climb together. fall apart.",
    "title_in": 39.0,
    "song": ROOT / "Content" / "Songs" / "Swept Away.mp3",
    "start": 20.0,
    "out": Path(r"D:\Builds\Fourteener_Trailer.mp4"),
    "log": "Trailer.log",
}
RALLY = {
    "game": "/Script/DungeonCrawlerDenver.DCCKartGameMode",
    "command": "DCC.RallyTrailer",
    "frames": Path(r"D:\Builds\RallyTrailerFrames"),
    "length": 51.0,
    "title": "DUNGEON CRAWLER DENVER",
    "subtitle": "REPO RALLY  -  hook it. tow it. drop it.",
    "title_in": 44.0,
    "song": ROOT / "Content" / "Songs" / "Repo Rally.mp3",
    "start": 0.0,
    # The tag beat (24 s) switches to FREAKS (2026-11-16). Its big hit is at 62.1 s in the song; starting it at 60.5 s,
    # 0.4 s before the switch, lands that hit on the first tag (25.2 s). It runs ~3 dB hotter than Repo Rally.
    "song2": ROOT / "SourceArt" / "Audio" / "Freaks.mp3",
    "switch_at": 24.0,
    "song2_start": 60.5,
    "song2_gain": 0.7,
    "out": Path(r"D:\Builds\RepoRally_Trailer.mp4"),
    "log": "RallyTrailer.log",
}
# Dead Air: a fixed mine (-MineSeed) that has a cart run, powder, firedamp and a ghost; the HUD is in the frames
# (extraction bars and the Scroller feed are HUD), so it captures at 1920x1080 directly.
HAUNT = {
    "game": "/Script/DungeonCrawlerDenver.DCCHauntGameMode",
    "command": "DCC.HauntTrailer",
    "frames": Path(r"D:\Builds\HauntTrailerFrames"),
    "length": 64.0,
    "title": "DUNGEON CRAWLER DENVER",
    "subtitle": "DEAD AIR  -  film the ghosts. get back to the cage.",
    "title_in": 59.0,
    "song": ROOT / "Content" / "Songs" / "Platinum Dust Mine.mp3",
    "start": 0.0,
    "out": Path(r"D:\Builds\DeadAir_Trailer.mp4"),
    "log": "HauntTrailer.log",
    "res": (1920, 1080),
    "extra": ["-MineSeed=9001"],
    "bars": False,
}
# F.I.A.T., Friend In A Tube (2026-11-17): Marcel at the gacha in the Den. FREAKS, its big hit (62.1 s) on the button-mashing (13 s).
GACHA = {
    "game": "/Script/DungeonCrawlerDenver.DCCLobbyGameMode",
    "command": "DCC.GachaTrailer",
    "frames": Path(r"D:\Builds\GachaTrailerFrames"),
    "length": 40.0,
    "title": "DUNGEON CRAWLER DENVER",
    "subtitle": "F.I.A.T.  -  FRIEND IN A TUBE.  100 tickets. one more pull.",
    "title_in": 35.0,
    "song": ROOT / "SourceArt" / "Audio" / "Freaks.mp3",
    "start": 49.1,
    "out": Path(r"D:\Builds\FIAT_Trailer.mp4"),
    "log": "GachaTrailer.log",
    "res": (1920, 1080),
}
TITLE_FADE = 2.5

# The Training Grounds (2026-12-07): Hiss walks the new hall (Arcade/DCCTrainingTrailer.cpp). His lines come from
# Tools/make_training_trailer_vo.py, the beat from the Boythrob song, and it ends on the Supercan warning card.
DOWNLOADS = Path.home() / "Downloads"
TRAINING = {
    "game": "/Script/DungeonCrawlerDenver.DCCLobbyGameMode",
    "command": "DisableAllScreenMessages, DCC.TrainingTrailer",
    "frames": Path(r"D:\Builds\TrainingTrailerFrames"),
    "length": 56.0,
    "title": "DUNGEON CRAWLER DENVER",
    "subtitle": "THE TRAINING GROUNDS  -  now open, south of the Safe Room",
    "bed": ROOT / "Content" / "Songs" / "Repo Rally.mp3",
    "bed_start": 20.0,
    "beat": ROOT / "SourceArt" / "Boythrob" / "FiveOne_IfTheMountain.m4a",
    "beat_start": 153.5,   # the build into the last chorus
    "beat_at": 46.0,       # CJ's pose ends and the boombox drops it
    "bell_at": 26.1,       # Kyle rings the bell
    "card": 3.8,           # the title card, on black
    "warning": DOWNLOADS / "Supercan-Warning.jpg",
    "warning_sound": DOWNLOADS / "Warning Sound.mp3",
    "out": Path(r"D:\Builds\TrainingGrounds_Trailer.mp4"),
    "log": "TrainingTrailer.log",
    "res": (1920, 1080),
}


def bell_wav(dest):
    """The Training Grounds' bell, the same struck tone the game makes in code (DCCTraining.cpp BellPcm)."""
    import numpy as np
    import soundfile as sf
    rate = 48000
    t = np.arange(rate * 3) / rate
    partials = [(523, 1.0, 1.1), (1046, 0.5, 1.6), (1250, 0.35, 2.2), (1572, 0.3, 2.8), (2093, 0.18, 3.6)]
    v = sum(a * np.sin(2 * np.pi * f * t) * np.exp(-d * t) for f, a, d in partials)
    v = v * np.minimum(1.0, t * 400.0) * 0.33
    sf.write(str(dest), v.astype(np.float32), rate)


def encode_training(spec, out):
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    from make_training_trailer_vo import LINES, OUT as VO_DIR
    frames = sorted(spec["frames"].glob("frame_*.png"))
    if not frames:
        sys.exit("no frames; run without --encode-only first")
    first = int(frames[0].stem.split("_")[1])
    length = len(frames) / FPS
    card = spec["card"]
    warn_len = float(subprocess.run([str(FFMPEG.with_name("ffprobe.exe")), "-v", "error", "-show_entries", "format=duration",
                                     "-of", "csv=p=0", str(spec["warning_sound"])], capture_output=True, text=True, check=True).stdout) + 0.4
    bell = spec["frames"] / "bell.wav"
    bell_wav(bell)
    inputs = ["-framerate", str(FPS), "-start_number", str(first), "-i", str(spec["frames"] / "frame_%05d.png"),
              "-loop", "1", "-framerate", str(FPS), "-t", f"{warn_len:.2f}", "-i", str(spec["warning"]),
              "-ss", str(spec["bed_start"]), "-t", f"{length + card:.2f}", "-i", str(spec["bed"]),
              "-ss", str(spec["beat_start"]), "-t", "9", "-i", str(spec["beat"]),
              "-i", str(bell), "-i", str(spec["warning_sound"])]
    for i in range(len(LINES)):
        inputs += ["-i", str(VO_DIR / f"VO_{i}.wav")]
    t_in = 0.6
    title_alpha = f"if(lt(t,{t_in}),0,min(1,(t-{t_in})/1.4))"
    sub_alpha = f"if(lt(t,{t_in + 1.0}),0,min(1,(t-{t_in + 1.0})/1.4))"
    beat_at = spec["beat_at"]
    video = (
        f"[0:v]scale=1920:1080:flags=lanczos,drawbox=x=0:y=0:w=iw:h={BAR}:color=black:t=fill,"
        f"drawbox=x=0:y=ih-{BAR}:w=iw:h={BAR}:color=black:t=fill,fade=t=in:st=0:d=1.2,"
        f"fade=t=out:st={length - 1.0:.2f}:d=1.0,setsar=1,format=yuv420p[foot];"
        f"color=c=black:s=1920x1080:r={FPS}:d={card},"
        f"drawtext=fontfile='{TITLE_FONT}':text='{spec['title']}':fontsize=120:fontcolor=white:alpha='{title_alpha}'"
        f":x=(w-text_w)/2:y=(h-text_h)/2-50:shadowcolor=black@0.6:shadowx=4:shadowy=4,"
        f"drawtext=fontfile='{SUB_FONT}':text='{spec['subtitle']}':fontsize=40:fontcolor=0xFFD27A:alpha='{sub_alpha}'"
        f":x=(w-text_w)/2:y=(h/2)+50,fade=t=out:st={card - 0.5:.2f}:d=0.5,setsar=1,format=yuv420p[card];"
        # The warning lands hard (no fade in), with a quick punch-in, and goes out to black at the very end.
        f"[1:v]scale=1920:1080:flags=lanczos,zoompan=z='if(lt(on,4),1.12-0.03*on,1.0)':d=1:s=1920x1080:fps={FPS},"
        f"fade=t=out:st={warn_len - 0.35:.2f}:d=0.35,setsar=1,format=yuv420p[warn];"
        f"[foot][card][warn]concat=n=3:v=1:a=0[vout]"
    )
    # Audio: a low bed under Hiss (out before the beat), the boombox, the bell, his lines, then the warning sound.
    vo = len(LINES)
    parts = [
        f"[2:a]volume=0.16,afade=t=in:st=0:d=1.5,afade=t=out:st={beat_at - 2.0:.2f}:d=1.8,atrim=0:{beat_at:.2f}[bed]",
        f"[3:a]volume=0.95,afade=t=in:st=0:d=0.15,afade=t=out:st=5.4:d=1.4,atrim=0:6.9,adelay=delays={int(beat_at * 1000)}:all=1[beat]",
        f"[4:a]volume=0.8,adelay=delays={int(spec['bell_at'] * 1000)}:all=1[bell]",
        f"[5:a]volume=1.0,adelay=delays={int((length + card) * 1000)}:all=1[warn]",
    ]
    for i, (at, _) in enumerate(LINES):
        parts.append(f"[{6 + i}:a]volume=1.15,adelay=delays={int(at * 1000)}:all=1[vo{i}]")
    mix = "[bed][beat][bell][warn]" + "".join(f"[vo{i}]" for i in range(vo))
    parts.append(f"{mix}amix=inputs={4 + vo}:normalize=0:duration=longest,atrim=0:{length + card + warn_len:.2f}[aout]")
    graph = video + ";" + ";".join(parts)
    cmd = [str(FFMPEG), "-y", "-hide_banner", "-loglevel", "error", *inputs, "-filter_complex", graph,
           "-map", "[vout]", "-map", "[aout]", "-c:v", "libx264", "-preset", "slow", "-crf", "17", "-pix_fmt", "yuv420p",
           "-c:a", "aac", "-b:a", "192k", "-movflags", "+faststart", str(out)]
    Path(out).parent.mkdir(parents=True, exist_ok=True)
    subprocess.run(cmd, check=True)
    print(f"wrote {out} ({length + card + warn_len:.1f} s)")
    drive_copy(Path(out))


def render(spec):
    frames_dir = spec["frames"]
    if frames_dir.exists():
        shutil.rmtree(frames_dir)
    frames_dir.mkdir(parents=True)
    log = ROOT / "Saved" / "Logs" / spec["log"]
    cmd = [str(ENGINE), str(ROOT / "DungeonCrawlerDenver.uproject"),
           f"/Engine/Maps/Entry?game={spec['game']}",
           "-game", "-windowed", f"-ResX={spec.get('res', (1280, 720))[0]}", f"-ResY={spec.get('res', (1280, 720))[1]}",
           "-benchmark", f"-fps={FPS}", "-deterministic", "-nosound", f"-log={spec['log']}"] + spec.get("extra", []) + [
           f"-ExecCmds=stat none, {spec['command']} capture {frames_dir.as_posix()}"]
    print("rendering frames (slower than real time; a few minutes)...")
    started = time.time()
    proc = subprocess.Popen(cmd)
    try:
        proc.wait(timeout=60 * 60)
    except subprocess.TimeoutExpired:
        proc.kill()
        sys.exit("the game did not finish within an hour; see Saved/Logs/Trailer.log")
    frames = sorted(frames_dir.glob("frame_*.png"))
    print(f"{len(frames)} frames in {time.time() - started:.0f} s (want {int(spec['length'] * FPS)})")
    if len(frames) < spec["length"] * FPS * 0.9:
        sys.exit(f"too few frames; see {log}")


def encode(spec, song, start, out):
    frames = sorted(spec["frames"].glob("frame_*.png"))
    if not frames:
        sys.exit("no frames; run without --encode-only first")
    first = int(frames[0].stem.split("_")[1])
    length = len(frames) / FPS
    title_in = spec["title_in"]
    title_alpha = f"if(lt(t,{title_in}),0,min(1,(t-{title_in})/{TITLE_FADE}))"
    sub_alpha = f"if(lt(t,{title_in + 1.2}),0,min(1,(t-{title_in + 1.2})/{TITLE_FADE}))"
    video = ",".join([
        "scale=1920:1080:flags=lanczos",
        *([f"drawbox=x=0:y=0:w=iw:h={BAR}:color=black:t=fill", f"drawbox=x=0:y=ih-{BAR}:w=iw:h={BAR}:color=black:t=fill"]
          if spec.get("bars", True) else []),
        "fade=t=in:st=0:d=1.2",
        f"drawtext=fontfile='{TITLE_FONT}':text='{spec['title']}':fontsize=110:fontcolor=white:alpha='{title_alpha}'"
        f":x=(w-text_w)/2:y=(h-text_h)/2-60:shadowcolor=black@0.6:shadowx=4:shadowy=4",
        f"drawtext=fontfile='{SUB_FONT}':text='{spec['subtitle']}':fontsize=42:fontcolor=0xFFD27A:alpha='{sub_alpha}'"
        f":x=(w-text_w)/2:y=(h/2)+40:shadowcolor=black@0.6:shadowx=2:shadowy=2",
        f"fade=t=out:st={length - 0.8:.2f}:d=0.8",
    ])
    ending = f"afade=t=out:st={max(0.0, length - 3.0):.2f}:d=3.0"
    inputs = ["-framerate", str(FPS), "-start_number", str(first), "-i", str(spec["frames"] / "frame_%05d.png"),
              "-ss", str(start), "-t", f"{length:.2f}", "-i", str(song)]
    if spec.get("song2"):
        # A second song takes over at switch_at: the first fades out over 1.6 s, the second comes in 0.4 s early.
        sw = spec["switch_at"]
        lead = 0.4
        inputs += ["-ss", str(spec["song2_start"]), "-t", f"{length - sw + lead + 1:.2f}", "-i", str(spec["song2"])]
        graph = (f"[1:a]afade=t=in:st=0:d=1.0,afade=t=out:st={sw - 1.0:.2f}:d=1.6,atrim=0:{sw + 0.6:.2f}[a1];"
                 f"[2:a]volume={spec.get('song2_gain', 1.0)},afade=t=in:st=0:d=0.8,adelay=delays={int((sw - lead) * 1000)}:all=1[a2];"
                 f"[a1][a2]amix=inputs=2:normalize=0:duration=longest,{ending}[aout]")
        audio_args = ["-filter_complex", graph, "-map", "0:v", "-map", "[aout]"]
    else:
        audio_args = ["-af", f"afade=t=in:st=0:d=1.0,{ending}"]
    cmd = [str(FFMPEG), "-y", "-hide_banner", "-loglevel", "error", *inputs,
           "-vf", video, *audio_args,
           "-c:v", "libx264", "-preset", "slow", "-crf", "17", "-pix_fmt", "yuv420p",
           "-c:a", "aac", "-b:a", "192k", "-shortest", "-movflags", "+faststart", str(out)]
    Path(out).parent.mkdir(parents=True, exist_ok=True)
    subprocess.run(cmd, check=True)
    print(f"wrote {out}")
    drive_copy(Path(out))


# Zoe keeps the latest of each ad in Google Drive ("Dungeon Crawler Denver - Trailers"), 2026-11-16. Claude's Drive
# upload takes at most 10 MB of base64, so a file must be under ~7 MB: a 720p copy sized to fit, two-pass.
DRIVE_BYTES = 6.7e6


def drive_copy(src):
    probe = subprocess.run([str(FFMPEG.with_name("ffprobe.exe")), "-v", "error", "-show_entries", "format=duration",
                            "-of", "csv=p=0", str(src)], capture_output=True, text=True, check=True)
    seconds = float(probe.stdout.strip())
    video_k = int((DRIVE_BYTES * 8 / seconds - 112000) / 1000)
    dst = src.parent / "Web" / (src.stem + "_drive.mp4")
    dst.parent.mkdir(parents=True, exist_ok=True)
    common = [str(FFMPEG), "-y", "-hide_banner", "-loglevel", "error", "-i", str(src), "-vf", "scale=1280:-2",
              "-c:v", "libx264", "-preset", "slow", "-b:v", f"{video_k}k"]
    log = str(src.parent / "ffmpeg2pass")
    subprocess.run(common + ["-pass", "1", "-passlogfile", log, "-an", "-f", "mp4", "NUL"], check=True)
    subprocess.run(common + ["-pass", "2", "-passlogfile", log, "-c:a", "aac", "-b:a", "112k", "-movflags", "+faststart", str(dst)], check=True)
    for leftover in src.parent.glob("ffmpeg2pass*"):
        leftover.unlink()
    print(f"drive copy {dst} ({dst.stat().st_size / 1e6:.1f} MB)")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--rally", action="store_true", help="Repo Rally ad instead of Fourteener")
    ap.add_argument("--haunt", action="store_true", help="Dead Air ad instead of Fourteener")
    ap.add_argument("--gacha", action="store_true", help="the F.I.A.T. ad (Marcel in the Den)")
    ap.add_argument("--training", action="store_true", help="the Training Grounds video (Hiss in the Safe Room)")
    ap.add_argument("--seed", type=int, default=None, help="Dead Air: mine layout seed")
    ap.add_argument("--song", default=None)
    ap.add_argument("--start", type=float, default=None, help="where in the song the ad's audio starts, seconds")
    ap.add_argument("--out", default=None)
    ap.add_argument("--encode-only", action="store_true")
    args = ap.parse_args()
    if args.training:
        if not args.encode_only:
            render(TRAINING)
        encode_training(TRAINING, args.out or TRAINING["out"])
        return
    spec = RALLY if args.rally else HAUNT if args.haunt else GACHA if args.gacha else CLIMB
    if args.seed is not None:
        spec["extra"] = [f"-MineSeed={args.seed}"]
    song = args.song or spec["song"]
    start = spec["start"] if args.start is None else args.start
    out = args.out or spec["out"]
    if not args.encode_only:
        render(spec)
    encode(spec, song, start, out)


if __name__ == "__main__":
    main()
