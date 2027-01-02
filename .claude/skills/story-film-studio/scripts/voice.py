#!/usr/bin/env python3
"""Gives a film its voice and the time of every word. Python 3.9+, standard library, FFmpeg.

  voice.py check                        does the ElevenLabs key work?
  voice.py voices [WORD]                names and ids of your ElevenLabs voices
  voice.py say PROJECT --voice ID       ElevenLabs speaks PROJECT/script.tsv
  voice.py own PROJECT RECORDING        your own recording of the script, with a pause after every line

Both write PROJECT/voice/: voice.wav, times.json, captions.tsv.  Then: film.py timing PROJECT SCENE.cpp

Options of say: --model eleven_v4 (default) | --gap 0.55 (silence between lines) | --language fil (Filipino) | --dry-run (sends nothing, costs nothing)
script.tsv: one sentence per line, or with tabs: pause before the line in seconds, who, caption, spoken text, speed of the line (1.1 is a little faster, same pitch, costs nothing).
The spoken text may hold voice directions like [curious]; they never reach the captions.
Every line is kept in PROJECT/voice/eleven, so a changed script only costs the changed lines.
The key: ELEVENLABS_API_KEY in the environment, or in a file .env in the current folder. Never in a command, a chat or a repository.
"""
import argparse, array, base64, hashlib, json, os, re, shutil, subprocess, sys, urllib.error, urllib.parse, urllib.request, wave
from pathlib import Path

RATE = 44100
API = os.environ.get("ELEVENLABS_API_URL", "https://api.elevenlabs.io").rstrip("/")


def die(text):
    sys.exit("ERROR: " + text)


def key():
    k = os.environ.get("ELEVENLABS_API_KEY", "").strip()
    env = Path(".env")
    if not k and env.is_file():
        for line in env.read_text(encoding="utf-8", errors="replace").splitlines():
            m = re.match(r"\s*(?:export\s+)?ELEVENLABS_API_KEY\s*=\s*(.*)", line)
            if m:
                k = m.group(1).strip().strip("\"'")
    if not k:
        die("no ElevenLabs key. Make one at elevenlabs.io (Settings, API keys), then put it into the environment as "
            "ELEVENLABS_API_KEY, or into a file .env in this folder: ELEVENLABS_API_KEY=your_key\n"
            "Do not paste the key into the chat.")
    return k


def call(path, body=None):
    data = json.dumps(body).encode() if body is not None else None
    req = urllib.request.Request(API + path, data=data, headers={"xi-api-key": key(), "Content-Type": "application/json"})
    try:
        with urllib.request.urlopen(req, timeout=180) as r:
            return json.load(r)
    except urllib.error.HTTPError as e:
        raw = e.read().decode("utf-8", "replace")
        try:
            d = json.loads(raw).get("detail", raw)
        except ValueError:
            d = raw
        if isinstance(d, dict):
            d = d.get("message") or d.get("status") or d
        why = {401: "the key is wrong, expired, or not allowed to do this (it needs access to Text to Speech and Voices)",
               402: "this voice or model needs a paid ElevenLabs plan. Choose another voice with: voice.py voices",
               403: "this account may not use that voice or model",
               404: "that voice does not exist. See: voice.py voices",
               422: "ElevenLabs did not accept the request. Another model may help: --model eleven_multilingual_v2",
               429: "too many requests, or no credits left"}.get(e.code, "ElevenLabs answered with an error")
        die(f"{why}\n(ElevenLabs, {e.code}: {str(d)[:300]})")
    except urllib.error.URLError as e:
        die(f"cannot reach {API}: {e.reason}. In a cloud session the address api.elevenlabs.io has to be allowed in the network settings.")


def lines_of(project, gap):
    f = project / "script.tsv"
    if not f.is_file():
        die(f"no {f}. Write the script first, one sentence per line")
    out = []
    for n, raw in enumerate(f.read_text(encoding="utf-8-sig").splitlines(), 1):
        c = raw.rstrip().split("\t")
        if not any(x.strip() for x in c):
            continue
        if len(c) > 2:
            try:
                pause = float(c[0].replace(",", ".")) if c[0].strip() else gap
            except ValueError:
                die(f"script.tsv, line {n}: the first column is the pause in seconds, not {c[0]!r}")
            who, text = c[1].strip() or "n", (c[3] if len(c) > 3 and c[3].strip() else c[2]).strip()
        else:
            pause, who, text = gap, "n", c[-1].strip()
        if text:
            caption = c[2] if len(c) > 2 and c[2].strip() else text
            try:
                tempo = float(c[4].replace(",", ".")) if len(c) > 4 and c[4].strip() else 1.0
            except ValueError:
                tempo = 0
            if not .7 <= tempo <= 1.4:
                die(f"script.tsv, line {n}: the fifth column is the speed of the line, 0.7 to 1.4, not {c[4]!r}")
            out.append((pause, who, text, " ".join(re.sub(r"\[[^\]]*\]", " ", caption).split()), tempo))
    if not out:
        die(f"{f} is empty")
    return out


