# The owner's style

Learned over MALI, DALAWA ANG BAYAD and the jeepney test. **Read this before every film. It wins over anything else in this folder that says otherwise.**

## Camera: one take per place

The owner's words: the camera zooms in, stops and zooms in again every time somebody talks, in the same place. They do not want that.

- **One place, one shot, one `take()`.** All sentences spoken in the same place by the same people belong to one shot, up to about 20 seconds. In `shots.tsv` a shot runs from its first line to its last line. The camera flies in once, then glides on evenly to the end.
- A new sentence, a new speaker or a new face is **no** reason to move or cut. Faces, hands and looks carry the talk.
- Move somewhere else only when the picture must show something else (the empty seat, a lid with writing, somebody who arrives). Put that as one more stop into the same `take`: it glides there without stopping.
- **The take tells the story like a master filmed it.** Plan it as a chain of details, each on the word that needs it, with one unbroken move between them: a thing very close (the coins in the hand), the face behind it, where the face looks, the hand that acts, the empty place from above, then the face again from a new side. The owner asked for exactly this: extreme close-ups of hands and small things, a zoom to the empty seat, then another angle on Lola.
  - 4 to 6 details in 10 seconds at most. Every detail must show something the story needs. Stay 0.7 to 1.5 seconds on each, still gliding.
  - Change height and side on the way: at seat level, from above, from the eyes of somebody who is not there. Lens 40 for hands and things, 52 to 57 for faces.
  - First and last second belong to the strongest pictures: start on the detail that raises the question, end on the face that answers or hides it.
  - **Hands stay drawn, always.** The owner does not want modelled hands with fingers. A close-up of a hand shows the plain round hand, and the thing it holds or touches carries the detail.
  - Things seen close need real detail: `peso()` is a coin with a rim and a number. Build the same for other things the camera goes close to. Hands must touch what they touch.
  - People are flat: go close to a hand from in front of its owner. From the side the hand slides into the wall or the seat and is cut off.
  - `steady(f, seconds)` refuses stops, jerks and moves that are too fast. Keep it in every take.
- **Exception, the outburst:** 6 to 9 shots of 2 to 4 seconds, each from a new side, each still gliding, no fly-in (`cookbook/breakdown.cpp`). Calm takes before and after it.
- Cut only for: another place, another time, a surprise that must appear at once, or a take longer than 20 seconds. After a cut inside the same place use `take(stops, until, false)`: no second fly-in, and a clearly different angle.
- `arc`, `cam` and `cut2` fly in again at every shot. Use them only for the first shot in a new place. They caused the fault in DALAWA ANG BAYAD.
- Sad scenes: `calm(xShot)`, the same path, slow and small.
- Check before rendering: read the shot list. Two shots in a row in one place with one group of people? Join them.
- Working example with a self-check for stops and jerks: `templates/seat.cpp`.

## A real 3D world

- The first picture of a place shows the whole thing: jeep, house, shed. The camera comes from high, far or the side (`FROM` is set by each place), then goes in. `orbit` goes right round a thing.
- Near, middle and far things in every picture, on the camera's side too, because it flies past there. Look at stills at 0, 0.35, 0.9 and 1.8 seconds, in the middle and at the end of each shot: walls and roofs hide in the first second.
- Rooms have walls, a ceiling, a window with a garden behind it. Under a roof the camera stays low (`LOW`), or the roof hides the faces.
- People are flat drawings that turn to the camera, with painted shading. Say so honestly when asked; the engine has no real displacement or scattering, and blur and reflections are built from copies in the scene (`look/`).

### The camera path the owner liked: keep it

"I like the camera angles you used, just retain that." It is ready for any size: `w->camera = heroPath({.nose = 3.8, .tail = -2.7, .ground = ROAD, .detail = wheel, .person = face}, 12)` in `world/path.h`. Use it for every vehicle or big thing, in one unbroken take. The numbers for the jeepney (metres, 6.5 long, nose at x 3.8):

