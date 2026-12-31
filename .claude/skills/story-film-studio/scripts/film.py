#!/usr/bin/env python3
"""Helps the user's own cartoon-shorts skill to follow a voice and keep a calm pace.

  film.py find [--install]                       where is the cartoon-shorts copy?
  film.py timing PROJECT SCENE.cpp [--tail 1.8]  voice times -> shot lengths and captions for the scene
  film.py pace FILM.mp4 [--json]                 is this film calm? 0 = calm, 1 = too fast, 2 = could not check

cartoon-shorts is only called where it is installed, never copied or changed. Its licence forbids sharing it.
Python 3.9 or newer, standard library only. pace needs FFmpeg.
"""
import argparse
import json
import os
import re
import shutil
import stat
import struct
import subprocess
import sys
import tempfile
import zipfile
from pathlib import Path, PurePosixPath

SKILL = Path(__file__).resolve().parent.parent
FPS = 30
NAME = "cartoon-shorts"
MARK = "film.py timing"           # stands in every file this script writes, so it knows its own work again
MUST_HAVE = ("LICENSE.txt", "scripts/short.py", "engine/src/kit.h", "engine/src/rk/scene.h")

# the calm limits
MIN_AVERAGE, MIN_SHOT = 3.5, 2.5    # seconds
WINDOW, MAX_CUTS = 6.0, 3           # not more than 3 cuts in any 6 seconds = 1 cut every 2 seconds


class Problem(Exception):
    """Something the user can fix. Shown as plain text, without a traceback."""

    def __init__(self, text, code=1):
        super().__init__(text)
        self.code = code


def say(text=""):
    print(text, file=sys.stderr, flush=True)


# ------------------------------------------------------------------ small helpers
def tool(name):
    """Path of ffmpeg or ffprobe. The variables FFMPEG and FFPROBE win."""
    wish = os.environ.get(name.upper())
    if wish:
        hit = shutil.which(wish)
        if hit:
            return hit
        raise Problem(f"The variable {name.upper()} points to {wish}, but there is no such program.")
    hit = shutil.which(name)
    if hit:
        return hit
    main = shutil.which(os.environ.get("FFMPEG", "ffmpeg"))
    beside = Path(main).with_name(name + (".exe" if os.name == "nt" else "")) if main else None
    if beside and beside.is_file():
        return str(beside)
    how = "brew install ffmpeg" if sys.platform == "darwin" else "winget install -e --id Gyan.FFmpeg" if os.name == "nt" else "sudo apt install ffmpeg"
    raise Problem(f"{name} is missing. Install FFmpeg: {how}")


def run(words, folder=None):
    """Starts a program without a shell, so spaces and quotes in names are harmless."""
    return subprocess.run(list(map(str, words)), cwd=folder, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.PIPE)


def last_lines(raw, n=4):
    return "\n".join("  " + x for x in raw.decode("utf-8", "replace").strip().splitlines()[-n:]) or "  (no message)"


def probe(path, kind):
    """Facts about the first video ('v') or audio ('a') stream of a file, or None if it has none."""
    path = Path(path)
    if not path.is_file():
        raise Problem(f"There is no file {path}")
    fields = "stream=codec_name,duration,nb_frames,avg_frame_rate,width,height:format=duration"
    r = run([tool("ffprobe"), "-v", "error", "-select_streams", kind + ":0", "-show_entries", fields, "-of", "json", path])
    if r.returncode:
        raise Problem(f"FFmpeg cannot read {path.name}:\n{last_lines(r.stderr)}")
    data = json.loads(r.stdout.decode("utf-8", "replace") or "{}")
    streams = data.get("streams") or []
    if not streams:
        return None
    s = streams[0]
    for value in (s.get("duration"), (data.get("format") or {}).get("duration")):
        try:
            s["seconds"] = float(value)
            break
        except (TypeError, ValueError):
            s["seconds"] = 0.0
    return s


def read_text(path, what):
    try:
        return Path(path).read_text(encoding="utf-8-sig")
    except FileNotFoundError:
        raise Problem(f"{what} is missing: {path}") from None
    except UnicodeDecodeError:
        raise Problem(f"{path} is not saved as UTF-8 text. Save it again as UTF-8.") from None


