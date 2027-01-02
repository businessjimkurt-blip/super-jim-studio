// ULTRA FAST PACE: the camera. It rests 0.8 to 2 seconds on a thing, still drifting, then whips to the next one in 0.25 to 0.6 s with real motion blur. No cuts.
//   auto w = ...; whips(*w, {{.t = 0, .p = {0, 2, 9}, .look = {0, 2, 0}, .fov = 40, .drift = {0, 0, -0.4}},
//                            {.t = 1.9, .p = {6, 1.5, 3}, .look = {9, 1.2, 0}, .fov = 34, .whip = 0.4}}, 4.0);
// .t = the moment it ARRIVES (put it 2 frames before the word). Landscape: fov is the height of the picture; 28 to 36 for faces, 40 to 50 for places, 60 for speed.
#pragma once
#include "world/studio.h"
namespace {
struct Whip {
  double t; vec3 p, look; double fov = 40;
  double whip = 0.42;            // seconds the move to this stop takes; 1 to 2 = a flight (drone rise, push through a gate)
  vec3 drift{}, glance{};        // metres a second while it rests: the camera, and the point it looks at
  double zoom = 0, roll = 0;     // degrees of fov a second while it rests; degrees of tilt
  double arc = 0;                // metres the way bends up on the move (over a fence, a roof)
  double kick = 1;               // how much it overshoots and settles; 0 for flights
};
struct FastOpt { double hand = 1; double shutter = 1 / 55.; double longest = 3.2; };   // hand = handheld shaking, longest = the longest rest that is allowed
inline double smoother(double x) { x = clamp(x, 0, 1); return x * x * x * (x * (x * 6 - 15) + 10); }
Fly whipPath(std::vector<Whip> S, double until, FastOpt o = {}) {
  if (S.empty()) throw std::runtime_error("whips: no stops"); double rest = 0;
  for (size_t k = 0; k < S.size(); k++) { if (k && S[k].t - S[k].whip < S[k - 1].t - 1e-6) throw std::runtime_error("whips: stop " + std::to_string(k) + " starts to move before the camera arrived at the one before, second " + std::to_string(S[k].t));
    const double end = k + 1 < S.size() ? S[k + 1].t - S[k + 1].whip : until; rest = end - S[k].t; if (rest > o.longest) throw std::runtime_error("whips: it rests " + std::to_string(rest) + " s at stop " + std::to_string(k) + ". Add a stop, or set FastOpt::longest if it is the quiet moment"); }
  return [S, o](double t, Camera& c) {
    size_t i = 0; while (i + 1 < S.size() && t >= S[i + 1].t - S[i + 1].whip) i++; const Whip& b = S[i];
    struct Pose { vec3 p; double yaw, pitch, far, fov, roll; };
    auto pose = [&](const Whip& s) { const double u = t - s.t; const vec3 p = s.p + s.drift * u, d = s.look + s.glance * u - p; return Pose{p, std::atan2(-d.x, -d.z), std::atan2(d.y, std::hypot(d.x, d.z)), length(d), s.fov + s.zoom * u, s.roll}; };
    Pose q = pose(b); if (i) { const Pose a = pose(S[i - 1]); const double x = b.whip > 0 ? (t - (b.t - b.whip)) / b.whip : 1, s = std::max(0., t - b.t); const double u = x < 1 ? smoother(x) : 1 + 0.018 * b.kick * std::exp(-8 * s) * std::sin(24 * s), v = clamp(u, 0, 1);
      const double turn = std::remainder(q.yaw - a.yaw, 2 * PI); q.p = mix(a.p, q.p, v) + vec3{0, b.arc * 4 * v * (1 - v), 0}; q.yaw = a.yaw + turn * u; q.pitch = lerp(a.pitch, q.pitch, u); q.fov = lerp(a.fov, q.fov, v) + (x < 1 ? 7 * std::sin(PI * v) * std::min(1., std::fabs(turn)) : 0); q.roll = lerp(a.roll, q.roll, v) + (x < 1 ? clamp(-turn * 3, -4., 4.) * std::sin(PI * v) : 0); }
    const double h = o.hand * 0.0028 * q.fov / 40; q.yaw += h * (std::sin(t * 2.1) + 0.5 * std::sin(t * 5.3 + 1)); q.pitch += h * 0.8 * (std::sin(t * 2.7 + 2) + 0.5 * std::sin(t * 6.1));
    c.pos = q.p; c.fov = q.fov; c.rot = eulerYXZ(q.pitch, q.yaw, rad(q.roll)); };
}
void whips(World& w, std::vector<Whip> stops, double until, FastOpt o = {}) { w.camera = whipPath(std::move(stops), until, o); w.shutter = o.shutter; }
/** Adds a blow to the camera that is already set: explosions, a gate, the BANG. */
void shake(World& w, double at, double k = 1, double len = 0.6) { auto f = w.camera; w.camera = [=](double t, Camera& c) { f(t, c); const double s = t - at; if (s < 0 || s > len * 2) return; const double a = 0.02 * k * std::exp(-4 * s / len); c.rot = c.rot * eulerYXZ(a * std::sin(s * 71), a * std::sin(s * 57 + 1), a * 0.8 * std::sin(s * 63 + 2)); }; }
}