| Second | Angle | `.p` | `.look` | `.fov` |
|---|---|---|---|---|
| 0 | low, three quarters from the front, all of it in the picture | 8.2, -0.1, 4.6 | 2.4, 0.7, 0 | 52 |
| 2.2 | one moving detail very close: the wheel | 4.4, -0.2, 2.7 | 2.95, -0.15, 0.9 | 46 |
| 4.4 | the person who matters, through the side | 2.6, 0.4, 4.6 | 1.2, 0.75, 0.4 | 54 |
| 6.6 | far back and level: the whole thing and its mirror image | 2.6, 0.35, 11.4 | 0.35, 0.2, 0 | 60 |
| 8.6 | round to the front again | 8.6, 0.35, 6.4 | 1.8, 0.6, 0 | 54 |
| 10.1 | far in front, low | 10.8, 0.05, 1.9 | 2.6, 0.65, 0 | 56 |
| 12 | almost under it, it fills the picture | 6.5, -0.25, 0.55 | 3.0, 0.85, 0 | 64 |

## Eight words that make it real

From a video the owner sent: the same train, first a toy, then real. "Claude knows all eight. You just have to say them." **Every film uses all eight, where the scene has a place for them.** The code is ready in `look/` (namespace `rk::eight`); each header explains its functions and values in one line each. Read the header before you use it.

| Word, in the video's words | Do this | Header |
|---|---|---|
| 1 **Bevels.** "Nothing real has a perfectly sharp edge." | Every box, board, tin and sign with round edges that catch the sun; bolts and trims where parts meet: `softSlab`, `softDrum`, `softBoard`, `boltRow` | `bevels.h` |
| 2 **Rigging.** "The pistons push the rods, and the rods turn the wheels." | Nothing moves alone: wheels roll as far as the car drives, the body dips on its springs, rings and flags swing late: `rig`, `riding`, `hang`, `hinge`, `slider` | `rigging.h` |
| 3 **Materials.** "Old paint, warm copper, greasy steel." | A stranger can name every surface, and sees that it was used: `oldPaint`, `chrome`, `oldWood`, `roofTin`, `wet`, `wearPanel` over painted panels (0.15 to 0.25). Call `fitted` before `bake` | `materials.h` |
| 4 **Shadows.** "One low sun, and every bolt gets a dark side." | One low sun from the side, 15 to 25 degrees up: `lowSun`; long shadows from outside the picture: `castInto`; window light: `windowLight`. Rain: `Hour::Grey` | `shadows.h` |
| 5 **Reflections.** "Flood the field, and you get two trains." | Floods, puddles, wet roads mirror the thing the story is about: `water`, `puddle`, `wetRoad`. Name only the few things the lens sees in the water | `reflections.h` |
| 6 **Volumetrics.** "Now you can see the air." | Sun shafts, lamp cones, low mist: `sunShafts`, `lightCone`, `mistBanks`. Thin: faces stay clear | `volumetrics.h` |
| 7 **Particles.** "Steam, sparks, and rain." | Something small always moves in the air: `steam`, `smoke`, `dust`, `spray`, `sparks`, `rain`, `litter` | `particles.h` |
| 8 **Film.** "Blur the fast parts, and let the lights glow." | Only fast parts blur: wheels (`spin`), land (`rush`), road (`ground`). Lamps glow (`glow`). `finish` for the whole picture. Faces and the main thing stay sharp | `film.h` |

- All eight together on one thing, in one take: `templates/drive.cpp`. The detailed jeepney: `world/jeepney.h` (`jeepney()`, `jeepWheel()`), better than `jeep()` for close views.
- `#include "world/studio.h"` brings everything in the right order; helpers of the eight words need `using namespace rk::eight;`. Order in a scene: place and `breathe`, `lowSun` and `finish`, land and `rush`, things, people, water, air, particles, camera.
- **Check, word by word, on the stills:** sharp edges? anything moving alone? a surface without a name? no dark side? water without a mirror image? air invisible? nothing in the air? fast parts sharp, lamps flat? Fix what fails.
- Learned on the jeepney: mist between lens and thing makes the picture milky (`k` 0.25); a lamp cone seen from the front washes the car out, so fade it with `.power`; a sun under 20 degrees lets far trees shade the whole car.
- More from the critics: a mirror image as bright as the thing looks like a flipped copy (`.mirror` 0.85, `.murk` 0.34, `.deep` dark); in rain the road is wet too (`wetRoad`, 0.3, at least 0.04 above other road layers); decals sit 1 cm or more off the panel, or the paint vanishes in the mirror; flags need `.air` and `.wind`; hub holes must not turn half their spacing in one frame (4, not 6, at 7 m/s); sparks start outside the side panel.
- **Fast is the standard.** Full size is drawn with the fast setting by itself (about a third of the time, hardly a visible difference); `SHORT film ... --best` or `SHORT shot ... --best` only when the owner asks. Measured on the jeepney: each of the eight words costs 0 to 8 % on its own, so never leave one out to save time. What costs time: see-through layers that fill the picture. Keep `spin` at 6 copies (16 took nearly half the time in the wheel close-up), one water and one wet road per scene, no more than five people near the lens.
- Behind a wheel that `spin` blurs stands a solid dark disc that does not turn, or lines shine through the hub (see `templates/drive.cpp`).
- `GOLD`, `RAIN` and `NIGHT` from `mood` stay right for the finished films. New films start from `lowSun` and `finish`.

