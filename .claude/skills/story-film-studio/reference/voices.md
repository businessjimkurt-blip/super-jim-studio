# Filipino voices and pronunciation

## Pronunciation

Always `VOICE say ... --language fil`. In `script.tsv` the third column is the caption in normal spelling, the fourth is what the voice reads. Respell only the fourth, one word for one word, so every caption keeps its exact time.

- Shortened words lose the apostrophe: `'Tay` Táy, `'to` tó, `n'yo` nyo, `'yung` yung, `'pag` pag.
- `ng` nang, `cellphone` selpon. Leave `mga` alone.
- **Few accent marks:** an accent makes the voice stretch the word. The owner found bangkóng too slow (0.44 s, plain 0.32 s). Use one only where the word could be another word and it did not get slower: buról (hill, not wake), sála (living room, not sin), burahín, tumúro. Not yet measured: upó, kilalá.
- `[slowly]` drags single words too. Make a line calm with the pause before it instead.
- A comma stretches the word before it ("Sa tuktok," was too slow): leave it out of the spoken column, keep it in the caption.
- Two words that must run together are written as one: `Heloboy?` for the caption "Hello Boy?".
- Tatay Ramon: `[warmly, soft smile]` at speed 1.0 sounds warm, `[cheerful]` at 1.18 did not.
- When the owner names a word that sounds wrong, fix it in the script and add it here.

The owner heard a first test: some words too slow. The version with fewer accents is not yet confirmed by ear.

## Characters

The owner makes these with Voice Design in ElevenLabs and saves them under the name shown. `VOICE voices NAME` finds the id: write it here. Kurt Jimson stays the male hero.

### Tatay Ramon

Gentle father or grandfather. Id: `Mcq9ebRipfzIjd0mZpoM`.

Description:

```text
Native Filipino man from Batangas, 72 years old, speaking natural Tagalog with an authentic Philippine accent. Thin, warm, slightly raspy voice with a soft tremble and audible breath. Slow, gentle pace with small pauses. Humble, playful and tender, like a father hiding his worry behind a joke. Rolled Filipino R, pure Tagalog vowels. No American accent. Close, clean studio recording.
```

Preview text:

```text
Hello, anak? Ay, pasensya ka na, mali yata ang napindot ko. Pero nandito ka na rin lang... kumain ka na ba? Huwag kang magpapagod, ha. Ayos lang ako rito.
```

### Mang Boy

Funny neighbor, driver, vendor. Id: `F8nousR13TJT5FZp1kjH`.

Description:

```text
Native Filipino man, 58 years old, a talkative neighbor from a Philippine barangay, speaking natural street Tagalog with an authentic Philippine accent. Loud, rough, gravelly voice with a nasal edge and a chuckle under the words. Quick, lively pace, big ups and downs in pitch. Friendly, nosy and comic. Rolled Filipino R. No American accent. Clean studio recording.
```

Preview text:

```text
Ha? Ako, may cellphone? Naku, wala akong ganyan, 'toy! Kung may kailangan ka sa akin, sumigaw ka lang diyan sa bakod. Maririnig ka ng buong barangay!
```

### Nanay Luz

Strict but loving mother. Id: `yr72myZjxevCZkXZtmIm`.

Description:

```text
Native Filipino woman, 48 years old, a hardworking mother from Manila, speaking natural Tagalog with an authentic Philippine accent. Medium-low, firm, slightly tired voice with warmth underneath. Brisk pace, sharp when scolding, suddenly soft at the end of a sentence. Rolled Filipino R, pure Tagalog vowels. No American accent. Clean studio recording.
```

Preview text:

```text
Anong oras na, bakit ngayon ka lang? Kanina pa malamig ang ulam mo. Hay naku, umupo ka na riyan at iinitin ko. Basta sa susunod, magsabi ka naman, anak.
```

### Lola Ising

Sweet grandmother. Id: `YFwc8MYCefVFf13pCMJt`.

Description:

```text
Native Filipino woman, 80 years old, a sweet provincial grandmother, speaking slow natural Tagalog with an authentic Philippine accent. High, thin, fragile voice with a clear quaver and soft breaths. Very slow, patient pace, as if telling a secret to a child. Loving and a little mischievous. No American accent. Close, clean studio recording.
```

