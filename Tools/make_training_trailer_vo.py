"""Hiss Cranson's lines for the Training Grounds video (2026-12-07), in his own voice (the talk show's Kokoro blend).

    python Tools/make_training_trailer_vo.py

Writes SourceArt/Voice/Trailer/Training/VO_<n>.wav and prints each line's length, which is what
Arcade/DCCTrainingTrailer.cpp's beats are timed to (and Tools/make_trailer.py --training places them by LINES below).
"""
import subprocess
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from gen_talkshow_lines import FFMPEG, KOKORO_DIR, VOICE, spoken  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "SourceArt" / "Voice" / "Trailer" / "Training"

# (when it starts in the video, seconds; the line). Each beat in the director starts with its line.
LINES = [
    (0.6, "Good evening, Denver! Hiss Cranson, coming to you live from the Safe Room's brand new Training Grounds. Walk with me."),
    (10.2, "Here we see Zoe and Vaughn at the target range. Look at those numbers! Hot pink neon. Molten ore. Damage has never been this fashionable."),
    (19.4, "On the rock wall, Marcel and Kyle are racing for the bell. Marcel is pacing himself. Kyle is not."),
    (28.0, "And in the Arena, Scott versus three very angry mushrooms. Alone? Oh, no. Not Scott. Scott brought more Scott."),
    (41.0, "And rounding the last corner of the obstacle course... CJ. In full Boythrob. Of course he stopped to pose."),
    (51.5, "Train hard, crawlers. The audience is always watching."),
]


def main():
    import numpy as np
    import soundfile as sf
    from kokoro_onnx import Kokoro
    kokoro = Kokoro(str(KOKORO_DIR / "kokoro-v1.0.onnx"), str(KOKORO_DIR / "voices-v1.0.bin"))
    spec, speed = VOICE
    style, total = None, 0.0
    for part in spec.split("+"):
        name, _, w = part.partition(":")
        v = kokoro.get_voice_style(name) * float(w or 1)
        style, total = (v if style is None else style + v), total + float(w or 1)
    style = style / total
    OUT.mkdir(parents=True, exist_ok=True)
    for i, (at, text) in enumerate(LINES):
        audio, rate = kokoro.create(spoken(text), voice=style, speed=speed, lang="en-us")
        dest = OUT / f"VO_{i}.wav"
        with tempfile.TemporaryDirectory() as tmp:
            raw = Path(tmp) / "raw.wav"
            sf.write(str(raw), np.asarray(audio), rate, subtype="PCM_16")
            chain = "equalizer=f=3000:t=q:w=1.5:g=3,aecho=0.8:0.5:40:0.12,loudnorm=I=-16:TP=-2:LRA=11"
            subprocess.run([str(FFMPEG), "-y", "-v", "error", "-i", str(raw), "-af", chain, "-ac", "1", "-ar", "48000",
                            "-c:a", "pcm_s16le", str(dest)], check=True)
        print(f"VO_{i}  at {at:5.1f}  {len(audio) / rate:5.2f} s  ends {at + len(audio) / rate:5.1f}  {text[:60]}")


if __name__ == "__main__":
    main()
