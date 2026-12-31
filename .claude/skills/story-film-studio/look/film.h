// FILM: blur the fast parts, let the lights glow, finish the picture. People and faces are never blurred: do not hand them to these functions.
// The renderer knows no motion blur. A fast thing is drawn as see-through copies spread over the time the shutter is open (1/60 s); a slow one is left alone.
#pragma once
#include "kit.h"

namespace rk::eight {
namespace film_ {
constexpr double OPEN = 1 / 60.;   // seconds the shutter is open, centred on t
using At = std::function<mat4(double t, double dt)>;   // the node's own matrix at t + dt
struct Part { N node, ghost; Mat body, veil; mat4 rel; std::vector<mat4> inst; double thick, op; Blend blend; bool depth, cast; };
inline Mat twin(const Mat& m) { auto q = std::make_shared<Material>(*m); q->id = materialCount++; q->s.local = true; return q; }   // materials are shared, so a fading one has to be its own
inline double thickness(const Geometry& g) {   // 4 x volume / surface: the width of a pole, the wall of a house
  double V = 0, S = 0; for (size_t k = 0; k + 2 < g.i.size(); k += 3) { auto p = [&](int j) { auto& q = g.v[g.i[k + j]].p; return vec3{q[0], q[1], q[2]}; }; const vec3 a = p(0), n = cross(p(1) - a, p(2) - a); V += dot(a, n) / 6; S += length(n) / 2; } return S > 0 ? 4 * std::fabs(V) / S : 0; }
inline void live(Node* n) { n->dynamic = true; for (auto& k : n->kids) live(k.get()); }
/** from, full: how far it moves across the picture while the shutter is open, in radians, where the smear begins and where it is complete (1 degree = 0.017). */
inline void shutter(World& w, N n, At at, int copies, double from, double full, bool ride) {
  live(n.get()); auto parts = std::make_shared<std::vector<Part>>(); vec3 lo{1e9, 1e9, 1e9}, hi = lo * -1;
  std::function<void(const N&, const mat4&)> walk = [&](const N& q, const mat4& rel) {
    if (q->geo && q->mat && !q->mat->special) { Part p{q, nullptr, twin(q->mat), twin(q->mat), rel, q->inst, thickness(*q->geo), q->mat->s.opacity, q->mat->s.blend, q->mat->s.depthWrite, q->cast}; if (p.inst.empty()) p.inst.push_back({});
      q->mat = p.body; Surf& s = p.veil->s; if (p.blend == Blend::Opaque) s.blend = Blend::Alpha; s.depthWrite = false; s.env = 0; s.offset -= 2; p.ghost = mesh(q->geo, p.veil); p.ghost->cast = false; p.ghost->order = q->order; p.ghost->local = rel; p.ghost->dynamic = true; p.ghost->visible = false; for (int k = 0; k < copies; k++) p.ghost->instCol.insert(p.ghost->instCol.end(), q->instCol.begin(), q->instCol.end());
      for (auto& i : p.inst) for (auto& v : q->geo->v) { const vec3 c = (rel * i).point({v.p[0], v.p[1], v.p[2]}); for (int k = 0; k < 3; k++) { lo[k] = std::min(lo[k], c[k]); hi[k] = std::max(hi[k], c[k]); } } parts->push_back(p); }
    for (auto& k : q->kids) walk(k, rel * k->matrix()); };
  walk(n, {}); if (parts->empty()) return; for (auto& p : *parts) n->add(p.ghost); Node* me = n.get();
  w.lateTick([=](double t, World& q) {
    const mat4 W = me->world, P = W * inverse(me->matrix()), back = inverse(W); const vec3 eye = q.cam.pos, e = back.point(eye), near{clamp(e.x, lo.x, hi.x), clamp(e.y, lo.y, hi.y), clamp(e.z, lo.z, hi.z)};
    auto lens = [&](double dt) { Camera c = q.cam; if (q.camera) q.camera(t + dt, c); return c; }; const Camera c0 = lens(0), ca = lens(-OPEN / 2), cb = lens(OPEN / 2); const bool follow = ride && length(ca.pos - cb.pos) < 1 && dot(ca.forward(), cb.forward()) > 0.97;   // a cut is not a movement
    auto put = [&](double dt) { mat4 D; if (follow) { const Camera c = lens(dt); D = mat4::compose(c0.pos, c0.rot, {1, 1, 1}) * inverse(mat4::compose(c.pos, c.rot, {1, 1, 1})); } return back * D * P * at(t, dt); };   // place at t + dt as the lens sees it, in the node's own space
    const mat4 A = put(-OPEN / 2), B = put(OPEN / 2); double turn = 0, far = 0; const double ty = 1.1 * std::tan(q.cam.fov * PI / 360), tx = ty * 9 / 16; int out[5] = {};   // out: corners beyond each side of the picture; all of them = not in it
    for (int k = 0; k < 9; k++) { const vec3 p = k == 8 ? near : vec3{k & 1 ? lo.x : hi.x, k & 2 ? lo.y : hi.y, k & 4 ? lo.z : hi.z}, a = W.point(p) - eye; const double d = std::max(0.4, length(a)); if (k < 8) { const vec3 c = conj(q.cam.rot) * a; out[0] += c.z > 0; out[1] += c.x > -c.z * tx; out[2] += -c.x > -c.z * tx; out[3] += c.y > -c.z * ty; out[4] += -c.y > -c.z * ty; } auto go = [&](const mat4& m) { const vec3 v = W.point(m.point(p)) - W.point(p); far = std::max(far, 2 * length(v)); return length(cross(v, a * (1 / d))) / d; }; turn = std::max(turn, go(A) + go(B)); }
    const double k = *std::max_element(out, out + 5) < 8 && far < 8 ? smoothstep(from, full, turn) : 0;   // far: it was set back to the start of its round
    const int many = ride ? std::clamp((int)std::ceil(turn / 0.009), 3, copies) : copies;   // a short way needs few copies
    std::vector<mat4> way; if (k > 0) for (int i = 0; i < many; i++) { const double u = 2 * (i + 0.5) / many - 1; way.push_back(put(OPEN / 2 * u * (ride ? 0.6 + 0.4 * std::fabs(u) : 1))); }   // denser in the middle: the smear runs out softly
    for (auto& p : *parts) { const double gone = k * smoothstep(p.thick * 0.4, p.thick * 1.6, far); Surf& s = p.body->s; const bool fading = gone > 0 && p.blend == Blend::Opaque; s.blend = fading ? Blend::Alpha : p.blend; s.opacity = p.op * (1 - gone); s.depthWrite = p.depth && gone < 0.5; s.colorWrite = gone < 1; p.node->cast = p.cast && (ride || gone < 0.5); p.ghost->cast = p.cast && !p.node->cast;   // a spinning wheel throws the shadow of a disc
      p.ghost->visible = k > 0; if (k <= 0) continue; p.veil->s.opacity = p.op * k * (1 - std::pow(ride ? 0.05 : 0.22, 1. / many)); const mat4 r = inverse(p.rel); p.ghost->inst.clear(); for (auto& m : way) for (auto& i : p.inst) p.ghost->inst.push_back(r * m * p.rel * i); p.ghost->instDirty = true; } });
}
inline Tex soft(bool star) { return tex(256, 256, [=](Canvas& c) { for (int y = 0; y < 256; y++) for (int x = 0; x < 256; x++) { const double a = (x - 127.5) / 127.5, b = (y - 127.5) / 127.5, r = std::hypot(a, b), out = std::pow(clamp(1 - r), 2); double v = star ? out * (0.9 * std::exp(-r * r * 90) + 0.75 * std::exp(-std::fabs(a) * 60) + 0.75 * std::exp(-std::fabs(b) * 60)) : out * (0.16 + 0.84 * std::exp(-r * 5.5)); uint8_t* q = &c.px[(y * 256 + x) * 4]; q[0] = q[1] = q[2] = q[3] = (uint8_t)std::lround(255 * clamp(v)); } }); }
inline Node* card(World& w, Tex t, const std::string& col, int order) { N n = plane(1, 1, uniqueMat(col, {.side = Side::Double, .map = t, .opacity = 0, .blend = Blend::Add, .depthWrite = false, .unlit = true, .fog = false})); n->order = order; n->cast = false; n->dynamic = true; return w.add(n); }
inline void show(Node* n, const Camera& c, vec3 p, double size, double k, double expo) {   // held in front of the lamp, at the same size on screen
  const vec3 v = c.pos - p; const double d = length(v), pull = std::min(0.45, d * 0.35); n->visible = k > 0.004; n->pos = p + v * (pull / d); n->rot = c.rot; n->scl = vec3{1, 1, 1} * (size * (d - pull) / d); n->mat->s.opacity = k / expo; }
}  // namespace film_

/** Anything that moves fast. way(t) = its own matrix (place and turn) at time t; do not move it in a tick as well. Slow: drawn as it is. Fast: smeared along its way, also when the camera swings past it. */
inline void smear(World& w, N n, std::function<mat4(double)> way, int copies = 12) { Node* q = n.get(); film_::live(q); w.tick([=](double t, World&) { q->local = way(t); }); n->local = way(0); film_::shutter(w, n, [=](double t, double dt) { return way(t + dt); }, copies, 0.012, 0.035, true); }

/** Spokes of a wheel, propeller, fan: hand over only what turns, built round its own middle. axis = the axle, turned(t) = radians, blades = how many equal spokes. It may hang on a moving car. */
inline void spin(World& w, N n, vec3 axis, std::function<double(double)> turned, int blades, int copies = 6) {
  Node* q = n.get(); const quat rest = n->rot; film_::live(q); w.tick([=](double t, World&) { q->rot = rest * quat::axis(axis, turned(t)); }); const double gap = 2 * PI / blades;
  film_::shutter(w, n, [=](double t, double dt) { const double a = turned(t), arc = turned(t + film_::OPEN / 2) - turned(t - film_::OPEN / 2), k = std::fabs(arc) > gap ? gap / std::fabs(arc) : 1; return mat4::compose(q->pos, rest * quat::axis(axis, a + arc * k * dt / film_::OPEN), q->scl); }, copies, 0.012, 0.06, false); }

/** All scenery that already runs past at this speed (metres a second, as land() of the jeepney films does): near things smear, far ones stay sharp. Call it straight after building the land, before the people. */
inline void rush(World& w, vec3 speed) {
  std::vector<N> all; std::vector<vec3> was; for (auto& f : w.ticks) f(0, w); for (auto& n : w.root->kids) if (n->dynamic) { all.push_back(n); was.push_back(n->pos); } for (auto& f : w.ticks) f(0.01, w);
  for (size_t i = 0; i < all.size(); i++) if (length((all[i]->pos - was[i]) * 100 - speed) < 0.05 * length(speed)) { Node* q = all[i].get(); film_::shutter(w, all[i], [=](double, double dt) { return mat4::translate(speed * dt) * q->matrix(); }, 8, 0.02, 0.05, true); } }

/** Ground rushing past along x: a strip from corner a to corner b (same height), over the old road. gone(t) = metres travelled toward +x, top = fastest speed in the shot. Grain at rest, streaks at speed. */
inline Node* ground(World& w, vec3 a, vec3 b, const char* col, std::function<double(double)> gone, double top, bool grass = false) {
  constexpr int X = 1024, Y = 1024; constexpr double tile = 6, wide = 5; const double full = std::max(top * film_::OPEN, 0.01), len = std::ceil(std::fabs(b.x - a.x) / tile + 1) * tile, dz = std::fabs(b.z - a.z);
  std::vector<float> base(X * Y, 0.8f); { rng r(grass ? 31 : 14); const int n = grass ? 26000 : 15000; for (int i = 0; i < n; i++) { const double cx = r() * X, cy = r() * Y, big = r(), s = grass ? 1.5 + 4 * big : 0.9 + 5 * std::pow(big, 7), sx = grass ? s * 0.5 : s * X / tile * wide / Y, v = 0.8 + (r() - 0.55) * (grass ? 0.45 : 0.36); for (int y = int(-s); y <= s; y++) for (int x = int(-sx); x <= sx; x++) if (x * x / (sx * sx) + y * y / (s * s) <= 1) base[((int(cy) + y + Y) % Y) * X + (int(cx) + x + X) % X] = (float)v; } }
  std::vector<double> amount{0, full / 3, full}; N g = group(); std::vector<Mat> mats;
  for (int l = 0; l < 3; l++) { const int half = (int)std::lround(amount[l] / tile * X / 3); Tex t = tex(X, Y, [&](Canvas& c) { for (int y = 0; y < Y; y++) { std::vector<double> row(&base[y * X], &base[y * X] + X); for (int pass = 0; pass < 2; pass++) { const auto q = row; double s = 0; for (int x = -half; x <= half; x++) s += q[(x + X) % X]; for (int x = 0; x < X; x++) { row[x] = s / (2 * half + 1); s += q[(x + half + 1) % X] - q[(x - half + X) % X]; } } const double tone = 1 + 0.10 * std::sin(y * 2 * PI / Y * 3) * std::sin(y * 2 * PI / Y * 7 + 1); for (int x = 0; x < X; x++) { const double v = clamp(row[x] * tone); uint8_t* p = &c.px[(y * X + x) * 4]; p[0] = p[1] = p[2] = (uint8_t)std::lround(255 * v); p[3] = 255; } } }, true);
    Mat m = uniqueMat(col, {.rough = 0.9, .map = t, .offset = -1. - l}); mats.push_back(m); Geo p = geometry(); const double u = len / tile, v = dz / wide; p->quad({-len / 2, 0, dz / 2}, {len / 2, 0, dz / 2}, {len / 2, 0, -dz / 2}, {-len / 2, 0, -dz / 2}); const vec2 uv[] = {{0, 0}, {u, 0}, {u, v}, {0, v}}; for (int k = 0; k < 4; k++) { p->v[k].uv[0] = (float)uv[k].x; p->v[k].uv[1] = (float)uv[k].y; } N n = mesh(p, m); n->cast = false; g->add(n); }
  film_::live(g.get()); Node* q = w.add(g); const vec3 mid = (a + b) * 0.5; w.tick([=](double t, World&) { const double s = gone(t), d = std::fabs(gone(t + film_::OPEN / 2) - gone(t - film_::OPEN / 2)), at = clamp(d < amount[1] ? d / amount[1] : 1 + (d - amount[1]) / (amount[2] - amount[1]), 0, 2); q->pos = {mid.x - tile * (s / tile - std::floor(s / tile)) + tile / 2, a.y, mid.z}; const int lo = std::min(1, int(at)); const double f = at - lo;
    for (int l = 0; l < 3; l++) { const bool over = l == lo + 1; q->kids[l]->visible = over ? f > 0.02 : l == lo && f < 0.98; Surf& m = mats[l]->s; m.blend = over && f < 0.98 ? Blend::Alpha : Blend::Opaque; m.depthWrite = m.blend == Blend::Opaque; m.opacity = over ? f : 1; } }); return q; }

/** A light that glows. at = middle of the lens, face = where it shines (leave out for a bare bulb), r = radius of the lens, halo = width of the glow in metres when it looks at the camera, on = the car it hangs on, level(t) = 0 off .. 1 on. */
struct Glow { vec3 at, face{0, 0, 0}; double r = 0.1, halo = 2, k = 1; std::string col = "#ffb54a"; Node* on = nullptr; std::function<double(double)> level = nullptr; };
inline void glow(World& w, Glow g) {
  static Tex round = film_::soft(false); const bool bulb = length(g.face) < 0.01; Mat hot = uniqueMat("#fff0cc", {.rough = 0.4, .emit = 1, .emitCol = g.col, .fog = false}); N core = mesh(bulb ? sphereGeo(g.r, 20, 14) : sphereGeo(g.r, 24, 10, 0, 2 * PI, 0, PI / 2), hot); core->cast = false; core->dynamic = true;
  if (!bulb) { g.face = normalize(g.face); core->rot = quat::between({0, 1, 0}, g.face); core->scl = {1, 0.25, 1}; } core->pos = g.at; if (g.on) g.on->add(core); else w.add(core); Node *wideCard = film_::card(w, round, "#ff963c", 20), *tight = film_::card(w, round, "#fff0c8", 21);
  w.lateTick([=](double t, World& q) { const double k = g.k * (g.level ? clamp(g.level(t)) : 1), E = q.look.expo; const vec3 p = g.on ? g.on->world.point(g.at) : g.at, v = normalize(q.cam.pos - p); double a = 1; if (!bulb) a = dot(v, normalize(g.on ? g.on->world.dir(g.face) : g.face)); const double see = bulb ? 0.55 : smoothstep(-0.05, 0.5, a), eye = bulb ? 0.35 : std::pow(clamp(a), 10);
    hot->s.emit = 8 * k / E; film_::show(wideCard, q.cam, p, g.halo * (0.55 + 0.45 * eye), k * see * (0.7 + 0.6 * eye), E); film_::show(tight, q.cam, p, g.r * (3.2 + 3.5 * eye), k * see * (0.7 + 0.8 * eye), E); }); }

/** The sun flashing off a coin, a window, chrome: a small star that lights up only while the mirror (normal = where the surface looks) throws the sun at the camera. wideOpen: smaller = flashes from more angles. No flash without a strong sun. */
inline void glint(World& w, vec3 at, vec3 normal, double size = 0.35, double k = 1, Node* on = nullptr, double wideOpen = 60) {
  static Tex star = film_::soft(true); Node* n = film_::card(w, star, "#fff0d0", 22); w.lateTick([=](double, World& q) { const vec3 p = on ? on->world.point(at) : at, m = normalize(on ? on->world.dir(normal) : normal), v = normalize(q.cam.pos - p); const double a = std::pow(clamp(dot(m, normalize(v + q.sunDir))), wideOpen) * (dot(m, v) > 0 ? 1 : 0); film_::show(n, q.cam, p, size * (0.5 + 0.5 * a), 2.2 * k * a * smoothstep(1.6, 2.8, q.look.sun.k), q.look.expo); }); }

/** The finishing of the whole picture, called last: warm light against cool shade, deeper contrast, dark corners, far things softer, lights that bloom while faces and pale walls do not. time = "day" "golden" "night" "rain". Starts from the values of mood(). */
inline void finish(World& w, const std::string& time = "golden") {
  Look& L = w.look; const bool gold = time == "golden", night = time == "night", rain = time == "rain"; auto tint = [](Tone& t, const char* to, double u, double k) { const color c = mix(hex(t.col), hex(to), u); auto s = [](double v) { return (int)std::lround(255 * clamp(v <= 0.0031308 ? v * 12.92 : 1.055 * std::pow(v, 1 / 2.4) - 0.055)); }; char h[8]; snprintf(h, 8, "#%02x%02x%02x", s(c.r), s(c.g), s(c.b)); t.col = h; t.k *= k; };
  tint(L.sun, gold ? "#ff9f4a" : night ? "#8fa6f0" : rain ? "#c4d0e4" : "#ffd9a0", 0.35, gold ? 1.12 : 1.05); tint(L.amb, "#6f7fe0", night ? 0.1 : 0.3, night ? 0.8 : 0.85); tint(L.side, "#8088d8", 0.25, 0.85);
  L.bloom = night ? 0.5 : rain ? 0.42 : 0.36; L.bloomAt = night ? 1.5 : rain ? 1.7 : gold ? 3.4 : 3.2; L.vig = night ? 0.3 : 0.24; L.soft = 0.8; L.sat = rain ? 0.98 : 1.1; L.lift = night ? 0.012 : 0.006; }
}  // namespace rk::eight
