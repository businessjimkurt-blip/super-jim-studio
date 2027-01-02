#!/usr/bin/env python3
"""Puts background music and sound effects under a film, together with the voice. Python 3.9+, FFmpeg.

  sound.py check FILM_FOLDER             is the list right? Names every sound with its second in the film
  sound.py make  FILM_FOLDER             lets ElevenLabs make the sounds that have a description and no file yet
  sound.py mix   FILM_FOLDER IN.mp4 OUT.mp4    voice + music + effects under the picture; the picture is copied, not rendered again

FILM_FOLDER is films/NAME. The list is films/NAME/NAME_sound/sounds.tsv, the sound files lie next to it.
Columns, with tabs:  when | sound | volume in dB | description for ElevenLabs | length in seconds
  when     walk:0.5 = second 0.5 on the clock of the shot walk (follows new shot lengths and slow motion); 12.4 = second of the film;
           music = the background music (one line at most; it loops, sinks under the voice and fades out)
  sound    name of the file without ending: door_slam -> door_slam.mp3 (or .wav .m4a .ogg .flac)
  volume   0 = as intended (that is the default), -6 = clearly quieter, 4 = louder
A line starting with # is a remark. Options of make: --dry-run (sends nothing, costs nothing), --again NAME (makes one sound anew).
"""
import argparse, json, re, subprocess, sys, urllib.error, urllib.request
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import voice  # the key and the address of ElevenLabs

ENDINGS = (".mp3", ".wav", ".m4a", ".ogg", ".flac")
LIBRARY = Path(__file__).resolve().parent.parent / "sounds"          # every sound made so far, for every film
EFFECT_PEAK, MUSIC_LUFS, MUSIC_ALONE = -7.0, -29.0, -19.0     # where 0 dB lies: effects; music with a voice; music without one
die = voice.die


def number(text, what):
    try:
        return float(text.replace(",", "."))
    except ValueError:
        die(f"{what}: {text!r} is not a number")


class Film:
    def __init__(self, folder):
        self.dir = Path(folder)
        self.name = self.dir.resolve().name
        self.sounds = self.dir / f"{self.name}_sound"
        self.voice = self.dir / f"{self.name}_voice" / "voice" / "voice.wav"
        if not self.dir.is_dir():
            die(f"there is no folder {self.dir}")
        self.shots = []                                     # name, start in the film, length, speed
        f, t = self.dir / f"{self.name}_timing.txt", 0.0
        for line in f.read_text(encoding="utf-8").splitlines() if f.is_file() else []:
            c = line.split("#")[0].split()
            if len(c) > 1:
                length, speed = number(c[1], f.name), number(c[2], f.name) if len(c) > 2 else 1.0
                if length > 0:
                    self.shots.append((c[0], t, length, speed if speed > 0 else 1.0))
                    t += length
        self.length = t

    def second(self, when, line):
        if ":" not in when:
            t = number(when, f"sounds.tsv, line {line}")
        else:
            shot, s = when.split(":", 1)
            hit = [q for q in self.shots if q[0] == shot]
            if not hit:
                die(f"sounds.tsv, line {line}: there is no shot {shot!r} in {self.name}_timing.txt. It has: {', '.join(q[0] for q in self.shots) or 'none'}")
            _, start, length, speed = hit[0]
            inside = number(s, f"sounds.tsv, line {line}") / speed
            if not 0 <= inside < length:
                die(f"sounds.tsv, line {line}: {when} lies outside the shot, which shows {length * speed:.2f} s of its clock")
            t = start + inside
        if t < 0 or (self.length and t >= self.length):
            die(f"sounds.tsv, line {line}: second {t:.2f} is not in the film, which is {self.length:.2f} s long")
        return t

    def list(self):
        """rows: time or None for the music, name, volume, description, length"""
        f, rows = self.sounds / "sounds.tsv", []
        if not f.is_file():
            return rows
        for n, raw in enumerate(f.read_text(encoding="utf-8-sig").splitlines(), 1):
            if not raw.strip() or raw.lstrip().startswith("#"):
                continue
            c = [x.strip() for x in raw.split("\t")] + [""] * 5
            if not re.fullmatch(r"[A-Za-z0-9_-]+", c[1]):
                die(f"sounds.tsv, line {n}: the second column is the name of a sound (letters, digits, _), with a tab before it, not {c[1]!r}")
            t = None if c[0].lower() == "music" else self.second(c[0], n)
            if t is None and any(r[0] is None for r in rows):
                die(f"sounds.tsv, line {n}: only one line of music is possible")
            rows.append((t, c[1], number(c[2], f"sounds.tsv, line {n}") if c[2] else 0.0, c[3], number(c[4], f"sounds.tsv, line {n}") if c[4] else None))
        return rows

    def file(self, name):
        return next((p for d in (self.sounds, LIBRARY) for p in (d / (name + e) for e in ENDINGS) if p.is_file()), None)


