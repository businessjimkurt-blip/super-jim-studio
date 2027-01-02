// PAJOTA: what every shot needs. All times are film seconds (World::start).
#pragma once
#include "pj_camp.h"
#include "pj_plane.h"
#include "pj_people.h"
#include "pj_bridge.h"
#include "pj_carts.h"
namespace {
using namespace pajota; using Shots = std::vector<Shot>; using W = std::shared_ptr<World>; using P = std::vector<Whip>;
inline double inDeg(double r) { return r * 180 / PI; }
inline double ramp(double t, double a, double b) { return smoothstep(a, b, t); }
/** A world whose clock shows film seconds. field: with the tall grass; camp: with the camp and its gate. */
struct Place { bool camp = true, road = true, field = false; CampOpt gate = {}; FieldOpt grass = {}; };
W valley(double start, Place p = {}) { auto w = std::make_shared<World>("dusk"); w->start = start; duskLook(*w); if (p.camp) camp(*w, p.gate); if (p.road) road(*w); if (p.field) field(*w, p.grass); return w; }
/** Somebody walks or runs from a to b. */
void go(A a, double t0, double t1, vec3 from, vec3 to) { a->key({.t = t0 - 0.01, .dur = 0, .at = from}); a->key({.t = t0, .dur = t1 - t0, .ease = "linear", .at = to, .walk = 1}); }
/** Dust jumps up where something heavy lands. */
void dustBurstAt(World& w, vec3 at, double t, double k = 1) { cx::dustBurst(w, at, 2.6 * k, .5 * k, t, k < 1 ? 18 : 40); }
void look(A a, double t, double x, double y, double dur = 0.12) { a->key({.t = t, .dur = dur, .gaze = vec2{x, y}}); }
}  // namespace
