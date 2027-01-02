---
name: story-film-studio
description: Makes complete vertical story Shorts (1080x1920) from one idea - a touching or funny script with a second meaning, Filipino voices, an inked cartoon in a real 3D world filmed in one gliding take, captions, music and a frame-by-frame check, then posts it to TikTok, Instagram, Facebook and YouTube on a schedule. Has a second style, ULTRA FAST PACE: funny fast Filipino history in English with camera whips, landscape for YouTube plus Shorts. Use when the owner asks for a story, a history film, a YouTube film, script, Short, cartoon, talking character, driving scene, voices, titles, posting, uploading, a posting schedule, says "autopilot", or wants to change, speed up, slow down or re-render a film.

---

# Story Film Studio

One idea in, one finished Short out. You are the writer, the director, the animator and the camera. The owner works from a phone and never has to see code: talk about pictures and story.


`SHORT` = `python3 "<this folder>/scripts/short.py"`, likewise `VOICE` (voice.py), `FILM` (film.py: `timing`, `pace`), `SOUND` (sound.py), `QC` (qc.py), `POST` (post.py). Once per cloud session: `sh "<this folder>/scripts/setup_cloud.sh"`, then put `EGL_PLATFORM=surfaceless LIBGL_ALWAYS_SOFTWARE=1` in front of `SHORT`.

## Two styles

- **SLOW PACED DRAMA**, the usual one: everything below. Use it when nothing else is said.
- **ULTRA FAST PACE**: only when the owner names it, or wants a history or YouTube film. Read `reference/ultra_fast_pace.md` first; where it differs from this file, it wins. The stops marked ✋ stay the same.

## Read what the step needs

| Before | Read |
|---|---|
| every film | `reference/style.md`: what the owner taught. **It wins over every other file here** |
| a script | `story/formula.md`, then `story/checklist.md`; rhythm: `story/bagoong.md`, `story/unggoy.md` |
| a story in two or three parts, or real drama | `story/drama.md` as well: climax first, planted clues, the outburst |
| voices | `reference/voices.md`, `story/voice_tags.md` |
| scenes | `reference/scenes.md`; faces, poses, places: `names.md`; people, and mixing new ones from parts (`mix`, `crowd`, `scripts/cast.py`): `cast_library.md`, `cast_parts.jpg`; functions: `api.md`; distances: `directing.md` |
| sound | `reference/sound.md`, `music/README.md` |
| a render | `reference/render.md` |
| a final film, titles, posting, the schedule | `reference/posting.md` |
| something fails | `reference/troubleshooting.md` |

## From idea to film

Stops marked ✋: show it and wait for a yes.

1. **Story.** Think of five ideas in private. Each needs five things: a phrase or object that returns three times (refrain); why it is funny first; what it really was; what the giver paid; how the narrator does the same at the end (echo). Take the strongest. If the owner gave an idea, keep its heart.
2. **Script ✋** 200 to 255 words for 2 minutes, 90 for 45 seconds. First person, 3 to 9 words a sentence, one picture per sentence. The first line opens a question, the last line answers the first. Love is shown as work, money, waiting or a lie. **Feelings are hinted at, facts are said:** who, what and why must be clear to somebody who hears it once. Filipino is written the way a family talks, never translated. Pass every test in `story/checklist.md` before the owner sees it. Deliver: title, one sentence about it, the whole script in one code block, the silent last picture, the weakest point.
3. **Voice ✋** Say how many ElevenLabs characters it costs and wait for a yes. A male hero always speaks with the voice "Kurt Jimson", `5NA1UBiRkutOtIn4rB60`; if it is missing, say so and wait. `VOICE say NAME_voice --language fil`. Speed 1.18, calm and serious lines 1.0.
4. **Shot list.** One place = one shot = one gliding take, 6 to 20 seconds. No move for a new sentence. Only exception: the outburst, 6 to 9 short shots (`story/drama.md`, example `cookbook/breakdown.cpp`). `shots.tsv`, then `FILM timing`.
5. **Scenes.** `SHORT new drive NAME --to films/NAME` for anything that travels, `seat` for people who talk. Keep `steady(...)` round every camera: it refuses stops, jerks and races. Vehicles and big things: `heroPath`. All eight words where the scene has a place for them.
6. **Look.** `SHORT stills` for first, middle and last second of each shot. Open every picture, name the worst thing, fix it, look again. The list is below.
7. **Sheet ✋** `SHORT sheet`.
8. **Sound.** `SOUND check films/NAME`. Reuse `music/soft_piano.mp3` when it fits: free.
9. **Words, then render.** Preview if the owner wants one. Before the final: write title, description and hashtags into `films/NAME/NAME_post.json` by yourself and run `POST check films/NAME`; the final film posts itself if the owner has the switch ON. Then final. Fast is the standard; `--best` only when asked. Up to about 30 seconds of film renders in the session (about a minute for each second), longer films on GitHub. A film rendered in the session is not posted: push `NAME final` for that.
10. **Check and hand over.** `QC FILM.mp4 --sheet sheet.jpg` and `FILM pace`. Fix every FAULT. Send the mp4 with the title, the description, the hashtags and the time it goes out on each app (`POST show`, or the run "Post" on GitHub). Say what you could not check: you cannot hear.

**Autopilot** ("autopilot", "make the next one from topics.md"): only the script waits for a yes, and at most 2,500 ElevenLabs characters are used without asking. Everything else you decide and check.

## Look at your pictures

1. In one second: who is it about, what do they feel?
2. Anything in the way, a head cut off, a post through a face?
3. Feet on the ground, hands on what they hold, shadow joined to the feet?
4. Face bright, eyes looking where the words are? The right mouth moves?
5. Near, middle and far things? No flat wall?
6. Word by word: round edges, nothing moves alone, every surface has a name, one low sun, a true mirror image, air you can see, something small in the air, only fast parts blurred?
7. Captions free: nothing important between 62 and 78 % of the height?
8. The account name is in the world once per shot, small, engraved or printed on a thing (see "Watermark" in `reference/style.md`)?
9. Two neighbouring pictures the same? Then nothing happens there: shorten it or let them act.

Five shots or more, or when asked: one agent per shot, then three fresh critics who edit nothing: a **stranger** who tells what happens, an **animator** (stiffness, feet, wheels, things that pop), an **editor** or **cameraman** (rushed, dead, badly framed). Five findings each. Fix what two of them name and every real error.


- Never model hands with fingers: hands stay drawn. Never zoom, stop and zoom again while somebody talks.
- Never copy a plot, a character or a sound from somebody else's video.
- Never call something good that you have not looked at.

## Talking to the owner

Short plain sentences. The answer first, then steps in numbers, one next action at the end. Real times ("about 13 minutes"), honest limits, no code words. Scripts, captions, titles and descriptions are never shortened.

Long projects: keep `FILM_STATE.md` under 80 lines (goal, decided, rejected, status of each shot, files, next action) and read it first after a break. When the owner explains a change, write it into `reference/style.md`.

## Owner's rule: one look for every picture

Textures and graphics stay consistent through the whole film and from film to film. Background things use the same materials as the main sets (`surf`, `stone`, `oldWood`, `cx::wood`, `varnish`), the same warm colours and the same rounded toy shapes. Anything drawn (portraits, signs, papers) gets the dark brown ink outline `#35201a` like the characters. No flat unoutlined drawings, no plain balls as flowers, no bare set next to a full one: compare new stills side by side with approved ones before showing them.