def write_text(path, text):
    """Written beside the target first, so a full disk never leaves half a file."""
    part = path.with_name(path.name + ".part")
    try:
        with open(part, "w", encoding="utf-8", newline="\n") as f:
            f.write(text)
        os.replace(part, path)
    finally:
        if part.exists():
            part.unlink()


# ------------------------------------------------------------------ find
def missing_parts(folder):
    return [p for p in MUST_HAVE if not (folder / p).is_file()]


def skills_home():
    return Path.home() / ".claude" / "skills"


def places():
    """Folders where a copy may be, the best first."""
    seen, out = set(), []
    for label, p in (("your skills folder", skills_home() / NAME), ("this project's skills folder", Path.cwd() / ".claude" / "skills" / NAME),
                     ("next to this skill", SKILL.parent / NAME)):
        key = os.path.normcase(os.path.abspath(p))
        if key not in seen:
            seen.add(key)
            out.append((label, p))
    return out


def unsafe_reason(info):
    """Why an entry of a zip must not be unpacked, or None."""
    name = info.filename.replace("\\", "/")
    parts = PurePosixPath(name).parts
    if name.startswith("/") or re.match(r"^[A-Za-z]:", name):
        return "an absolute path"
    if ".." in parts:
        return "a path that climbs out of its folder"
    if "\0" in name or any(ord(c) < 32 or c == ":" for c in name):
        return "a forbidden character in a name"
    kind = stat.S_IFMT(info.external_attr >> 16)
    if kind and kind not in (stat.S_IFREG, stat.S_IFDIR):
        return "a link or a special file"
    if info.flag_bits & 1:
        return "a password"
    return None


def look_into(path):
    """Finds the skill inside a zip: (prefix of its folder, None) or (None, reason)."""
    try:
        with zipfile.ZipFile(path) as z:
            infos = z.infolist()
    except (zipfile.BadZipFile, OSError, ValueError, NotImplementedError) as e:
        return None, f"cannot be opened ({e})"
    for i in infos:
        why = unsafe_reason(i)
        if why:
            return None, f"is not safe: it holds {why} ({i.filename[:80]!r})"
    names = {i.filename.replace("\\", "/") for i in infos}
    tail = "scripts/short.py"
    bases = sorted((n[:-len(tail)] for n in names if n == tail or n.endswith("/" + tail)), key=lambda b: (PurePosixPath(b).name != NAME, len(b)))
    for base in bases:
        lacks = [p for p in MUST_HAVE if base + p not in names]
        if not lacks:
            return base, None
    if bases:
        return None, "is not a complete copy: it lacks " + ", ".join(p for p in MUST_HAVE if bases[0] + p not in names)
    return None, "does not hold the skill (no scripts/short.py inside)"


def zips():
    seen, out = set(), []
    for folder in (Path.home() / "Downloads", Path.cwd(), Path.home()):
        try:
            hits = [p for p in folder.iterdir() if p.suffix.lower() == ".zip" and p.name.lower().startswith(NAME) and p.is_file()]
        except OSError:
            continue
        for p in sorted(hits, key=lambda p: p.stat().st_mtime, reverse=True):
            key = os.path.realpath(p)
            if key not in seen:
                seen.add(key)
                out.append(p)
    return out


def install(path, base):
    """Unpacks one zip into ~/.claude/skills/cartoon-shorts. Never touches an existing folder."""
    target = skills_home() / NAME
    if os.path.lexists(target):
        raise Problem(f"{target} already exists, so nothing was unpacked. Rename or remove it yourself if you want a fresh copy.")
    target.parent.mkdir(parents=True, exist_ok=True)
    work = Path(tempfile.mkdtemp(prefix=".cartoon-shorts-", dir=target.parent))
    try:
        room, total = work.resolve(), 0
        with zipfile.ZipFile(path) as z:
            for i in z.infolist():
                name = i.filename.replace("\\", "/")
                why = unsafe_reason(i)
                if why:
                    raise Problem(f"{path} is not safe: it holds {why}. Nothing was installed.")
                if not name.startswith(base) or name.endswith("/") or i.is_dir():
                    continue
                goal = work / name[len(base):]
                if room not in goal.resolve().parents:
                    raise Problem(f"{path} is not safe: {name!r} would land outside the skill folder. Nothing was installed.")
                goal.parent.mkdir(parents=True, exist_ok=True)
                with z.open(i) as src, open(goal, "xb") as dst:
                    while True:
                        block = src.read(1 << 20)
                        if not block:
                            break
                        total += len(block)
                        if total > 600_000_000:
                            raise Problem(f"{path} unpacks to more than 600 MB. That is not this skill. Nothing was installed.")
                        dst.write(block)
        lacks = missing_parts(work)
        if lacks:
            raise Problem(f"{path} is not a complete copy: it lacks {', '.join(lacks)}. Nothing was installed.")
        os.chmod(work, 0o755)
        if os.path.lexists(target):
            raise Problem(f"{target} appeared while unpacking. Nothing was replaced.")
        os.rename(work, target)
    except (zipfile.BadZipFile, OSError, RuntimeError, NotImplementedError, EOFError) as e:
        raise Problem(f"Could not unpack {path}: {e}") from None
    finally:
        shutil.rmtree(work, ignore_errors=True)
    return target