def voices_of(project, given):
    v = {}
    f = project / "voices.tsv"
    if f.is_file():
        for l in f.read_text(encoding="utf-8-sig").splitlines():
            c = l.split("\t")
            if len(c) > 1 and c[1].strip():
                v[c[0].strip()] = c[1].strip()
    d = given or v.get("n") or os.environ.get("ELEVENLABS_VOICE_ID", "").strip()
    if d:
        v["n"] = d
    return v


def new_generation(model):
    return model.startswith(("eleven_v3", "eleven_v4"))


def spoken(text, model):
    """older models would read [curious] aloud"""
    return text if new_generation(model) else " ".join(re.sub(r"\[[^\]]*\]", " ", text).split())


def request(folder, text, voice, model, before, after, language=""):
    name = hashlib.sha1("\0".join((model, voice, text) + ((language,) if language else ())).encode()).hexdigest()[:20]
    f = folder / (name + ".json")
    if f.is_file():
        try:
            return json.loads(f.read_text(encoding="utf-8")), False
        except ValueError:
            pass
    body = {"text": text, "model_id": model}
    if language:
        body["language_code"] = language
    if not new_generation(model):       # these models use the neighbours for a natural melody
        if before:
            body["previous_text"] = before
        if after:
            body["next_text"] = after
    a = call(f"/v1/text-to-speech/{urllib.parse.quote(voice, safe='')}/with-timestamps?output_format=mp3_44100_128", body)
    if not a.get("audio_base64"):
        die("ElevenLabs sent no sound for: " + text)
    folder.mkdir(parents=True, exist_ok=True)
    f.write_text(json.dumps({"text": text, "audio_base64": a["audio_base64"], "alignment": a.get("alignment")}), encoding="utf-8")
    return a, True


def pcm(audio, tempo=1.0):
    ff = os.environ.get("FFMPEG", "ffmpeg")
    if not shutil.which(ff):
        die("FFmpeg is missing. See SKILL.md, Setup")
    p = subprocess.run([ff, "-v", "error", "-i", "pipe:0", "-af", f"atempo={tempo}", "-ac", "1", "-ar", str(RATE), "-f", "s16le", "pipe:1"], input=audio, capture_output=True)
    if p.returncode or not p.stdout:
        die("FFmpeg could not read the sound: " + p.stderr.decode("utf-8", "replace")[:200])
    s = array.array("h")
    s.frombytes(p.stdout)
    if sys.byteorder == "big":
        s.byteswap()
    return s


def trim(s):
    """cuts the silence at both ends, so that the pauses of the script are exact. Returns the sound and how much went at the start"""
    step, quiet = RATE // 100, 180
    n = len(s) // step
    loud = [i for i in range(n) if max(map(abs, s[i * step:(i + 1) * step])) > quiet]
    if not loud:
        return s, 0.0
    a, b = max(0, loud[0] - 3) * step, min(len(s), (loud[-1] + 12) * step)
    return s[a:b], a / RATE


