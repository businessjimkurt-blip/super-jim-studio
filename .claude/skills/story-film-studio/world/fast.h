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
void shake(World& w, double at, double k = 1, double len = 0.6) { auto f = w.camera; w.camera = [=](double t, Camera& c) { f(t, c); const double s = t - at; if (s < 0 || s > len * 2) return; const double a = 0.015 * k * std::exp(-4 * s / len); c.rot = c.rot * eulerYXZ(a * std::sin(s * 47), a * std::sin(s * 38 + 1), a * 0.8 * std::sin(s * 42 + 2)); }; }
struct WordOpt { std::string face = "#fff3d2", side = "#b3261e"; double depth = 0.28, glow = 0.35, gap = 0.03; std::string font = "Anton-Regular"; };   // depth and gap in heights of the word
/** A word as real, thick letters that stand in the world: only for key words (1945, SUICIDE, 516). Foot on y = 0, middle on x = 0, readable from +z. height in metres. */
N bigWord(const std::string& text, double height, WordOpt o = {}) {
  const Font& f = Font::get(o.font); double top = 0; for (auto& c : f.glyph('H').contours) for (auto& p : c) top = std::max(top, p[1]); const double k = height / std::max(top, 0.1); double x = 0; N g = group(); Mat face = surf(o.face, {.emit = o.glow}), side = surf(o.side, {.emit = o.glow * 0.5});
  auto area = [](const std::vector<vec2>& q) { double a = 0; for (size_t i = 0; i < q.size(); i++) { const vec2 &b = q[i], &c = q[(i + 1) % q.size()]; a += b.x * c.y - c.x * b.y; } return a / 2; };
  auto inside = [](const std::vector<vec2>& q, vec2 p) { bool in = false; for (size_t i = 0, j = q.size() - 1; i < q.size(); j = i++) if ((q[i].y > p.y) != (q[j].y > p.y) && p.x < (q[j].x - q[i].x) * (p.y - q[i].y) / (q[j].y - q[i].y) + q[i].x) in = !in; return in; };
  for (unsigned char ch : text) { const auto& gl = f.glyph(ch); std::vector<std::vector<vec2>> C; for (auto& c : gl.contours) { std::vector<vec2> q; const size_t n = c.size(); auto P = [&](size_t i) { return vec2{(c[i % n][0]) * k + x, c[i % n][1] * k}; }; auto on = [&](size_t i) { return c[i % n][2] > 0.5; };
      for (size_t i = 0; i < n; i++) { if (on(i)) { q.push_back(P(i)); continue; } const vec2 m = P(i), a = on(i + n - 1) ? P(i + n - 1) : (P(i + n - 1) + m) * 0.5, b = on(i + 1) ? P(i + 1) : (P(i + 1) + m) * 0.5; for (int s = 1; s <= 5; s++) { const double u = s / 6.0; q.push_back(a * ((1 - u) * (1 - u)) + m * (2 * u * (1 - u)) + b * (u * u)); } if (!on(i + 1)) q.push_back(b); }
      std::vector<vec2> r; for (auto& p : q) if (r.empty() || std::hypot(p.x - r.back().x, p.y - r.back().y) > 1e-4 * height) r.push_back(p); if (r.size() > 2 && std::hypot(r[0].x - r.back().x, r[0].y - r.back().y) < 1e-4 * height) r.pop_back(); if (r.size() > 2) C.push_back(r); }
    double big = 0; for (auto& q : C) if (std::fabs(area(q)) > std::fabs(big)) big = area(q);
    for (auto& q : C) if (area(q) * big > 0) { Shape s(q); if (area(q) < 0) std::reverse(s.p.begin(), s.p.end()); for (auto& h : C) if (area(h) * big < 0 && inside(q, h[0])) { auto r = h; if (area(r) > 0) std::reverse(r.begin(), r.end()); s.hole(r); } const double d = o.depth * height;
      g->add(mesh(extrudeGeo(s, {.depth = d}), side, {0, 0, -d})); g->add(mesh(extrudeGeo(s, {.depth = 0.02 * height}), face, {0, 0, 0.001})); }
    x += gl.advance * k + o.gap * height; }
  for (auto& n : g->kids) n->pos.x -= (x - o.gap * height) / 2; return bake(g);
}
/** The word falls into the world at t0 (lands exactly then, squashes, settles) and drops into the ground at t1. */
Node* slam(World& w, N word, vec3 at, double yaw, double t0, double t1 = 1e9, double from = 5) {
  N h = group({word}); h->dynamic = true; h->pos = at; h->rot = euler(0, yaw, 0); Node* q = w.add(h); w.tick([=](double t, World&) { const double fall = clamp((t - t0 + 0.13) / 0.13, 0, 1), s = t - t0, out = clamp((t - t1) / 0.18, 0, 1); q->visible = fall > 0 && out < 1; const double b = s > 0 ? 0.28 * std::exp(-9 * s) * std::cos(26 * s) : -0.15 * fall; q->pos = at + vec3{0, from * (1 - fall * fall) - 4 * out * out, 0}; q->scl = {1 + b * 0.5, 1 - b, 1 + b * 0.5}; }); return q;
}
}
