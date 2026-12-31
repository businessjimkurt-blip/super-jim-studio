// PARTICLES: steam, smoke, dust, sparks, embers, spray, rain that lands, loose leaves. Every bit is a pure function of time: bit i is born again and again, its cycle k gives it new luck,
// so it runs already at t = 0, never restarts visibly and any frame can be drawn alone. Call after breathe(): World::wind carries everything.
// flow = how fast the ground runs past a vehicle that stands still in the set ({-5, 0, 0} in ride(..., 5)); leave it 0 when the vehicle itself moves.
#pragma once
#include "kit.h"
#include <type_traits>

namespace rk::eight {
/** Where bits come from: a place, or a function of time (it is also asked for times a little before 0). */
struct Spot { std::function<vec3(double)> f; Spot(vec3 p) : f([p](double) { return p; }) {} template <class F, class = std::enable_if_t<std::is_invocable_r_v<vec3, F, double>>> Spot(F g) : f(std::move(g)) {} };

namespace particles_ {
struct Bit { double age, u, born; rng r; };   // seconds old, share of its life, when it was born, its own luck
inline Bit bit(double t, int i, double life, int seed) { rng a(i * 7919 + seed * 104729 + 11); a(); const double L = life * (0.75 + 0.5 * a()), q = t / L + a(), k = std::floor(q); rng b(i * 7919 + seed * 104729 + k * 611953 + 5); b(); return {(q - k) * L, q - k, t - (q - k) * L, b}; }
inline double noise(double x, double y) { auto h = [](double a, double b) { const double s = std::sin(a * 127.1 + b * 311.7) * 43758.5453; return s - std::floor(s); }; const double i = std::floor(x), j = std::floor(y), u = smoothstep(0, 1, x - i), v = smoothstep(0, 1, y - j); return lerp(lerp(h(i, j), h(i + 1, j), u), lerp(h(i, j + 1), h(i + 1, j + 1), u), v); }
/** A flat card whose normals bulge like a heap of balls, so the real sun, lamps and shadows model it; its picture gives the soft, frayed edge. low: sits on the ground. */
struct Shape3 { Geo geo; Tex map; };
inline const Shape3& puffShape(int v, bool low) {
  static std::map<int, Shape3> made; Shape3& s = made[v + (low ? 10 : 0)]; if (s.geo) return s;
  struct Ball { double x, y, r; }; std::vector<Ball> b{{0, low ? -0.35 : 0, 0.5}}; rng r(v * 37 + 9 + low * 500); for (int i = 0; i < 13; i++) { const double a = i * 2.4 + r(), d = 0.25 + 0.33 * r(); b.push_back({d * std::cos(a) * (low ? 1.25 : 1), low ? -0.35 + 0.6 * d * std::sin(a) : d * std::sin(a), 0.19 + 0.17 * r()}); }
  auto field = [&](double x, double y, vec2& g) { double sum = 0; g = {}; for (auto& q : b) { const double dx = x - q.x, dy = y - q.y, h = (q.r * q.r - dx * dx - dy * dy) / q.r, e = std::exp(9 * h); sum += e; g = g + vec2{dx, dy} * (2 * e / q.r); } g = g * (1 / sum); return std::log(sum) / 9; };
  const int N1 = 26; s.geo = geometry(); for (int j = 0; j <= N1; j++) for (int i = 0; i <= N1; i++) { const double x = 2. * i / N1 - 1, y = 2. * j / N1 - 1; vec2 g; field(x, y, g); s.geo->vert({x, y, 0}, normalize({g.x * 0.8 + x * 0.5, g.y * 0.8 + y * 0.5, 0.75}), {(x + 1) / 2, (y + 1) / 2}); }
  for (int j = 0; j < N1; j++) for (int i = 0; i < N1; i++) { const uint32_t a = j * (N1 + 1) + i; s.geo->tri(a, a + 1, a + N1 + 2); s.geo->tri(a, a + N1 + 2, a + N1 + 1); }
  s.map = tex(256, 256, [&](Canvas& c) { for (int j = 0; j < 256; j++) for (int i = 0; i < 256; i++) { const double x = (i + 0.5) / 128 - 1, y = 1 - (j + 0.5) / 128; vec2 g; const double fray = noise(x * 5 + v * 9, y * 5) * 0.5 + noise(x * 11, y * 11 + v) * 0.3 + noise(x * 23, y * 23) * 0.2, h = field(x, y, g) + 0.32 * (fray - 0.5);
      const double a = smoothstep(-0.08, 0.42, h) * (1 - smoothstep(0.72, 0.97, std::hypot(x, y))) * (low ? smoothstep(-0.85, -0.45, y) : 1), tone = 0.86 + 0.14 * smoothstep(0.15, 0.5, h) - 0.10 * (1 - fray); uint8_t* p = &c.px[(j * 256 + i) * 4]; for (int k = 0; k < 3; k++) p[k] = uint8_t(255 * a * tone + 0.5); p[3] = uint8_t(255 * a + 0.5); } });
  return s; }
/** A coordinate that runs through a box of half-size half and comes in again on the other side; k fades to 0 at both ends. (Per axis by name: vec3's [] on a local is not safe under the optimiser.) */
inline double wrap(double x, double mid, double half, double soft, double& k) { const double q = (x - mid) / (2 * half) + 0.5, f = q - std::floor(q); k *= smoothstep(0, soft, std::min(f, 1 - f)); return mid + (2 * f - 1) * half; }
/** Soft little pictures: 0 streak with a bright head, 1 ring with a fainter one inside. */
inline Tex picture(int kind) {
  static Tex made[2]; if (made[kind]) return made[kind];
  return made[kind] = tex(128, 128, [=](Canvas& c) { rng r(4); if (kind == 0) for (int j = 0; j < 128; j++) for (int i = 0; i < 128; i++) { const double x = (i + 0.5) / 128, y = std::fabs((j + 0.5) / 64 - 1), a = smoothstep(0, 0.75, x) * (1 - smoothstep(0.86, 1, x)) * std::exp(-5 * y * y) * (1 - smoothstep(0.8, 1, y)); for (int k = 0; k < 4; k++) c.px[(j * 128 + i) * 4 + k] = uint8_t(255 * a); }
    if (kind == 1) for (auto [rad, a, w] : {std::tuple{56., 0.25, 8.}, {55., 0.9, 3.5}, {31., 0.12, 7.}, {31., 0.4, 3.}}) { c.strokeStyle(rgba("#ffffff", a)); c.lineWidth(w); c.beginPath(); c.arc(64, 64, rad, 0, 2 * PI); c.stroke(); } }); }
/** One draw call full of glowing or pale cards. Black = invisible, so bits come and go without a pop. */
inline Node* swarm(World& w, int n, int kind, double offset = 0) { N c = mesh(planeGeo(1, 1), uniqueMat("#ffffff", {.pattern = Pat::None, .side = Side::Double, .map = picture(kind), .blend = Blend::Add, .depthWrite = false, .unlit = true, .fog = false, .offset = offset})); c->cast = c->receive = false; c->dynamic = true; c->order = 5; c->inst.assign(std::max(1, n), mat4::scale({0, 0, 0})); c->instCol.assign(c->inst.size(), {}); return w.add(c); }
inline mat4 card(vec3 x, vec3 y, vec3 p) { mat4 m; const vec3 z = normalize(cross(x, y)); const double v[16] = {x.x, x.y, x.z, 0, y.x, y.y, y.z, 0, z.x, z.y, z.z, 0, p.x, p.y, p.z, 1}; std::copy(v, v + 16, m.m); return m; }
inline mat4 streak(vec3 tail, vec3 head, double wide, vec3 eye) { vec3 d = head - tail; const double l = length(d); d = l > 1e-6 ? d / l : vec3{0, 1, 0}; const vec3 c = (head + tail) * 0.5; return card(d * (l + wide), normalize(cross(eye - c, d)) * wide, c); }
/** How bright a drop of water is there: the sky, a little sun, the lamps. */
inline color wetLight(const World& w, vec3 p) { const Look& L = w.look; color c = hex(L.amb.col) * (L.amb.k * 0.55) + hex(L.sun.col) * (L.sun.k * 0.10); for (auto& q : w.lamps) { const double d = std::max(0.25, length(q.at - p)), f = clamp(1 - std::pow(d / q.dist, 4)); c = c + q.col * (q.k * L.lamp * f * f * std::pow(d, -1.8)); } return c; }
inline bool covered(const World& w, vec3 p) { const vec3 d = p - w.shelter.at, h = w.shelter.half; return std::fabs(d.x) < h.x && std::fabs(d.z) < h.z && d.y < h.y; }
inline vec3 speedOf(const Spot& s, double t, vec3 flow) { return (s.f(t) - s.f(t - 0.05)) * 20 - flow; }   // over the ground
}  // namespace particles_

/** The numbers behind steam(), smoke() and dust(). from / to: only bits born in that time, so it starts and dies down by itself. */
struct Puffs { int n = 24; double size = 0.42, start = 0.09, life = 2.6, rise = 0.5, k = 0.8; std::string col = "#d3cfcb"; vec3 push{}, flow{}; bool low = false; double byWheel = 0, from = -1e9, to = 1e9; int seed = 1; };
/** Any cloud made of puffs: they rise, swell, thin out and drift. size = radius at the end in metres, push = the shove at birth, k = how thick. */
inline void puffs(World& w, Spot at, Puffs o) {
  using namespace particles_; const color sun = hex(w.look.sun.col); const double top = std::max({sun.r, sun.g, sun.b, 1e-3}), calm = std::min(1.0, (o.low ? 3.4 : 1.75) / (0.8 * w.look.sun.k * top + 0.8 * w.look.amb.k)); auto clean = [&](double c, double s1) { return c * calm / lerp(1, std::max(0.1, s1 / top), 0.6); };   // a cloud scatters all colours alike: take most of the sun's tint back, or thin steam turns brown. calm: never far over white, because people skip the film curve and would glow behind it
  for (int i = 0; i < o.n; i++) {
    const Shape3& s = puffShape(i % 4, o.low); Mat m = uniqueMat(o.col, {.pattern = Pat::None, .emitCol = "#ffffff", .side = Side::Double, .map = s.map, .opacity = 0, .blend = Blend::Alpha, .depthWrite = false}); m->col = {clean(m->col.r, sun.r), clean(m->col.g, sun.g), clean(m->col.b, sun.b)}; const color own = m->col; N c = mesh(s.geo, m); c->cast = false; c->dynamic = true; c->order = 5; Node* q = w.add(c); Material* mm = m.get();
    Mat veil = uniqueMat("#cfcfd4", {.pattern = Pat::None, .side = Side::Double, .map = s.map, .blend = Blend::Card, .depthWrite = false, .unlit = true}); N v = mesh(s.geo, veil); v->cast = false; v->order = 5; c->add(v); Material* vm = veil.get();   // all but invisible: it only tells the ink to fade behind thick cloud
    w.lateTick([=](double t, World& W) { Bit b = bit(t, i, o.life, o.seed); const double going = o.byWheel > 0 ? length(speedOf(at, b.born, o.flow)) : 0, thick = o.byWheel > 0 ? clamp(going / o.byWheel) : 1, u = b.u, a = b.age;
      q->visible = b.born >= o.from && b.born <= o.to && thick > 0.02; if (!q->visible) return;
      const double r1 = b.r(), r2 = b.r(), r3 = b.r(), R = lerp(o.start, o.size, std::pow(u, 0.7)) * (0.75 + 0.5 * r1), ph = r2 * 6.28, slow = (1 - std::exp(-2.2 * a)) / 2.2;
      vec3 p = at.f(b.born) + o.flow * a + W.wind * (a * a / (a + 2.5)) + o.push * (slow * (0.7 + 0.6 * r3)) + vec3{std::sin(a * 1.9 + ph), 0, std::cos(a * 1.6 + ph * 2)} * (0.32 * o.size * u) + vec3{std::cos(ph), 0, std::sin(ph)} * (o.start * 0.5);
      p.y += o.rise * a * (1.15 - 0.35 * u) * (0.85 + 0.3 * r1) + (o.low ? R * 0.62 : 0); q->pos = p; q->scl = {R, R, R}; q->rot = W.cam.rot * quat::axis({0, 0, 1}, o.low ? 0.3 * (r2 - 0.5) : ph + (r3 - 0.5) * 0.9 * a);
      const vec3 eye = W.cam.pos - p; mm->s.opacity = o.k * thick * smoothstep(0, 0.1, u) * std::pow(1 - u, 1.25) * smoothstep(R * 0.6, R * 1.6 + 0.2, length(eye));   // clear right at the lens
      vm->s.opacity = 0.07 * mm->s.opacity; q->kids[0]->visible = mm->s.opacity > 0.02; const color lamp = wetLight(W, p); mm->col = own * std::min(1.0, 1.5 / std::max(lamp.r, lamp.g));   // a lamp inside the cloud must not turn it into a fireball
      mm->s.emit = mm->col.g * (0.22 * W.look.amb.k + 0.10 * W.look.sun.k * (0.4 + std::max(0.0, -dot(normalize(eye), W.sunDir)))); });   // sun from behind shines through
  }
}
/** Steam off a pot, a cup, a grill, a wet road. big: 1 = a cooking pot, 0.3 = a cup, 3 = a locomotive. */
inline void steam(World& w, Spot at, double big = 1, double k = 0.8, vec3 flow = {}) { puffs(w, at, {.size = 0.36 * big, .start = 0.10 * big, .life = 2.6 * std::sqrt(big), .rise = 0.52 * std::sqrt(big), .k = k, .flow = flow}); }
/** Smoke of an exhaust pipe or a fire. push = which way the pipe blows. */
inline void smoke(World& w, Spot at, double big = 1, vec3 push = {}, vec3 flow = {}, const std::string& col = "#6d6870") { puffs(w, at, {.size = 0.42 * big, .start = 0.05 * big, .life = 2.2 * std::sqrt(big), .rise = 0.30 * std::sqrt(big), .k = 0.45, .col = col, .push = push, .flow = flow, .seed = 3}); }
/** Dust behind a wheel on a dry road. wheel = where the tyre meets the ground. The two rear wheels are enough. It comes by itself when the wheel moves over the ground and stays away when it stands. */
inline void dust(World& w, Spot wheel, vec3 flow = {}, double big = 1, const std::string& col = "#b89a78") { puffs(w, wheel, {.n = 14, .size = 0.95 * big, .start = 0.20 * big, .life = 1.6, .rise = 0.14, .k = 0.72, .col = col, .push = flow * -0.9 + vec3{0, 0.35, 0}, .flow = flow, .low = true, .byWheel = 5, .seed = 5}); }

/** speed = metres a second at birth, wide = 0 a jet .. 1 all round, fall = gravity, ground = where they bounce once, thick = width in metres. */
struct Sparks { int n = 110; double speed = 3.2, wide = 0.35, life = 0.9, fall = 9.8, ground = -1e9, thick = 0.007, glow = 9; std::string col = "#ffb04a"; vec3 flow{}; double from = -1e9, to = 1e9; int seed = 2; };
/** Sparks: welding, a scraping bumper, a cut wire. dir = where they fly. They streak along their speed, cool from white to red, bounce once and die. */
inline void sparks(World& w, Spot at, vec3 dir, Sparks o = {}) {
  using namespace particles_; Node* q = swarm(w, o.n, 0); const vec3 d = normalize(dir); const color warm = hex(o.col);
  w.lateTick([=](double t, World& W) { for (int i = 0; i < o.n; i++) { Bit b = bit(t, i, o.life, o.seed); q->instCol[i] = {}; q->inst[i] = mat4::scale({0, 0, 0}); if (b.born < o.from || b.born > o.to) continue;
      const double z = 2 * b.r() - 1, a = 6.283 * b.r(), s = std::sqrt(1 - z * z), force = o.speed * (0.45 + 0.75 * b.r()), ph = b.r() * 6.28; const vec3 p0 = at.f(b.born), v = normalize(d + vec3{s * std::cos(a), z, s * std::sin(a)} * o.wide) * force; const bool ember = o.fall <= 0;
      const double h = p0.y - o.ground, hit = o.fall > 0 && h < 1e6 ? (v.y + std::sqrt(std::max(0.0, v.y * v.y + 2 * o.fall * h))) / o.fall : 1e9;
      auto pos = [&](double g) { vec3 p; if (g < hit) p = p0 + v * g + vec3{0, -0.5 * o.fall * g * g, 0}; else { const double e = g - hit; p = p0 + v * hit + vec3{v.x * 0.5, 0, v.z * 0.5} * e; p.y = o.ground + std::max(0.004, 0.35 * (o.fall * hit - v.y) * e - 0.5 * o.fall * e * e); } if (ember) p = p + W.wind * (g * g / (g + 2.5)) + vec3{std::sin(g * 3.1 + ph), 0, std::cos(g * 2.3 + ph)} * (0.10 * g); return p + o.flow * g; };
      q->inst[i] = streak(pos(std::max(0.0, b.age - 1 / 36.)), pos(b.age), o.thick * (1 - 0.5 * b.u), W.cam.pos);
      const double hot = std::pow(1 - b.u, 1.3) * (ember ? smoothstep(0, 0.12, b.u) * (0.65 + 0.35 * std::sin(b.age * 13 + ph)) : 1); q->instCol[i] = color{warm.r, warm.g * lerp(0.35, 1.25, 1 - b.u), warm.b * lerp(0.1, 1.6, (1 - b.u) * (1 - b.u))} * (o.glow * hot); } q->instDirty = true; });
}
/** Embers: glowing bits that float up from coals or a fire and go out. */
inline void embers(World& w, Spot at, int n = 40, double rise = 0.55) { sparks(w, at, {0, 1, 0}, {.n = n, .speed = rise, .wide = 0.55, .life = 2.4, .fall = -0.25, .thick = 0.012, .glow = 8, .col = "#ff8a30", .seed = 4}); }

/** Water thrown up by a wheel in the wet: drops in an arc behind the tyre and a fine mist. Needs movement, like dust(). big: 1 = wet road, 2 = through a puddle. */
inline void spray(World& w, Spot wheel, vec3 flow = {}, double big = 1, double from = -1e9, double to = 1e9) {
  using namespace particles_; const int n = int(130 * big); Node* q = swarm(w, n, 0); puffs(w, wheel, {.n = 12, .size = 0.5 * big, .start = 0.12 * big, .life = 0.9, .rise = 0.1, .k = 0.3, .col = "#b9c2cc", .push = flow * -0.8 + vec3{0, 0.8, 0}, .flow = flow, .low = true, .byWheel = 5, .from = from, .to = to, .seed = 6});
  w.lateTick([=](double t, World& W) { for (int i = 0; i < n; i++) { Bit b = bit(t, i, 0.55 * std::sqrt(big), 7); const vec3 v = speedOf(wheel, b.born, flow); const double go = std::min(length(v), 9.0); q->instCol[i] = {}; q->inst[i] = mat4::scale({0, 0, 0}); if (go < 0.3 || b.born < from || b.born > to) continue;
      const vec3 on = normalize(v), side = normalize(cross(on, {0, 1, 0})), p0 = wheel.f(b.born) + side * (0.2 * (b.r() - 0.5)); const vec3 u = v * (0.75 - 0.55 * b.r()) + vec3{0, go * std::sqrt(big) * (0.14 + 0.5 * b.r()), 0} + side * (go * 0.32 * std::sqrt(big) * (b.r() - 0.5));
      auto pos = [&](double g) { vec3 p = p0 + (u + flow) * g; p.y = std::max(p0.y, p.y - 4.9 * g * g); return p; }; const vec3 p = pos(b.age); const bool down = b.age > 0.05 && p.y <= p0.y + 1e-6; q->inst[i] = streak(pos(std::max(0.0, b.age - 1 / 50.)), p, 0.008 + 0.012 * b.r(), W.cam.pos); q->instCol[i] = wetLight(W, p) * (down ? 0 : 0.9 * smoothstep(0, 0.08, b.u) * (1 - b.u)); } q->instDirty = true; });
}

/** A surface that rain falls on: a corner and its two edges. water: wide slow rings and hardly any splash. flow: the surface runs past. */
struct Pad { vec3 at, u, v; bool water = false; vec3 flow{}; };
/** Rain that is really there: streaks close to the lens and drops that jump up, with a ring, on every pad. breathe(weather = "rain") still makes the rain in the distance. Nothing lands under World::shelter. k = how hard. */
inline void rain(World& w, const std::vector<Pad>& pads, double k = 1) {
  using namespace particles_; const int nearBy = int(70 * k); Node* d = swarm(w, nearBy, 0); const double B = 4.4;
  w.lateTick([=](double t, World& W) { const vec3 mid = W.cam.pos + W.cam.forward() * 1.9; for (int i = 0; i < nearBy; i++) { rng r(i * 7919 + 3); r(); const vec3 v = W.wind * 1.1 + vec3{0, -8.5 - 2 * r(), 0}; double edge = 1; const double x = B * r() + v.x * t, y = B * r() + v.y * t, z = B * r() + v.z * t; const vec3 p{wrap(x, mid.x, B / 2, 0.12, edge), wrap(y, mid.y, B / 2, 0.12, edge), wrap(z, mid.z, B / 2, 0.12, edge)};
      const double far = length(p - W.cam.pos), len = 0.016 + 0.03 * r() * r(); d->inst[i] = streak(p - v * len, p, 0.0035 + 0.002 * r(), W.cam.pos); d->instCol[i] = wetLight(W, p) * (covered(W, p) || covered(W, p - v * len) ? 0 : 0.75 * edge * smoothstep(0.35, 0.9, far)); } d->instDirty = true; });
  for (size_t j = 0; j < pads.size(); j++) { const Pad g = pads[j]; const vec3 up = normalize(cross(g.v, g.u)) * (cross(g.v, g.u).y < 0 ? -1.0 : 1.0); const int n = std::min(420, int(length(cross(g.u, g.v)) * (g.water ? 8 : 20) * k) + 1); Node *ring = swarm(w, n, 1, -3), *hop = swarm(w, n * 4, 0); const vec3 eu = normalize(g.u), ev = normalize(cross(up, eu));
    w.lateTick([=](double t, World& W) { for (int i = 0; i < n; i++) { Bit b = bit(t, i, g.water ? 1.1 : 0.42, 20 + int(j)); const vec3 p = g.at + g.u * b.r() + g.v * b.r() + g.flow * b.age; const double luck = 0.6 + 0.8 * b.r(), R = 2 * luck * (g.water ? 0.03 + 0.20 * std::sqrt(b.u) : 0.012 + 0.055 * std::sqrt(b.u));
        const color c = wetLight(W, p) * (covered(W, p) ? 0 : 1 - smoothstep(9, 16, length(p - W.cam.pos))); ring->inst[i] = card(eu * R, ev * R, p + up * 0.004); ring->instCol[i] = c * (1.3 * smoothstep(0, 0.06, b.u) * (1 - b.u) * (1 - b.u)); 
        for (int m = 0; m < 4; m++) { const double way = 6.28 * b.r(), out = 0.25 + 0.45 * b.r(), high = (g.water ? 0.7 : 1.0) * (0.5 + 0.8 * b.r()); auto pos = [&](double s) { return p + eu * (std::cos(way) * out * s) + ev * (std::sin(way) * out * s) + vec3{0, high * s - 4.9 * s * s, 0}; }; const double end = high / 4.9; hop->inst[i * 4 + m] = streak(pos(std::max(0.0, b.age - 1 / 45.)), pos(b.age), 0.010, W.cam.pos); hop->instCol[i * 4 + m] = c * (b.age < end ? 1.4 * smoothstep(0, 0.02, b.age) * (1 - smoothstep(0.6, 1, b.age / end)) : 0); } } ring->instDirty = hop->instDirty = true; }); }
}

/** Loose leaves (or paper, by colour) tumbling through a box with the wind. fall = metres a second. */
inline void litter(World& w, vec3 mid, vec3 half, int n = 14, const std::string& col = "#b98a3a", double size = 0.05, double fall = 0.35, vec3 flow = {}) {
  using particles_::wrap; Node* q = w.add(many(gridGeo(4, 3, [](double u, double v) { const double x = 2 * u - 1, y = (2 * v - 1) * 0.42 * std::sqrt(std::max(0.0, 1 - x * x)) * (1.1 - 0.35 * x); return vec3{x, 0.35 * y * y / 0.18 + 0.12 * x * x, y}; }), uniqueMat(col, {.side = Side::Double, .local = true}), std::vector<Put>(n))); q->dynamic = true;
  w.lateTick([=](double t, World& W) { for (int i = 0; i < n; i++) { rng r(i * 977 + 13); r(); const double ph = 6.28 * r(), sway = 1.2 + r(); const vec3 v = W.wind * (0.8 + 0.6 * r()) + flow + vec3{0, -fall * (0.7 + 0.6 * r()), 0}; double k = 1; const double x = 2 * half.x * r() + v.x * t, y = 2 * half.y * r() + v.y * t, z0 = 2 * half.z * r() + v.z * t; vec3 p{wrap(x, mid.x, half.x, 0.08, k), wrap(y, mid.y, half.y, 0.08, k), wrap(z0, mid.z, half.z, 0.08, k)};
      p = p + vec3{std::sin(t * sway + ph), 0.3 * std::sin(2 * t * sway + ph), std::cos(t * sway * 0.8 + ph)} * 0.12; const double z = size * (0.7 + 0.6 * r()) * k; q->inst[i] = mat4::compose(p, euler(0.9 * std::sin(t * sway * 1.3 + ph), ph + 0.8 * t * (r() - 0.5), 0.9 * std::cos(t * sway + ph)), {z, z, z}); } q->instDirty = true; });
}
}  // namespace rk::eight