def cmd_check(a):
    film = Film(a.folder)
    rows, missing = film.list(), []
    for t, name, vol, text, _ in sorted(rows, key=lambda r: -1 if r[0] is None else r[0]):
        there = film.file(name)
        if not there and name not in missing:
            missing.append(name)
        print(f"  {'music' if t is None else f'{t:6.2f} s'}  {name:<20} {vol:+.0f} dB  {there.name if there else 'NO FILE' + (', can be made: sound.py make' if text else '')}")
    if not rows:
        print(f"{film.name} has no music and no effects.")
    if missing:
        die("sound files are missing: " + ", ".join(missing))


def fetch(path, body):
    req = urllib.request.Request(voice.API + path, data=json.dumps(body).encode(), headers={"xi-api-key": voice.key(), "Content-Type": "application/json"})
    try:
        with urllib.request.urlopen(req, timeout=300) as r:
            return r.read()
    except urllib.error.HTTPError as e:
        why = {401: "the key is wrong, or not allowed to do this (it needs access to Sound Effects and Music Generation)",
               402: "this needs a paid ElevenLabs plan", 403: "this account may not do that",
               429: "too many requests, or no credits left"}.get(e.code, "ElevenLabs answered with an error")
        die(f"{why}\n(ElevenLabs, {e.code}: {e.read().decode('utf-8', 'replace')[:300]})")
    except urllib.error.URLError as e:
        die(f"cannot reach {voice.API}: {e.reason}. In a cloud session the address api.elevenlabs.io has to be allowed.")


def cmd_make(a):
    film, done = Film(a.folder), set()
    rows = film.list()
    if a.again and a.again not in [r[1] for r in rows]:
        die(f"there is no sound {a.again} in sounds.tsv")
    for t, name, _, text, length in rows:
        if name in done or not text or (film.file(name) and name != a.again) or (a.again and name != a.again):
            continue
        done.add(name)
        if t is None:
            ms = int(min(600, max(10, length or film.length or 60)) * 1000)
            path, body, size = "/v1/music", {"prompt": text, "music_length_ms": ms, "force_instrumental": True}, f"{ms / 1000:.0f} s of music"
        else:
            path, body, size = "/v1/sound-generation", {"text": text}, "effect"
            if length:
                body["duration_seconds"] = min(30.0, max(0.5, length))
                size = f"{body['duration_seconds']:.1f} s effect"
        print(f"  {name:<20} {size}: {text}", flush=True)
        if a.dry_run:
            continue
        data = fetch(path, body)
        old = film.file(name)
        if old and old.parent == film.sounds:
            old.unlink()
        (film.sounds / (name + ".mp3")).write_bytes(data)
    print(f"{len(done)} sounds {'would be made, nothing was sent' if a.dry_run else 'made'}.")


def ff(args, what):
    r = subprocess.run(["ffmpeg", "-hide_banner", "-nostdin", *map(str, args)], capture_output=True, text=True)
    if r.returncode:
        die(f"{what}:\n{r.stderr[-1500:]}")
    return r.stderr


def measured(path, filt, pattern):
    """loudness of a file, so that 0 dB means the same for every recording"""
    m = re.findall(pattern, ff(["-i", path, "-map", "0:a:0", "-af", filt, "-f", "null", "-"], f"{path.name} cannot be read"))
    if not m or m[-1] == "-inf" or float(m[-1]) < -69:
        die(f"{path.name} is silent")
    return float(m[-1])


def seconds(path):
    r = subprocess.run(["ffprobe", "-v", "error", "-show_entries", "format=duration", "-of", "csv=p=0", str(path)], capture_output=True, text=True)
    return float(r.stdout) if r.stdout.strip() else die(f"{path} cannot be read")