def git_warning(folder):
    """cartoon-shorts must never reach a repository. Says so when its folder lies inside one that does not ignore it."""
    root = next((p for p in Path(folder).resolve().parents if (p / ".git").exists()), None)
    if not root or not shutil.which("git"):
        return
    r = run(["git", "-C", root, "check-ignore", "-q", Path(folder).resolve()])
    if r.returncode == 1:
        say(f"WARNING: this copy lies inside the git repository {root} and is not ignored.\n"
            f"         Its licence forbids publishing it. Add this line to {root / '.gitignore'}:  {NAME}/")


def find_copy():
    """The user's installed copy, or None. Problems with a half copy are told on the way."""
    wish = os.environ.get("CARTOON_SHORTS_DIR")
    if wish:
        p = Path(wish).expanduser()
        lacks = missing_parts(p)
        if lacks:
            raise Problem(f"CARTOON_SHORTS_DIR points to {p}, but " + (f"it lacks {', '.join(lacks)}." if p.is_dir() else "there is no such folder."))
        return p.resolve()
    for label, p in places():
        if not p.is_dir():
            continue
        lacks = missing_parts(p)
        if not lacks:
            return p.resolve()
        say(f"note: {p} ({label}) is not a complete copy, it lacks {', '.join(lacks)}")
    return None


def cmd_find(a):
    copy = find_copy()
    if copy:
        git_warning(copy)
        if a.install:
            say("Already installed, nothing to do.")
        print(copy)
        return 0
    good, found = [], zips()
    for z in found:
        base, why = look_into(z)
        if why:
            say(f"note: {z} {why}")
        else:
            good.append((z, base))
    if a.install:
        if not good:
            raise Problem((f"None of the {NAME} zips can be used, see above. Get a fresh download from its maker" if found else
                           f"Found no {NAME}*.zip in Downloads, this folder or your home folder. Put your own download there") + ", then run this again.")
        z, base = good[0]
        target = install(z, base)
        say(f"Installed from {z}\nIts licence stays with it: {target / 'LICENSE.txt'}. Your films are yours to publish; the folder must stay on your own computer.")
        git_warning(target)
        print(target)
        return 0
    if good:
        raise Problem(f"The {NAME} skill is not installed yet, but its download is here:\n  {good[0][0]}\nInstall it with: film.py find --install")
    raise Problem(f"The {NAME} skill is not on this computer. Looked in:\n" + "\n".join(f"  {p}   ({label})" for label, p in places()) +
                  f"\n  {NAME}*.zip in Downloads, this folder and your home folder\n"
                  "If you own it, put your zip in Downloads or set CARTOON_SHORTS_DIR to its folder.")


# ------------------------------------------------------------------ timing
def wav_seconds(path):
    """Length of a wav from its header. Python's own wave module refuses some kinds of wav."""
    try:
        with open(path, "rb") as f:
            head = f.read(12)
            if head[:4] != b"RIFF" or head[8:12] != b"WAVE":
                return None
            rate, size = 0, os.fstat(f.fileno()).st_size
            while True:
                h = f.read(8)
                if len(h) < 8:
                    return None
                kind, n = h[:4], struct.unpack("<I", h[4:])[0]
                if kind == b"fmt ":
                    rate = struct.unpack("<I", f.read(n + (n & 1))[8:12])[0]     # bytes a second
                elif kind == b"data":
                    return min(n, size - f.tell()) / rate if rate else None
                else:
                    f.seek(n + (n & 1), 1)
    except (OSError, struct.error):
        return None


