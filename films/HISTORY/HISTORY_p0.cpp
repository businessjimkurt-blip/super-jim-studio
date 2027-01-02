// Part 0, seconds 0 to 37.2: the broken plane, four words, the title.
#include "hist_places.h"   // all parts include the same header: the table of people lives in an anonymous namespace
namespace {
const vec3 UP{-6, 34, 30};
W cockpitShot() {
  auto w = std::make_shared<World>("dusk"); w->start = 0; duskLook(*w, {.far = false, .ground = false}); w->nearShadow = {{0, .5, 0}, 4, 90, .009};
  cockpit(*w, {.ignition = [](double t) { return 1 - ramp(t, 2.24, 2.32); }, .alarm = [](double t) { return t > 2.3 ? 1. : 0.; }, .shake = [](double) { return .4; }, .at = {0, 60, 0}});
  auto a = someone(*w, "pilot", {-.05, 60.10 + sitY("paolo", 0.0), 0}); feels(a, -1, "chew"); bubble(a, .35); feels(a, 1.5, "oneBrow");
  nameSign(*w, {.69, 60.41, .552}, 0, .085, -PI / 2);
  calm(*w, {{.t = 0, .p = {.80, 60.92, .17}, .look = {0, 60.74, .03}, .fov = 58, .drift = {-.06, 0, -.01}}, {.t = 2.0, .p = {.28, 60.62, .47}, .look = {.72, 60.46, .33}, .fov = 42, .whip = .45, .drift = {.06, -.01, -.02}}, {.t = 3.42, .p = {.2, 60.7, .4}, .look = {-.9, 60.9, 1.2}, .fov = 46, .whip = .44}}, 3.6); return w; }
W campShot() {
  auto w = valley(3.2, {.gate = {.yaw = [](double t) { return -6 + 12 * std::sin(t * 1.3); }, .pitch = [](double t) { return 6 + 4 * std::sin(t); }}});
  plane(*w, {.place = [](double t) { return mat4::compose(UP + vec3{0, .25 * std::sin(t * 3), 0}, euler(.05 * std::sin(t * 2.3), 0, -.03), {1, 1, 1}); }, .spinL = [](double t) { return 1 - ramp(t, 3.1, 4.3); }, .smoke = [](double t) { return 1 - ramp(t, 4.6, 5.0); }, .air = {-16, 0, 0}});
  auto g = someone(*w, "guard", {.95, 0, 1.6}), h = someone(*w, "guard2", {2.15, 0, 1.8}), up = someone(*w, "guard3", {-8.5, 5.35, -2.3}); lookUp(up, 4.9); lookUp(g, 5.6, .2, .8); lookUp(h, 5.8, .1, .5); deadpan(g, 7.3); deadpan(h, 7.4); laugh(g, 7.98, 10.3); talkLine(g, 8.08, 10.1, "happy"); suspicious(h, 8.9, -1);
  nameSign(*w, {3.25, 0, 2.3}, .55, .7, -.15);
  filmed(*w, 3.2, 10.5, {{.p = UP + vec3{9.5, .6, -7.5}, .look = UP + vec3{3.4, .1, -2.4}, .fov = 42, .drift = {-.4, .1, .2}}, {.t = 5.5, .p = {-1, 11, 28}, .look = {0, 1, -7}, .fov = 46, .whip = .8, .drift = {.3, -1.6, -3}, .kick = 0}, {.t = 7.1, .p = {1.4, 1.5, 6.8}, .look = {1.5, 1.45, 1}, .fov = 32, .whip = .5, .drift = {0, 0, -.3}}}); return w; }
W hutShot() {
  auto w = valley(10.5, {.camp = false}); pajota::hut(*w, {.line = [](double) { return 1.; }, .pencil = false}); const vec3 T = TABLE;
  auto m = someone(*w, "mucci", {T.x - .55, 0, T.z - .95}), r1 = someone(*w, "ranger1", {T.x - 1.6, 0, T.z - .75}), r2 = someone(*w, "ranger2", {T.x + .5, 0, T.z - 1.05}), p = someone(*w, "pajota", {T.x + 1.75, 0, T.z + .15}); feels(m, 0, "sure"); feels(r1, 0, "joy"); feels(r2, 0, "proud"); feels(p, 0, "deadpan"); slowBlink(p, 13.6, .3); look(p, 15.4, -.6, .3); feels(p, 16.6, "clever"); oneEyebrow(p, 18.0); look(r1, 12.5, .8, .2); look(m, 13.2, .8, 0);
  nameSign(*w, {T.x + .75, .70, T.z + .74}, 0, .5);
  filmed(*w, 10.5, 20.4, {{.p = {T.x + .5, 1.75, T.z + 4.9}, .look = {T.x + .2, 1.2, T.z - .5}, .fov = 40, .drift = {.05, 0, -.3}}, {.t = 13.4, .p = {T.x + 1.55, 1.35, T.z + 3.3}, .look = {T.x + 1.7, 1.28, T.z}, .fov = 30, .whip = .5, .drift = {.01, 0, -.16}}, {.t = 17.3, .p = {T.x + 1.9, 1.3, T.z + 2.0}, .look = {T.x + 1.75, 1.24, T.z}, .fov = 27, .whip = .5, .drift = {-.03, 0, -.05}}}); return w; }
/** The beach of all strangers: a queue of boats, and everybody puts his flag into the same sand. */
W strangersShot() {
  auto w = std::make_shared<World>("day"); w->start = 20.4; light(*w, GOLDEN); coast(*w);
  struct Who { const char *n, *flag; double x, t0, t1; const char* mood; }; const Who q[] = {{"spaniard", "spain1500", -2.6, 27.53, 28.97, "angry"}, {"british", "britain", 0, 29.50, 30.70, "calm"}, {"american", "usa", 2.6, 30.75, 32.0, "happy"}};
  for (auto& k : q) { const vec3 to = stand(k.x, -4.6), from = stand(k.x + .6, 2.6); auto a = someone(*w, k.n, from); go(a, 21.2 + .5 * (k.x + 2.6) / 2.6, 25.4 + .2 * k.x, from, to); feels(a, 0, "proud"); talkLine(a, k.t0, k.t1, k.mood); feels(a, k.t1 + .1, "proud"); eyesPop(a, 32.7); flag(*w, to + vec3{.75, 0, .1}, k.flag, 2.7, 1.25, k.t0 + .05); shake(*w, k.t0 + .05, .5, .3); }
  const char* who[] = {"lapulapu", "warrior1", "boatlolo"}; for (int i = 0; i < 3; i++) { auto a = someone(*w, who[i], stand(6.6 + 1.1 * i, -6.4 - .3 * i)); feels(a, 0, "deadpan"); look(a, 27.6, -.9, 0); slowBlink(a, 28.6 + .3 * i, .3); oneEyebrow(a, 30.9 + .1 * i); }
  for (int i = 0; i < 4; i++) { const double x = -12 + 9 * i; afloat(*w, rowboat(i % 2 ? "#8f5f3a" : "#a8713f"), [=](double) { return vec3{x, .0, 8. + 2 * (i % 2)}; }, 90 + 8 * i, .7, i); } afloat(*w, tallShip(*w), [](double t) { return vec3{-16 + .3 * (t - 20), 0, 66}; }, 10, .6);
  slam(*w, bigWord("THE ENTIRE HISTORY", .98, {.face = "#fff3d2", .side = "#c8281e"}), stand(0, -2.7) + vec3{0, 1.24, 0}, 0, 33.75, 1e9, 6); slam(*w, bigWord("OF THE PHILIPPINES", 1.22, {.face = "#ffd23e", .side = "#c8281e"}), stand(0, -2.7), 0, 32.95, 1e9, 6); shake(*w, 33.75, .8, .5);
  nameSign(*w, stand(-4.7, -4.0), .6, .8, .2);
  filmed(*w, 20.4, 37.2, {{.p = {5.5, 2.1, -9.5}, .look = {-3, 1.0, 14}, .fov = 46, .drift = {-.45, 0, .1}}, {.t = 24.0, .p = {.4, 1.5, 3.2}, .look = {0, 1.5, -4.6}, .fov = 42, .whip = .8, .drift = {0, 0, -.1}, .kick = 0}, {.t = 27.45, .p = {-2.6, 1.55, -.6}, .look = {-2.2, 1.6, -4.6}, .fov = 36, .whip = .4, .drift = {0, 0, -.08}}, {.t = 29.45, .p = {.1, 1.55, -.6}, .look = {.35, 1.6, -4.6}, .fov = 36, .whip = .35}, {.t = 30.78, .p = {2.7, 1.55, -.6}, .look = {2.95, 1.6, -4.6}, .fov = 36, .whip = .3},
    {.t = 32.85, .p = {.3, 1.9, 6.2}, .look = {.1, 1.75, -4}, .fov = 46, .whip = .75, .drift = {-.15, .1, .25}, .kick = 0}}); return w; }
}  // namespace
std::vector<Shot> historyPart0() { return {{"h_cockpit", 3.2, cockpitShot}, {"h_camp", 7.3, campShot}, {"h_hut", 9.9, hutShot}, {"h_strangers", 16.8, strangersShot}}; }
