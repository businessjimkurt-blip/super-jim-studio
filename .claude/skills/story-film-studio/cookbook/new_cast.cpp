// The new cast (world/cast.h) in the street: twenty people, every one known by the outline alone, then ten strangers mixed from parts. Also shows how to line up a crowd and let a reaction run through it.
#include "world/studio.h"
using namespace rk::eight;

namespace {
using V = vec3;
/** Outside: a yard with a village round it. */
void barangay(World& w, const char* ground = "#b3a794") {
  N s = group(); s->add(box({90, 0.2, 60}, {0, -0.1, -8}, surf(ground, {.pattern = Pat::Paving, .w = 0.9, .h = 0.9, .grime = 0.5}))); s->add(box({700, 0.3, 700}, {0, -0.3, 0}, surf("#7d9a4c", {.pattern = Pat::Grass})));
  for (int i = 0; i < 7; i++) { const double x = -18 + i * 6; s->add(i % 3 == 0 ? hut({x, 0, -12}, "#e3a98f", "#5f7f8a") : i % 3 == 1 ? kubo({x, 0, -13}, i) : tree({x, 0, -11}, 5, i)); s->add(palm({x + 2.5, 0, -15}, 6 + i % 3, i + 2)); s->add(tree({x + 1, 0, -21}, 7, i + 9)); }
  for (int i = 0; i < 3; i++) s->add(pole({-14. + i * 12, 0, -8.6}, 12)); for (int i = 0; i < 7; i++) { N m = mesh(sphereGeo(1, 24, 14), surf(i % 2 ? "#7d9fc0" : "#8fb0cc"), {-120. + i * 40, -10, -150}); m->scl = {60, 26, 20}; s->add(m); } w.add(bake(s)); clouds(w);
}
void glide(World& w, std::vector<Stop> s, double end) { w.camera = steady(take(s, end, false), end, 1.15); }
/** Ten people side by side, the small ones in front. The camera glides past, and everyone reacts when it comes to them. */
W row(const std::vector<std::string>& names, const std::vector<std::string>& faces) {
  auto w = world(GOLD, {-0.5, 0.62, 0.8}); barangay(*w); const int n = (int)names.size(); const double gap = 0.80, T = 7;
  for (int i = 0; i < n; i++) { const double x = (i - (n - 1) / 2.0) * gap, t = 0.35 + 5.6 * i / (n - 1.0); const bool kid = looks().at(names[i]).h < 0.7; auto a = person(*w, names[i], {x, 0, kid ? 0.32 : i % 2 ? -0.12 : 0.05});
    a->key({.t = 0, .dur = 0, .face = i % 3 ? "content" : "deadpan", .pose = "relaxed", .gaze = vec2{-0.6, 0}, .yaw = -0.45}); a->key({.t = t, .dur = 0.45, .gaze = vec2{0, 0}, .yaw = 0.05}); a->key({.t = t + 0.25, .dur = 0.2, .ease = "back", .face = faces.empty() ? "content" : faces[i], .tilt = i % 2 ? 5.0 : -5.0, .pop = 0.8}); if (faces.empty()) feel(a, names[i], t + 0.25, i % 5 == 3 ? "fear" : i % 5 == 1 ? "anger" : "joy"); a->key({.t = t + 1.6, .dur = 0.6, .yaw = 0.4, .tilt = 0}); }
  const double e = (n - 1) / 2.0 * gap; glide(*w, {{.t = 0, .p = {-e + 0.25, 1.35, 3.0}, .look = V{-e + 0.45, 1.12, 0}, .fov = 50}, {.t = T, .p = {e - 0.25, 1.35, 3.0}, .look = V{e - 0.45, 1.12, 0}, .fov = 50}}, T); finish(*w); return w; }
W one() { return row({"paolo", "nanay_luz", "tatay_ben", "bunso", "jun", "mika", "boss_victor", "lola_nena", "rey", "aling_pasing"}, {"cheerful", "happy", "grin", "surprised", "laugh", "cheerful", "stern", "happy", "smug", "shock"}); }
W two() { return row({"guard_tony", "trixie", "lolo_ambo", "ningning", "marlon", "sir_ramil", "joy", "boknoy", "mang_tino", "dong"}, {"stern", "smug", "happy", "cheerful", "laugh", "nervous", "happy", "grin", "surprised", "cheerful"}); }
W three() { return row(crowd(10, 7), {}); }
}
RK_SCENE(new_cast) { return joinShots({{"one", 7, one}, {"two", 7, two}, {"three", 7, three}}); }
