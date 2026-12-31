#!/usr/bin/env python3
"""Puts a finished film on the owner's TikTok, Instagram, Facebook and YouTube, one film a day, each app at its best hour. Python 3.9+, FFmpeg.

  post.py check  FILM_FOLDER             are title, description and hashtags ready? The last line is post=yes or post=no
  post.py post   FILM_FOLDER FILM.mp4    checks the film, sets its loudness, plans it for the next free day
                 --when 2027-01-05           that day, each app at its hour
                 --when "2027-01-05 19:00"   from that time on, half an hour between the apps
                 --try   only show what would happen          --anyway   also with a fault in the film
                 --from-render   a switch that is OFF is no error
  post.py show                           the switch, what is planned, what is out, what failed
  post.py cancel NAME                    takes a planned film out of the calendar (cancel --all: every planned film)
  post.py accounts                       which accounts are connected?
  post.py best                           at which hours the owner's own videos got the most views
  post.py switch on|off                  turns posting on or off in posting.json. On only with a key and a connected account

FILM_FOLDER is films/NAME. The words are in films/NAME/NAME_post.json: title, description, hashtags (language and when: optional).
The calendar is posting.json in the main folder. The key of Zernio is the environment variable ZERNIO_API_KEY.
One film is posted once: a new render replaces what is still planned and leaves alone what is already out.
"""
import argparse, json, os, re, statistics, subprocess, sys, tempfile, time, urllib.error, urllib.parse, urllib.request, uuid
from datetime import datetime, timedelta, timezone
from pathlib import Path
from zoneinfo import ZoneInfo

sys.path.insert(0, str(Path(__file__).resolve().parent))
import qc

BASE = os.environ.get("ZERNIO_URL", "https://zernio.com/api").rstrip("/")
NAMES = {"tiktok": "TikTok", "instagram": "Instagram", "facebook": "Facebook", "youtube": "YouTube"}
DAYS = ["mon", "tue", "wed", "thu", "fri", "sat", "sun"]
STATUS = {"scheduled": "planned", "publishing": "going out now", "published": "posted", "partial": "partly posted", "failed": "FAILED", "pending_approval": "waits for a yes"}
OUT = ("published", "publishing", "partial")     # never sent a second time
LOUD = -15.0                                     # LUFS, see reference/style.md
REEL = 90                                        # seconds: Facebook takes longer films as an ordinary video
STEP = 30                                        # minutes between the apps when the owner names a time himself
READY = 20                                       # minutes a time must lie ahead: checking and uploading a film takes a while
KEPT = 6                                         # days: Zernio does not say how long it keeps a film that waits
said = []


def tell(text=""):
    print(text, flush=True)
    said.append(text)


def die(text):
    tell(f"STOPPED: {text}")
    summary()
    sys.exit(1)


def summary():
    """The same words on the page of the GitHub run, readable on a phone."""
    f = os.environ.get("GITHUB_STEP_SUMMARY")
    if f and said:
        with open(f, "a", encoding="utf-8") as h:
            h.write("\n".join(f"- {x}" for x in said if x) + "\n")


# ---------------------------------------------------------------- what the owner decided
def load(path):
    try:
        return json.loads(Path(path).read_text(encoding="utf-8-sig"))
    except FileNotFoundError:
        die(f"there is no {path}")
    except ValueError as e:
        die(f"{path} is not valid JSON: {e}")


def minutes(text):
    m = re.fullmatch(r"([01]\d|2[0-3]):([0-5]\d)", str(text))
    return int(m[1]) * 60 + int(m[2]) if m else die(f"posting.json: a time looks like 19:00, not {text!r}")


