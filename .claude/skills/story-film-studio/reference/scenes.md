# Building scenes

Commands, the grammar of a scene, timing, captions. Read before writing C++.

## Commands

| Command | Does |
|---|---|
| `SHORT templates` | lists the templates |
| `SHORT new <template> <name> --to <folder>` | starts a film |
| `SHORT shots <scene.cpp>` | shows every shot and its place in the film |
| `SHORT stills <scene.cpp> 0,1.5,walk:0.4` | single pictures, half size; `--full` for full size |
| `SHORT sheet <scene.cpp>` | contact sheet; `--shot react`, `--every 0.1` for a closer look; also takes a finished `.mp4` |
| `SHORT shot <scene.cpp> react` | one shot as mp4; `--half`; `--best` for smoother edges, three times slower |
| `SHORT preview <scene.cpp>` / `SHORT film <scene.cpp>` | the whole film, half or full size; `film --best` for smoother edges, three times slower; `--voice voice.mp3` lays a recording under it |

## How a scene is built

```cpp
#include "kit.h"                                                   // everything: street, cars, people, air, light
using namespace rk;
namespace {
std::shared_ptr<World> reactShot() {                                   // one function per shot, its clock starts at 0
  auto w = std::make_shared<World>("cityDay");                     // the light
  w->sun({0.45, 0.85, -0.75}); breathe(*w, {.place = "city"});     // where the sun stands, then the air
  w->add(cityStreet());                                            // the set
  auto a = w->keep(std::make_shared<Actor>("ivy", ActorOpt{.at = {-1, WALK_Y, 7.4}, .base = PI})); w->add(a->node);
  a->key({.t = 0, .dur = 0, .face = "content", .pose = "relaxed"});  // what is true at the start
  a->key({.t = 0.6, .dur = 0.06, .face = "shock", .pop = 1});         // only what changes
  a->live(*w);                                                     // once, after all keys
  w->nearShadow = {{-1, 0.5, 7}, 12};                              // crisp shadows around the action
  w->camera = cameraPath({{.t = 0, .p = {-0.35, 1.45, 4.6}, .look = vec3{-0.95, 1.3, 7.4}, .fov = 70, .creep = 0.2}});
  return w;
}
}
RK_SCENE(my_film) { return joinShots({{"react", 2.5, reactShot}}); }   // name of the file, then the shots: name, seconds, function
```

- Names of shot functions end in `Shot`. Short words like `wait` or `time` already belong to the system.
- Metres, y up, seconds. Everything is a function of the time `t`: no counters, no state from frame to frame. Frames are drawn in any order.
- Fields in `{.a = , .b = }` must stand in the order of the header. The compiler says "out of order" otherwise.
- Every `Actor` goes through `w->keep(...)`, its `node` into the world (or into the car), and gets `live(*w)` after the last key. Something that a `tick` changes is kept alive the same way or captured as a shared pointer.
- Names of faces, poses, looks, places and people: `reference/names.md`, with pictures in `reference/faces.jpg`, `poses.jpg`, `cast.jpg`. Look at the pictures when you choose. Besides `max`, `ivy`, `gus` and `leo` there are 100 library people (`c01_pilot_captain` ... `c100_commuter_man`, aliases like `nurse_head` or `pirate_captain`): see `reference/cast_library.md`. No two people in a film may look alike: rules at the end of that file, picture `reference/character_variety.jpg`.
- Functions: `reference/api.md`. Fields of a struct: the header it names, in `engine/src/`. Do not guess a field; the headers are short.
- Working examples for talk, two people, a story in fog, rain at night, a landscape, a room, a flash, a shockwave, camera moves: `reference/cookbook.md`, picture `reference/cookbook.jpg`. Finished films: `examples/`.
- Never change files in `engine/`. A new prop or a new place belongs into the scene file (or into `my_film_props.cpp` next to it: every file that starts with the film's name is built with it).

## Changing the length without touching the scene

`my_film_timing.txt`, one line per shot: `name seconds speed`.

```
walk   3.2  1      # plays on after the last key
react  1.8  1      # loses its end
fall   2.0  0.5    # slow motion
extra  0           # left out
```

The order of the lines is the order of the film. For "make it a bit longer", "swap these two", "slow this down", change this file and run `SHORT preview` again.

## Voice and captions

- With a recording: get its length (`ffprobe`) and its pauses (`ffmpeg -i voice.mp3 -af silencedetect=noise=-35dB:d=0.2 -f null -`), set the shot lengths so that a new picture comes with a new thought, then `SHORT film my_film.cpp --voice voice.mp3`. The film decides the length; the command says when the voice is longer.
- Captions: `Film f = joinShots({...}); f.captions = {{"I", 0, 0.2}, {"found", 0.2, 0.45}}; return f;` in seconds of the film. One or two words, a new one about three times a second, no gaps. They stand at 70 % of the height: keep faces, hands and anything important out of the band from 62 to 78 %.

## The look

- One pen, flat figures, real 3D around them. Skin in Filipino tones, shadows are blue, the sun is low and warm. Only fast parts blur, and lights glow; faces and the main thing stay sharp. **Go through the eight words in `reference/style.md` for every scene** (code in `look/`): bevels, rigging, materials, shadows, reflections, volumetrics, particles, film.
- A head is 15 to 40 % of the picture wide, usually a quarter, a little above the middle. Camera at chest height (1.3 to 1.5 m), lens 66 to 75.
- The camera glides on in one take while people act and talk (`reference/style.md`).
- One clear reaction per shot, then hold it: first the eyes, two or three frames later the head, then the arms. A change of face hides behind a blink. Nothing stops dead.
- One light per film, one place per shot, 10 to 28 separate things in a street picture. Close things carry detail, far things stay simple and sink into the haze.
- Weight: a braking car dives, somebody who is startled jumps up a little and settles.
