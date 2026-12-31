"""python3 test_voice.py: captions keep their spelling when the spoken text is respelled."""
import tempfile
from pathlib import Path
import voice

with tempfile.TemporaryDirectory() as d:
    Path(d, "script.tsv").write_text("0.5\tt\t'Tay, mali.\t[softly] Táy, malí.\t1.2\nplain line\n", encoding="utf-8")
    L = voice.lines_of(Path(d), .55)
assert L == [(.5, "t", "[softly] Táy, malí.", "'Tay, mali.", 1.2), (.55, "n", "plain line", "plain line", 1.0)]
assert voice.caption_words([(0, 1, "Táy,"), (1, 2, "malí.")], "'Tay, mali.") == [(0, 1, "'Tay,"), (1, 2, "mali.")]
assert [w for _, _, w in voice.caption_words([(0, 2, "seventy")], "72 years")] == ["72", "years"]
loud, soft = (voice.array.array("h", [v, -v] * 22050) for v in (12000, 600))
assert 1 < max(voice.level(loud)) / max(voice.level(soft)) < 3 and voice.level(voice.array.array("h", [0] * 5000)) == voice.array.array("h", [0] * 5000)
print("ok")