def settings():
    s = load("posting.json")
    bad = [x for x in s.get("apps") or [None] if x not in NAMES]
    if bad or len(set(s["apps"])) != len(s["apps"]):
        die(f"posting.json: apps holds {', '.join(NAMES)}, each once" + (f", not {bad[0]!r}" if bad else ""))
    s["zones"] = {}
    for language, zone in (s.get("viewers") or {}).items():
        try:
            s["zones"][language] = ZoneInfo(zone)
        except Exception:
            die(f"posting.json: there is no timezone {zone!r}. For the Philippines: Asia/Manila")
    if s.get("language") not in s["zones"]:
        die("posting.json: viewers needs a timezone for the usual language of the films")
    s["home"] = ZoneInfo("Asia/Manila")          # the clock in every message to the owner
    for key in ("minutes_before_first_post", "hours_between_films"):
        if not isinstance(s.get(key), int) or s[key] < 0:
            die(f"posting.json: {key} is a whole number, 0 or more")
    s["rounds"] = {}                             # weekday -> list of {app: minute of the day}, one entry for each film of that day
    for day, hours in (s.get("week") or {}).items():
        if day not in DAYS:
            die(f"posting.json: a day is one of {', '.join(DAYS)}, not {day!r}")
        lists = {}
        for app in s["apps"]:
            if app not in hours:
                die(f"posting.json: {day} has no hour for {app}")
            lists[app] = [minutes(x) for x in (hours[app] if isinstance(hours[app], list) else [hours[app]])]
        n = len(lists[s["apps"][0]])
        if not n or any(len(x) != n for x in lists.values()):
            die(f"posting.json: on {day} every app needs the same number of hours")
        for app, x in lists.items():
            if any(b - a < s["hours_between_films"] * 60 for a, b in zip(x, x[1:])):
                die(f"posting.json: on {day} the hours of {app} lie closer together than hours_between_films ({s['hours_between_films']})")
        s["rounds"][DAYS.index(day)] = [{app: lists[app][i] for app in s["apps"]} for i in range(n)]
    if not s["rounds"]:
        die("posting.json: week is empty, so no film can ever go out")
    return s


def words(folder):
    """title, description and hashtags of a film, checked"""
    name = Path(folder).resolve().name
    f = Path(folder) / f"{name}_post.json"
    if not f.is_file():
        die(f"{f} is missing. It holds the title, the description and the hashtags")
    w = load(f)
    extra = set(w) - {"title", "description", "hashtags", "language", "when"}
    if extra:
        die(f"{f.name}: unknown entry {sorted(extra)[0]!r}")
    for key, most in (("title", 100), ("description", 1500)):
        v = w.get(key)
        if not isinstance(v, str) or not v.strip():
            die(f"{f.name}: the {key} is empty")
        if len(v) > most:
            die(f"{f.name}: the {key} has {len(v)} characters, at most {most} are possible")
        if "<" in v or ">" in v:
            die(f"{f.name}: YouTube refuses the signs < and > in the {key}")
        w[key] = v.strip()
    if "\n" in w["title"]:
        die(f"{f.name}: the title must be one line")
    tags = w.get("hashtags")
    if not isinstance(tags, list) or not 1 <= len(tags) <= 5 or not all(isinstance(t, str) and re.fullmatch(r"#\w+", t) for t in tags):
        die(f"{f.name}: one to five hashtags, each like #kuwentongpinoy")
    return name, w


def language(s, name, w):
    """The language of a film decides whose clock counts: the hours of posting.json are hours where the viewers live."""
    code = w.get("language") or s["language"]
    return code if code in s["zones"] else die(f"{name}_post.json: posting.json knows no viewers for the language {code!r}, only {', '.join(s['zones'])}")


# ---------------------------------------------------------------- Zernio
def call(method, path, query=None, body=None, again=None):
    """Returns (status, answer). again = a key that makes it safe to send the same thing twice."""
    key = os.environ.get("ZERNIO_API_KEY", "").strip()
    if not key:
        die("there is no key of Zernio. On GitHub: Settings, Secrets and variables, Actions, New repository secret, name ZERNIO_API_KEY")
    url = BASE + path + ("?" + urllib.parse.urlencode(query) if query else "")
    head = {"Authorization": f"Bearer {key}", "Accept": "application/json", "User-Agent": "super-jim-studio/1.0"}
    data = None
    if body is not None:
        data, head["Content-Type"] = json.dumps(body).encode(), "application/json"
    if again:
        head["Idempotency-Key"] = again
    tries = 4 if method in ("GET", "DELETE") or again else 1
    for n in range(1, tries + 1):
        wait = 3 * n
        try:
            with urllib.request.urlopen(urllib.request.Request(url, data, head, method=method), timeout=180) as r:
                return r.status, json.loads(r.read() or b"{}")
        except urllib.error.HTTPError as e:
            try:
                answer = json.loads(e.read() or b"{}")
            except ValueError:
                answer = {}
            busy = e.code == 429 or e.code >= 500 or answer.get("code") == "idempotency_conflict"
            if e.code == 401:
                die("Zernio does not accept the key. Make a new one there and save it again as ZERNIO_API_KEY")
            if not busy or n == tries:
                return e.code, answer
            after = e.headers.get("Retry-After", "")
            wait = min(60, int(after)) if after.isdigit() else wait
        except (urllib.error.URLError, TimeoutError, ConnectionError) as e:
            if n == tries:
                die(f"Zernio cannot be reached: {getattr(e, 'reason', e)}")
        time.sleep(wait if BASE.startswith("https") else 0)