def tighten(s, longest):
    """ULTRA FAST PACE: pauses inside a line never last longer than this. Returns the sound and a function that moves old seconds to new ones"""
    step, quiet = RATE // 100, 260
    still = [max(map(abs, s[i:i + step])) <= quiet for i in range(0, len(s) - step + 1, step)]
    cuts, i, keep = [], 0, round(longest * 100)
    while i < len(still):
        j = i
        while j < len(still) and still[j]:
            j += 1
        if j - i > keep:
            cuts.append((i + keep // 2, i + keep // 2 + j - i - keep))
        i = max(j, i + 1)
    out, last, fade = array.array("h"), 0, RATE // 400
    for a, b in cuts:
        out.extend(s[last:a * step]); last = b * step
        for k in range(min(fade, len(out), len(s) - last)):       # no click where the ends meet
            out[-1 - k] = int(out[-1 - k] * k / fade); s[last + k] = int(s[last + k] * k / fade)
    out.extend(s[last:])
    return out, lambda t: t - sum(min(max(t * 100 - a, 0), b - a) for a, b in cuts) / 100


def level(s, target=2600, share=0.75):
    """brings a line 3/4 of the way to one loudness: speakers match, a whisper stays softer than a shout, nothing clips"""
    step = RATE // 50
    power = [sum(v * v for v in s[i:i + step]) / step for i in range(0, len(s) - step + 1, step)]
    loud = [p for p in power if p > 180 ** 2]
    if not loud:
        return s
    gain = min((target / (sum(loud) / len(loud)) ** .5) ** share, 29000 / max(map(abs, s)))
    return array.array("h", (int(v * gain) for v in s))


def words(alignment, offset):
    if not alignment:
        return None
    out, w, a, b, tag = [], "", 0.0, 0.0, False
    for c, t0, t1 in zip(alignment.get("characters", []), alignment.get("character_start_times_seconds", []), alignment.get("character_end_times_seconds", [])):
        if c == "[":
            tag = True
        if tag or c.isspace():
            if w:
                out.append((a + offset, b + offset, w))
                w = ""
            tag = tag and c != "]"
            continue
        if not w:
            a = t0
        w, b = w + c, t1
    if w:
        out.append((a + offset, b + offset, w))
    return out


SMALL = set("a an the of to in on at by for and or but so as is was it he she we i my his her its ang ng sa na mga si ni ay at".split())


def save(project, sound, phrases):
    """phrases: per line a list of (start, end, word)"""
    folder = project / "voice"
    folder.mkdir(parents=True, exist_ok=True)
    if sys.byteorder == "big":
        sound.byteswap()
    with wave.open(str(folder / "voice.wav"), "wb") as f:
        f.setnchannels(1); f.setsampwidth(2); f.setframerate(RATE); f.writeframes(sound.tobytes())
    blocks, spoken_lines = [], []
    for ws in phrases:
        spoken_lines.append([round(ws[0][0], 3), round(ws[-1][1], 3), "n", " ".join(w for _, _, w in ws)])
        now, mine = [], []
        for k, w in enumerate(ws):
            now.append(w)
            last = k + 1 == len(ws)
            small = re.sub(r"\W", "", w[2].lower()) in SMALL
            full = len(now) >= 3 or len(" ".join(x[2] for x in now)) > 12
            if last or w[2][-1] in ".,!?;:" or full or not small:
                mine.append([now[0][0], " ".join(x[2] for x in now)])
                now = []
        for k, (t, text) in enumerate(mine):       # a caption leaves when the voice stops
            blocks.append((t, mine[k + 1][0] if k + 1 < len(mine) else ws[-1][1] + .2, text))
    rows = []
    for k, (t, end, text) in enumerate(blocks):
        a, b = round(t * 30), round(end * 30)
        if k + 1 < len(blocks):
            b = min(b, round(blocks[k + 1][0] * 30))
        rows.append(f"{a}\t{max(a + 1, b)}\t{text}\n")
    (folder / "captions.tsv").write_text("".join(rows), encoding="utf-8")
    (folder / "times.json").write_text(json.dumps({"falas": spoken_lines}, ensure_ascii=False, indent=1), encoding="utf-8")
    for n, (a, b, _, t) in enumerate(spoken_lines, 1):
        print(f"  {n:>2}  {a:6.2f} to {b:6.2f} s  {t}")
    talk = sum(b - a for a, b, _, _ in spoken_lines)
    count = sum(map(len, phrases))
    print(f"voice: {folder / 'voice.wav'}, {len(sound) / RATE:.1f} s, {count / talk * 60:.0f} words a minute while speaking (calm is 130 to 165)")
    print("next: write shots.tsv (name, first line, last line), then film.py timing")


def spread(text, a, b):
    """no word times: share the time by the length of the words"""
    ws = text.split()
    size = [len(w) + 2 for w in ws]
    out, t = [], a
    for w, n in zip(ws, size):
        d = (b - a) * n / sum(size)
        out.append((t, t + d, w)); t += d
    return out


def caption_words(ws, caption):
    """the caption keeps its own spelling when the spoken text is respelled for the voice"""
    c = caption.split()
    if len(c) == len(ws):
        return [(a, b, w) for (a, b, _), w in zip(ws, c)]
    return spread(caption, ws[0][0], ws[-1][1])


def say(o):
    project = Path(o.project)
    L, V = lines_of(project, o.gap), voices_of(project, o.voice)
    texts = [spoken(t, o.model) for _, _, t, *_ in L]
    total = sum(map(len, texts))
    if o.dry_run:
        for (p, w, *_), t in zip(L, texts):
            print(f"  {p:4.2f} s  {w:<8} {t}")
        print(f"{len(L)} lines, {total} characters with {o.model}. Nothing was sent.")
        return
    for w in sorted({w for _, w, *_ in L}):
        if w not in V and "n" not in V:
            die("which voice? Give --voice ID. Your voices: voice.py voices")
    sound, P, paid = array.array("h", bytes(2 * int(.25 * RATE))), [], 0
    for i, (pause, who, _, caption, tempo) in enumerate(L):
        if i:
            sound.extend(array.array("h", bytes(2 * int(max(0.0, pause) * RATE))))
        a, fresh = request(project / "voice" / "eleven", texts[i], V.get(who, V.get("n")), o.model, texts[i - 1] if i else "", texts[i + 1] if i + 1 < len(L) else "", o.language)
        paid += len(texts[i]) if fresh else 0
        s, cut = trim(pcm(base64.b64decode(a["audio_base64"]), tempo))
        s, moved = tighten(s, o.tight) if o.tight else (s, lambda t: t)
        s = level(s)
        t0 = len(sound) / RATE
        w = [(moved(x / tempo - cut) + t0, moved(y / tempo - cut) + t0, z) for x, y, z in words(a.get("alignment"), 0) or []] or spread(re.sub(r"\[[^\]]*\]", " ", texts[i]), t0, t0 + len(s) / RATE)
        P.append([(max(0, x), max(0, y), z) for x, y, z in caption_words(w, caption)])
        sound.extend(s)
    print(f"{paid} characters sent to ElevenLabs, {total - paid} kept from before.")
    save(project, sound, P)


def own(o):
    project = Path(o.project)
    rec = Path(o.recording)
    if not rec.is_file():
        die(f"there is no file {rec}")
    L = [caption for _, _, _, caption, _ in lines_of(project, .5)]
    s = pcm(rec.read_bytes())
    step = RATE // 100
    level = [max(map(abs, s[i * step:(i + 1) * step])) for i in range(len(s) // step)]
    quiet = max(180, sorted(level)[int(len(level) * .95)] * .04)
    loud = [i for i, v in enumerate(level) if v > quiet]
    if not loud:
        die("the recording is silent")
    gaps = sorted(((b - a, a, b) for a, b in zip(loud, loud[1:]) if b - a > 20), reverse=True)[:len(L) - 1]
    if len(gaps) < len(L) - 1:
        die(f"the script has {len(L)} lines, but only {len(gaps) + 1} parts with a pause between them can be heard. Leave half a second of silence after every line, or join lines in script.tsv")
    edges = [loud[0]] + [x for _, a, b in sorted(gaps, key=lambda g: g[1]) for x in (a, b)] + [loud[-1]]
    P = [spread(t, edges[2 * k] / 100, edges[2 * k + 1] / 100 + .01) for k, t in enumerate(L)]
    save(project, s, P)
    print("note: line starts are measured; words inside a line are estimated. If a line starts in the wrong place, a pause inside a sentence was longer than the one after it.")


def check(_):
    n = len(call("/v1/voices").get("voices", []))
    print(f"ok    the key works, {n} voices")
    try:
        req = urllib.request.Request(API + "/v1/user/subscription", headers={"xi-api-key": key()})
        with urllib.request.urlopen(req, timeout=30) as r:
            s = json.load(r)
        print(f"plan  {s.get('tier', '?')}: {s.get('character_limit', 0) - s.get('character_count', 0)} of {s.get('character_limit', 0)} credits left this month")
        if s.get("tier") == "free":
            print("note  the free plan does not allow commercial use, which includes monetised videos")
    except (urllib.error.URLError, ValueError, TypeError):
        print("note  this key may not read the plan, so the credits left are unknown. That is fine")


def voices(o):
    L = [v for v in call("/v1/voices").get("voices", []) if not o.word or o.word.lower() in json.dumps(v, ensure_ascii=False).lower()]
    for v in sorted(L, key=lambda v: (v.get("category", ""), v.get("name", ""))):
        lab = v.get("labels") or {}
        print(f"{v.get('voice_id', '')}  {v.get('name', '')}  ({', '.join(str(x) for x in [v.get('category')] + list(lab.values()) if x)})")
    if not L:
        print("no voice matches")


def main():
    for s in (sys.stdout, sys.stderr):
        if hasattr(s, "reconfigure"):
            s.reconfigure(encoding="utf-8", errors="replace")
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    c = p.add_subparsers(dest="do", required=True)
    c.add_parser("check").set_defaults(run=check)
    v = c.add_parser("voices"); v.add_argument("word", nargs="?", default=""); v.set_defaults(run=voices)
    s = c.add_parser("say"); s.add_argument("project"); s.add_argument("--tight", type=float, default=0, help="longest pause inside a line in seconds: 0.14 for ULTRA FAST PACE"); s.add_argument("--voice", default=""); s.add_argument("--model", default="eleven_v4")
    s.add_argument("--gap", type=float, default=.55); s.add_argument("--language", default=""); s.add_argument("--dry-run", action="store_true"); s.set_defaults(run=say)
    s = c.add_parser("own"); s.add_argument("project"); s.add_argument("recording"); s.set_defaults(run=own)
    o = p.parse_args()
    o.run(o)


if __name__ == "__main__":
    main()