def project_folder(text):
    p = Path(text).expanduser()
    if not p.is_dir():
        raise Problem(f"There is no project folder {p}")
    return p.resolve()


def read_phrases(project):
    path = project / "voice" / "times.json"
    try:
        data = json.loads(read_text(path, "The voice sync"))
    except json.JSONDecodeError as e:
        raise Problem(f"{path} is damaged (line {e.lineno}). Run voice.py again.") from None
    try:
        out = [(float(f[0]), float(f[1]), str(f[3])) for f in data.get("falas", [])]
    except (AttributeError, IndexError, TypeError, ValueError):
        raise Problem(f"{path} was not written by voice.py. Run it again.") from None
    if not out:
        raise Problem(f"{project.name} has no voice yet. Write its script.tsv, then run voice.py say PROJECT, or voice.py own PROJECT RECORDING")
    if any(b[0] < a[0] for a, b in zip(out, out[1:])):
        raise Problem(f"The phrases in {path} are not in order of time. Run voice.py again.")
    return out


def read_captions(project):
    path = project / "voice" / "captions.tsv"
    if not path.exists():
        say(f"note: {path} is missing, so the film gets no captions")
        return []
    out = []
    for n, line in enumerate(read_text(path, "The captions").splitlines(), 1):
        if not line.strip():
            continue
        c = line.split("\t")
        try:
            a, b, text = int(c[0]), int(c[1]), " ".join("\t".join(c[2:]).split())
        except (IndexError, ValueError):
            raise Problem(f"{path}, line {n}: expected  first frame, last frame, text  with tabs between them. Found: {line[:60]!r}") from None
        if text and b > a:
            out.append((a, b, text))
    return sorted(out)


def phrase_list(phrases):
    return "\n".join(f"  {n:>3}  {a:6.2f} s  {t}" for n, (a, _, t) in enumerate(phrases, 1))


def read_shots(project, phrases):
    path = project / "shots.tsv"
    if not path.exists():
        raise Problem(f"Write {path}: one line per shot, with tabs:  name  first phrase  last phrase  [extra hold in seconds]\n"
                      f"for example:  street<TAB>1<TAB>2\nThe phrases of this voice:\n{phrase_list(phrases)}")
    shots, names, want = [], set(), 1
    for n, line in enumerate(read_text(path, "The shot list").splitlines(), 1):
        c = line.split("#", 1)[0].split()
        if not c:
            continue
        where = f"{path}, line {n}: "
        if len(c) not in (3, 4):
            raise Problem(where + "expected  name, first phrase, last phrase, and maybe an extra hold in seconds. A name has no spaces.")
        try:
            first, last = int(c[1]), int(c[2])
            hold = float(c[3].replace(",", ".")) if len(c) == 4 else 0.0
        except ValueError:
            if not shots and not re.search(r"\d", line):
                continue                                    # a heading
            raise Problem(where + f"the phrases must be whole numbers and the hold a number. Found: {line.strip()!r}") from None
        if not re.fullmatch(r"[A-Za-z][A-Za-z0-9_]*", c[0]):
            raise Problem(where + f"the shot name {c[0]!r} may only have letters, digits and _, and starts with a letter")
        if c[0] in names:
            raise Problem(where + f"the name {c[0]} is used twice. cartoon-shorts needs a new name for every shot")
        if not 0 <= hold <= 30:
            raise Problem(where + "the extra hold must be between 0 and 30 seconds")
        if last < first:
            raise Problem(where + f"the last phrase ({last}) comes before the first ({first})")
        if last > len(phrases):
            raise Problem(where + f"there is no phrase {last}. The voice has {len(phrases)}:\n{phrase_list(phrases)}")
        if first != want:
            raise Problem(where + (f"phrase {want} is in no shot" if first > want else f"phrase {first} is already in the shot before") +
                          f". This shot must start at phrase {want}." + ("" if first > want else " To cut inside a phrase, split it into two lines in script.tsv and run voice.py again."))
        names.add(c[0])
        want = last + 1
        shots.append((c[0], first, last, hold))
    if not shots:
        raise Problem(f"{path} has no shots in it.")
    if want <= len(phrases):
        raise Problem(f"{path} stops too early. In no shot: phrase {want}" + (f" to {len(phrases)}" if want < len(phrases) else "") + f":\n{phrase_list(phrases)}")
    return shots


