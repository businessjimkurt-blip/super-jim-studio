#!/usr/bin/env python3
"""Layered sound design for fast narrated films: voice, ambience, foley, hits, whooshes, comedy, music. Python 3.9+, numpy, FFmpeg.

  sound_fast.py check FILM_FOLDER                    is the list right, where is it empty, where does it cover the voice?
  sound_fast.py mix   FILM_FOLDER IN.mp4 OUT.mp4     everything mixed under the picture; the picture is copied, not rendered again
  sound_fast.py mix   FILM_FOLDER --audio OUT.wav    only the sound (48 kHz, 24 bit). Both together work too

FILM_FOLDER is films/NAME. The list is films/NAME/NAME_sound/layers.tsv. Sound files lie next to it or in the library sounds/ of this skill (.mp3 .wav .m4a .ogg .flac).
Columns, with tabs:  when | sound | bus | dB | options
  when     walk:0.55 = second 0.55 on the clock of the shot walk; 12.4 = second of the film
  sound    name of the file without ending, or  silence  (see gap)
  bus      ambience foley hit whoosh comedy music. The voice comes by itself from NAME_voice/voice/voice.wav
  dB       0 or empty = a sensible level for this bus, -6 = clearly quieter, 4 = louder
  options  key=value, separated by spaces:
    at=peak        the loudest moment lands on the time, not the start (whooshes, impacts, risers)
    pan=-0.5       -1 left, 0 middle, 1 right;  pan=-0.8>0.8 moves while the sound lasts
    far=0..1       distance: quieter, darker, more echo
    rev=0..1       echo;  room=field|hall|small  which one (field if not given)
    pitch=-3       semitones, lower is also slower;  lp=800  only below 800 Hz (muffled);  hp=200  only above 200 Hz
    len=2  in=0.3  out=0.5    length and fades in seconds;  loop=1  repeats up to len, or to the end of the film
    vary=1         a small change of pitch and level, so that repeated sounds differ; the same at every mix
    doppler=1      flies past: higher, closest near the middle of the sound, lower. Moves from left to right if there is no pan
    gap=1 len=0.5  only on a line silence: everything except the voice goes away from `when` on, for len seconds
    stay=1         this sound is heard during a silence too: the crickets, the one small sound that makes it funny
A line starting with # is a remark. Silence at the start of a file is skipped, so the time is where the sound can be heard.
mix also writes a report next to the result: OUT.sound.txt
"""
import argparse, math, random, re, subprocess, sys, zlib
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from sound import Film, die, ff, seconds  # the clock of the shots, the search for files

try:
    import numpy as np
except ImportError:
    die("numpy is missing. Install it with: python3 -m pip install numpy")

SR, TARGET, CEILING = 48000, -14.0, -1.0
VOICE_LUFS = -16.0
#            loudness at 0 dB, cut under the voice in dB: everything, and 1-4 kHz on top of it
BUSES = {"ambience": (-31.0, -5.0, -8.0), "foley": (-24.0, -1.5, -5.0), "hit": (-16.0, 0.0, -1.5),
         "whoosh": (-21.0, -1.0, -4.0), "comedy": (-20.0, -1.5, -5.0), "music": (-24.0, -5.0, -7.0)}
REVERB_DUCK = (-3.0, -6.0)
STEADY = ("ambience", "music")                  # measured over their whole length; the others at their loudest 0.2 s
FADES = {"ambience": (.3, .5), "music": (.005, 1.0)}
#         seconds to fade by 60 dB at 125 Hz .. 8 kHz; wait before it; single echoes (second, strength)
ROOMS = {"small": ((.45, .42, .38, .34, .28, .2, .14), .004, ((.007, .5), (.011, .4), (.017, .3))),
         "hall": ((2.8, 2.7, 2.4, 2.1, 1.7, 1.2, .7), .022, ((.031, .4), (.047, .35), (.071, .3))),
         "field": ((1.5, 1.4, 1.2, 1.0, .7, .45, .25), .045, ((.14, .9), (.23, .7), (.39, .5), (.61, .3)))}
RANGE = {"rev": (0, 1), "far": (0, 1), "pitch": (-36, 36), "lp": (40, 24000), "hp": (10, 20000), "in": (0, 600), "out": (0, 600),
         "len": (.01, 36000), "loop": (0, 1), "vary": (0, 1), "doppler": (0, 1), "gap": (0, 1), "stay": (0, 1)}
STEP = 240                                      # 5 ms, the grid of the ducking
CELL = 2400                                     # 50 ms, the grid of the checks
COVERED = 3.0                                   # dB the voice has to be above the rest in 1-4 kHz


def db(x):
    return 10 ** (x / 20)


def to_db(x, floor=1e-12):
    return 10 * np.log10(np.maximum(x, floor))


# ---------- filters, all through the FFT

