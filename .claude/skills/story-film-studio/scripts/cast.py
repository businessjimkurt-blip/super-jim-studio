#!/usr/bin/env python3
"""Draws the people of a film on one page before anything is filmed. Free, takes seconds.
  cast.py front paolo jun rey          whole figures            cast.py shadow paolo jun rey    the outline test
  cast.py turn paolo                   turned left and right    cast.py faces paolo             six feelings, tears included
  cast.py crowd 7 12 [man lola ...]    12 strangers of seed 7   cast.py parts hair              one kind of part:
       heads eyes hair tints skins extras bodies cuts fabrics tempers
  cast.py check                        480 strangers: does anybody look like somebody else?
Own people of a film: put mix("name", {...}) into a header and give it with --with people.h. Output: --out FILE (default out/cast.png), --big 2 for a sharp picture."""
import argparse, os, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
import short

a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
a.add_argument("what", choices="front turn faces shadow crowd parts check".split()); a.add_argument("names", nargs="*")
a.add_argument("--out", default="out/cast.png"); a.add_argument("--big", type=float, default=1); a.add_argument("--with", dest="own"); a = a.parse_args()
cxx = short.compiler() or short.stop("No C++ compiler found.")
shelf = short.ENGINE / "build"
shelf = shelf if short.writable(shelf) else Path.home() / ".cache" / "story-film-studio"
shelf = shelf / "sheet"; shelf.mkdir(parents=True, exist_ok=True)
src = Path(__file__).with_name("cast_sheet.cpp")
if a.own:
    text = src.read_text(encoding="utf-8").replace('#include "world/studio.h"\n', f'#include "world/studio.h"\n#include "{Path(a.own).resolve()}"\n', 1); src = shelf / "cast_sheet_own.cpp"
    if not src.exists() or src.read_text(encoding="utf-8") != text: src.write_text(text, encoding="utf-8")
code = [p for k in ("rk", "kit") for p in sorted((short.ENGINE / "src" / k).glob("*.cpp")) if p.name != "main.cpp"]
objects, _ = short.compile_all(code, shelf, cxx); mine, _ = short.compile_all([src], shelf, cxx); tool = shelf / src.stem
if not tool.exists() or any(o.stat().st_mtime > tool.stat().st_mtime for o in [*objects, *mine]):
    r = short.run([cxx, *objects, *mine, *short.LIBS, "-o", tool], capture_output=True, text=True)
    if r.returncode: short.stop(r.stderr[:2000])
out = Path(a.out).resolve(); out.parent.mkdir(parents=True, exist_ok=True); n = a.names; b = a.big
size = lambda cols, w, h, s: [str(cols), str(int(w * b)), str(int(h * b)), str(s * b)]
grid = {"front": (10, 190, 430, .52), "shadow": (10, 190, 430, .52), "turn": (9, 200, 270, .68), "faces": (6, 240, 280, .72)}
part = {"bodies": (9, 180, 380, .48), "cuts": (9, 180, 400, .5), "fabrics": (6, 200, 400, .5), "tempers": (10, 180, 235, .6), "extras": (8, 180, 235, .6), "hair": (7, 200, 250, .62)}
if a.what == "check": args = ["check"]
elif a.what == "parts": args = ["parts", n[0], *size(*part.get(n[0], (7, 180, 235, .6)))]
elif a.what == "crowd": args = ["crowd", n[0], n[1], *size(*grid["front"]), " ".join(n[2:])]
else: c, w, h, s = grid[a.what]; k = {"turn": 3, "faces": 6}.get(a.what, 1); args = [a.what, *size(min(c, len(n) * k), w, h, s), *n]
r = short.run([tool, out, *args], cwd=short.ENGINE, env={**os.environ, "BIG": str(b)}, capture_output=True, text=True)
if r.returncode: short.stop((r.stderr or r.stdout)[-1500:])
print(r.stdout.strip() or out)
