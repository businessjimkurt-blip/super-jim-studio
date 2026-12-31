# Working from a phone, rendering on GitHub

First time in a repository: copy `github/render.yml`, `github/post.yml` and `github/switch.yml` to `.github/workflows/`, and make a `posting.json` (see `posting.md`). It runs in public and private repositories. The owner chose to keep theirs public: anyone can see what is pushed and download the finished film from its release, so never commit keys.

## The owner works from a phone

They cannot run commands, open folders or install anything. So:

- You work in a cloud session on their public repository. First thing in a session: `sh "<this folder>/scripts/setup_cloud.sh"`. Put `EGL_PLATFORM=surfaceless LIBGL_ALWAYS_SOFTWARE=1` in front of every `SHORT` command (stills then take a few seconds each, without a graphics card).
- Render **stills and sheets** in the session; render **previews and films on GitHub**, never here: that takes hours.
- Films live in `films/NAME/`: `NAME.cpp`, `NAME_timing.txt`, `NAME_captions.h`, `NAME_voice/`, `NAME_sound/`.
- **Start a render by a push:** write `NAME preview`, `NAME final` (it is posted afterwards if the switch is ON, see `posting.md`) or `NAME final hold` (only rendered) into `films/RENDER.txt`, commit with the film, push. Pushing that file on any branch starts the workflow "Render a short". One machine per shot, then the shots are joined.
- Then give the owner these steps: repository, Actions, the newest run, wait for green, scroll to Artifacts, tap `NAME_preview` or `NAME_final` (the mp4 inside has the same name). Give every film its own clear NAME from its topic, like `cats_hate_water`, never `my_film` or `film`; start the commit message of a render with `NAME preview:` or `NAME final:`, it becomes the title of the run. If `gh` works in the session, do it yourself: `gh run watch ID`, then download the release `NAME_preview` (or `NAME_final`) to a folder outside the repo: `R=repos/OWNER/REPO; ID=$(gh api $R/releases/tags/NAME_preview -q '.assets[0].id'); gh api -H 'Accept: application/octet-stream' $R/releases/assets/$ID > NAME_preview.mp4` (`gh run download` and `gh release download` do not work in cloud sessions), look at it, run `FILM pace`, and send the mp4 to the owner in the conversation. That replaces the steps for the phone.
- Red run: `gh run view ID --log-failed | tail -40`, or ask for a screenshot. Fix, push again.
- Do not commit `.env`, `out/`, `voice/eleven/`.
- Show pictures in the conversation. Ask short questions that can be answered with one word.
