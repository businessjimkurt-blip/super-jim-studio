"""HISTORY_script.txt -> HISTORY_voice/script.tsv and voices.tsv. Pauses, speeds, acting notes and spoken spellings live here."""
import re
from pathlib import Path
H = Path(__file__).parent; V = H / "HISTORY_voice"
VO = dict(KURT="5NA1UBiRkutOtIn4rB60", PAJOTA="pDVIsonsVeKAV7p0zoFZ", FARMER="F8nousR13TJT5FZp1kjH", TITA="yr72myZjxevCZkXZtmIm", KID="P2Ea4oOJJgdW6X89MaWL", SAILOR="nj224ltGSWG9fAG55RQp", RECRUIT="nj224ltGSWG9fAG55RQp", CROWD="F8nousR13TJT5FZp1kjH", PRESIDENT="ZaAsDgnXsF6kjGyVhJIK", LAPULAPU="nPczCjzI2devNBz1zQrb",
  GUARD="N2lVS1w4EtoT3dr4eOWO", GUARD2="SOYHLrjzK2X1ezoPC6cr", OFFICER="pNInz6obpgDQGcFmaJgB", MAGELLAN="cjVigY5qzO86Huf0OWal", SPANIARD="iP95p4xoKVk53GoZ742B", SOLDIER="TX3LPaxmHKxFdv7VOQHJ", GOVERNOR="pqHfZKP75CvOlQylNhV4", CEREZO="onwK4e9ZLuTAKqWW03F9", LIMAHONG="N2lVS1w4EtoT3dr4eOWO", BRITISH="JBFqnCBsd6RMkjVDRZzb", ADMIRAL="CwhRBWXzGAHq8TQ4Fs17", AMERICAN="bIHbv24MWmeRgasZH58o", TEACHER="XrExE9yKIg1WjnnlVkGX")
MINE = dict(MAGELLAN="[proud, Spanish accent]", SPANIARD="[pompous, Spanish accent]", LIMAHONG="[menacing pirate]", BRITISH="[very polite British gentleman]", AMERICAN="[cheerful salesman]", OFFICER="[cold, strict]", PRESIDENT="[calm, powerful]", FARMER="[proud, happy]")
TAG = {"How many more": "[tired]", "...We're going": "[worried]", "Keep the receipt": "[strict aunt]", "No.": "[calm, very firm]", "I just said": "[annoyed, Spanish accent]", "What is he": "[whispering, suspicious]", "...I kept": "[offended]", "This is OURS": "[shouting with joy]", "So... theater": "[amused, dry]", "With real": "[serious, Spanish accent]",
  "That's what an enemy": "[suspicious, Spanish accent]", "Very good": "[stubborn, Spanish accent]", "...Oh": "[small voice]", "Good morning, class": "[bright, cheerful]", "Good morning, ma'am": "[little girl, innocent]", "Sir, with": "[calm, polite]", "It's going": "[excited]", "...Did": "[suspicious]", "Beep": "[proudly]", "So... the plane": "[small voice]", "No. But": "[flatly]",
  "You look hungry": "[motherly, warm]", "...No, ma'am": "[embarrassed young man]", "Ha!": "[laughing]", "This is... yours": "[awkward]",
  "This pilot is": "[dead serious storyteller]", "On the thirtieth": "[quiet, serious]", "The Filipinos did not accept": "[serious]", "Filipinos and Americans": "[serious]", "The war left": "[quiet, serious]", "Thousands were": "[quiet, serious]", "Four days": "[warm]", "So let's count": "[calm, proud]", "Oh, and one": "[playful]", "And then he says": "[smiling]"}
SAY = [("Pajota", "Pahota"), ("Kawit", "Kahwit"), ("Rizal", "Reezal"), ("EDSA", "Edsa"), ("Limahong", "Leemahong"), ("Baler", "Bahler"), ("OURS", "ours"), ("José", "Hosay")]
# pause before the line, seconds
LONG = {"On the thirtieth": .9, "But months earlier": 1.3, "The Filipinos did not accept": .9, "And then America": .9, "Three years later, five": .8, "Thousands were": .7, "They did not bring": .7, "So let's count": 1.0, "Oh, and one": 1.5, "And then he says": .7, "...Oh": .8, "No. But": .5, "So... the plane": .7, "...No, ma'am": .6, "Carabao carts": .35, "This is... yours": .6, "You would think": .6, "...I kept": .5, "...We're": .4}
rows = []; part = False
for l in (H / "HISTORY_script.txt").read_text().split("\n")[1:]:
    if re.match(r"^\d\. ", l): part = True; continue
    m = re.match(r"^([A-Z ]+): (.*)", l)
    if not m: continue
    who, text = m.groups(); who = who.replace("GUARD TWO", "GUARD2")
    if text.startswith("...No, ma'am"): who = "RECRUIT"
    for w in (["SPANIARD", "BRITISH", "AMERICAN"] if who == "EVERYBODY" else [who]):
        tag = MINE.get(w, "") if text.startswith("This is mine") else next((v for k, v in TAG.items() if text.startswith(k)), "")
        say = text
        for a, b in SAY: say = say.replace(a, b)
        gap = next((v for k, v in LONG.items() if text.startswith(k)), .22 if w == "KURT" else .18)
        if part: gap = max(gap, .9)
        if who == "EVERYBODY": gap = .08
        rows.append("\t".join([f"{gap if rows else .1:.2f}", w, text, (tag + " " + say).strip(), "1.05" if w == "KURT" else "1.0"])); part = False
V.mkdir(exist_ok=True); (V / "script.tsv").write_text("\n".join(rows) + "\n")
used = {r.split("\t")[1] for r in rows}; (V / "voices.tsv").write_text("".join(f"{k}\t{v}\n" for k, v in VO.items() if k in used)); assert used <= set(VO), used - set(VO)
print(len(rows), "lines,", sum(len(r.split("\t")[3]) for r in rows), "characters")