def fft_size(n):
    best = 1 << max(1, n - 1).bit_length()
    for three in (1, 3, 9, 27):
        for five in (1, 5, 25):
            m = three * five
            best = min(best, m << max(0, math.ceil(math.log2(max(1, n / m)))))
    return best


def through(x, response, pad=.25):
    """x with a frequency response; response gets the frequencies in Hz"""
    n = x.shape[-1]
    size = fft_size(n + int(pad * SR))
    h = response(np.fft.rfftfreq(size, 1 / SR)).astype(np.complex64)
    out = np.empty_like(x)
    for c in range(x.shape[0]):                 # one channel after the other saves memory
        out[c] = np.fft.irfft(np.fft.rfft(x[c], size) * h, size)[:n]
    return out


def biquad(b, a):
    def response(f):
        z = np.exp(-2j * np.pi * f / SR)
        return (b[0] + b[1] * z + b[2] * z * z) / (a[0] + a[1] * z + a[2] * z * z)
    return response


def cut(kind, hz):
    """12 dB per octave, never rings before the sound"""
    w = 2 * math.pi * min(hz, SR * .49) / SR
    c, al = math.cos(w), math.sin(w) / math.sqrt(2)
    k = (1 - c) / 2 if kind == "lp" else (1 + c) / 2
    return biquad((k, 2 * k if kind == "lp" else -2 * k, k), (1 + al, -2 * c, 1 - al))


def speech(f):
    """1 from 1 to 4 kHz, soft edges down to 500 Hz and up to 8 kHz, no delay"""
    o = np.abs(np.log2(np.maximum(f, 1) / 2000)) - 1
    return np.cos(np.clip(o, 0, 1) * np.pi / 2) ** 2


K1 = biquad((1.53512485958697, -2.69169618940638, 1.19839281085285), (1, -1.69065929318241, .73248077421585))
K2 = biquad((1, -2, 1), (1, -1.99004745483398, .99007225036621))


def weighted(x):
    """power of every sample as the ear weighs it (ITU-R BS.1770)"""
    y = through(x, lambda f: K1(f) * K2(f))
    return (y * y).sum(axis=0, dtype=np.float64)


def lufs(x):
    p = np.concatenate([[0.0], np.cumsum(weighted(x))])
    n, hop = int(.4 * SR), int(.1 * SR)
    if len(p) <= n:
        return float(-.691 + to_db(p[-1] / max(1, len(p) - 1)))
    a = np.arange(0, len(p) - n, hop)
    e = (p[a + n] - p[a]) / n
    e = e[-.691 + to_db(e) > -70]
    if not len(e):
        return -120.0
    e = e[to_db(e) > to_db(e.mean()) - 10]
    return float(-.691 + to_db(e.mean()))


