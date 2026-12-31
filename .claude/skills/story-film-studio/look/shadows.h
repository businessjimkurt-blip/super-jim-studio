// SHADOWS: one low sun, and every bolt gets a dark side. Call lowSun() after the place, its mood and breathe(), and before castInto() and windowLight(): they ask where the sun is.
#pragma once
#include "kit.h"

namespace rk::eight {
/** Golden: warm, 22 degrees up. Late: red, 13 degrees. Moon: cold and pale, 28 degrees. Grey: rain and thick cloud, no hard sun, only soft dark places under things. */
enum class Hour { Golden, Late, Moon, Grey };
/** from: where the sun stands, degrees to the right of the camera's back (0 = behind the lens and flat, 65 = best, 90 = from the side, 130 = against the light, negative = left).
 *  size: metres of the crisp shadow box, 0 = from the distance to `at`. dark: 1 = as designed, 0.7 = softer (small children, comedy), 1.3 = harder. up: height of the sun in degrees, 0 = by the hour. */
struct LowSun { Hour hour = Hour::Golden; double from = 65, size = 0, dark = 1, up = 0; };

namespace shadows_ {
// Seen by the shadow maps, never by the lens: alphaTest 2 throws every pixel away, the offset pushes it behind the picture so that it costs next to nothing.
inline Surf unseenSurf() { return {.pattern = Pat::None, .side = Side::Double, .alphaTest = 2, .depthWrite = false, .unlit = true, .fog = false, .offset = 1e7, .colorWrite = false}; }
inline Mat unseenMat() { static Mat m = uniqueMat("#000000", unseenSurf()); return m; }
inline void walk(const N& n, const std::function<void(const N&)>& f) { f(n); for (auto& k : n->kids) walk(k, f); }
inline void flat(Geometry& g, vec2 a, vec2 b, double ta, double tb) { vec2 d = b - a; const double l = std::max(1e-9, length(d)); const vec2 q{-d.y / l / 2, d.x / l / 2}; auto v = [](vec2 p) { return vec3{p.x, p.y, 0}; }; g.quad(v(a - q * ta), v(b - q * tb), v(b + q * tb), v(a + q * ta)); }
inline void leaf(Geometry& g, vec2 p, double len, double wide, double a) { const vec3 u{std::cos(a) * len / 2, std::sin(a) * len / 2, 0}, v{-std::sin(a) * wide / 2, std::cos(a) * wide / 2, 0}, c{p.x, p.y, 0}; g.quad(c - u, c - v, c + u, c + v); }
}  // namespace shadows_

/** The crisp shadow box, tight round the action. size: metres; a film picture of a person needs 4, a close-up of bolts 1. Everything outside falls back to the wide map. */
inline void crispBox(World& w, vec3 at, double size) { w.nearShadow = {at, size, 90, clamp(size * 0.0012, 0.0022, 0.009)}; }

/** One low sun for the whole scene, seen from eye toward at: light and dark sides, long shadows, both shadow maps, the light on faces. */
inline void lowSun(World& w, vec3 eye, vec3 at, LowSun o = {}) {
  struct Light { double up; Tone sun, amb, side, bounce; FaceLight face; std::array<std::string, 3> sky; };
  static const Light all[] = {
    {22, {"#ffb469", 7.6}, {"#7d92ea", 0.72}, {"#9694d6", 0.46}, {"#c08050", 0.34}, {"#fff3e0", "#b08aa6", 0.85, 0.42, "#4a3f78", "#b49ac0"}, {"#4f7fb8", "#8fb0cf", "#f6d9ae"}},
    {13, {"#ff8a4c", 9.0}, {"#6f7ee6", 0.68}, {"#8276d0", 0.40}, {"#a8586a", 0.32}, {"#ffe6cf", "#a07aa8", 0.85, 0.46, "#40306e", "#a58cc0"}, {"#46508f", "#a77f9f", "#f7b483"}},
    {28, {"#a9c0ff", 2.6}, {"#5068c0", 0.78}, {"#5466b0", 0.52}, {"#454f86", 0.36}, {"#e4e9f8", "#7f8cc4", 0.85, 0.46, "#1f2660", "#93a0d4"}, {"#101a38", "#1a2850", "#34456e"}},
    {58, {"#c3cee0", 1.1}, {"#93a6c8", 1.45}, {"#8a9aba", 0.62}, {"#5a6880", 0.24}, {"#eef0f4", "#9da9c6", 0.8, 0.3, "#4a5a8a", "#cfd4e2"}, {"#4f5f78", "#6c7d95", "#98a6b8"}}};
  const Light& l = all[(int)o.hour]; Look& L = w.look; const double e = rad(o.up > 0 ? o.up : l.up), a = std::atan2(eye.x - at.x, eye.z - at.z) + rad(o.from), fill = (1 + 0.45 * smoothstep(90, 130, std::fabs(o.from))) / std::max(0.2, o.dark);   // against the light we look at the dark sides only: a little more fill
  w.sun({std::sin(a) * std::cos(e), std::sin(e), std::cos(a) * std::cos(e)}); L.sun = l.sun; L.amb = l.amb; L.side = l.side; L.bounce = l.bounce; L.amb.k *= fill; L.side.k *= fill; L.bounce.k *= fill; L.face = l.face; L.sky = l.sky; if (o.hour == Hour::Grey) L.ao = std::max(L.ao, 2.0);
  crispBox(w, at, o.size > 0 ? o.size : clamp(1.7 * length(eye - at), 0.8, 16)); w.farShadow = {{at.x, 0, at.z}, 60, 220, 0.009}; if (o.hour == Hour::Grey) { w.nearShadow.soft = 0.06; w.farShadow.soft = 0.05; }
}

/** The crisp box goes where the lens looks, `ahead` metres in front of it. For flights and rides. The size stays the same all through the shot: that keeps the edges still. */
inline void shadowFollows(World& w, double ahead, double size) { crispBox(w, {}, size); w.lateTick([=](double, World& q) { q.nearShadow.at = q.cam.pos + q.cam.forward() * ahead; }); }
/** The crisp box rides along with a thing (its origin plus off). */
inline void shadowFollows(World& w, N thing, double size, vec3 off = {}) { crispBox(w, {}, size); Node* n = thing.get(); w.lateTick([=](double, World& q) { q.nearShadow.at = n->world.point(off); }); }

/** Small things throw a shadow from their very foot on: bolts, coins, buttons, lettering. The engine forgives the first 12 mm behind a thing; this wins 9 of them back. Call it on the finished (baked) node, for close-ups. */
inline void tinyShadows(World& w, N thing) {
  std::vector<N> l; shadows_::walk(thing, [&](const N& n) { if (n->geo && n->cast && n->mat && n->mat->s.blend == Blend::Opaque) l.push_back(n); });
  for (auto& n : l) { N g = mesh(n->geo, shadows_::unseenMat()); g->inst = n->inst; g->order = 99; g->dynamic = true; n->cast = false; Node *a = n.get(), *b = w.add(g); w.lateTick([=](double, World& q) { b->local = mat4::translate(q.sunDir * 0.009) * a->world; b->visible = a->visible; }); }
}

/** Turns any freshly built thing (a real tree, a jeep) into a shadow without a body. */
inline N unseen(N thing) { shadows_::walk(thing, [](const N& n) { if (n->mat) { n->mat = shadows_::unseenMat(); n->order = 99; n->cast = true; } }); return thing; }

/** Flat, bodiless shadow makers, standing on y = 0: "tree" "palm" "pole" (with wires) "flags" (banderitas on a string). h = metres high. */
inline N shade(const std::string& kind, double h, int seed = 1) {
  using namespace shadows_; auto g = geometry(); rng r(seed);
  if (kind == "tree") { flat(*g, {0, 0}, {0.06 * h, 0.62 * h}, 0.07 * h, 0.035 * h); for (int i = 0; i < 7; i++) { const double a = 0.35 + i * 0.4 + 0.2 * r(), l = h * (0.24 + 0.12 * r()); const vec2 b{0.05 * h, h * (0.46 + 0.02 * i)}, t{b.x + std::cos(a) * l, b.y + std::sin(a) * l * 0.8}; flat(*g, b, t, 0.025 * h, 0.008 * h); for (int k = 0; k < 70; k++) { const double d = 0.15 * h * std::sqrt(r()), q = 6.283 * r(); leaf(*g, {t.x + d * std::cos(q), t.y + d * std::sin(q)}, h * (0.03 + 0.025 * r()), h * 0.018, 3.14 * r()); } } }
  else if (kind == "palm") { flat(*g, {0, 0}, {0.05 * h, 0.9 * h}, 0.045 * h, 0.028 * h); for (int i = 0; i < 9; i++) { const double a = -0.35 + i * 0.48 + 0.15 * r(), l = h * (0.34 + 0.08 * r()); vec2 p{0.05 * h, 0.9 * h}; for (int k = 0; k < 12; k++) { const double u = k / 12., b = a - (std::cos(a) > 0 ? 1.3 : -1.3) * u; const vec2 n{p.x + std::cos(b) * l / 12, p.y + std::sin(b) * l / 12}; flat(*g, p, n, 0.008 * h, 0.006 * h); for (int s : {-1, 1}) leaf(*g, n, l * 0.42 * (1 - 0.6 * u), 0.018 * h, b + s * 0.9); p = n; } } }
  else if (kind == "pole") { flat(*g, {0, 0}, {0, h}, 0.24, 0.18); flat(*g, {-0.8, h * 0.93}, {0.8, h * 0.93}, 0.12, 0.12); for (int s : {-1, 1}) for (double x : {-0.7, 0.0, 0.7}) for (int i = 0; i < 10; i++) { auto y = [&](double u) { return h * 0.94 - 2.4 * u * (1 - u) - 0.1 * x; }; flat(*g, {x + s * 1.4 * i, y(i / 10.)}, {x + s * 1.4 * (i + 1), y((i + 1) / 10.)}, 0.035, 0.035); } }
  else if (kind == "flags") { for (int i = -16; i < 16; i++) { auto y = [&](double x) { return h - 0.7 + 0.7 * (x / 4) * (x / 4); }; const double x = i * 0.25; flat(*g, {x, y(x)}, {x + 0.25, y(x + 0.25)}, 0.02, 0.02); g->quad({x + 0.03, y(x), 0}, {x + 0.12, y(x) - 0.3, 0}, {x + 0.13, y(x) - 0.3, 0}, {x + 0.22, y(x), 0}); } }
  else { fprintf(stderr, "shadows: no shade called %s. Have: tree palm pole flags\n", kind.c_str()); exit(1); }
  N n = mesh(g, unseenMat()); n->order = 99; return n;
}
/** Something outside the picture throws its shadow in: the point `height` metres up on the thing falls on `spot` (on the ground or on a wall). sway: radians, for leaves and flags. */
inline Node* castInto(World& w, N thing, vec3 spot, double height, double ground = 0, double sway = 0) {
  const vec3 s = w.sunDir; const vec3 at = spot + s * ((ground + height - spot.y) / std::max(0.1, s.y)); const quat face = quat::axis({0, 1, 0}, std::atan2(s.x, s.z)); N g = group({thing}); g->pos = {at.x, ground, at.z}; g->rot = face; shadows_::walk(g, [](const N& n) { n->dynamic = true; }); Node* q = w.add(g);
  if (sway > 0) w.tick([=](double t, World&) { q->rot = face * quat::axis({0, 0, 1}, sway * (0.6 * std::sin(t * 1.3 + at.x) + 0.3 * std::sin(t * 2.9) + 0.1 * std::sin(t * 6.1))); }); return q;
}
/** A room where the sun comes only through a window: a bright patch with the bars in it falls on spot, all else is in the shade. The room's own walls must not cast. */
inline Node* windowLight(World& w, vec3 spot, double wide = 1.3, double high = 1.7, int across = 4, int down = 2, double away = 7) {
  auto g = geometry(); const double B = 16, x = wide / 2, y = high / 2; for (int s : {-1, 1}) { shadows_::flat(*g, {s * (x + B / 2), -B}, {s * (x + B / 2), B}, B, B); shadows_::flat(*g, {-x, s * (y + B / 2)}, {x, s * (y + B / 2)}, B, B); }
  w.nearShadow.soft = std::min(w.nearShadow.soft, 0.0035); for (int i = 1; i < across; i++) shadows_::flat(*g, {-x + wide * i / across, -y}, {-x + wide * i / across, y}, 0.05, 0.05); for (int i = 1; i < down; i++) shadows_::flat(*g, {-x, -y + high * i / down}, {x, -y + high * i / down}, 0.06, 0.06);
  N n = mesh(g, shadows_::unseenMat(), spot + w.sunDir * away, quat::axis({0, 1, 0}, std::atan2(w.sunDir.x, w.sunDir.z)) * quat::axis({1, 0, 0}, -std::asin(w.sunDir.y))); n->order = 99; n->dynamic = true; return w.add(n);
}

/** A drawn person throws his real outline, on the ground, on walls and on cars, instead of the engine's capsule on the ground. Call after person() or live(). */
inline void bodyShadow(World& w, std::shared_ptr<Actor> a) {
  Surf s = shadows_::unseenSurf(); s.alphaTest = 0.5; Mat m = uniqueMat("#000000", s); Node *q[2], *n = a->node.get();   // the whole outline a step behind him, so that it does not darken his own drawing; and his shins right at the shoes, so that there is no gap
  for (int i = 0; i < 2; i++) { const float top = i ? 0.26f : 1; auto g = planeGeo(1, 1); for (auto& v : g->v) v.uv[1] *= top, v.p[1] = v.uv[1] - 0.5f; N c = mesh(g, m); c->order = 99; c->dynamic = true; c->visible = false; q[i] = w.add(c); }
  w.lateTick([=](double, World& W) { q[0]->visible = q[1]->visible = false; const mat4 turn = mat4::rotate(quat::axis({0, 1, 0}, std::atan2(W.sunDir.x, W.sunDir.z))); for (auto& k : n->kids) { if (k->mat && k->mat->special == 2) k->mat->s.opacity = 0; if (!k->geo) for (auto& p : k->kids) if (p->mat && p->mat->special == 1 && p->mat->s.map && p->local && !q[0]->visible) { m->s.map = p->mat->s.map; const vec3 at = (n->world * k->matrix()).position(); for (int i = 0; i < 2; i++) { q[i]->visible = n->visible; q[i]->local = mat4::translate(at - W.sunDir * (i ? 0.03 : 0.24)) * turn * *p->local; } } } });
}

/** Soft dark place where a thing stands on the ground, if ambient occlusion is not enough (cars, pots, furniture; people have one). wide along x, deep along z, k = 0..1. Hang it on the thing if that moves. */
inline N contact(vec3 at, double wide, double deep, double k = 0.6) {
  const double e = std::min(wide, deep) * 0.5, W = wide + e, D = deep + e; Tex t = tex(96, 96, [=](Canvas& c) { c.fillStyle("#fff"); c.fillRect(0, 0, 96, 96); for (int y = 0; y < 96; y++) for (int x = 0; x < 96; x++) { const double dx = std::max(0.0, std::fabs((x + 0.5) / 96 - 0.5) * W - wide / 2 + e / 2), dz = std::max(0.0, std::fabs((y + 0.5) / 96 - 0.5) * D - deep / 2 + e / 2), v = 1 - smoothstep(0, 1, std::hypot(dx, dz) / e); char h[40]; snprintf(h, 40, "rgba(18,14,34,%.3f)", k * v); c.fillStyle(h); c.fillRect(x, y, 1, 1); } });
  N n = plane(W, D, uniqueMat("#ffffff", {.pattern = Pat::None, .map = t, .blend = Blend::Multiply, .depthWrite = false, .unlit = true, .fog = false, .offset = -3}), at + vec3{0, 0.012, 0}, {-PI / 2, 0, 0}); n->order = 1; return n;
}
}  // namespace rk::eight
