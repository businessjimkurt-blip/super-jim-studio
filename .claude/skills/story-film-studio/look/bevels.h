// BEVELS: nothing real has a perfectly sharp edge. Boxes, drums, signs, bolts and trims whose edges are round and catch the sun as a thin bright line.
// Metres, y up. They take the same materials as slab() and box(), return an N like those, and may be baked.
#pragma once
#include "kit.h"
#include <mutex>

namespace rk::eight {
/** r: radius of the edge in metres, 0 = chosen from the size. shine: how much lighter and glossier the edge is than the paint, 0 = same material (for colours that change over time). */
struct Bevel { double r = 0, shine = 1; vec3 rot = {}; bool cast = true; };

namespace bevels_ {
/** A third of a thin sheet at most, otherwise a share of the middle side: 5 mm on a lath, 25 mm on a car door. */
inline double radius(vec3 s, double want) { double a[3] = {s.x, s.y, s.z}; std::sort(a, a + 3); return std::min(want > 0 ? want : clamp(0.2 * a[1], 0.0, 0.028), (want > 0 ? 0.49 : 0.36) * a[0]); }
/** The paint of an edge: rubbed smooth by hands, so lighter and glossy. One per paint and strength. */
inline Mat rubbed(const Mat& m, double k, double gloss) {
  static std::map<std::tuple<Mat, double, double>, Mat> cache; static std::mutex mu; std::lock_guard<std::mutex> lk(mu); Mat& o = cache[{m, k, gloss}]; if (o) return o;
  Surf s = m->s; s.rough = std::min(s.rough, lerp(s.rough, 0.36, std::min(gloss, 1.0))); o = uniqueMat("#ffffff", s); o->col = mix(m->col, color{1, 1, 1}, 0.02 * k) * (1 + 0.22 * k); return o;
}
/** Flat parts keep the paint, tight curves (tighter than 1.5 r) get the rubbed one, as a child of the same node. */
inline N split(Geo g, Mat m, double r, const Bevel& o) {
  const double k = o.shine * std::round(4 * clamp((0.032 - r) / 0.016, 0.0, 1.0)) / 4;   // a wide curve shows as a painted band when it is lighter: there the round shape does the work
  if (m->s.blend != Blend::Opaque || m->s.unlit || o.shine <= 0) { N n = mesh(g, m); n->cast = n->cast && o.cast; return n; }
  auto part = [&](bool edge) { Geo q = geometry(); std::vector<int> to(g->v.size(), -1);
    for (size_t t = 0; t + 2 < g->i.size(); t += 3) { double bend = 0; for (int c = 0; c < 3; c++) { const Vertex &a = g->v[g->i[t + c]], &b = g->v[g->i[t + (c + 1) % 3]]; const double d = std::hypot(a.p[0] - b.p[0], a.p[1] - b.p[1], a.p[2] - b.p[2]), n = std::hypot(a.n[0] - b.n[0], a.n[1] - b.n[1], a.n[2] - b.n[2]); if (d > 1e-7) bend = std::max(bend, n / d); }
      if ((bend * r > 0.65) == edge) for (int c = 0; c < 3; c++) { const uint32_t j = g->i[t + c]; if (to[j] < 0) { to[j] = int(q->v.size()); q->v.push_back(g->v[j]); } q->i.push_back(to[j]); } }
    N n = mesh(q, edge ? rubbed(m, k, o.shine) : m); n->cast = n->cast && o.cast; return n; };
  N n = part(false); n->add(part(true)); return n;
}
}  // namespace bevels_

/** Box by size and centre with round edges: seats, crates, posts, doors, sheets. A map on it reads the right way round on every side. */
inline N softBox(vec3 size, vec3 centre, Mat m, Bevel o = {}) {
  const double r = bevels_::radius(size, o.r); const int seg = r > 0.03 ? 2 : 1; Geo g = roundBoxGeo(size.x, size.y, size.z, r, seg); const size_t one = g->v.size() / 6;
  for (size_t k = 0; k < g->v.size(); k++) { auto& v = g->v[k]; const double x = v.p[0] / size.x + 0.5, y = v.p[1] / size.y + 0.5, z = v.p[2] / size.z + 0.5; const int f = int(k / one); v.uv[0] = float(f == 0 ? z : f == 1 ? 1 - z : f == 4 ? 1 - x : x); v.uv[1] = float(f == 2 ? z : f == 3 ? 1 - z : y); }   // the engine's own uv lies on its side on four of the six faces
  N n = bevels_::split(g, m, r, o); n->pos = centre; n->rot = euler(o.rot.x, o.rot.y, o.rot.z); return n;
}
/** Box by two corners with round edges: put it where a slab() stands now. */
inline N softSlab(vec3 a, vec3 b, Mat m, Bevel o = {}) { return softBox({std::fabs(b.x - a.x), std::fabs(b.y - a.y), std::fabs(b.z - a.z)}, (a + b) * 0.5, m, o); }

/** Drum, disc or lid standing on y, centre in its middle, with round rims: tins, wheels, stools, pots. A map wraps once round the wall, its middle toward +z, and lies on both ends. */
inline N softDrum(double radius, double height, vec3 centre, Mat m, Bevel o = {}, int sides = 0) {
  const double r = std::min(o.r > 0 ? bevels_::radius({2 * radius, height, 2 * radius}, o.r) : 0.45 * bevels_::radius({2 * radius, height, 2 * radius}, 0), 0.9 * radius), R = radius - r, H = height / 2 - r; if (!sides) sides = int(clamp(24 + radius * 100, 24, 64));
  auto at = [&](int k) { const double a = k * PI / 8; return vec2{R + r * std::cos(a), H + r * std::sin(a)}; }; auto low = [](vec2 p) { return vec2{p.x, -p.y}; };   // k = 0 wall .. 4 top, the middle ring at 45 degrees
  Geo g = latheGeo({low(at(2)), low(at(0)), at(0), at(2)}, sides, PI), top = latheGeo({at(2), at(4), {0, height / 2}}, sides, PI), base = latheGeo({{0, -height / 2}, low(at(4)), low(at(2))}, sides, PI);
  for (auto& v : g->v) v.uv[1] = float(v.p[1] / height + 0.5); for (Geo e : {top, base}) { for (auto& v : e->v) { v.uv[0] = float(0.5 + v.p[0] / radius / 2); v.uv[1] = float(0.5 + (e == top ? -1 : 1) * v.p[2] / radius / 2); } g->add(*e); }
  for (auto& v : g->v) { const double q = std::hypot(v.p[0], v.p[2]), y = v.p[1], c = q > 1e-9 ? std::max(0.0, q - R) / q : 0; const vec3 n = normalize(vec3{v.p[0] * c, y - clamp(y, -H, H), v.p[2] * c}); v.n[0] = float(n.x); v.n[1] = float(n.y); v.n[2] = float(n.z); }   // true round normals: the welded ones tilt the flat lid
  N n = bevels_::split(g, m, r, o); n->pos = centre; n->rot = euler(o.rot.x, o.rot.y, o.rot.z); return n;
}

/** Board or sign cut from any outline (Shape, holes too), front facing +z, from z = 0 to depth, with round edges. A map fills the outline's bounding box and reads right on the front, and mirrored back on the rear. */
inline N softBoard(const Shape& s, double depth, vec3 at, Mat m, Bevel o = {}) {
  vec2 lo = s.p[0], hi = lo; for (auto q : s.p) { lo = {std::min(lo.x, q.x), std::min(lo.y, q.y)}; hi = {std::max(hi.x, q.x), std::max(hi.y, q.y)}; } const vec2 size = hi - lo; double r = bevels_::radius({size.x, size.y, depth}, o.r);
  auto room = [&](std::vector<vec2> p, bool ccw) { double a = 0; for (size_t k = 0; k < p.size(); k++) { vec2 b = p[k], c = p[(k + 1) % p.size()]; a += b.x * c.y - c.x * b.y; } if ((a > 0) != ccw) std::reverse(p.begin(), p.end()); std::vector<vec2> q; for (auto b : p) if (q.empty() || length(b - q.back()) > 1e-6) q.push_back(b); while (q.size() > 1 && length(q[0] - q.back()) < 1e-6) q.pop_back();
    const size_t n = q.size(); auto turn = [&](size_t k) { const vec2 u = q[k % n] - q[(k + n - 1) % n], v = q[(k + 1) % n] - q[k % n]; return std::tan(clamp(std::atan2(u.x * v.y - u.y * v.x, u.x * v.x + u.y * v.y), -2.6, 2.6) / 2); }; for (size_t k = 0; k < n; k++) { const double t = turn(k) + turn(k + 1); if (t > 1e-6) r = std::min(r, 0.9 * length(q[(k + 1) % n] - q[k]) / t); } };   // an edge may shrink, never turn inside out
  room(s.p, true); for (auto& h : s.holes) room(h, false); r = std::max(r, 1e-4); Geo g = extrudeGeo(s, {.depth = depth, .bevel = r, .seg = 2});
  for (auto& v : g->v) { const double z = v.p[2], up = clamp((std::max(0.0, z - (depth - r)) - std::max(0.0, r - z)) / r, -1, 1), q = std::hypot(v.n[0], v.n[1]), k = std::sqrt(1 - up * up) / std::max(q, 1e-9); v.n[0] = float(v.n[0] * k); v.n[1] = float(v.n[1] * k); v.n[2] = float(up); const double u = (v.p[0] - lo.x) / size.x; v.uv[0] = float(up < -0.99 ? 1 - u : u); v.uv[1] = float((v.p[1] - lo.y) / size.y); }   // true normals: the welded ones tilt the flat front
  N n = bevels_::split(g, m, r, o); n->pos = at; n->rot = euler(o.rot.x, o.rot.y, o.rot.z); return n;
}

/** Bolts at given places, heads pointing along out. hex: a nut with six sides, otherwise a round rivet. size = width of the head. One draw call. */
inline N bolts(const std::vector<vec3>& at, vec3 out, Mat m, double size = 0.026, bool hex = false) {
  const double r = size / 2; Geo g = hex ? latheGeo({{r, -r * 0.3}, {r, r * 0.62}, {r * 0.8, r * 0.8}, {0, r * 0.8}}, 6) : latheGeo({{r, -r * 0.2}, {r * 0.94, r * 0.3}, {r * 0.6, r * 0.62}, {0, r * 0.74}}, 9);
  N n = mesh(g, m); for (vec3 p : at) n->inst.push_back(mat4::compose(p, quat::between({0, 1, 0}, normalize(out)), {1, 1, 1})); return n;
}
/** n bolts in a row from a to b, both ends included: along a panel's edge, a plank, a beam. */
inline N boltRow(vec3 a, vec3 b, int n, vec3 out, Mat m, double size = 0.026, bool hex = false) { std::vector<vec3> p; for (int i = 0; i < n; i++) p.push_back(a + (b - a) * (n > 1 ? i / (n - 1.0) : 0.5)); return bolts(p, out, m, size, hex); }
/** n bolts round a ring: wheels, lids, lamps, drums. */
inline N boltRing(vec3 centre, double radius, int n, vec3 out, Mat m, double size = 0.026, bool hex = false) { const quat q = quat::between({0, 0, 1}, normalize(out)); std::vector<vec3> p; for (int i = 0; i < n; i++) p.push_back(centre + q * vec3{radius * std::cos(2 * PI * i / n), radius * std::sin(2 * PI * i / n), 0}); return bolts(p, out, m, size, hex); }

/** Raised strip along a path that lies on a surface: seams, door frames, belts of chrome. out = away from the surface, high = how far it stands out. For a frame end the path where it began. */
inline N softTrim(const std::vector<vec3>& path, vec3 out, Mat m, double wide = 0.03, double high = 0.012, Bevel o = {}) {
  N g = group(); out = normalize(out); for (size_t i = 0; i + 1 < path.size(); i++) { const vec3 d = path[i + 1] - path[i], x = normalize(d);
    N n = softBox({length(d) + wide * (path.size() > 2 ? 1 : 0), wide, high * 2}, {}, m, o); const vec3 c = (path[i] + path[i + 1]) * 0.5; const quat a = quat::between({1, 0, 0}, x); const vec3 z = a * vec3{0, 0, 1}; const double tw = std::atan2(dot(cross(z, out), x), dot(z, out)); n->pos = c; n->rot = quat::axis(x, tw) * a; g->add(n); } return g;   // half of it is sunk in
}
}  // namespace rk::eight
