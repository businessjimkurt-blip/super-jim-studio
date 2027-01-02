# Sound

## Music and effects

`films/NAME/NAME_sound/sounds.tsv`, columns with **tabs**: when, sound, volume in dB, description for ElevenLabs, length in seconds. The sound files lie next to it (`door_slam.mp3`, also .wav .m4a .ogg .flac) and are committed with the film.

```
music	soft_piano	0	slow warm solo piano, sparse, tender, no drums
walk:0.0	footsteps	-4	calm footsteps on a stone pavement	2
react:0.55	gasp	0	short surprised cartoon gasp, man	1
```

- `walk:0.55` is the shot's own clock, the same second as in `.t = 0.55` of its keys. It follows new shot lengths and slow motion. A plain `12.4` is a second of the film.
- `music`: one line. Leave its length empty: then it is made as long as the film. Made music ends with a pause, so a shorter piece leaves a hole when it loops. It loops, sinks under the voice, comes back in the pauses and fades out. Volume 0 is right for most; loudness is evened out, so change it in steps of 3.
- **Few effects:** one per action that can be seen, at most one every 3 seconds, one steady background (rain, street) at -12 or lower. None on top of the punchline or the quiet moment before it. Sad stories: hardly any.
- **Saved music:** look in `music/README.md` first. Reusing a track costs nothing. Save every new track there too.
- The person's own files: put them there under a plain name. Only files they have the rights to; ask once where music is from. Never take sounds from other people's videos.
- ElevenLabs makes the rest (in a cloud session put `ELEVENLABS_API_KEY=proxy-injected` in front of `SOUND` and `VOICE` commands; the real key is saved in the environment super-jim-studio, formerly my-shorts): `SOUND make films/NAME --dry-run` lists what it would make; without `--dry-run` it uses the person's credits, so say what you will make and let them agree. `--again gasp` makes one anew. Music needs a paid plan.
- **Changing only the sound needs no new render:** download the finished film, change the list, `SOUND mix films/NAME NAME_final.mp4 OUT.mp4`. This takes seconds and works in the session.
- You cannot hear the result. Say so, and ask the person whether a sound is too loud, late or wrong.

Captions know Latin letters with accents, but no peso sign: write "pesos".

## ULTRA FAST PACE: layers

`scripts/sound_fast.py check|mix films/NAME` reads `NAME_sound/layers.tsv` (help: top of the file). Example: `films/PAJOTA`. Sounds come from the library `sounds/README.md` first.

- Measured in the owner's three references: sound follows **actions**, not camera moves. No whoosh per whip; about 5 quiet ones a minute, where the place changes. Steady music (114 to 124 beats a minute) that thins out for 2 to 4 seconds before a punchline. Big booms 1 to 6 a minute. Never total silence.
- A `silence` line before a joke, with `stay=1` on the crickets and on the one small sound that makes it funny.
- `check` names every second where an effect covers the voice. Give a huge sound its own pause in the voice (first column of `script.tsv`), which costs nothing.