def cut_frames(shots, phrases, captions, total):
    """First frame of every shot, plus the end of the film. A cut falls together with the caption change next to it, so no caption blinks over a cut."""
    marks = [c[0] for c in captions]
    cuts = [0]
    for (_, _, _, hold), (_, first, _, _) in zip(shots, shots[1:]):
        f = phrases[first - 1][0] * FPS
        near = min(marks, key=lambda m: abs(m - f), default=None)
        f = near if near is not None and abs(near - f) <= 6 else round(f)
        cuts.append(int(f) + round(hold * FPS))
    cuts.append(total)
    for (name, *_), a, b in zip(shots, cuts, cuts[1:]):
        if b - a < 6:
            raise Problem(f"The shot {name} would have only {max(0, b - a) / FPS:.2f} s. Make the hold of the shot before it shorter, or join the two shots.")
    return cuts


def cpp_text(s):
    """A C++ string literal. Letters of all alphabets stay as they are (UTF-8)."""
    out = "".join("\\" + c if c in '"\\' else c for c in s if ord(c) >= 32 and ord(c) != 127)
    return '"' + out.replace("??", "?\\?") + '"'


def shots_in_scene(text):
    """Names written as {"name", seconds, function} in a scene file. A help for warnings, not a C++ reader."""
    text = re.sub(r"//[^\n]*", "", text)
    return re.findall(r'\{\s*"([A-Za-z0-9_]+)"\s*,\s*[0-9.]+\s*,\s*[A-Za-z_]', text)


def old_speeds(path):
    """Slow motion somebody wrote into the timing file survives a new run."""
    out = {}
    if path.exists():
        for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
            c = line.split("#", 1)[0].split()
            try:
                if len(c) >= 3 and float(c[2]) > 0 and float(c[2]) != 1:
                    out[c[0]] = c[2]
            except ValueError:
                pass
    return out