## Surfaces and light

- Everything has a feel: `surfaced()` gives grain, gloss and bumps. Used things are used: `worn()` (dust, rain streaks, scratches, rust), `roadDirt()` (tyre tracks, pebbles), `clouds()`, `turf()`, `tufts()`.
- Low sun, long shadows, sun rays (`rays`), strong contrast, warm light against blue shade. Rain and night have their own `mood`.
- Moving air: flags, leaves, laundry, birds, hanging rings.

## People

- Filipino faces and places. Skin from fair to deep brown, mixed; this wins over "faces stay nearly white". No two people alike: `cast_library.md`.
- **Crying:** faces `rage`, `wail`, `plead`, `cry`, `holdback`; talk `cry`, `sobbing`, and `grave` for serious talk without a grin; `.tears` 0 to 1 (tracks on the cheeks, drops run by themselves), `.sob` 0 to 1 (the body jerks). Never `angry`, `worried` or `shout` in a sad scene: they show rows of teeth, which look like a grin.
- Mouths: `says(who, S(n), E(n))` only for the person whose voice speaks line n. Compare every `says` with the speaker in `script.tsv` before rendering: once Tatay mouthed Jepoy's thought.

## Voice

- Pace: `speed` 1.18, serious and calm lines 1.0. No dragging. Pronunciation: `voices.md`.
- Ask before spending ElevenLabs credits. Reuse `music/soft_piano.mp3` when it fits; it is free.

## Finishing

- Titles are short and give nothing away. Descriptions ask the question and do not answer it.
- Posting is fully automatic, no question before it, but only while the owner has the switch ON. Films never go out all at once: one a day, each app at its best hour. No AI label on TikTok; on YouTube nothing is chosen, only title and description. See `posting.md`.
- After the download: `SOUND mix`, then `volume=7.5dB,alimiter=limit=0.84:level=false`; aim for about -15 LUFS.
- No test clips on your own account. When the owner explains a change, save it here and use it in the next film; make a test only when they ask for one.
- Look for black and frozen frames, then send each part as soon as it is ready.
- One wrong scene needs no new film: `SHORT shot FILM.cpp NAME` in the session (about 7 minutes for 8 seconds in full size), then put it in at its frame. Compare frames to find the exact place.
- GitHub minutes: about 4 for each second of a full scene in final quality. A film of 2 minutes costs about 450; in a public repository they are free; in a private one the free plan has 2,000 a month. A job stops after 120 minutes, another reason for takes under 20 seconds.
- **Watermark, in every film from TAWAD part 2 on** (the owner, 31 December 2026; TAWAD part 1 stays without). The account name `ABSURD BUT TRUE` is part of the world, never laid over the video: engraved in the side of the jeepney, carved into the counter, printed on a flour sack, the head of a newspaper, stamped on a metal plate. Every shot has one, on a thing that belongs there. Small but readable on a phone: about 15 to 25 % of the picture's width at its best moment. It takes the light and the shadow of the scene, stands outside the caption band (62 to 78 % of the height) and never beside the face or the object the shot is about. Check it in the stills.
- A story in parts: each part ends on a question and opens with one sentence that brings a new viewer up to date.
- **Climax first, and real tears** (the owner, 31 December 2026, about two films they sent): the most emotional moment of part 2 opens part 1, unexplained. The main character breaks down with full force: screams, cries, shakes. Not "sad face": see `story/drama.md`. Keep our own second meaning, humour and world; never copy their story or people.

## Ready to use

`#include "world/studio.h"` gives all of the above, plus places (`ride`, `shed`, `market`, `room`, `land`), two jeepneys, trees, houses, carabao, boats, coins, umbrellas and 18 people (`looks()`). New places go into the film that needs them.
