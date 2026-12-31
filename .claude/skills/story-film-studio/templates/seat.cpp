// Two people's story without a cut: one continuous take that tells the story by itself: the coins in her hand, her face, the hand that pats the seat, the empty seat, then Lola seen from that seat. One place, one shot, one take().
#include "world/studio.h"

namespace {
const double LX = -0.95, EX = -0.28, PAT = 4.8, END = 11.5;
W seatShot() {
  auto w = ride(); N u = umbrella(SMALL, 0.8, false); u->pos = {EX + 0.02, 0.98, -0.62}; u->rot = euler(0, 0, 0.12); w->add(u);
  auto a = person(*w, "lola", onBench("lola", LX)); a->key({.t = 0, .dur = 0, .face = "cheerful", .pose = "relaxed"}); says(a, 0, 4.42, "happy");
  N pay = group(); const vec3 on[] = {{-0.035, 0.005, 0}, {0.03, 0.02, 0.004}, {-0.004, 0.04, 0.008}, {0.022, -0.03, 0.012}, {-0.01, -0.008, 0.018}}; for (int i = 0; i < 5; i++) { N c = peso(0.027); c->pos = on[i]; c->rot = euler(PI / 2, 0.25 * (i % 3 - 1), 0); pay->add(c); }
  const vec3 give{LX + 0.37, 0.93, 0.15}, up{EX - 0.19, 0.78, -0.24}, down{EX - 0.19, 0.675, -0.24}, lap{LX + 0.2, 0.68, -0.15}; hold(*w, a, pay, false, {{0, 0, give}, {PAT - 0.35, 0.3, lap}}); onlyFrom(*w, pay, 0, PAT - 0.05);
  a->key({.t = PAT, .dur = 0.3, .gripR = up}); for (int i = 0; i < 4; i++) { a->key({.t = 5.12 + i * 0.5, .dur = 0.18, .gripR = down}); a->key({.t = 5.37 + i * 0.5, .dur = 0.2, .gripR = up}); } a->key({.t = 7.1, .dur = 0.4, .gripR = lap});
  a->key({.t = 1.0, .dur = 0.16, .face = "happy", .pop = 0.4}); a->key({.t = 2.0, .dur = 0.18, .tilt = -4}); a->key({.t = 3.1, .dur = 0.25, .gaze = vec2{0.95, 0.1}, .yaw = 0.55, .tilt = 4}); a->key({.t = PAT, .dur = 0.3, .face = "content", .gaze = vec2{0.9, 0.3}, .tilt = 0}); a->key({.t = 9.3, .dur = 0.4, .gaze = vec2{0, 0}, .yaw = 0, .tilt = 4}); a->blink({0.95, 3.05, 6.2, 9.25, 10.7});
  auto f = take({{.t = 0, .p = {-0.62, 1.13, 0.48}, .look = vec3{-0.575, 0.92, 0.16}, .fov = 40},       // the coins
                 {.t = 0.7, .p = {-0.66, 1.13, 0.56}, .look = vec3{-0.57, 0.95, 0.14}, .fov = 41},
                 {.t = 2.3, .p = {-0.93, 1.28, 1.42}, .look = vec3{-0.78, 1.15, -0.5}, .fov = 57},      // who pays
                 {.t = 3.8, .p = {-0.75, 1.22, 1.2}, .look = vec3{-0.62, 1.06, -0.5}, .fov = 54},       // her look goes to the side
                 {.t = 5.3, .p = {-0.68, 0.96, 0.66}, .look = vec3{-0.38, 0.6, -0.4}, .fov = 42},      // the hand that pats
                 {.t = 6.7, .p = {-0.62, 0.93, 0.5}, .look = vec3{-0.36, 0.59, -0.4}, .fov = 41},
                 {.t = 8.3, .p = {0.1, 1.38, 0.42}, .look = vec3{-0.2, 0.62, -0.58}, .fov = 52},         // nobody, from above
                 {.t = 10.4, .p = {0.2, 1.02, 0.42}, .look = vec3{-0.85, 1.14, -0.5}, .fov = 52},       // Lola, seen from the empty seat
                 {.t = END, .p = {0.08, 1.05, 0.34}, .look = vec3{-0.88, 1.16, -0.5}, .fov = 50}}, END, false); w->camera = steady(f, END); return w;
}
}
RK_SCENE(seat) { return joinShots({{"seat", END, seatShot}}); }