def why(answer):
    text = answer.get("error") or answer.get("message") or answer.get("code") or "no reason given"
    return text if isinstance(text, str) else json.dumps(text)[:300]


def get(path, query=None):
    code, answer = call("GET", path, query)
    return answer if code == 200 else die(f"Zernio answered {code}: {why(answer)}")


def moment(text):
    if not text:
        return None
    t = datetime.fromisoformat(text.replace("Z", "+00:00"))
    return t if t.tzinfo else t.replace(tzinfo=timezone.utc)


def posts(since=None, **query):
    """Posts, the latest time first. Stops at `since`."""
    found, cursor = [], None
    while True:
        page = get("/v1/posts", {"limit": 100, "sortBy": "scheduled-desc", **query, **({"cursor": cursor} if cursor else {})})
        for p in page.get("posts", []):
            p["time"] = moment(p.get("scheduledFor"))
            found.append(p)
        cursor = (page.get("pagination") or {}).get("nextCursor")
        last = next((p["time"] for p in reversed(found) if p["time"]), None)
        if not cursor or (since and last and last < since):
            return [p for p in found if not since or not p["time"] or p["time"] >= since]


def connected(s):
    """app -> account, and a list of what is wrong"""
    rows = get("/v1/accounts", {"platforms": ",".join(NAMES), "excludeHidden": "true"}).get("accounts", [])
    use, wrong = {}, []
    for app in s["apps"]:
        mine = [a for a in rows if a["platform"] == app]
        wish = str((s.get("accounts") or {}).get(app, "")).lstrip("@").casefold()
        if wish:
            mine = [a for a in mine if wish in (str(a.get("username", "")).lstrip("@").casefold(), str(a.get("displayName", "")).casefold(), a["_id"])]
            if not mine:
                wrong.append(f"{NAMES[app]}: the account {wish} of posting.json is not connected")
                continue
        if len(mine) > 1:
            wrong.append(f"{NAMES[app]}: {len(mine)} accounts are connected ({', '.join(str(a.get('username')) for a in mine)}). Write the right one into posting.json under accounts")
        elif mine and (mine[0].get("isActive") is False or mine[0].get("needsReconnection")):
            wrong.append(f"{NAMES[app]}: the connection has ended. Connect it again on zernio.com")
        elif mine:
            use[app] = mine[0]
    return use, wrong


