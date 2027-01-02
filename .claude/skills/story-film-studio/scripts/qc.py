#!/usr/bin/env python3
"""Looks at every frame of a finished mp4 before a person does.

  qc.py FILM.mp4 [--sheet sheet.jpg]     size, length, black, frozen and flashing frames, cuts, loudness
  qc.py --self-test                      proves on small made-up clips that it finds each fault

Ends with code 1 when something is wrong."""
import argparse
import json
import re
import subprocess
import sys
import tempfile
from pathlib import Path

W, H = 27, 48  # every frame as a tiny grey picture


def ff(*a):
    return subprocess.run(["ffmpeg", "-v", "error", "-nostdin", *map(str, a)], capture_output=True)


def distance(a, b):
    return sum(abs(x - y) for x, y in zip(a, b)) / len(a)


def look(path, loud=(-17.0, -13.0)):
    """Returns (faults, notes)."""
    faults, notes = [], []
    r = subprocess.run(["ffprobe", "-v", "error", "-show_entries", "stream=codec_type,width,height,avg_frame_rate,duration", "-of", "json", str(path)], capture_output=True, text=True)
    if r.returncode:
        return [f"cannot be read: {r.stderr.strip()[:200]}"], notes
    streams = json.loads(r.stdout).get("streams", [])
    video = next((s for s in streams if s["codec_type"] == "video"), None)
    audio = next((s for s in streams if s["codec_type"] == "audio"), None)
    if not video:
        return ["there is no picture in it"], notes
    size = (video["width"], video["height"])
    if size not in ((1080, 1920), (540, 960), (1920, 1080), (960, 540)):
        faults.append(f"size {size[0]} x {size[1]}, expected 1080 x 1920 or 1920 x 1080")
    n, d = map(int, video["avg_frame_rate"].split("/"))
    fps = n / d if d else 0
    if abs(fps - 30) > 0.01:
        faults.append(f"{fps:.2f} frames a second, expected 30")
    fps = fps or 30
    raw = ff("-i", path, "-vf", f"scale={W}:{H}:out_range=pc,format=gray", "-f", "rawvideo", "-").stdout
    f = [raw[i:i + W * H] for i in range(0, len(raw) - W * H + 1, W * H)]
    notes.append(f"{size[0]} x {size[1]}, {len(f)} frames, {len(f) / fps:.2f} s")
    step = [distance(a, b) for a, b in zip(f, f[1:])]

    def runs(flags, least):
        start = None
        for i, x in enumerate([*flags, False]):
            if x and start is None:
                start = i
            elif not x and start is not None:
                if i - start >= least:
                    yield start / fps, i / fps
                start = None

    for a, b in runs([max(p) < 24 for p in f], 1):
        faults.append(f"black from {a:.2f} to {b:.2f} s")
    for a, b in runs([x < 0.02 for x in step], int(fps / 2)):
        faults.append(f"frozen from {a:.2f} to {b:.2f} s")
    cuts = []
    for i, x in enumerate(step):
        near = sorted(step[max(0, i - 6):i] + step[i + 1:i + 7])
        if x < 6 or x < 4 * (near[len(near) // 2] if near else 0):
            continue
        if i + 1 < len(step) and step[i + 1] > 0.6 * x and distance(f[i], f[i + 2]) < 0.4 * x:
            faults.append(f"one frame flashes at {(i + 1) / fps:.2f} s")
        elif not (i and step[i - 1] > 0.6 * x and distance(f[i - 1], f[i + 1]) < 0.4 * x):
            if not cuts or (i + 1) / fps - cuts[-1] > 0.15:  # a cut into a fast move jumps twice
                cuts.append((i + 1) / fps)
    notes.append("cuts at " + (", ".join(f"{c:.2f}" for c in cuts) + " s" if cuts else "no second: one take"))
    for a, b in zip([0, *cuts], [*cuts, len(f) / fps]):
        if cuts and b - a < 1:
            faults.append(f"a shot of only {b - a:.2f} s at {a:.2f} s: too short to read")
    if not audio:
        notes.append("no sound")
    else:
        text = subprocess.run(["ffmpeg", "-nostdin", "-hide_banner", "-i", str(path), "-map", "0:a:0", "-af", "ebur128=peak=true", "-f", "null", "-"], capture_output=True, text=True).stderr
        end = text[text.rfind("Summary:"):]
        lufs, peak = re.search(r"I:\s+(-?[\d.]+|-inf) LUFS", end), re.search(r"Peak:\s+(-?[\d.]+|-inf) dBFS", end)
        if lufs and peak:
            l, p = float(lufs[1]), float(peak[1])
            notes.append(f"loudness {l:.1f} LUFS, peak {p:.1f} dB")
            if not loud[0] <= l <= loud[1]:
                faults.append(f"loudness {l:.1f} LUFS, wanted about -15: {'too quiet' if l < loud[0] else 'too loud'}")
            if p > -0.5:
                faults.append(f"the sound clips (peak {p:.1f} dB)")
        gap = len(f) / fps - float(audio.get("duration") or 0)
        if abs(gap) > 0.3:
            faults.append(f"sound and picture differ by {abs(gap):.2f} s")
    return faults, notes


def self_test():
    base = "testsrc2=s=1080x1920:r=30"
    clips = {
        "clean": (f"{base}:d=3", None),
        "black": (f"{base}:d=3,drawbox=t=fill:c=black:enable='between(n,40,50)'", "black"),
        "frozen": (f"{base}:d=3,trim=end=1,tpad=stop_mode=clone:stop_duration=2", "frozen"),
        "flash": (f"{base}:d=3,drawbox=t=fill:c=white:enable='eq(n,45)'", "flashes"),
        "small": ("testsrc2=s=720x1280:r=30:d=2", "size"),
        "slow": ("testsrc2=s=1080x1920:r=24:d=2", "frames a second"),
    }
    bad = 0
    with tempfile.TemporaryDirectory() as t:
        for name, (src, want) in clips.items():
            p = Path(t) / f"{name}.mp4"
            r = ff("-y", "-f", "lavfi", "-i", src, "-pix_fmt", "yuv420p", "-preset", "ultrafast", p)
            assert not r.returncode, r.stderr.decode()
            faults = look(p)[0]
            ok = (any(want in x for x in faults) if want else not faults)
            bad += not ok
            print(f"{'ok ' if ok else 'BAD'} {name}: {faults or 'no fault'}")
        p = Path(t) / "quiet.mp4"
        ff("-y", "-f", "lavfi", "-i", f"{base}:d=3", "-f", "lavfi", "-i", "sine=d=3,volume=-30dB", "-pix_fmt", "yuv420p", "-preset", "ultrafast", p)
        faults = look(p)[0]
        ok = any("too quiet" in x for x in faults)
        bad += not ok
        print(f"{'ok ' if ok else 'BAD'} quiet: {faults}")
    return bad


def main():
    q = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    q.add_argument("film", nargs="?")
    q.add_argument("--sheet", help="also write 24 pictures of the film side by side")
    q.add_argument("--self-test", action="store_true")
    a = q.parse_args()
    if a.self_test:
        sys.exit(1 if self_test() else 0)
    if not a.film or not Path(a.film).is_file():
        q.error("which film?")
    faults, notes = look(a.film)
    print("\n".join(notes + [f"FAULT: {x}" for x in faults] + ([] if faults else ["No fault found. Now look at the pictures yourself: this cannot judge acting, story or sound."])))
    if a.sheet:
        n = int(notes[0].split(", ")[1].split()[0]) if notes else 24
        ff("-y", "-i", a.film, "-vf", f"select='not(mod(n,{max(1, -(-n // 24))}))',scale=230:-1,tile=8x3", "-fps_mode", "passthrough", "-frames:v", "1", a.sheet)
    sys.exit(1 if faults else 0)


if __name__ == "__main__":
    main()
