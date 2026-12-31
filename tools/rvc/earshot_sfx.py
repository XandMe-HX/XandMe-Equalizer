"""Optional offline-production adapter for reviewed Earshot CLI installs.

Not called by the voice runtime. Only non-musical one-shot UI cues.
"""
import argparse
from pathlib import Path
import subprocess
import tempfile
import wave

CUES = {
    "tap": "one short dry mechanical button click, no music",
    "switch": "one soft mechanical switch click, no music",
    "error": "one short muted wooden thud, no music",
    "success": "one soft camera shutter click, no music",
}
MAX_BYTES = 4 * 1024 * 1024

def validate(path):
    if not 44 < path.stat().st_size <= MAX_BYTES:
        raise ValueError("Invalid WAV size")
    with wave.open(str(path), "rb") as audio:
        channels, rate, width, frames = (audio.getnchannels(), audio.getframerate(),
                                       audio.getsampwidth(), audio.getnframes())
        if channels not in (1, 2) or not 8000 <= rate <= 96000 or width not in (1, 2, 3, 4) or not 0 < frames <= rate * 5:
            raise ValueError("Invalid one-shot audio format")
        if len(audio.readframes(frames)) != frames * channels * width:
            raise ValueError("Truncated WAV")

def render(executable, cue, destination):
    executable = Path(executable).resolve(strict=True)
    destination = Path(destination).resolve()
    if executable.name.lower() not in ("earshot", "earshot.exe") or not executable.is_file():
        raise ValueError("Choose the reviewed Earshot executable")
    if cue not in CUES or destination.suffix.lower() != ".wav":
        raise ValueError("Choose a supported cue and WAV output")
    with tempfile.TemporaryDirectory() as tmp:
        wav = Path(tmp) / "cue.wav"
        subprocess.run([str(executable), "make", CUES[cue], "-o", str(wav)],
                       check=True, timeout=120, cwd=tmp)
        validate(wav)
        # Never replace an existing file.
        with destination.open("xb") as target:
            target.write(wav.read_bytes())
    return destination

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--earshot", required=True, type=Path)
    parser.add_argument("--cue", required=True, choices=sorted(CUES))
    parser.add_argument("--out", required=True, type=Path)
    args = parser.parse_args()
    print(render(args.earshot, args.cue, args.out))

if __name__ == "__main__":
    main()