def cmd_timing(a):
    project, scene = project_folder(a.project), Path(a.scene).expanduser()
    if scene.suffix != ".cpp":
        scene = scene.with_name(scene.name + ".cpp")
    scene = scene.resolve()
    if not scene.parent.is_dir():
        raise Problem(f"There is no folder {scene.parent}. Start the film first:  short.py new walker {scene.stem} --to FOLDER")
    if not 0 <= a.tail <= 30:
        raise Problem("--tail must be between 0 and 30 seconds")
    phrases, captions = read_phrases(project), read_captions(project)
    shots = read_shots(project, phrases)
    voice = wav_seconds(project / "voice" / "voice.wav")
    if voice is None:
        voice = phrases[-1][1]
        say(f"note: no readable voice/voice.wav, so the voice is taken to end with its last phrase, at {voice:.2f} s")
    elif phrases[-1][0] > voice:
        raise Problem("voice/times.json and voice/voice.wav do not belong together: a phrase starts after the end of the recording. Run voice.py again.")
    total = round((voice + a.tail + shots[-1][3]) * FPS)
    cuts = cut_frames(shots, phrases, captions, total)
    captions = [(max(0, x), min(y, total), t) for x, y, t in captions if x < total]

    stem = scene.stem
    timing, header = scene.with_name(f"{stem}_timing.txt"), scene.with_name(f"{stem}_captions.h")
    known = shots_in_scene(scene.read_text(encoding="utf-8", errors="replace")) if scene.is_file() else []
    mine = [s[0] for s in shots]
    speeds = {k: v for k, v in old_speeds(timing).items() if k in mine}
    if timing.exists() and MARK not in timing.read_text(encoding="utf-8", errors="replace"):
        keep = scene.with_name(f"{stem}_timing.before.txt")
        if not keep.exists():
            shutil.copyfile(timing, keep)
            say(f"note: your timing file from before is kept as {keep.name}")

    rows = [f"# Made by {MARK} from the voice of {project.name}. Change shots.tsv there, not this file.",
            f"# {total} frames = {total / FPS:.3f} s: voice {voice:.3f} s, then a hold",
            "# shot, seconds, speed. Below each shot: when its phrases are spoken, on the shot's own clock (for faces, gestures and .talk)"]
    for (name, first, last, _), x, y in zip(shots, cuts, cuts[1:]):
        speed = speeds.get(name, "1")
        rows.append(f"{name:<18} {(y - x) / FPS:.6f}  {speed:<4}  # frame {x} to {y}")
        for start, end, text in phrases[first - 1:last]:
            rows.append(f"#    {(start - x / FPS) * float(speed):6.2f} to {(end - x / FPS) * float(speed):6.2f}  {' '.join(text.split())}")
    dropped = [n for n in dict.fromkeys(known) if n not in mine]
    fits = any(n in mine for n in known)
    if fits:
        rows += [f"{n:<18} 0               # in the scene, but not in shots.tsv" for n in dropped]
    write_text(timing, "\n".join(rows) + "\n")

    var = re.sub(r"\W", "_", stem, flags=re.ASCII)
    var = ("film_" if var[0].isdigit() else "") + var + "_captions"
    lines = [f"// Made by {MARK} from the voice of {project.name}. Do not edit: run the command again.",
             f"// In {scene.name}:   #include \"{header.name}\"   and, after joinShots:   f.captions = {var};",
             "#pragma once", "#include <vector>", '#include "rk/scene.h"',
             f"inline const std::vector<rk::Word> {var} = [] {{",
             f"  auto at = [](int frame) {{ return (frame - 0.25) / {FPS}.0; }};   // a quarter of a frame early: rounding can never delay a caption",
             "  return std::vector<rk::Word>{"]
    lines += [f"      {{{cpp_text(t)}, at({x}), at({y})}}," for x, y, t in captions]
    write_text(header, "\n".join(lines + ["  };", "}();"]) + "\n")

    print(f"{'shot':<18} {'from':>7} {'seconds':>8}  first frame")
    for (name, *_), x, y in zip(shots, cuts, cuts[1:]):
        print(f"{name:<18} {x / FPS:7.2f} {(y - x) / FPS:8.2f}  {x}" + (f"   speed {speeds[name]}" if name in speeds else ""))
    print(f"film {total / FPS:.2f} s = voice {voice:.2f} s + hold {total / FPS - voice:.2f} s, {len(captions)} captions\n{timing}\n{header}")
    for w in pace_flags([c / FPS for c in cuts[1:-1]], total / FPS):
        print("too fast: " + w)
    if not scene.is_file():
        print(f"note: {scene.name} does not exist yet. cartoon-shorts needs these names in its joinShots: {', '.join(mine)}")
    else:
        if known and not fits:
            print(f"warning: {scene.name} has none of these shots. It has: {', '.join(dict.fromkeys(known))}. Use the same names in both, or cartoon-shorts stops.")
        elif known:
            lacks = [n for n in mine if n not in known]
            if lacks:
                print(f"warning: {scene.name} has no shot called {', '.join(lacks)}. cartoon-shorts stops until it does.")
            if dropped:
                print(f"note: left out of the film, because shots.tsv does not name them: {', '.join(dropped)}")
        if header.name not in scene.read_text(encoding="utf-8", errors="replace"):
            print(f'Add to {scene.name}:   #include "{header.name}"   and, after joinShots:   f.captions = {var};')
    return 0


# ------------------------------------------------------------------ pace
def pace_flags(cuts, length):
    """The calm limits. cuts and length in seconds."""
    if not cuts:
        return []
    edges = [0.0, *cuts, length]
    shots = [b - a for a, b in zip(edges, edges[1:])]
    out, average = [], length / len(shots)
    if average < MIN_AVERAGE:
        out.append(f"shots last {average:.1f} s on average, calm is {MIN_AVERAGE:.1f} s or more")
    short = [(a, d) for a, d in zip(edges, shots) if d < MIN_SHOT - 1e-6]
    if short:
        out.append(f"{len(short)} shot{'s are' if len(short) > 1 else ' is'} shorter than {MIN_SHOT} s: " + ", ".join(f"{d:.1f} s at {a:.1f}" for a, d in short[:8]) + (" ..." if len(short) > 8 else ""))
    crowd = [k for k in range(len(cuts) - MAX_CUTS) if cuts[k + MAX_CUTS] - cuts[k] < WINDOW - 1e-6]
    if crowd:
        k = crowd[0]
        n = sum(1 for c in cuts if cuts[k] <= c < cuts[k] + WINDOW)
        out.append(f"{n} cuts within {WINDOW:.0f} s from {cuts[k]:.1f} s on, calm is {MAX_CUTS} at most")
    return out


