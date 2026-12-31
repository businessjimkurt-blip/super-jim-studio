# Posting by itself, each film at its own time

The owner's words: after the render it makes the title by itself and uploads it to my socials, on a schedule, so that it does not upload all at once. So nobody is asked before a film is posted.

**What happens:** a push of `NAME final` renders the film, checks it, sets its loudness and plans it for the next free time in `posting.json`. One film per time, one app after the other. Zernio (zernio.com) sends it out. Nothing is posted from a preview.

## Your part: the words

Before you push `NAME final`, write `films/NAME/NAME_post.json` and commit it with the film. Without it the final render stops in its first minute.

```json
{
  "title": "Bakit laging sunog ang kanin ni Nanay?",
  "description": "Araw-araw, sunog ang kanin sa bahay namin. Akala ko, hindi lang siya marunong magluto.",
  "hashtags": ["#kuwentongpinoy", "#nanay", "#pamilya", "#animation", "#shorts"]
}
```

- **title:** one line, best under 60 characters (100 is the end), in the language of the film. It makes people curious and gives nothing away: name the odd thing from the first half, never what it really was.
- **description:** two sentences. They ask the question and do not answer it.
- **hashtags:** three to five. Two about this story, one or two about Filipino families or stories, one about the kind of film. No spaces, no signs.
- **when** (optional): `"2027-01-05 19:00"`, only if the owner names a time for this film.
- Read the script again before you write them. A title that fits any film is a bad title.
- Check: `POST check films/NAME`. `POST` = `python3 "<this folder>/scripts/post.py"`, from the main folder of the repository.

Render without posting: `NAME final hold`.

## The calendar: `posting.json`

| Entry | Meaning |
|---|---|
| `on` | `false` stops all new planning. What is already planned still goes out: cancel it too if the owner wants silence |
| `days`, `times` | when a film may go out, Philippine time. Two films a day: `["12:00", "19:00"]` |
| `apps` | the order in which they get the film |
| `minutes_between_apps` | the pause between two apps |
| `minutes_before_first_post` | how long after the render the first post may come at the earliest |
| `ai_label` | the apps that show "made with AI". The voices are made by AI, so it is on where realistic voices count |
| `made_for_kids` | what YouTube is told. The owner decides this, not you |
| `tiktok_agreed` | TikTok wants the owner to say that he has seen what he posts and agrees to it. Only the owner's own yes in the conversation turns this to `true` |
| `accounts` | only if two accounts of one app are connected: `{"tiktok": "@name"}` |

Say the new plan in one sentence after a change ("two films a day, at 12 and at 7 in the evening") and push it to `main`.

## On GitHub: Actions, "Post a film", Run workflow

`show` = what is planned, out or failed. `post` = plan a finished film, move it (`when`), or try again. `cancel` = take it out. `accounts` = who is connected. The answer is on the page of the run. With `gh`: `gh workflow run post.yml -f do=show`.

- **One film goes out once.** A new `final` replaces what is still planned and keeps its time; an app that already has the film is left alone. So a repaired film is safe to render again.
- An app that is not connected is left out. Connect it later and run `post` again: only that app is added.
- A red run "Post" says why. `Fault in the film`: repair, render again. If the owner likes the film as it is: `post` with "anyway".
- `show` says FAILED for a post that an app refused later. The reason stands behind it.
- YouTube gets the film up to 15 minutes early, still private. In those minutes `cancel` comes too late for YouTube.
- Facebook takes Reels up to 90 seconds this way; longer films go there as an ordinary video.
- Three films that finish within the same two minutes: GitHub drops the middle one ("cancelled"). Run `post` for it.

## Setting it up, once, by the owner

1. zernio.com: make an account and connect TikTok, Instagram, Facebook, YouTube. Instagram must be a Business or Creator account, Facebook a Page.
2. There: API keys, make a key.
3. GitHub, this repository: Settings, Secrets and variables, Actions, New repository secret. Name `ZERNIO_API_KEY`, the key as the value. **Never in the conversation and never in a file: this repository is public.**
4. Run `accounts`.

Without the secret films are rendered as before and not posted.