def cmd_mix(a):
    film = Film(a.folder)
    rows, length = film.list(), seconds(a.input)
    if Path(a.input).resolve() == Path(a.output).resolve():
        die("the new film needs another name than the old one")
    if any(r[0] is not None for r in rows) and film.length and abs(film.length - length) > 0.2:
        die(f"the film is {length:.2f} s long, but {film.name}_timing.txt says {film.length:.2f} s. The sounds would come at the wrong time")
    said = film.voice.is_file()
    if not rows and not said:
        ff(["-y", "-i", a.input, "-map", "0:v:0", "-c", "copy", "-movflags", "+faststart", a.output], "the film could not be written")
        print("no voice, no music, no effects: a silent film")
        return
    inputs, graph, out = ["-i", a.input], [], []
    same = "aresample=44100,aformat=sample_fmts=fltp:channel_layouts=stereo"

    def add(path, *before):
        inputs.extend([*before, "-i", path])
        return sum(1 for x in inputs if x == "-i") - 1

    if said:
        k = add(film.voice)
        ducks = any(r[0] is None for r in rows)
        graph.append(f"[{k}:a:0]{same},apad=whole_dur={length:.4f},atrim=0:{length:.4f}" + (",asplit=2[voice][key]" if ducks else "[voice]"))
        out.append("[voice]")
    for i, (t, name, vol, _, _) in enumerate(rows):
        p = film.file(name) or die(f"there is no sound file {film.sounds / name}.mp3")
        if t is None:
            gain = vol + (MUSIC_LUFS if said else MUSIC_ALONE) - measured(p, "ebur128", r"\bI:\s+(-?[\d.]+|-inf) LUFS")
            k, fade = add(p, "-stream_loop", "-1"), min(2.0, length / 4)
            graph.append(f"[{k}:a:0]{same},atrim=0:{length:.4f},asetpts=PTS-STARTPTS,volume={gain + (6 if said else 0):.2f}dB,afade=t=in:d=0.4,afade=t=out:st={length - fade:.4f}:d={fade:.4f}[m{'0' if said else ''}]")
            if said:                                        # 6 dB up in the pauses, down again while somebody speaks
                graph.append("[m0][key]sidechaincompress=threshold=0.02:ratio=4:attack=60:release=700[m]")
            out.append("[m]")
        else:
            gain = min(40.0, vol + EFFECT_PEAK - measured(p, "volumedetect", r"max_volume: (-?[\d.]+|-inf) dB"))
            k = add(p)
            graph.append(f"[{k}:a:0]{same},volume={gain:.2f}dB,adelay={round(t * 1000)}:all=1[e{i}]")
            out.append(f"[e{i}]")
    graph.append(f"{''.join(out)}amix=inputs={len(out)}:duration=longest:normalize=0,apad=whole_dur={length:.4f},alimiter=limit=0.89:level=0[a]")
    ff(["-y", *inputs, "-filter_complex", ";".join(graph), "-map", "0:v:0", "-map", "[a]", "-c:v", "copy", "-c:a", "aac", "-b:a", "192k", "-t", f"{length:.4f}", "-movflags", "+faststart", a.output], "the sound could not be mixed")
    if said and seconds(film.voice) > length + 0.05:
        print(f"WARNING: the last {seconds(film.voice) - length:.2f} s of the voice are cut off. Make a shot longer in the timing file.")
    print(f"{a.output}: {length:.2f} s, {'voice, ' if said else ''}{'music, ' if any(r[0] is None for r in rows) else ''}{sum(r[0] is not None for r in rows)} effects")


def main():
    p = argparse.ArgumentParser(prog="sound.py", description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    c = p.add_subparsers(dest="cmd", required=True)
    s = c.add_parser("check"); s.add_argument("folder"); s.set_defaults(run=cmd_check)
    s = c.add_parser("make"); s.add_argument("folder"); s.add_argument("--dry-run", action="store_true"); s.add_argument("--again", default=""); s.set_defaults(run=cmd_make)
    s = c.add_parser("mix"); s.add_argument("folder"); s.add_argument("input"); s.add_argument("output"); s.set_defaults(run=cmd_mix)
    a = p.parse_args()
    f = Path(a.folder)
    if a.cmd != "make" and (f / f"{f.resolve().name}_sound" / "layers.tsv").exists():  # ULTRA FAST PACE: many layers, another mixer with the same commands
        sys.exit(subprocess.run([sys.executable, str(Path(__file__).with_name("sound_fast.py")), *sys.argv[1:]]).returncode)
    a.run(a)


if __name__ == "__main__":
    main()