Preview text:

```text
Halika rito, apo, at may ibibigay ako sa iyo. Huwag mong sasabihin sa nanay mo, ha? Itinago ko talaga ito para sa iyo. Kumain ka nang marami, ang payat mo na.
```

### Ate Mika

Daughter, sister, girlfriend. Id: `P2Ea4oOJJgdW6X89MaWL`.

Description:

```text
Native Filipino woman, 24 years old, from Quezon City, speaking modern everyday Tagalog with an authentic Philippine accent. Bright, clear, youthful voice, medium-high pitch, with a light teasing smile. Natural conversational pace, expressive, able to turn quiet and hurt. Rolled Filipino R. No American accent. Clean studio recording.
```

Preview text:

```text
Uy, Kuya, akala ko ba uuwi ka na? Tatlong Pasko mo nang sinasabi iyan, eh. Sige na nga, naiintindihan ko naman. Basta may itinabi akong pagkain para sa iyo.
```

### Boss Victor

Cold boss, landlord, villain. Id: `ZaAsDgnXsF6kjGyVhJIK`.

Description:

```text
Native Filipino man, 45 years old, a wealthy Manila businessman, speaking formal Tagalog with an authentic Philippine accent. Very deep, smooth, resonant voice with cold control. Slow, precise pace, low volume, long confident pauses. Intimidating without shouting. Rolled Filipino R, pure Tagalog vowels. No American accent. Close, clean studio recording.
```

Preview text:

```text
Alam mo ba kung ilang beses na kitang pinagbigyan? Tatlong beses. Hindi ako galit. Pero bukas ng umaga, ayaw ko nang makita ang mukha mo sa opisinang ito.
```

### Mang Nestor

Working father of about 50: driver, fisherman, carpenter. Id: `pDVIsonsVeKAV7p0zoFZ`.

Description:

```text
Native Filipino man, 50 years old, a hardworking jeepney driver and father from Manila, speaking natural everyday Tagalog with an authentic Philippine accent. Low, warm, slightly hoarse voice, tired from long days on the road. Steady, unhurried pace, few words, gentle even when serious. Can sound ashamed and close to tears without shouting. Rolled Filipino R, pure Tagalog vowels. No American accent. Close, clean studio recording.
```

Preview text:

```text
Anak, kumain ka na ba? Maaga pa tayo bukas, ha. Hindi ako magaling magsalita, alam mo 'yan. Pero lahat ng biyahe ko, para sa iyo. Patawarin mo ako kung minsan, nagkamali ako.
```

### Justine

Best friend, young man, co-worker. Id: `nj224ltGSWG9fAG55RQp`.

Description:

```text
Native Filipino man, 25 years old, from Manila, speaking modern everyday Tagalog with an authentic Philippine accent. Medium-high, light, slightly husky voice, relaxed and teasing, like a loyal best friend who is always half joking. Natural conversational pace, can turn soft and sincere. Rolled Filipino R, pure Tagalog vowels. No American accent. Close, clean studio recording.
```

Preview text:

```text
Pre, umamin ka na. Naaawa na ko sa lapis. Kalahati na lang siya. Uy, ikaw ba si Neveah? Kumusta na kayo ni Lee? Ah, sige. Pasok ka lang. Ingat.
```

### Jayann

Excited friend, young woman. Id: `PAMKiSJd1NwuzVaPsa92`.

Description:

```text
Native Filipino woman, 27 years old, from Quezon City, speaking modern everyday Tagalog with an authentic Philippine accent. High, bright, bubbly voice, fast and excited, big ups and downs in pitch, always about to laugh, like a friend bursting with good news on the phone. Rolled Filipino R, pure Tagalog vowels. No American accent. Close, clean studio recording.
```

Preview text:

```text
Nev! Bilisan mo! May kamukha ka rito sa museum! Ayan ka na pala! O, tingnan mo! Kamukhang-kamukha mo! Hindi ako nagbibiro, ha. Halika na, dali!
```

### Camille

Second young woman beside Ate Mika (Mia in ANG LAPIS). Id: `BtcCEANLn920ZIoN9grW`. Ready-made in the owner's account, no description needed.