# ---------------------------------------------------------------- the calendar
# A slot says when a film goes out: "2027-01-05/0" = that day, each app at its hour (0 = first film of the day),
# "2027-01-05 19:00" = the owner's own time in the Philippines, one app after the other.
def hours_of(slot, s, zone, apps=None):
    """app -> moment"""
    if "/" in slot:
        day, n = slot.split("/")
        d = datetime.strptime(day, "%Y-%m-%d")
        rounds = s["rounds"].get(d.weekday(), [])
        if int(n) >= len(rounds):
            return None                          # the week was changed since
        return {app: d.replace(hour=m // 60, minute=m % 60, tzinfo=zone) for app, m in rounds[int(n)].items()}
    t = datetime.strptime(slot, "%Y-%m-%d %H:%M").replace(tzinfo=s["home"])
    return {app: t + timedelta(minutes=STEP * i) for i, app in enumerate(apps or s["apps"])}


def asked(text, s):
    """What the owner wrote -> slot"""
    text = " ".join(str(text).split())
    for form in ("%Y-%m-%d %H:%M", "%Y-%m-%d"):
        try:
            d = datetime.strptime(text, form)
        except ValueError:
            continue
        if "%H" in form:
            return d.strftime(form)
        return f"{d:%Y-%m-%d}/0" if d.weekday() in s["rounds"] else die(f"posting.json has no hours for a {d:%A}. Give a time too: {text} 19:00")
    die(f"a date looks like 2027-01-05 or 2027-01-05 19:00, not {text!r}")


def free_slot(s, zone, now, busy, apps):
    """The next day of posting.json with room on all these apps. busy: app -> moments already taken."""
    first, apart = now + timedelta(minutes=s["minutes_before_first_post"]), timedelta(hours=s["hours_between_films"])
    today = now.astimezone(zone).date()
    for n in range(-1, 366):
        d = today + timedelta(days=n)
        for i in range(len(s["rounds"].get(d.weekday(), []))):
            slot = f"{d}/{i}"
            t = hours_of(slot, s, zone)
            if all(t[app] >= first and not any(abs(t[app] - b) < apart for b in busy.get(app, [])) for app in apps):
                return slot
    die("there is no free day within a year")


def nice(t, zone):
    return t.astimezone(zone).strftime("%a %d %b %Y, %H:%M")


# ---------------------------------------------------------------- the film
def loudness(path, filters=""):
    r = subprocess.run(["ffmpeg", "-nostdin", "-hide_banner", "-i", str(path), "-map", "0:a:0", "-af", f"{filters}ebur128", "-f", "null", "-"], capture_output=True, text=True)
    m = re.findall(r"\bI:\s+(-?[\d.]+|-inf) LUFS", r.stderr)
    if r.returncode or not m or m[-1] == "-inf" or float(m[-1]) < -60:
        die("there is no sound in the film")
    return float(m[-1])


def finish(film, folder):
    """The film as loud as the owner wants it. The picture is copied, not rendered again."""
    now = loudness(film)
    if abs(now - LOUD) <= 1:
        return film
    gain = LOUD - now
    for _ in range(4):                           # the limiter takes a little away again
        chain = f"volume={gain:.2f}dB,alimiter=limit=0.84:level=false"
        got = loudness(film, chain + ",")
        if abs(got - LOUD) <= 0.5:
            break
        gain += LOUD - got
    out = Path(folder) / Path(film).name
    r = subprocess.run(["ffmpeg", "-v", "error", "-nostdin", "-y", "-i", str(film), "-map", "0:v:0", "-map", "0:a:0", "-c:v", "copy", "-af", chain, "-ar", "44100", "-c:a", "aac", "-b:a", "192k", "-movflags", "+faststart", str(out)], capture_output=True, text=True)
    if r.returncode:
        die(f"the loudness could not be set: {r.stderr[-300:]}")
    tell(f"Loudness set from {now:.1f} to {got:.1f} LUFS.")
    return out


def seconds(path):
    r = subprocess.run(["ffprobe", "-v", "error", "-show_entries", "format=duration", "-of", "csv=p=0", str(path)], capture_output=True, text=True)
    return float(r.stdout) if r.stdout.strip() else die(f"{path} cannot be read")


def upload(film):
    size = film.stat().st_size
    code, a = call("POST", "/v1/media/presign", body={"filename": film.name, "contentType": "video/mp4", "size": size}, again=str(uuid.uuid4()))
    if code != 200:
        die(f"Zernio does not take the film ({code}): {why(a)}")
    for n in range(3):
        try:
            with open(film, "rb") as h:
                urllib.request.urlopen(urllib.request.Request(a["uploadUrl"], h, {"Content-Type": "video/mp4", "Content-Length": str(size)}, method="PUT"), timeout=900).close()
            return a["publicUrl"]
        except (urllib.error.URLError, TimeoutError, ConnectionError) as e:
            last = f"{getattr(e, 'code', '')} {getattr(e, 'reason', e)}".strip()
            time.sleep(5 if BASE.startswith("https") else 0)
    die(f"the film could not be uploaded: {last}")


def request(app, account, s, name, w, url, length, slot, t):
    """What Zernio is asked to do for one app."""
    tags, ai = " ".join(w["hashtags"]), app in (s.get("ai_label") or [])
    body = {"title": w["title"], "content": f"{w['title']}\n\n{w['description']}\n\n{tags}", "mediaItems": [{"type": "video", "url": url}],
            "scheduledFor": t.astimezone(timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ"), "timezone": str(s["home"]),
            "externalId": name, "metadata": {"film": name, "slot": slot, "when": w.get("when") or ""}}
    entry = {"platform": app, "accountId": account["_id"]}
    if app == "youtube":                         # upright and up to 3 minutes: YouTube makes it a Short by itself
        body["content"] = f"{w['description']}\n\n{tags}"
        entry["platformSpecificData"] = {"title": w["title"], "visibility": "public"}   # the owner: do not click anything there. The text goes along as the description
    elif app == "instagram":
        entry["platformSpecificData"] = {"shareToFeed": True, "isAiGenerated": ai}
    elif app == "facebook":
        entry["platformSpecificData"] = {"isAiGenerated": ai, **({"contentType": "reel", "title": w["title"]} if length <= REEL else {})}
    else:
        body["tiktokSettings"] = {"privacyLevel": "PUBLIC_TO_EVERYONE", "allowComment": True, "allowDuet": True, "allowStitch": True, "commercialContentType": "none", "videoMadeWithAi": ai, "contentPreviewConfirmed": True, "expressConsentGiven": True}
    return {**body, "platforms": [entry]}


# ---------------------------------------------------------------- commands
def cmd_check(a):
    s = settings()
    on = s.get("on") is True
    name = Path(a.folder).resolve().name
    if not on and not (Path(a.folder) / f"{name}_post.json").is_file():
        tell(f"{name}: no title yet. The switch is OFF, so the film is only rendered.")
        print("post=no")
        return
    name, w = words(a.folder)
    zone = s["zones"][language(s, name, w)]
    if w.get("when") and min(hours_of(asked(w["when"], s), s, zone).values()) < datetime.now(timezone.utc):
        die(f"{name}_post.json: {w['when']} is over. Take out \"when\" or give a later day")
    tell(f"{name}: {w['title']!r}, {len(w['hashtags'])} hashtags." + ("" if on else " The switch is OFF. It counts how it stands when the film is finished."))
    print("post=yes")


def cmd_accounts(a):
    s = settings()
    use, wrong = connected(s)
    for app in s["apps"]:
        if app in use:
            tell(f"{NAMES[app]}: connected as {use[app].get('username') or use[app].get('displayName')}")
        elif not any(x.startswith(NAMES[app]) for x in wrong):
            tell(f"{NAMES[app]}: not connected on zernio.com, so it is left out")
    if "tiktok" in s["apps"] and not s.get("tiktok_agreed"):
        tell("TikTok: waits for the owner's yes (tiktok_agreed in posting.json)")
    for x in wrong:
        tell(x)
    return 1 if wrong else 0


def switched_on():
    """The switch as it stands on the main branch at this moment. A film takes minutes to upload, and the owner may turn it off meanwhile."""
    branch = os.environ.get("POSTING_BRANCH")
    if not branch:
        return load("posting.json").get("on") is True
    for cmd in (["git", "fetch", "-q", "--depth", "1", "origin", branch], ["git", "show", "FETCH_HEAD:posting.json"]):
        r = subprocess.run(cmd, capture_output=True, text=True)
        if r.returncode:
            die(f"the switch cannot be read, so nothing is planned: {r.stderr.strip()[-200:]}")
    try:
        return json.loads(r.stdout).get("on") is True
    except ValueError:
        die("posting.json on the main branch is not valid, so nothing is planned")


def too_late(app, p):
    """True when a planned post is out, on its way or about to go. Then it stays as it is, or the film might go out twice."""
    code, answer = call("GET", f"/v1/posts/{p['_id']}")
    if code == 404:
        return False
    if code != 200:
        die(f"Zernio answered {code}: {why(answer)}")
    now = answer.get("post") or answer
    t = moment(now.get("scheduledFor"))
    ahead = timedelta(minutes=16 if app == "youtube" else 2)     # YouTube gets its film up to 15 minutes early
    return now.get("status") in OUT or bool(now.get("status") == "scheduled" and t and t - datetime.now(timezone.utc) < ahead)


def cmd_post(a):
    s, now = settings(), datetime.now(timezone.utc)
    name = Path(a.folder).resolve().name
    if not a.dry and not switched_on():
        if a.from_render:
            tell(f"The switch is OFF: {name} is finished, but not planned. Later: turn the switch ON, then Post a film, post, {name}.")
            return 0
        die("the switch is OFF, nothing was planned. Turn it on first: Actions, Posting switch")
    name, w = words(a.folder)
    film = Path(a.film)
    if not film.is_file():
        die(f"there is no film {film}")
    zone = s["zones"][language(s, name, w)]
    use, wrong = connected(s)
    for app in s["apps"]:
        if app not in use and not any(x.startswith(NAMES[app]) for x in wrong):
            tell(f"{NAMES[app]}: not connected on zernio.com, so it is left out.")
    if "tiktok" in use and not s.get("tiktok_agreed"):
        del use["tiktok"]
        tell("TikTok is left out: it wants the owner to agree first (tiktok_agreed in posting.json).")
    if not use:
        die("no app can be used. " + (" ".join(wrong) or "Connect the accounts on zernio.com"))

    old = {}
    for p in posts(externalId=name):
        for q in p.get("platforms", []):
            old.setdefault(q["platform"], []).append(p)
    todo = []
    for app in s["apps"]:
        if app in use and any(p["status"] in OUT or (p["status"] == "scheduled" and too_late(app, p)) for p in old.get(app, [])):
            tell(f"{NAMES[app]}: {name} is already out or about to go, not sent again.")
        elif app in use:
            todo.append(app)
    if not todo:
        for x in wrong:
            tell(x)
        return 1 if wrong else 0

    # When? The owner's wish, or else the time an app already had, or else the day of this film, or else the next free day.
    soon, at, slots = now + timedelta(minutes=READY), {}, {}
    known = [p.get("metadata") or {} for q in old.values() for p in q]
    wish = a.when or (w.get("when") if w.get("when") not in [m.get("when") for m in known] else None)
    if wish:
        slot = asked(wish, s)
        t = hours_of(slot, s, zone, todo)
        if min(t[app] for app in todo) >= soon:
            at, slots = {app: t[app] for app in todo}, dict.fromkeys(todo, slot)
        elif a.when:
            die(f"{wish} is over or too close, some apps could not follow. Give a later day or time")
        else:
            tell(f"{wish} is over or too close, so the film takes the next free day.")
    if not at:
        for app in todo:
            for p in old.get(app, []):
                if p["status"] == "scheduled" and p["time"] and p["time"] >= soon:
                    at[app], slots[app] = p["time"], (p.get("metadata") or {}).get("slot") or f"{p['time'].astimezone(s['home']):%Y-%m-%d %H:%M}"
        for slot in sorted({m["slot"] for m in known if m.get("slot")}):
            for app, t in (hours_of(slot, s, zone) or {}).items():
                if app in todo and app not in at and t >= soon:
                    at[app], slots[app] = t, slot
        rest = [app for app in todo if app not in at]
        if rest:
            mine, busy = {p["_id"] for app in todo for p in old.get(app, [])}, {}
            for p in posts(since=now - timedelta(days=2), status="scheduled,publishing,published,partial,pending_approval"):
                for q in p.get("platforms", []) if p["_id"] not in mine else []:
                    t = moment(q.get("scheduledFor")) or p["time"]
                    if t:
                        busy.setdefault(q["platform"], []).append(t)
            slot = free_slot(s, zone, now, busy, rest)
            t = hours_of(slot, s, zone)
            for app in rest:
                at[app], slots[app] = t[app], slot

    with tempfile.TemporaryDirectory() as tmp:
        length = seconds(film)
        ready = Path(finish(film, tmp))
        faults, notes = qc.look(ready)
        for x in faults:
            tell(f"Fault in the film: {x}")
        if faults and not a.anyway:
            die("nothing was posted. Repair the film and render it again, or post it anyway")
        if a.dry:
            for app in todo:
                tell(f"{NAMES[app]}: would go out {nice(at[app], s['home'])}")
                print(json.dumps(request(app, use[app], s, name, w, "https://example.com/film.mp4", length, slots[app], at[app]), ensure_ascii=False, indent=1))
            return 1 if wrong else 0
        url = upload(ready)

    for app in sorted(todo, key=at.get):
        t, stuck = at[app], False
        if not switched_on():                    # asked again before every single app
            die("the switch was turned OFF meanwhile. " + ("The apps above are planned already: OFF and cancel takes them out" if app != min(todo, key=at.get) else "Nothing was planned"))
        if t - datetime.now(timezone.utc) < timedelta(minutes=2):      # Zernio would send it out at once
            wrong.append(f"{NAMES[app]}: its time went by during the upload. Run post again, then it gets a new one")
            continue
        for p in old.get(app, []):               # out of the calendar first, so that nothing can go out twice
            if p["status"] == "scheduled" and too_late(app, p):
                tell(f"{NAMES[app]}: the film planned before is going out right now and stays.")
                stuck = True
                continue
            code, answer = call("DELETE", f"/v1/posts/{p['_id']}")
            if code not in (200, 204, 404):
                wrong.append(f"{NAMES[app]}: the old plan could not be removed, so nothing new was planned: {why(answer)}")
                stuck = True
        if stuck:
            continue
        code, answer = call("POST", "/v1/posts", body=request(app, use[app], s, name, w, url, length, slots[app], t), again=str(uuid.uuid4()))
        if code in (200, 201):
            tell(f"{NAMES[app]}: planned for {nice(t, s['home'])}")
            for x in answer.get("warnings") or []:
                tell(f"{NAMES[app]}, note: {x if isinstance(x, str) else json.dumps(x, ensure_ascii=False)}")
        else:
            wrong.append(f"{NAMES[app]}: not planned ({code}): {why(answer)}")
    if max(at.values()) - now > timedelta(days=KEPT):
        tell(f"That is more than {KEPT} days ahead. To be safe run Post a film, post, {name} again a day or two before: it sends the film anew and keeps the time.")
    tell(f"Title: {w['title']}")
    for x in wrong:
        tell(x)
    return 1 if wrong else 0


def cmd_show(a):
    s, now = settings(), datetime.now(timezone.utc)
    tell("The switch is " + ("ON." if s.get("on") is True else "OFF: no new film is planned."))
    rows = [p for p in posts(since=now - timedelta(days=a.days)) if p["time"] and p["status"] in STATUS]
    if not rows:
        tell("Nothing is planned.")
    for p in sorted(rows, key=lambda p: p["time"]):
        for q in p.get("platforms", []):
            state = q.get("status") if q.get("status") in ("published", "failed") else p["status"]
            t = moment(q.get("scheduledFor")) or p["time"]
            tell(f"{nice(t, s['home'])}  {NAMES.get(q['platform'], q['platform'])}  {STATUS.get(state, state)}  {p.get('externalId') or ''}  {p.get('title') or ''}  {q.get('platformPostUrl') or q.get('errorMessage') or ''}".rstrip())
    return 0


def cmd_cancel(a):
    if bool(a.name) == a.all:
        die("give the name of one film, or --all")
    found, bad = posts(**({"status": "scheduled"} if a.all else {"externalId": a.name})), 0
    if a.all:                                    # only films of this studio, not what the owner planned himself
        found = [p for p in found if (p.get("metadata") or {}).get("film")]
        if not found:
            tell("Nothing was planned.")
    elif not found:
        die(f"there is no film {a.name} in the calendar")
    for p in found:
        app = ", ".join(NAMES.get(q["platform"], q["platform"]) for q in p.get("platforms", []))
        if p["status"] in OUT:
            tell(f"{app}: already out. Delete it in the app itself")
            continue
        code, answer = call("DELETE", f"/v1/posts/{p['_id']}")
        bad += code not in (200, 204, 404)
        tell(f"{p.get('externalId')}, {app}: " + ("taken out of the calendar" if code in (200, 204, 404) else f"could not be taken out: {why(answer)}"))
    return 1 if bad else 0


def cmd_best(a):
    """The middle number of views for each part of the day. Middle, not average: one viral film must not decide it."""
    s, now = settings(), datetime.now(timezone.utc)
    use, wrong = connected(s)
    zone, all_days = s["zones"][s["language"]], timedelta(days=a.days)
    for app in s["apps"]:
        if app not in use:
            continue
        views, cursor = {}, None
        while True:
            code, page = call("GET", "/v1/metrics/posts", {"accountId": use[app]["_id"], "fromDate": f"{now - all_days:%Y-%m-%d}", "toDate": f"{now:%Y-%m-%d}", "limit": 100, **({"cursor": cursor} if cursor else {})})
            if code != 200:
                wrong.append(f"{NAMES[app]}: no numbers ({code}): {why(page)}")
                break
            for r in page.get("data", []):
                t, m = moment(r.get("publishedAt")), r.get("metrics") or {}
                seen = m.get("views") if m.get("views") is not None else m.get("impressions")
                if t and seen is not None and now - t >= timedelta(days=7):      # younger ones are still growing
                    views.setdefault(t.astimezone(zone).hour // 3, []).append(seen)
            cursor = (page.get("pagination") or {}).get("nextCursor")
            if not cursor:
                break
        total = sum(map(len, views.values()))
        parts = sorted(((statistics.median(v), k, len(v)) for k, v in views.items() if len(v) >= 4), reverse=True)
        tell(f"{NAMES[app]}: {total} videos older than a week" + ("" if parts else ". Too few to say anything: at least 4 in the same part of the day are needed"))
        for mid, k, n in parts:
            tell(f"{NAMES[app]}: {k * 3:02d}:00 to {k * 3 + 3:02d}:00  middle {mid:,.0f} views, {n} videos")
        if 0 < total < 20:
            tell(f"{NAMES[app]}: with fewer than 20 videos this is a hint, not a result")
    for x in wrong:
        tell(x)
    return 1 if wrong else 0


def cmd_switch(a):
    on = a.to == "on"
    if on:                                       # OFF must work even with a mistake elsewhere in posting.json
        s = settings()
        use, wrong = connected(s)
        for x in wrong:
            tell(x)
        if not use:
            die("the switch stays OFF: no account is connected on zernio.com yet")
        tell("Connected: " + ", ".join(NAMES[app] for app in s["apps"] if app in use))
        left = [NAMES[app] for app in s["apps"] if app not in use]
        if left:
            tell("Left out until connected: " + ", ".join(left))
    f = Path("posting.json")
    text, n = re.subn(r'("on"\s*:\s*)(true|false)', rf"\g<1>{str(on).lower()}", f.read_text(encoding="utf-8"), count=1)
    if n != 1:
        die("the entry on was not found in posting.json")
    f.write_text(text, encoding="utf-8")


def main():
    q = argparse.ArgumentParser(prog="post.py", description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    c = q.add_subparsers(dest="cmd", required=True)
    s = c.add_parser("check"); s.add_argument("folder"); s.set_defaults(run=cmd_check)
    s = c.add_parser("post"); s.add_argument("folder"); s.add_argument("film"); s.add_argument("--when", default=""); s.add_argument("--try", dest="dry", action="store_true"); s.add_argument("--anyway", action="store_true"); s.add_argument("--from-render", action="store_true"); s.set_defaults(run=cmd_post)
    s = c.add_parser("show"); s.add_argument("--days", type=int, default=3, help="how many days back"); s.set_defaults(run=cmd_show)
    s = c.add_parser("cancel"); s.add_argument("name", nargs="?", default=""); s.add_argument("--all", action="store_true"); s.set_defaults(run=cmd_cancel)
    s = c.add_parser("accounts"); s.set_defaults(run=cmd_accounts)
    s = c.add_parser("best"); s.add_argument("--days", type=int, default=90, help="how many days back, at most 365"); s.set_defaults(run=cmd_best)
    s = c.add_parser("switch"); s.add_argument("to", choices=["on", "off"]); s.set_defaults(run=cmd_switch)
    a = q.parse_args()
    code = a.run(a)
    summary()
    sys.exit(code or 0)


if __name__ == "__main__":
    main()
