# ULTRA FAST PACE

The second film style, for funny, fast narrated history. Used only when the owner says **ULTRA FAST PACE** (or asks for a history film or a YouTube film). Everything else in this skill is **SLOW PACED DRAMA** and stays as it is. Never mix the two in one film. Example to copy from: `films/PAJOTA`.

Learned by measuring three reference films. Their figures, logos, plots and sounds are never copied.

## What it is

- English, told by the voice Kurt (`5NA1UBiRkutOtIn4rB60`, speed 1.36); others say only joke lines. `VOICE say ... --language en --tight 0.14`, about 190 words a minute.
- Filipino history and cool Filipino facts. Every fact has a source in `films/NAME/FACTS.md`, with a list of what is invented. Funny all the way, but never about the dead or about people who suffer; enemies are funny because of their character, not their looks.
- YouTube: landscape 1920 x 1080, up to 10 minutes. From every long film 2 to 3 vertical Shorts, each a small story with its own ending and a pointer to the full film.
- No AI label. The name ABSURD BUT TRUE stands small in the world once per shot.

## The script

Absurd act first ("This pilot switched off his own engine") → "You see, ..." and the situation → somebody laughs at it → each solution makes a new problem ("Next problem:") → one comparison from Filipino daily life → how the trick works → payoff with real numbers → a small voice asks again, the first joke returns. One short sentence = one picture.

## The camera (`world/fast.h`)

- One film, no cut that can be seen. About 25 whips a minute, each 0.25 to 0.45 s with real motion blur, then 0.8 to 2 s rest. The rest always drifts. Longest rest 3.2 s, and only for a silence or a punchline.
- `whips(*w, {{.t, .p, .look, .fov, .whip, .drift}, ...}, end)`. `.t` is the moment of arrival: about 2 frames before the word.
- **Between two worlds** the border lies in the middle of a whip: the first shot ends with a stop it never reaches, the next begins with one it has already left, both turning the same way. Between two shots of the same place use one and the same list of stops.
- fov: faces 25 to 30, two people 32 to 36, places 40 to 48.
- `shake(*w, t, strength)` for blows: 0.4 a padlock, 1 a heavy word, 2 an explosion.

## Pictures

- `Film f = joinShots({...}); f.wide = true;`. In every world `w->start = first film second`, then all times are film seconds.
- One dusk that is never grey: violet sky, orange rim, warm lamps, long shadows.
- Figures: flat, thick outline, brown Filipino skin, big faces; every reaction is a face that changes at once (`lookUp`, `jawDrop`, `deadpan`, `suspicious`).
- Key words stand in the world as thick letters: `slam(*w, bigWord("1945", 2.6), at, turn, t_in, t_out)`. At most one in about 8 seconds, never as a subtitle, always with a blow and a sound. The vertical Shorts get the usual big captions as well.
- Several builders can work at once if the map with metres, the light and the list of shots are written first (`films/PAJOTA/MAP.md`).

## Sound

`reference/sound.md`, "ULTRA FAST PACE: layers". Things have sounds, the camera has none. Music is cut on the beat to the story and stops for the joke.

## Numbers from PAJOTA (75 s)

16 shots, 69 sound layers. Stills: about 5 to 10 s each at half size in the session, 45 s to build. Never render the whole film in the session, always on GitHub.
