// Crying at full force: an outburst cut into seven short shots (see story/drama.md). Order, facts, the turn, the collapse, the silence.
// New in the acting: faces rage, wail, plead, cry, holdback; talk "cry" and "sobbing"; .tears (tracks on the cheeks), .sob (the body jerks).
#include "world/studio.h"
using namespace rk::eight;

namespace {
using V = vec3;
A who(World& w, const char* n, V at, const char* face = "content", double yaw = 0) { auto a = person(w, n, at); a->key({.t = 0, .dur = 0, .face = face, .pose = "relaxed", .yaw = yaw}); return a; }
/** A room of our own: back wall with a window, side walls, ceiling. None of it keeps the sun out. */
void sala(World& w, const char* paint_, const char* trim, double winX = -1.3, bool tiles = false) {
  Mat wl = plaster(paint_, 0.35), wood = surf(trim, {.pattern = Pat::Planks, .w = 1.4, .h = 0.14}); const double H = 2.9, z = -1.9, a = winX - 0.45, b = winX + 0.45; N g = group();
  w.add(box({8, 0.2, 9}, {0, -0.1, 1.2}, tiles ? surf("#c9bfae", {.pattern = Pat::Paving, .w = 0.45, .h = 0.45, .rough = 0.35, .env = 0.12}) : surf("#94704e", {.pattern = Pat::Planks, .w = 1.8, .h = 0.17})));
  g->add(slab({-2.6, 0, z - 0.15}, {a, H, z}, wl)); g->add(slab({b, 0, z - 0.15}, {2.6, H, z}, wl)); g->add(slab({a, 0, z - 0.15}, {b, 1.25, z}, wl)); g->add(slab({a, 2.2, z - 0.15}, {b, H, z}, wl)); fitted(g, 2);
  for (int k : {-1, 1}) { N s = group({box({9, H, 0.1}, {0, 0, 0}, wl)}); s->pos = {k * 2.55, H / 2, 2.55}; s->rot = euler(0, PI / 2, 0); g->add(s); g->add(slab({k * 2.48 - 0.03, 0, z}, {k * 2.48 + 0.03, 0.13, 6}, wood)); }
  g->add(slab({-2.5, 0, z}, {2.5, 0.13, z + 0.04}, wood)); g->add(slab({-2.6, H, z - 0.1}, {2.6, H + 0.1, 6}, surf("#b99a72", {.pattern = Pat::Planks, .w = 3, .h = 0.2}))); for (int i = 0; i < 6; i++) g->add(slab({-2.5, H - 0.13, -1.3 + i}, {2.5, H, -1.2 + i}, wood));
  for (double x : {a, winX, b}) g->add(softSlab({x - 0.03, 1.22, z - 0.03}, {x + 0.03, 2.23, z + 0.05}, wood)); for (double y : {1.25, 1.72, 2.2}) g->add(softSlab({a - 0.05, y - 0.03, z - 0.03}, {b + 0.05, y + 0.03, z + 0.05}, wood));
  g->add(box({40, 24, 0.2}, {0, 6, -26}, surf("#a9d3ea", {.emit = 0.55}))); g->add(box({30, 0.2, 20}, {0, -0.5, -12}, surf("#8fb04c", {.pattern = Pat::Grass}))); g->add(kubo({winX - 2.2, -0.4, -16}, 2)); g->add(tree({winX + 1, -0.4, -10}, 3.8, 5)); g->add(banana({winX - 0.3, -0.4, -5}, 1.4, 6)); w.add(bake(g));
}
Tex plate(const std::string& a, const std::string& b, const char* ground, const char* ink) { return tex(512, 320, [=](Canvas& c) { c.fillStyle(Rgba(ground)); c.fillRect(0, 0, 512, 320); c.strokeStyle(Rgba(ink)); c.lineWidth(10); c.strokeRect(16, 16, 480, 288); c.textAlign("center"); c.fillStyle(Rgba(ink)); c.font("BarlowCondensed-ExtraBold", 78); c.fillText(a, 256, 116); c.font("Anton-Regular", 118); c.fillText(b, 256, 254); }); }
/** Outside: a yard with a village round it. */
void barangay(World& w, const char* ground = "#b3a794") {
  N s = group(); s->add(box({90, 0.2, 60}, {0, -0.1, -8}, surf(ground, {.pattern = Pat::Paving, .w = 0.9, .h = 0.9, .grime = 0.5}))); s->add(box({700, 0.3, 700}, {0, -0.3, 0}, surf("#7d9a4c", {.pattern = Pat::Grass})));
  for (int i = 0; i < 7; i++) { const double x = -18 + i * 6; s->add(i % 3 == 0 ? hut({x, 0, -12}, "#e3a98f", "#5f7f8a") : i % 3 == 1 ? kubo({x, 0, -13}, i) : tree({x, 0, -11}, 5, i)); s->add(palm({x + 2.5, 0, -15}, 6 + i % 3, i + 2)); s->add(tree({x + 1, 0, -21}, 7, i + 9)); }
  for (int i = 0; i < 3; i++) s->add(pole({-14. + i * 12, 0, -8.6}, 12)); for (int i = 0; i < 7; i++) { N m = mesh(sphereGeo(1, 24, 14), surf(i % 2 ? "#7d9fc0" : "#8fb0cc"), {-120. + i * 40, -10, -150}); m->scl = {60, 26, 20}; s->add(m); } w.add(bake(s)); clouds(w);
}
void clap(A a, V mid, double t0, double t1) { for (double t = t0; t < t1; t += 0.36) { a->key({.t = t, .dur = 0.13, .gripL = mid + V{-0.13, 0, 0.12}, .gripR = mid + V{0.13, 0, 0.12}}); a->key({.t = t + 0.18, .dur = 0.12, .gripL = mid + V{-0.035, 0.015, 0.12}, .gripR = mid + V{0.035, 0.015, 0.12}}); } }
void glide(World& w, std::vector<Stop> s, double end, bool fly = true) { w.camera = steady(take(s, end, fly), end, fly ? 2.2 : 1.15); }
const V BOX{0.10, 0.90, 0.10};                          // the forbidden thing: a dented red lunch box on the table
const V HERO{-0.62, 0, -0.12}, MAN{0.92, 0, -0.10};
N lunchBox() { Mat r = surf("#c8202a", {.rough = 0.4, .metal = 0.15, .local = true}), g = surf("#c9ced2", {.rough = 0.3, .metal = 0.4, .local = true}); return group({softBox({0.30, 0.17, 0.17}, {0, 0, 0}, r), softBox({0.31, 0.02, 0.18}, {0, 0.03, 0}, g), softBox({0.03, 0.05, 0.02}, {0, 0.03, 0.09}, g), mesh(torusGeo(0.055, 0.010, 8, 24), g, {0, 0.09, 0})}); }
struct Set { W w; A hero, man, a, b; Node* box; };
Set room_() {
  Set s; s.w = world(ROOM, {-0.5, 0.5, 0.8}); sala(*s.w, "#8fa3a0", "#4d6a68", -1.5); s.w->look.expo *= 0.98; N st = group(); Mat wood = oldWood(0.35, 4, "#8a5a38");
  st->add(fitted(softBox({1.5, 0.06, 0.62}, {0.12, 0.78, 0.10}, wood))); for (double x : {-0.55, 0.79}) for (double z : {-0.13, 0.33}) st->add(softBox({0.07, 0.76, 0.07}, {x, 0.38, z}, wood)); s.w->add(bake(st));
  s.w->lamps = {{{0.1, 2.2, 0.7}, hex("#ffc27a"), 2.1, 5}}; N b = lunchBox(); moving(b); b->pos = BOX; s.box = s.w->add(b);
  s.hero = who(*s.w, "jepoy", HERO, "stern", 0.5); s.man = who(*s.w, "tatay", MAN, "tired", -0.5); s.a = who(*s.w, "tindera", {1.55, 0, -0.75}, "suspicious", -0.4); s.b = who(*s.w, "binata", {0.30, 0, -1.05}, "tired", -0.2); return s;
}
void look1(Set& s, double t) { for (A q : {s.a, s.b}) q->key({.t = t, .dur = 0.5, .face = "sad", .gaze = vec2{0.2, 0.95}, .yaw = 0.35, .pitch = 0.6}); }
// 1 a hand goes to the box. "Bitawan mo 'yan!"
W orderShot() { auto s = room_(); s.man->key({.t = 0.1, .dur = 0.7, .gaze = vec2{-0.6, 0.8}, .gripL = BOX + V{0.17, 0.08, 0.06}}); s.hero->key({.t = 0, .dur = 0, .gaze = vec2{0.8, 0.7}});
  s.hero->key({.t = 1.0, .dur = 0.10, .face = "rage", .gaze = vec2{0.95, 0}, .yaw = 0.6, .shake = 0.8, .talk = "cry", .pop = 1, .tears = 0.45, .sob = 0.25}); s.hero->key({.t = 1.0, .dur = 0.18, .ease = "back", .lean = 9, .gripR = BOX + V{-0.12, 0.10, 0.08}}); s.man->key({.t = 1.16, .dur = 0.1, .face = "shock", .gaze = vec2{-0.9, 0}, .gripL = MAN + V{-0.22, 1.1, 0.2}, .pop = 1}); for (A q : {s.a, s.b}) q->key({.t = 1.25, .dur = 0.12, .face = "surprised", .gaze = vec2{-0.8, 0}, .pop = 0.7});
  glide(*s.w, {{.t = 0, .p = {0.55, 1.42, 2.15}, .look = V{0.16, 1.14, -0.15}, .fov = 62}, {.t = 2.7, .p = {0.34, 1.40, 1.85}, .look = V{-0.06, 1.16, -0.15}, .fov = 61}}, 2.7, false); finish(*s.w); return s.w; }
// 2 his face: facts, one arm throw each
W factsShot() { auto s = room_(); s.man->node->visible = true; auto& h = s.hero; h->key({.t = 0, .dur = 0, .face = "rage", .gaze = vec2{0.9, 0}, .yaw = 0.5, .shake = 0.9, .talk = "cry", .tears = 0.8, .sob = 0.45});
  for (int i = 0; i < 3; i++) { const double t = 0.25 + i * 0.95; h->key({.t = t, .dur = 0.14, .ease = "back", .face = i % 2 ? "rage" : "wail", .tilt = i % 2 ? 7.0 : -7.0, .lean = i % 2 ? 7.0 : 3.0, .gripR = i % 2 ? HERO + V{0.50, 1.02, 0.22} : HERO + V{0.44, 0.76, 0.25}}); }
  glide(*s.w, {{.t = 0, .p = {-0.02, 1.36, 1.15}, .look = V{-0.52, 1.26, -0.1}, .fov = 52}, {.t = 3.1, .p = {-0.22, 1.33, 0.92}, .look = V{-0.56, 1.27, -0.1}, .fov = 52}}, 3.1, false); finish(*s.w); return s.w; }
// 3 the guilty ones look away
W guiltyShot() { auto s = room_(); for (A q : {s.a, s.b, s.man}) q->key({.t = 0, .dur = 0, .face = "surprised", .gaze = vec2{-0.8, 0}}); look1(s, 0.5); s.man->key({.t = 0.9, .dur = 0.5, .face = "holdback", .gaze = vec2{0.3, 0.9}, .yaw = 0.3, .pitch = 0.6, .tears = 0.25}); s.a->key({.t = 0.9, .dur = 0.4, .gripL = V{1.52, 1.33, -0.55}});
  glide(*s.w, {{.t = 0, .p = {0.35, 1.42, 1.25}, .look = V{0.96, 1.24, -0.5}, .fov = 58}, {.t = 2.3, .p = {0.52, 1.40, 1.12}, .look = V{1.0, 1.24, -0.5}, .fov = 57}}, 2.3, false); finish(*s.w); return s.w; }
// 4 from the box, low: he shouts over it
W boxShot() { auto s = room_(); auto& h = s.hero; h->key({.t = 0, .dur = 0, .face = "wail", .at = V{-0.36, 0, -0.35}, .gaze = vec2{0.6, 0.7}, .yaw = 0.3, .shake = 1, .talk = "cry", .tears = 1, .sob = 0.6}); h->key({.t = 0, .dur = 0, .gripL = BOX + V{-0.15, 0.05, 0.06}, .gripR = BOX + V{0.10, 0.09, 0.07}}); h->key({.t = 1.2, .dur = 0.14, .ease = "back", .face = "rage", .tilt = 8}); h->key({.t = 2.1, .dur = 0.14, .ease = "back", .face = "wail", .tilt = -6}); look1(s, 0);
  glide(*s.w, {{.t = 0, .p = {0.42, 1.02, 1.12}, .look = V{-0.10, 1.16, -0.2}, .fov = 56}, {.t = 2.9, .p = {0.16, 0.98, 1.10}, .look = V{-0.16, 1.17, -0.2}, .fov = 56}}, 2.9, false); finish(*s.w); return s.w; }
// 5 the whole room, he is small. "Kayo... ako. Ako rin."
W smallShot() { auto s = room_(); auto& h = s.hero; h->key({.t = 0, .dur = 0, .face = "rage", .gaze = vec2{0.9, 0}, .yaw = 0.5, .talk = "cry", .tears = 1, .sob = 0.5, .gripR = HERO + V{0.55, 1.1, 0.2}}); h->key({.t = 1.0, .dur = 0.2, .face = "plead", .talk = "off"}); h->key({.t = 1.2, .dur = 0.7, .gaze = vec2{0, 0.9}, .pitch = 0.6, .sob = 0.8, .gripR = HERO + V{0.16, 0.95, 0.25}}); look1(s, 0); s.man->key({.t = 0, .dur = 0, .face = "sad", .gaze = vec2{0.2, 0.9}, .pitch = 0.6});
  glide(*s.w, {{.t = 0, .p = {0.42, 1.75, 2.75}, .look = V{0.22, 1.12, -0.3}, .fov = 60}, {.t = 2.6, .p = {0.16, 1.68, 2.6}, .look = V{0.16, 1.12, -0.3}, .fov = 60}}, 2.6, false); finish(*s.w); return s.w; }
// 6 very close, and stay: the smallest sentence
W smallestShot() { auto s = room_(); auto& h = s.hero; h->key({.t = 0, .dur = 0, .face = "plead", .gaze = vec2{0.4, 0.5}, .yaw = 0.2, .pitch = 0.3, .talk = "sobbing", .tears = 1, .sob = 0.9}); h->key({.t = 1.3, .dur = 0.3, .face = "cry", .gaze = vec2{0.1, 0.2}, .talk = "off"}); h->key({.t = 2.2, .dur = 0.5, .face = "wail", .mouth = "quiver", .tilt = 7}); h->key({.t = 3.6, .dur = 0.5, .face = "cry", .gaze = vec2{0.3, 0.8}, .sob = 0.45});
  glide(*s.w, {{.t = 0, .p = {-0.30, 1.34, 0.86}, .look = V{-0.56, 1.30, -0.1}, .fov = 50}, {.t = 4.6, .p = {-0.44, 1.32, 0.68}, .look = V{-0.59, 1.31, -0.1}, .fov = 49}}, 4.6, false); finish(*s.w); return s.w; }
}
RK_SCENE(breakdown) { return joinShots({{"order", 2.7, orderShot}, {"facts", 3.1, factsShot}, {"guilty", 2.3, guiltyShot}, {"box", 2.9, boxShot}, {"small", 2.6, calm(smallShot)}, {"smallest", 4.6, calm(smallestShot)}}); }