def loudest(x):
    """loudness of the loudest 0.2 s, for short sounds"""
    n = SR // 5
    p = np.concatenate([[0.0], np.cumsum(weighted(x))])
    a = np.arange(1 - n // 48, (len(p) - 1) // 48 + 1) * 48
    return float(-.691 + to_db((p[np.clip(a + n, 0, len(p) - 1)] - p[np.clip(a, 0, len(p) - 1)]).max() / n))


def oversampled_peak(x):
    """per sample the highest value there and at three places up to the next one: the true peak"""
    n = x.shape[1]
    size = fft_size(n + 4800)
    f = np.arange(size // 2 + 1)
    out = np.abs(x).max(axis=0)
    shifts = [np.exp(2j * np.pi * f * s / size).astype(np.complex64) for s in (.25, .5, .75)]
    for c in range(x.shape[0]):
        X = np.fft.rfft(x[c], size)
        for s in shifts:
            np.maximum(out, np.abs(np.fft.irfft(X * s, size)[:n]).astype(np.float32), out=out)
    return out


# ---------- one sound

def decode(path):
    r = subprocess.run(["ffmpeg", "-v", "error", "-nostdin", "-i", str(path), "-map", "0:a:0", "-ac", "2", "-ar", str(SR), "-f", "f32le", "pipe:1"], capture_output=True)
    if r.returncode or not r.stdout:
        die(f"{path} cannot be read: {r.stderr.decode('utf-8', 'replace')[:200]}")
    return np.frombuffer(r.stdout, "<f4").reshape(-1, 2).T.astype(np.float32)


def trimmed(x):
    """without the silence at both ends (50 dB below the peak)"""
    a = np.abs(x).max(axis=0)
    loud = np.flatnonzero(a > a.max() * db(-50)) if a.size and a.max() > 1e-5 else []
    return x[:, max(0, loud[0] - 24):loud[-1] + 480] if len(loud) else None


def read_at(x, pos, fastest):
    """the sound read at any places (samples): pitch and doppler"""
    n = x.shape[1]
    size = fft_size(n + SR // 10)
    f = np.fft.rfftfreq(size, 1 / SR)
    edge = SR / 2 / max(1.0, fastest)
    keep = np.clip((edge - f) / (edge * .06), 0, 1) if fastest > 1 else 1.0   # nothing above the limit may fold back
    i2 = pos * 2
    i = np.floor(i2).astype(np.int64)
    t = (i2 - i).astype(np.float32)
    out = np.empty((x.shape[0], len(pos)), np.float32)
    for c in range(x.shape[0]):
        up = np.fft.irfft(np.fft.rfft(x[c], size) * keep, size * 2).astype(np.float32) * 2
        a, b, d, e = (np.take(up, i + k, mode="wrap") for k in (-1, 0, 1, 2))
        out[c] = b + .5 * t * (d - a + t * (2 * a - 5 * b + 4 * d - e + t * (3 * (b - d) + e - a)))
    return np.where((pos >= 0) & (pos < n), out, 0).astype(np.float32)


def looped(x, n, join):
    """repeats with equal-power joins"""
    size = x.shape[1]
    join = min(join, size // 4)
    up = np.sin(np.linspace(0, np.pi / 2, join, dtype=np.float32))
    out, at = np.zeros((2, n + size), np.float32), 0
    while at < n:
        part = x.copy()
        if at:
            part[:, :join] *= up
        part[:, size - join:] *= up[::-1]
        out[:, at:at + size] += part
        at += size - join
    return out[:, :n]


def fade(x, a, b):
    a, b = (min(x.shape[1], int(s * SR)) for s in (a, b))
    if a:
        x[:, :a] *= np.sin(np.linspace(0, np.pi / 2, a, dtype=np.float32)) ** 2
    if b:
        x[:, x.shape[1] - b:] *= np.cos(np.linspace(0, np.pi / 2, b, dtype=np.float32)) ** 2


def panned(x, pan):
    """equal power; the further out, the narrower a stereo sound gets. pan: one number or one per sample"""
    mid, side, wide = (x[0] + x[1]) / 2, (x[0] - x[1]) / 2, 1 - np.abs(pan)
    m, s = float((mid * mid).mean()) + 1e-12, float((side * side).mean())
    even = np.minimum(2, np.sqrt((m + s) / (m + s * wide * wide)))     # what the lost width would take away in level
    mid, side = mid * even, side * even * wide
    w = (np.asarray(pan, np.float32) + 1) * (np.pi / 4)
    r = math.sqrt(2)
    return np.stack([(mid + side) * np.cos(w) * r, (mid - side) * np.sin(w) * r]).astype(np.float32)


def moment(x):
    """sample of the loudest moment: the strongest 20 ms, and the peak in it"""
    p = np.concatenate([[0.0], np.cumsum((x * x).sum(axis=0), dtype=np.float64)])
    n = min(SR // 50, x.shape[1])
    a = int(np.argmax(p[n:] - p[:-n]))
    return a + int(np.argmax((x[:, a:a + n] ** 2).sum(axis=0)))


class Row:
    def __init__(self, line, t, name, bus, vol, opt):
        self.line, self.t, self.name, self.bus, self.vol, self.opt = line, t, name, bus, vol, opt
        self.file, self.start, self.nth = None, 0, 0


def shaped(r, raw, total):
    """the finished sound of one line, and the sample of the film where it starts (can be below 0)"""
    o = r.opt
    x, far, vol, pitch = raw, o.get("far", 0.0), r.vol, o.get("pitch", 0.0)
    if o.get("vary"):
        rnd = random.Random(zlib.crc32(f"{r.name} {r.nth}".encode()))
        pitch += rnd.uniform(-.8, .8); vol += rnd.uniform(-1.5, 1.5)
    if pitch:
        v = 2 ** (pitch / 12)
        x = read_at(x, np.arange(int(x.shape[1] / v)) * v, v)
    zero, peak = round(r.t * SR), o.get("at") == "peak"
    if "len" in o or o.get("loop"):
        n = round(o["len"] * SR) if "len" in o else max(1, total - zero) + (x.shape[1] if peak else 0)
        x = looped(x, n, int((.5 if r.bus == "ambience" else .02) * SR)) if o.get("loop") and x.shape[1] < n else x[:, :n]
    if not peak:
        x = x[:, :max(1, total - zero)]
    x = x.copy()
    n, pan = x.shape[1], o.get("pan")
    if o.get("doppler"):                        # passes at 55 m/s, 16 m away
        d, s = 16.0, (np.arange(n) - n / 2) / SR * 55.0
        way = np.sqrt(s * s + d * d)
        k = np.arange(n)
        sent = np.interp(k, k + (way - way[0]) / 343 * SR, k)      # what is heard now left the plane a moment ago
        x = read_at(x, sent, 1.2)
        s, way = np.interp(sent, k, s), np.interp(sent, k, way)
        x *= ((d / way) ** .7).astype(np.float32)
        a, b = pan if isinstance(pan, tuple) else (-.8, .8) if pan is None else (pan, pan)
        side = s / way / max(1e-6, abs(s[0] / way[0]))
        pan = (a + (b - a) * (side + 1) / 2).astype(np.float32)
    elif isinstance(pan, tuple):
        pan = np.linspace(*pan, n, dtype=np.float32)
    for k in ("lp", "hp"):
        if k in o:
            x = through(x, cut(k, o[k]))
    if pan is not None:
        x = panned(x, pan)
    level = BUSES[r.bus][0]
    gain = level - (lufs(x) if r.bus in STEADY else loudest(x))
    if r.bus not in STEADY:                     # a click must not be blown up to the loudness of a bang
        gain = min(gain, level + 15 - 20 * math.log10(max(1e-9, float(np.abs(x).max()))))
    x *= db(min(gain, 60.0) + vol - 18 * far)
    if far:
        x = through(x, cut("lp", 20000 * .08 ** far))
    a, b = FADES.get(r.bus, (.0005, .01))
    fade(x, o.get("in", a), o.get("out", b))
    start = zero - (moment(x) if peak else 0)
    if start + n > total and peak:
        x = x[:, :max(1, total - start)]
        fade(x, 0, min(.01, b))
    return x, start


# ---------- the list

def rows_of(film):
    """all lines and all mistakes in words"""
    f, rows, bad, seen = film.sounds / "layers.tsv", [], [], {}
    if not f.is_file():
        die(f"there is no list {f}. Columns with tabs: when, sound, bus, dB, options")
    for n, raw in enumerate(f.read_text(encoding="utf-8-sig").splitlines(), 1):
        if not raw.strip() or raw.lstrip().startswith("#") or raw.lower().startswith("when\t"):
            continue
        c = [x.strip() for x in raw.split("\t")] + [""] * 5
        when, name, bus, vol, text = c[:5]
        here, before = f"line {n}", len(bad)
        quiet = name == "silence"
        if not re.fullmatch(r"[A-Za-z0-9_-]+", name):
            bad.append(f"{here}: the second column is the name of a sound (letters, digits, _), not {name!r}")
        if not quiet and bus not in BUSES:
            bad.append(f"{here}: " + ("the voice comes by itself and does not belong in the list" if bus == "voice" else f"there is no bus {bus!r}. There are: {', '.join(BUSES)}"))
        opt = {}
        for part in text.split():
            k, _, v = part.partition("=")
            try:
                if k == "pan":
                    p = [float(q) for q in v.split(">")]
                    if len(p) > 2 or any(not -1 <= q <= 1 for q in p):
                        raise ValueError
                    opt[k] = tuple(p) if len(p) == 2 else p[0]
                elif (k == "at" and v in ("peak", "start")) or (k == "room" and v in ROOMS):
                    opt[k] = v
                elif k in RANGE and RANGE[k][0] <= float(v) <= RANGE[k][1]:
                    opt[k] = float(v)
                else:
                    raise ValueError
            except ValueError:
                allowed = {"pan": "-1 to 1, or -0.8>0.8", "at": "peak", "room": " ".join(ROOMS)}.get(k) or (f"{RANGE[k][0]} to {RANGE[k][1]}" if k in RANGE else "")
                bad.append(f"{here}: {part!r} does not work, " + (f"{k} is {allowed}" if allowed else f"options are {' '.join(['at', 'pan', 'room', *RANGE])}"))
        if quiet and not (opt.get("gap") and "len" in opt):
            bad.append(f"{here}: silence needs gap=1 and len=seconds")
        if opt.get("gap") and not quiet:
            bad.append(f"{here}: gap=1 belongs on a line with the sound name silence")
        t, level = 0.0, 0.0
        try:
            t = film.second(when, n)
            if not math.isfinite(t):
                raise SystemExit(f"{here}: {when!r} is not a time")
        except SystemExit as e:
            bad.append(str(e).replace("ERROR: ", "").replace("sounds.tsv, ", ""))
        try:
            level = float(vol.replace(",", ".")) if vol and not (quiet and vol == "-") else 0.0
            if not -90 <= level <= 40:
                raise ValueError
        except ValueError:
            bad.append(f"{here}: {vol!r} is not a volume in dB")
        r = Row(n, t, name, bus, level, opt)
        r.nth = seen[name] = seen.get(name, 0) + 1
        if not quiet and re.fullmatch(r"[A-Za-z0-9_-]+", name):
            r.file = film.file(name)
            if not r.file:
                bad.append(f"{here}: there is no file {film.sounds / name}.mp3 (or .wav .m4a .ogg .flac)")
        r.good = len(bad) == before
        rows.append(r)
    return rows, bad


# ---------- the mix

def reverb(name):
    decay, wait, echoes = ROOMS[name]
    rng = np.random.default_rng(zlib.crc32(name.encode()))
    n = int((max(decay) * 1.1 + wait) * SR)
    size, t = fft_size(n), np.arange(n) / SR
    o = np.log2(np.maximum(np.fft.rfftfreq(size, 1 / SR), 1) / 125)
    noise = np.fft.rfft(rng.standard_normal((2, size)))
    ir = np.zeros((2, n))
    for k, rt in enumerate(decay):              # seven octaves, the high ones die first
        shape = np.clip(1 - np.abs(o - k), 0, 1) if k < 6 else np.clip(o - 5, 0, 1) * np.clip(7.2 - o, 0, 1)
        ir += np.fft.irfft(noise * shape, size)[:, :n] * 10 ** (-3 * t / rt)
    w = int(wait * SR)
    ir = np.concatenate([np.zeros((2, w)), ir[:, :n - w]], axis=1)
    ir /= math.sqrt((ir ** 2).sum() / 2)
    size = int(.012 * SR) if name == "field" else 40     # an echo from trees and hills is a short cloud, not a copy
    for s, g in echoes:
        for c in range(2):
            a = int(s * (1 + .03 * c) * SR)
            e = rng.standard_normal(size) * np.hanning(size)
            ir[c, a:a + size] += np.convolve(e, np.ones(9) / 9, "same") * (g * .5 / math.sqrt((np.convolve(e, np.ones(9) / 9, "same") ** 2).sum()))
    return (ir / math.sqrt((ir ** 2).sum() / 2)).astype(np.float32)


def convolved(x, ir):
    n = x.shape[1]
    size = fft_size(n + ir.shape[1])
    return np.stack([np.fft.irfft(np.fft.rfft(x[c], size) * np.fft.rfft(ir[c], size), size)[:n] for c in range(2)]).astype(np.float32)


def cells(p, size):
    """mean power per cell"""
    n = math.ceil(len(p) / size)
    return np.add.reduceat(p, np.arange(n) * size) / size


def speaking(voice):
    """0..1 on a 5 ms grid: down 80 ms before a word, held through the short holes, slowly back"""
    p = to_db(cells((voice * voice).mean(axis=0), STEP))
    a = np.clip((p + 42) / 10, 0, 1)
    ahead, hold = 16, 24
    wide = np.pad(a, (hold, ahead))
    a = np.lib.stride_tricks.sliding_window_view(wide, hold + ahead + 1).max(axis=1)
    out, now, back = np.empty_like(a), 0.0, math.exp(-STEP / SR / .18)
    for i, v in enumerate(a.tolist()):
        now = max(v, now * back)
        out[i] = now
    k = np.hanning(17)[1:-1]
    return np.convolve(np.pad(out, 7, "edge"), k / k.sum(), "valid")


def spread(a, n, size):
    """a grid back to samples"""
    return np.interp(np.arange(n, dtype=np.float32), np.arange(len(a)) * size + (size - 1) / 2, a).astype(np.float32)


def ducked(x, act, amounts):
    if act is None:
        return x
    whole, mid = amounts
    if mid:
        x -= through(x, speech) * (act * (1 - db(mid)))
    if whole:
        x *= 1 - act * (1 - db(whole))
    return x


class Mix:
    """voice and rest before the master, with what the checks need"""


def build(film, rows, length):
    m = Mix()
    n = m.n = round(length * SR)
    m.length, m.rows = length, rows
    m.voice, m.cut, act = None, 0.0, None
    if film.voice.is_file():
        v = decode(film.voice)
        m.cut = max(0.0, v.shape[1] / SR - length)
        v = np.pad(v[:, :n], ((0, 0), (0, max(0, n - v.shape[1]))))
        loud = lufs(v)
        if loud > -70:
            m.voice = v * np.float32(db(VOICE_LUFS - loud))
            act = spread(speaking(m.voice), n, STEP)
    m.rest, sends, raw, m.places = np.zeros((2, n), np.float32), {}, {}, []
    m.gaps, hush = [], np.ones(n, np.float32)
    for r in rows:
        if r.name == "silence":                 # gone within 20 ms, back exactly at the end, so the next hit is whole
            a, b = round(r.t * SR), min(n, round((r.t + r.opt["len"]) * SR))
            e, low = min(960, (b - a) // 2), db(-60)
            hush[a:b] *= np.interp(np.arange(b - a), [0, e, b - a - e, b - a], [1, low, low, 1]).astype(np.float32)
            m.gaps.append((a / SR, b / SR))
    for (bus, (_, *amounts)), stay in [(q, k) for q in BUSES.items() for k in (False, True)]:
        mine = [r for r in rows if r.bus == bus and r.name != "silence" and bool(r.opt.get("stay")) == stay]
        if not mine:
            continue
        buf = np.zeros((2, n), np.float32)
        for r in mine:
            if r.file not in raw:
                raw[r.file] = trimmed(decode(r.file))
                if raw[r.file] is None:
                    die(f"{r.file} is silent")
            x, r.start = shaped(r, raw[r.file], n)
            skip = max(0, -r.start)
            x = x[:, skip:]
            if not x.shape[1]:
                continue
            if skip:
                fade(x, .005, 0)
            a = r.start + skip
            buf[:, a:a + x.shape[1]] += x
            wet = min(1.0, r.opt.get("rev", 0.0) + .6 * r.opt.get("far", 0.0))
            if wet:
                send = sends.setdefault((r.opt.get("room", "field"), stay), np.zeros((2, n), np.float32))
                send[:, a:a + x.shape[1]] += x * wet
            b = through(x, speech, .05)
            p = np.pad((b * b).sum(axis=0), (a % CELL, 0))
            m.places.append((a // CELL, cells(p, CELL) * db(amounts[1] + amounts[0]) ** 2, r))
        m.rest += ducked(buf, act, amounts) * (1 if stay else hush)
    for (room, stay), send in sends.items():
        m.rest += ducked(convolved(send, reverb(room)), act, REVERB_DUCK) * (1 if stay else hush)
    m.rest, _ = limited(m.rest, oversampled_peak(m.rest), 1.0, -4.0)   # hard hits lose their tip here, not the voice in the master
    return m


def side_bass(x):
    """below 120 Hz left and right get the same"""
    side = through((x[:1] - x[1:]) / 2, lambda f: 1 / np.sqrt(1 + (135 / np.maximum(f, .01)) ** 16))[0]
    mid = (x[0] + x[1]) / 2
    return np.stack([mid + side, mid - side])


def glue(x):
    """gentle 2:1 above -14 dB, both sides together"""
    p = to_db(cells((x * x).mean(axis=0), 48))
    over = p + 14
    want = np.where(over < -3, 0, np.where(over > 3, over / 2, (over + 3) ** 2 / 24))
    out, now, up, down = np.empty_like(want), 0.0, math.exp(-1 / 15), math.exp(-1 / 160)
    for i, w in enumerate(want.tolist()):
        k = up if w > now else down
        now = w + (now - w) * k
        out[i] = now
    return x * spread(10 ** (-out / 20), x.shape[1], 48)


def limited(x, peaks, gain, ceiling):
    """look-ahead 6 ms, release 60 ms. peaks: the true peaks of x"""
    size = 48
    n = len(peaks)
    top = np.maximum.reduceat(peaks, np.arange(math.ceil(n / size)) * size) * gain
    need = np.minimum(1, db(ceiling) / np.maximum(top, 1e-9))
    now, back, soft = 0.0, math.exp(-1 / 60), np.empty_like(need, dtype=np.float64)
    for i, v in enumerate(need.tolist()):
        now = max(1 - v, now * back)
        soft[i] = 1 - now
    h = np.lib.stride_tricks.sliding_window_view(np.pad(soft, (1, 6), constant_values=1), 8).min(axis=1)
    a = np.lib.stride_tricks.sliding_window_view(np.pad(h, (5, 0), "edge"), 6).mean(axis=1)
    return x * (spread(a, n, size) * np.float32(gain)), abs(20 * math.log10(float(a.min())))


def mastered(m):
    x = m.rest if m.voice is None else m.rest + m.voice
    x = glue(side_bass(x))
    fade(x, 0, min(.03, m.length / 4))
    if float(np.abs(x).max()) < 1e-6:
        die("there is nothing to mix: no voice and no sounds")
    return x, oversampled_peak(x), lufs(x)


def finished(x, peaks, ceiling, gain, target):
    """as loud as the target after the limiter, which never takes more than 12 dB; gain is the first guess in dB"""
    old, most = None, ceiling + 12 - 20 * math.log10(max(1e-9, float(peaks.max())))
    gain = min(gain, most)
    for _ in range(8):
        y, work = limited(x, peaks, db(gain), ceiling)
        got = lufs(y)
        if abs(target - got) < .05 or (gain >= most and got < target):
            break
        slope = min(1.0, max(.2, (got - old[1]) / (gain - old[0]))) if old and gain != old[0] else 1.0   # a busy limiter eats some of it
        old = gain, got
        gain = min(most, gain + (target - got) / slope)
    return y, work, gain


def facts(m):
    """voice against the rest while somebody speaks: whole, 1-4 kHz, and per 50 ms in 1-4 kHz"""
    if m.voice is None:
        return None
    vb, rb = (cells((b * b).sum(axis=0), CELL) for b in (through(m.voice, speech), through(m.rest, speech)))
    v, r = (cells((b * b).sum(axis=0), CELL) for b in (m.voice, m.rest))
    k = np.ones(3) / 3
    vs, rs = np.convolve(vb, k, "same"), np.convolve(rb, k, "same")
    on = (v > v.max() * db(-30)) & (vs > np.percentile(vb[v > v.max() * db(-30)], 50) * db(-15))
    ratio = np.where(on, to_db(vs) - to_db(rs), 99.0)
    return float(to_db(v[on].sum()) - to_db(r[on].sum())), float(to_db(vb[on].sum()) - to_db(rb[on].sum())), ratio


def covered(m, ratio):
    """(from, to, lowest dB, who) where the words drown for 0.15 s or more"""
    out, i, low = [], 0, ratio < COVERED
    at = np.flatnonzero(low)
    for a, b in zip(at, at[1:]):                # one warning, not one per syllable
        low[a:b] |= b - a <= 6
    while i < len(low):
        j = i
        while j < len(low) and low[j]:
            j += 1
        if j - i >= 3:
            loud = []
            for a, p, r in m.places:
                s, e = max(i, a), min(j, a + len(p))
                if e > s:
                    loud.append((float(p[s - a:e - a].sum()), r))
            loud.sort(key=lambda q: -q[0])
            who = [f"{r.name} (line {r.line})" for p, r in loud[:3] if p > loud[0][0] * .2]
            out.append((i * .05, min(m.length, j * .05), float(ratio[i:j].min()), ", ".join(who) or "the echo"))
        i = max(j, i + 1)
    return out


def spans(flags):
    out = []
    for i, f in enumerate(flags):
        if f and out and out[-1][1] == i:
            out[-1][1] = i + 1
        elif f:
            out.append([i, i + 1])
    return ", ".join(f"{a} to {b} s" for a, b in out)


def warnings(m):
    out = []
    last = {}
    for r in sorted((r for r in m.rows if r.name != "silence"), key=lambda r: (r.t, r.line)):
        q = last.get(r.name)
        if q and r.t - q.t < .3 - 1e-9:
            out.append(f"the same sound twice within 0.3 s: {r.name}, {q.t:.2f} s (line {q.line}) and {r.t:.2f} s (line {r.line})")
        last[r.name] = r
        if r.start < 0:
            out.append(f"line {r.line}: {r.name} would have to start {-r.start / SR:.2f} s before the film, its beginning is cut")
    if m.cut > .05:
        out.append(f"the last {m.cut:.2f} s of the voice are cut off. Make a shot longer in the timing file")
    quiet = lambda x: to_db(cells((x * x).mean(axis=0), SR)) < -60
    rest = quiet(m.rest)
    planned = np.array([sum(max(0, min(k + 1, b) - max(k, a)) for a, b in m.gaps) > .5 for k in range(len(rest))], bool)
    nothing = rest & ~planned & (quiet(m.voice) if m.voice is not None else True)
    if nothing.any():
        out.append(f"no sound at all: {spans(nothing)}")
    only = rest & ~planned & ~nothing
    if only.any():
        out.append(f"only the voice, no other sound: {spans(only)}")
    return out


def masks(m, f):
    return [f"covers the voice {a:.2f} to {b:.2f} s, voice {lo:+.0f} dB against the rest in 1-4 kHz: {who}" for a, b, lo, who in covered(m, f[2])] if f else []


def length_of(film, video=None):
    if video:
        t = seconds(video)
        if film.length and abs(film.length - t) > .2:
            die(f"the film is {t:.2f} s long, but {film.name}_timing.txt says {film.length:.2f} s. The sounds would come at the wrong time")
    else:
        t = film.length or (seconds(film.voice) if film.voice.is_file() else 0)
        if not t:
            die(f"how long is the film? There is neither {film.name}_timing.txt nor a voice")
    film.length = film.length or t
    return t


def cmd_check(a):
    film = Film(a.folder)
    length = length_of(film)
    rows, bad = rows_of(film)
    for r in sorted(rows, key=lambda r: r.t):
        o = " ".join(f"{k}={'>'.join(f'{q:g}' for q in v) if isinstance(v, tuple) else v if isinstance(v, str) else f'{v:g}'}" for k, v in r.opt.items())
        print(f"  {r.t:7.2f} s  {r.name:<22} {r.bus:<9} {r.vol:+5.1f} dB  {o}")
    for b in bad:
        print(f"ERROR    {b}")
    m = build(film, [r for r in rows if r.good], length)
    f = facts(m)
    w = warnings(m) + masks(m, f)
    for x in w:
        print(f"WARNING  {x}")
    if m.voice is None:
        print(f"note: no voice in {film.voice}")
    else:
        print(f"voice against the rest while it speaks: {f[0]:+.1f} dB, in 1-4 kHz {f[1]:+.1f} dB (good is +6 or more)")
    print(f"{film.name}: {length:.2f} s, {len(rows)} layers, {len(bad)} errors, {len(w)} warnings" + (". Lines with errors were left out of the estimate" if bad else ""))
    sys.exit(1 if bad else 0)


def written(x, args, out):
    r = subprocess.run(["ffmpeg", "-v", "error", "-y", "-f", "f32le", "-ar", str(SR), "-ac", "2", "-i", "pipe:0", *map(str, args), str(out)], input=x.T.astype("<f4").tobytes(), capture_output=True)
    if r.returncode:
        die(f"{out} could not be written:\n{r.stderr.decode('utf-8', 'replace')[-800:]}")


def measure(path):
    """loudness and true peak of the finished file, by FFmpeg and not by this program"""
    e = ff(["-i", path, "-map", "0:a:0", "-af", "ebur128=peak=true:framelog=quiet", "-f", "null", "-"], f"{path} cannot be measured")
    i, p = re.findall(r"\bI:\s+(-?[\d.]+|-inf) LUFS", e), re.findall(r"Peak:\s+(-?[\d.]+|-inf) dBFS", e)
    return float(i[-1]), float(p[-1])


def cmd_mix(a):
    if bool(a.input) != bool(a.output) or not (a.output or a.audio):
        die("give IN.mp4 and OUT.mp4, or --audio OUT.wav, or both")
    used = [Path(p).resolve() for p in (a.input, a.output, a.audio) if p]
    if len(set(used)) < len(used):
        die("the new file needs another name than the old one")
    if a.audio and not a.audio.lower().endswith(".wav"):
        die("--audio writes a .wav file")
    film = Film(a.folder)
    length = length_of(film, a.input)
    rows, bad = rows_of(film)
    if bad:
        die("the list has mistakes:\n  " + "\n  ".join(bad))
    m = build(film, rows, length)
    f, w = facts(m), warnings(m)
    w += masks(m, f)
    x, peaks, loud = mastered(m)
    results, gain = [], TARGET - loud
    for out, video in ((a.audio, False), (a.output, True)):
        if not out:
            continue
        ceiling, target = CEILING - .1, TARGET
        for _ in range(5):                      # AAC makes peaks higher again: measure the file, and leave more room
            y, work, gain = finished(x, peaks, ceiling, gain, target)
            if video:
                written(y, ["-i", a.input, "-map", "1:v:0", "-map", "0:a:0", "-c:v", "copy", "-c:a", "aac", "-b:a", "256k", "-t", f"{length:.4f}", "-movflags", "+faststart"], out)
            else:
                written(y, ["-c:a", "pcm_s24le", "-fflags", "+bitexact", "-flags:a", "+bitexact"], out)
            i, p = measure(out)
            if p <= CEILING and (abs(i - TARGET) < .15 or work > 11.5):
                break
            ceiling -= p - CEILING + .05 if p > CEILING else 0
            target += TARGET - i
        mono = lufs(np.repeat(y.mean(axis=0, keepdims=True), 2, axis=0)) - lufs(y)
        lines = [f"{out}: {length:.2f} s, {len(rows)} layers" + ("" if m.voice is None else " and the voice"),
                 f"loudness            {i:.1f} LUFS (target {TARGET:g})", f"true peak           {p:.1f} dBTP (at most {CEILING:g})",
                 f"limiter             {work:.1f} dB at its hardest moment" + (", that is a lot: make the loudest hits quieter" if work > 9 else ""),
                 f"phone in mono       {mono:+.1f} dB against stereo" + (", too much gets lost" if mono < -3 else "")]
        if f and f[0] < 90:                     # with nothing but the voice there is nothing to compare
            lines[3:3] = [f"voice to the rest   {f[0]:+.1f} dB while it speaks, {f[1]:+.1f} dB in 1-4 kHz (good is +6 or more)"]
        if abs(i - TARGET) > .5:
            w.append(f"the loudness missed the target by {i - TARGET:+.1f} dB")
        if p > CEILING:
            w.append(f"the true peak is {p:.1f} dBTP, above {CEILING:g}")
        Path(out).with_suffix(".sound.txt").write_text("\n".join(lines + [f"WARNING  {q}" for q in w]) + "\n", encoding="utf-8")
        results.append("\n".join(lines))
    print("\n\n".join(results))
    for q in w:
        print(f"WARNING  {q}")


def main():
    p = argparse.ArgumentParser(prog="sound_fast.py", description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    c = p.add_subparsers(dest="cmd", required=True)
    s = c.add_parser("check"); s.add_argument("folder"); s.set_defaults(run=cmd_check)
    s = c.add_parser("mix"); s.add_argument("folder"); s.add_argument("input", nargs="?"); s.add_argument("output", nargs="?"); s.add_argument("--audio"); s.set_defaults(run=cmd_mix)
    a = p.parse_args()
    a.run(a)


if __name__ == "__main__":
    main()