TW, TH = 36, 64                     # a tiny grey copy of every frame, to tell a flash or a fast pan from a cut


def measure(film):
    """One pass of FFmpeg: for every frame its time, FFmpeg's scene score (0..1), the change of brightness, and a tiny copy."""
    with tempfile.TemporaryDirectory() as tmp:
        chain = ("scale=w='min(360,iw)':h=-2:flags=area,format=rgb24,select='gte(scene,0)',format=yuv420p,signalstats,"
                 f"metadata=mode=print:file=frames.txt,scale={TW}:{TH}:flags=area,format=gray")
        r = run([tool("ffmpeg"), "-hide_banner", "-nostdin", "-v", "error", "-i", film, "-map", "0:v:0", "-an", "-vf", chain, "-fps_mode", "passthrough", "-f", "rawvideo", "-"], tmp)
        if r.returncode and b"fps_mode" in r.stderr:         # FFmpeg before 5.1
            r = run([tool("ffmpeg"), "-hide_banner", "-nostdin", "-v", "error", "-i", film, "-map", "0:v:0", "-an", "-vf", chain, "-vsync", "0", "-f", "rawvideo", "-"], tmp)
        notes = Path(tmp) / "frames.txt"
        if r.returncode or not notes.exists():
            raise Problem(f"FFmpeg could not read {Path(film).name}:\n{last_lines(r.stderr)}", 2)
        frames = []
        for line in notes.read_text(encoding="utf-8", errors="replace").splitlines():
            if line.startswith("frame:"):
                m = re.search(r"pts_time:\s*(-?[0-9.]+)", line)
                frames.append([float(m.group(1)) if m else 0.0, 0.0, 0.0])
            elif frames and line.startswith("lavfi.scene_score="):
                frames[-1][1] = float(line.split("=", 1)[1])
            elif frames and line.startswith("lavfi.signalstats.YDIF="):
                frames[-1][2] = float(line.split("=", 1)[1])
    size = TW * TH
    tiny = [r.stdout[k * size:(k + 1) * size] for k in range(min(len(frames), len(r.stdout) // size))]
    return frames[:len(tiny)], tiny


def differs(a, b):
    """Mean difference of two tiny pictures, 0..255."""
    return sum(abs(x - y) for x, y in zip(a, b)) / len(a)


def find_cuts(frames, tiny, threshold):
    """Frames where a new picture starts. FFmpeg's score proposes, three questions decide: is the jump far above the movement around it,
    does the old picture come back at once (a flash), and is it the same change as the one just found?"""
    score = [f[1] for f in frames]
    jump = [0.0] + [differs(a, b) for a, b in zip(tiny, tiny[1:])]

    def usual(row, k):
        around = sorted(row[max(1, k - 8):k] + row[k + 1:k + 9])
        return around[len(around) * 3 // 4] if around else 0.0

    cuts = []
    for k in range(1, len(frames)):
        clear = score[k] >= threshold and jump[k] > 2 * usual(jump, k)
        small = score[k] >= threshold / 3 and jump[k] > 5 * usual(jump, k) + 2
        if not (clear or small):
            continue
        after = tiny[min(len(tiny) - 1, k + 4)]
        if min((differs(tiny[j], after) for j in range(max(0, k - 10), k - 1)), default=255.0) < 0.35 * jump[k]:
            continue                                        # what was there a moment ago is back
        if cuts and frames[k][0] - frames[cuts[-1]][0] < 0.2:
            if jump[k] > jump[cuts[-1]]:
                cuts[-1] = k                                # one change spread over some frames
            continue
        cuts.append(k)
    return cuts


def longest_still(frames, limit=0.12):
    """(start, seconds) of the longest run in which the brightness hardly changes from frame to frame."""
    best, start = (0.0, 0.0), 0
    for k in range(1, len(frames) + 1):
        if k == len(frames) or frames[k][2] >= limit:
            d = frames[k - 1][0] - frames[start][0]
            if d > best[1]:
                best = (frames[start][0], d)
            start = k
    return best


def cmd_pace(a):
    if not 0.05 <= a.threshold <= 1:
        raise Problem("--threshold must be between 0.05 and 1", 2)
    film = Path(a.film).expanduser().resolve()
    try:
        video = probe(film, "v")
        if not video:
            raise Problem(f"{film.name} has no picture in it.")
        frames, tiny = measure(film)
    except Problem as p:
        raise Problem(str(p), 2) from None
    if len(frames) < 2:
        raise Problem(f"{film.name} has fewer than two frames.", 2)
    t0 = frames[0][0]
    length = max(video["seconds"], frames[-1][0] - t0)
    cuts = [frames[k][0] - t0 for k in find_cuts(frames, tiny, a.threshold)]
    flags = pace_flags(cuts, length)
    edges = [0.0, *cuts, length]
    shots = [y - x for x, y in zip(edges, edges[1:])]
    still_at, still = longest_still(frames)
    note = ""
    if not cuts and length > 12:
        note = "No hard cut found. Either the film is one take, or it changes scenes with dissolves or wipes, which this check cannot see: look at a contact sheet."
    if a.json:
        print(json.dumps({"film": str(film), "seconds": round(length, 2), "shots": len(shots), "average_shot": round(length / len(shots), 2),
                          "shortest_shot": round(min(shots), 2), "cuts": [round(c, 2) for c in cuts], "longest_still": round(still, 1), "still_from": round(still_at - t0, 1),
                          "calm": not flags, "flags": flags, "note": note}, indent=1, ensure_ascii=False))
        return 1 if flags else 0
    print(f"{film.name}: {length:.1f} s, {len(shots)} shot{'s' if len(shots) > 1 else ''}, {length / len(shots):.1f} s on average, shortest {min(shots):.1f} s")
    if cuts:
        print("cuts at " + ", ".join(f"{c:.1f}" for c in cuts[:40]) + (" ..." if len(cuts) > 40 else ""))
    print(f"longest still stretch: {still:.1f} s" + (f" from {still_at - t0:.1f} s" if still >= 0.1 else "") + (". Over 2 s looks frozen: let the camera creep" if still > 2 else ""))
    if note:
        print("note: " + note)
    for f in flags:
        print("  - " + f)
    print("TOO FAST" if flags else "calm" + (" as far as cuts can tell" if note else ""))
    return 1 if flags else 0


# ------------------------------------------------------------------ command line
def main():
    for s in (sys.stdout, sys.stderr):
        if hasattr(s, "reconfigure"):
            s.reconfigure(encoding="utf-8", errors="replace")
    p = argparse.ArgumentParser(prog="film.py", description="Voice times, calm pace and setup for your own cartoon-shorts skill.")
    sub = p.add_subparsers(metavar="command")
    p.set_defaults(fn=None)
    q = sub.add_parser("find", help="print the folder of your cartoon-shorts copy")
    q.add_argument("--install", action="store_true", help="unpack your own downloaded zip into ~/.claude/skills")
    q.set_defaults(fn=cmd_find)
    q = sub.add_parser("timing", help="write shot lengths and captions from the voice times")
    q.add_argument("project", help="folder with voice/ and shots.tsv")
    q.add_argument("scene", help="scene file, for example my_film.cpp")
    q.add_argument("--tail", type=float, default=1.8, help="seconds the last shot stays after the voice (1.8)")
    q.set_defaults(fn=cmd_timing)
    q = sub.add_parser("pace", help="check whether a finished film is calm")
    q.add_argument("film")
    q.add_argument("--json", action="store_true", help="for programs")
    q.add_argument("--threshold", type=float, default=0.3, help="how big a jump is surely a cut, 0.05 to 1 (0.3)")
    q.set_defaults(fn=cmd_pace)
    a = p.parse_args()
    if a.fn is None:
        print(__doc__.strip())
        return 0
    return a.fn(a)


if __name__ == "__main__":
    try:
        sys.exit(main())
    except Problem as problem:
        say(f"\n{problem}\n")
        sys.exit(problem.code)
    except KeyboardInterrupt:
        sys.exit("\nStopped.")
    except OSError as problem:
        say(f"\nThe computer refused: {problem}\n")
        sys.exit(1)
