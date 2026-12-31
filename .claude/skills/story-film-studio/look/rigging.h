// RIGGING: parts are joined and drive each other, nothing moves alone. The road turns the wheels, the wheel pushes the rod, the body dips on its springs, the flags follow late.
// Everything is computed from the path itself, so any frame can be drawn on its own. Paths are asked for times before 0 too: s = 5 * t is right, s = 5 * max(0, t) is a jerk at t = 0.
// Vehicles as in the films: nose along +x, y up, metres, seconds. Angles in radians, only key lists and Hang.most in degrees.
#pragma once
#include "kit.h"
#include <unordered_map>

namespace rk::eight {
using Path = std::function<double(double)>;                 // time -> metres (or any other number)
using Ground = std::function<double(double, double)>;       // (metres along the road, z of the wheel) -> how high the road is there
/** A place and a turn. */
struct Where { vec3 p; quat r; vec3 operator*(vec3 q) const { return p + r * q; } Where operator*(const Where& o) const { return {*this * o.p, r * o.r}; } };
using Moves = std::function<Where(double)>;                 // time -> where something is

namespace rigging_ {
constexpr double STEP = 1.0 / 60;
/** Weights of a damped spring over its own past, until 1 % is left. push: answer to a force; else: the spring follows a value. The list never changes with t, so nothing pops. */
inline std::vector<double> past(double hz, double damp, bool push) {
  damp = clamp(damp, 0.03, 0.95); const double w = 2 * PI * hz, k = damp * w, d = w * std::sqrt(1 - damp * damp); const int n = std::min(1500, int(4.6 / k / STEP) + 2); std::vector<double> l(n); double sum = 0;
  for (int i = 0; i < n; i++) { const double x = i * STEP, h = std::exp(-k * x) * std::sin(d * x) / d, dh = std::exp(-k * x) * std::cos(d * x) - k * h; l[i] = (push ? w * w * h : w * w * h + 2 * k * dh) * (i ? 1 : 0.5); sum += l[i]; }
  for (double& q : l) q /= sum; return l;
}
inline double sum(const std::vector<double>& l, const Path& f, double t) { double v = 0; for (size_t i = 0; i < l.size(); i++) v += l[i] * f(t - i * STEP); return v; }
inline void loose(const N& n) { n->dynamic = true; for (auto& k : n->kids) loose(k); }
inline double wave(double t, double s) { return 0.6 * std::sin(t * 1.9 + s) + 0.3 * std::sin(t * 4.3 + s * 2.1) + 0.1 * std::sin(t * 9.7 + s * 0.7); }
/** Adds up f along the road from 0 to s, in fixed pieces of 25 cm: exact enough for wheels, and no jump when s grows. */
template <class T, class F> T along(double s, F f) { constexpr double c = 0.25; const double way = s < 0 ? -1 : 1, all = std::fabs(s); T v{}; for (int i = 0; i * c < all; i++) { const double a = i * c, b = std::min(all, a + c); v += (f(way * a) + f(way * (a + b) / 2) * 4 + f(way * b)) * (way * (b - a) / 6); } return v; }
[[noreturn]] inline void broken(const char* what) { fprintf(stderr, "rigging: %s\n", what); exit(1); }
}  // namespace rigging_

inline double speedOf(const Path& s, double t) { return (s(t + 0.01) - s(t - 0.01)) / 0.02; }
inline double accelOf(const Path& s, double t) { constexpr double h = 1.0 / 60; return (s(t + h) - 2 * s(t) + s(t - h)) / (h * h); }

/** The road travelled when you only know speeds: {{0, 5}, {2, 5}, {3.2, 0}} = 5 m/s until second 2, standing at 3.2. from = metres at t = 0. */
inline Path drive(std::vector<vec2> speeds, double from = 0) {
  auto run = [speeds](double t) { double s = 0; if (t <= speeds[0].x) return speeds[0].y * (t - speeds[0].x);
    for (size_t i = 0; i < speeds.size(); i++) { const vec2 a = speeds[i]; if (i + 1 == speeds.size()) return s + a.y * (t - a.x); const vec2 b = speeds[i + 1]; const double T = b.x - a.x, u = clamp((t - a.x) / T); s += T * (a.y * u + (b.y - a.y) * (u * u * u - u * u * u * u / 2)); if (t <= b.x) return s; } return s; };
  const double zero = run(0); return [=](double t) { return from + run(t) - zero; };
}
/** Follows a value late and swings past it, like a spring: hz = swings a second, damp 0.1 = rings long, 0.7 = just soft. */
inline Path follow(Path f, double hz, double damp) { auto l = rigging_::past(hz, damp, false); return [=](double t) { return rigging_::sum(l, f, t); }; }
/** Bumps and holes in the road: {metre, height, length}. rough = small unevenness everywhere (0.004 = asphalt, 0.012 = dirt road). */
inline Ground bumps(std::vector<vec3> list, double rough = 0) {
  return [=](double d, double z) { double h = rough * (std::sin(d * 2.1 + z * 1.3) + 0.6 * std::sin(d * 4.7 - z * 2)); for (auto& b : list) { const double u = (d - b.x) / b.z; if (std::fabs(u) < 0.5) h += b.y * std::pow(std::cos(PI * u), 2); } return h; };
}

// ------------------------------------------------------------------ vehicles
/** s = road travelled. hubs = middle of each wheel while it stands (vehicle space). turn = heading for a distance (radians, + = to the left): the front wheels then steer exactly as the bend needs. onSpot: the land runs past, the vehicle stays. */
struct Vehicle { Path s; std::vector<vec3> hubs; double r = 0.38; Ground ground = nullptr; Path turn = nullptr; bool onSpot = false; double hz = 1.5, damp = 0.32, dip = 0.011; };   // hz, damp: the springs. dip: radians per m/s2 of braking
struct Rolling { Where at; double angle; };                  // a wheel: place and steering, and how far it has turned (top forward)

/** Where the vehicle stands on its road, without springs. */
inline Where onRoad(const Vehicle& v, double t) {
  const double s = v.s(t); if (!v.turn) return {{v.onSpot ? 0 : s, 0, 0}, {}}; double back = 1e9; for (vec3 h : v.hubs) back = std::min(back, h.x);
  vec3 p = vec3{back, 0, 0} + rigging_::along<vec3>(s, [&](double d) { const double a = v.turn(d); return vec3{std::cos(a), 0, -std::sin(a)}; });   // the rear axle runs along the curve
  const quat q = quat::axis({0, 1, 0}, v.turn(s)); p = p - q * vec3{back, 0, 0}; if (v.onSpot) p = {}; return {p, q};
}
/** Wheel i, seen from the vehicle: it rolls exactly as far as its own hub travels, stays on the road and never dips with the body. */
inline Rolling wheelOf(const Vehicle& v, int i, double t) {
  const vec3 h = v.hubs.at(i); const double s = v.s(t); double y = v.ground ? v.ground(s + h.x, h.z) : 0; if (!v.turn) return {{h + vec3{0, y, 0}, {}}, s / v.r}; double back = 1e9; for (vec3 q : v.hubs) back = std::min(back, q.x);
  auto bend = [&](double d) { return (v.turn(d + 0.01) - v.turn(d - 0.01)) / 0.02; }; const double x = h.x - back, way = rigging_::along<double>(s, [&](double d) { const double b = bend(d); return std::hypot(1 + b * h.z, b * x); }), b = bend(s);
  return {{h + vec3{0, y, 0}, quat::axis({0, 1, 0}, std::atan2(b * x, 1 + b * h.z))}, way / v.r};
}
/** The body on its springs, seen from the vehicle: nose down when it brakes, back when it starts, bobbing after a bump, leaning out of a bend. */
inline Moves bodyOf(const Vehicle& v) {
  auto l = rigging_::past(v.hz, v.damp, false); vec3 mid; for (vec3 h : v.hubs) mid += h / v.hubs.size(); double xx = 1e-9, zz = 1e-9; for (vec3 h : v.hubs) { xx += (h.x - mid.x) * (h.x - mid.x); zz += (h.z - mid.z) * (h.z - mid.z); }
  return [=](double t) { double up = 0, nose = 0, side = 0; for (size_t i = 0; i < l.size(); i++) { const double q = t - i * rigging_::STEP, s = v.s(q);
      nose += l[i] * v.dip * accelOf(v.s, q); if (v.turn) { const double k = speedOf(v.s, q); side += l[i] * v.dip * k * k * (v.turn(s + 0.05) - v.turn(s - 0.05)) / 0.1; }
      if (v.ground) for (vec3 h : v.hubs) { const double y = l[i] * v.ground(s + h.x, h.z); up += y / v.hubs.size(); nose += y * (h.x - mid.x) / xx; side -= y * (h.z - mid.z) / zz; } }
    const quat r = euler(side, 0, nose); return Where{mid + vec3{0, up, 0} - r * mid, r}; };
}
/** The body in the world, remembered within a frame: pass it to hang() and to anything else that rides along. */
inline Moves riding(const Vehicle& v) {
  auto body = bodyOf(v); auto seen = std::make_shared<std::unordered_map<double, Where>>();
  return [=](double t) { auto it = seen->find(t); if (it != seen->end()) return it->second; if (seen->size() > 20000) seen->clear(); return (*seen)[t] = onRoad(v, t) * body(t); };
}
/** Puts body and wheels into the world and moves them. Wheels are built round their own middle, axle along z (see takeOut), one for each hub. People who ride along: person(w, who, at, base, body.get()). */
inline N rig(World& w, N body, std::vector<N> wheels, Vehicle v) {
  if (wheels.size() != v.hubs.size()) rigging_::broken("one wheel for each hub, please"); N all = group({body}); all->add(wheels); rigging_::loose(all); Node *a = all.get(), *b = body.get(); auto springs = bodyOf(v); w.add(all);
  w.tick([=](double t, World&) { const Where p = onRoad(v, t), q = springs(t); a->pos = p.p; a->rot = p.r; b->pos = q.p; b->rot = q.r; for (size_t i = 0; i < wheels.size(); i++) { const Rolling o = wheelOf(v, i, t); wheels[i]->pos = o.at.p; wheels[i]->rot = o.at.r * quat::axis({0, 0, 1}, -o.angle); } }); return all;
}
/** Cuts a part out of a finished thing so that it can move: everything whose middle lies in the box goes into a new group, built round 'middle'. Before bake(). The jeep's wheels: takeOut(j, {2.95, ROAD + 0.38, 0.86}, {0.3, 0.3, 0.2}). */
inline N takeOut(N from, vec3 middle, vec3 half) {
  auto in = [&](vec3 p) { p = p - middle; return std::fabs(p.x) <= half.x && std::fabs(p.y) <= half.y && std::fabs(p.z) <= half.z; }; N g = group(); std::vector<N> stay;
  for (N k : from->kids) { if (k->geo && !k->inst.empty()) { N c = std::make_shared<Node>(*k); c->inst.clear(); c->instCol.clear(); std::vector<mat4> rest; std::vector<color> col; const bool tint = !k->instCol.empty(); for (size_t i = 0; i < k->inst.size(); i++) { const bool out = in(k->matrix().point(k->inst[i].position())); (out ? c->inst : rest).push_back(k->inst[i]); if (tint) (out ? c->instCol : col).push_back(k->instCol[i]); }
      if (!c->inst.empty()) { c->pos = c->pos - middle; g->add(c); k->inst = rest; k->instCol = col; } if (!k->inst.empty()) stay.push_back(k); }
    else if (k->geo && !k->local && in(k->pos)) { k->pos = k->pos - middle; g->add(k); } else stay.push_back(k); }
  from->kids = stay; if (g->kids.empty()) rigging_::broken("takeOut found nothing there"); return g;
}
/** Dried mud on one side of a wheel: a round, even wheel does not show that it turns, this does. r = radius of the wheel, out = half its width plus a hair. Built like the wheel, axle along z. */
inline void muddy(N wheel, double r, double out, const std::string& col = "#8a6b4c", int seed = 1) {
  rng q(seed); N g = group(); Mat m = uniqueMat(col, {.local = true}); for (int k : {-1, 1}) for (int i = 0; i < 11; i++) { const double a = 0.4 + 2.3 * q(), d = r * (i < 8 ? 0.62 + 0.3 * q() : 0.2 + 0.25 * q()), z = r * (0.05 + 0.11 * q()); N b = mesh(sphereGeo(1, 10, 6), m, {d * std::cos(a), d * std::sin(a), k * out}, euler(0, 0, a)); b->scl = {z * 0.7, z * 1.5, r * 0.02}; g->add(b); } wheel->add(bake(g)); rigging_::loose(wheel);
}
/** A land that runs past at 'speed' (land(w, ROAD, 5)) brakes and starts with the vehicle: first = w.ticks.size() before land() was called. */
inline void landFollows(World& w, size_t first, Path s, double speed) { for (size_t i = first; i < w.ticks.size(); i++) w.ticks[i] = [f = w.ticks[i], s, speed](double t, World& q) { f(s(t) / speed, q); }; }

// ------------------------------------------------------------------ rods. All in the plane of the wheel (x, y), z = how far out. angle: 0 = +x, PI / 2 = up; a rolling wheel's pin sits at start - Rolling.angle
inline vec3 pinAt(vec3 centre, double r, double angle) { return centre + vec3{std::cos(angle), std::sin(angle), 0} * r; }
/** Piston end of a rod: it can only move on the straight line through 'line' in direction 'way' (radians), the rod keeps its length. */
inline vec3 slider(vec3 pin, double rod, vec3 line, double way = 0) { const vec3 d{std::cos(way), std::sin(way), 0}, n{-d.y, d.x, 0}; const double off = dot(pin - line, n), q = rod * rod - off * off; if (q < 0) rigging_::broken("the rod is too short for its slider"); vec3 p = line + d * (dot(pin - line, d) + std::sqrt(q)); p.z = pin.z; return p; }
/** Free end of a pedal or lever: fixed at 'pivot', 'arm' long, joined to the pin by a rod. side = 1 or -1: which of the two ways the elbow bends. */
inline vec3 lever(vec3 pin, double rod, vec3 pivot, double arm, int side = 1) { vec3 d = pivot - pin; d.z = 0; const double L = length(d), a = (rod * rod - arm * arm + L * L) / (2 * L), h = rod * rod - a * a; if (h < 0) rigging_::broken(("rod " + std::to_string(rod) + " and lever " + std::to_string(arm) + " do not span " + std::to_string(L) + " m from pin to pivot").c_str()); return pin + d / L * a + vec3{-d.y, d.x, 0} / L * (side * std::sqrt(h)); }
/** A rod from its first eye at the origin to the second at x = len. Lay it with layRod(). */
inline N rod(double len, double thick, Mat m, Mat boltMat = nullptr) { N g = group({slab({0, -thick * 0.42, -thick * 0.25}, {len, thick * 0.42, thick * 0.25}, m, {.r = thick * 0.1})}); for (double x : {0.0, len}) { g->add(mesh(cylinderGeo(thick, thick, thick * 0.7, 24), m, {x, 0, 0}, euler(PI / 2, 0, 0))); g->add(mesh(cylinderGeo(thick * 0.45, thick * 0.45, thick * 1.0, 6), boltMat ? boltMat : m, {x, 0, 0}, euler(PI / 2, 0, 0))); } rigging_::loose(g); return g; }
/** Lays a part built along +x with its origin on a, pointing at b. Use it in a tick. */
inline void layRod(Node* n, vec3 a, vec3 b) { const vec3 d = normalize(b - a); n->pos = a; n->rot = quat::axis({0, 0, 1}, std::atan2(d.y, d.x)) * quat::axis({0, 1, 0}, -std::asin(clamp(d.z, -1, 1))); }

// ------------------------------------------------------------------ things that hang, and hinges
/** len = metres from the hook to the heavy part (sets the tempo). air = how much the airstream takes it along (0 a ring or lamp indoors, 0.6 a paper flag, 1 cloth). wind = metres a second. axis: a thing on a line or rod only swings about it. most = degrees. */
struct Hang { double len = 0.25, damp = 0.18, air = 0; vec3 wind{}; double seed = 0; vec3 axis{}; double most = 65; };
/** The turn of a hanging thing (built downward from its hook), from the path of the hook in the world: it stays behind when the hook starts, swings on when it stops. */
inline std::function<quat(double)> swing(std::function<vec3(double)> hook, Hang h) {
  auto l = rigging_::past(std::sqrt(9.81 / h.len) / (2 * PI), h.damp, true);
  return [=](double t) { constexpr double e = rigging_::STEP; vec3 lean, a = hook(t + e), b = hook(t);
    for (size_t i = 0; i < l.size(); i++) { const double q = t - i * e; const vec3 c = hook(q - e); vec3 push = (a - b * 2 + c) / (-e * e); if (h.air > 0) { const vec3 rel = h.wind - (a - c) / (2 * e), over = cross({0, 1, 0}, rel); push += (rel * (1 + 0.45 * rigging_::wave(q, h.seed)) + over * (0.35 * rigging_::wave(q * 1.7, h.seed + 5))) * h.air; } lean += push * (l[i] / 9.81); a = b; b = c; }
    lean.y = 0; if (length(h.axis) > 0) lean = lean - h.axis * (dot(lean, h.axis) / dot(h.axis, h.axis)); const double k = length(lean), m = rad(h.most); if (k < 1e-9) return quat{}; const vec3 d = lean / k; const double g = m * std::tanh(k / m); return quat::axis({-d.z, 0, d.x}, g); };
}
/** Hangs a thing (built downward from its hook at the origin) on something that moves: on = riding(v), at = the hook on the body. Adds it to the world by itself. For a fixed hook leave 'on' out. */
inline Node* hang(World& w, N thing, vec3 at, Hang h = {}, Moves on = nullptr) {
  rigging_::loose(thing); Node* n = w.add(thing); auto hook = [=](double t) { return on ? on(t) * at : at; }; auto turn = swing(hook, h); w.tick([=](double t, World&) { const quat yaw = on ? [&] { const vec3 f = on(t).r * vec3{1, 0, 0}; return quat::axis({0, 1, 0}, std::atan2(-f.z, f.x)); }() : quat{}; n->pos = hook(t); n->rot = turn(t) * yaw; }); return n;
}
/** From t on the part goes to deg, in 'move' seconds. */
struct Turn { double t, deg, move = 0.5; };
/** Door, lid, bell: angle in radians from a key list. hz, damp: how it swings after (door 1.6 / 0.45, bell 0.9 / 0.06). shut: it cannot go below this many degrees and knocks back from the frame. */
inline Path hinge(std::vector<Turn> keys, double hz = 1.6, double damp = 0.45, double shut = -1e9) {
  auto to = [=](double t) { double a = keys.empty() ? 0 : keys[0].deg; for (size_t i = 1; i < keys.size(); i++) a += (keys[i].deg - keys[i - 1].deg) * smoothstep(0, 1, (t - keys[i].t) / std::max(0.05, keys[i].move)); return a; }; auto soft = follow(to, hz, damp);
  return [=](double t) { const double a = soft(t); return rad(a < shut ? shut + (shut - a) * 0.5 : a); };
}
/** Turns a part about its own origin (build it with the hinge line there). The first key is where it starts. */
inline void onHinge(World& w, N n, vec3 axis, Path angle) { rigging_::loose(n); Node* p = n.get(); const quat rest = n->rot; w.tick([=](double t, World&) { p->rot = rest * quat::axis(axis, angle(t)); }); }
}  // namespace rk::eight
