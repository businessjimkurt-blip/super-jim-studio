// The camera path the owner liked, for a thing of any size, and the check that a camera move is one even glide.
#pragma once
#include "world/barrio.h"
namespace {
/** The thing it is about. It points along +x and the lens stays on its +z side. detail = something small that moves (a wheel, a latch), person = where the face is that matters. */
struct Hero { double nose = 3.8, tail = -2.7, ground = ROAD; vec3 detail{2.95, -0.22, 0.9}, person{1.2, 0.75, 0.4}; };
/** Whole front, detail, person, the whole thing from far, round to the front, almost under it. The defaults are the jeepney; other sizes scale with the length. 12 seconds is right, less than 9 gets hectic. */
std::vector<Stop> heroStops(const Hero& h, double seconds = 12) {
  const double s = (h.nose - h.tail) / 6.5, k = seconds / 12; if (s <= 0) throw std::runtime_error("heroPath: the nose must lie at a larger x than the tail");
  auto at = [&](double x, double y, double z) { return vec3{h.nose + x * s, h.ground + y * s, z * s}; };
  return {{.t = 0, .p = at(4.4, 0.5, 4.6), .look = at(-1.4, 1.3, 0), .fov = 52},
          {.t = 2.2 * k, .p = h.detail + vec3{1.45, 0.02, 1.8} * s, .look = h.detail + vec3{0, 0.07, 0} * s, .fov = 46},
          {.t = 4.4 * k, .p = h.person + vec3{1.4, -0.35, 4.2} * s, .look = h.person, .fov = 54},
          {.t = 6.6 * k, .p = at(-1.2, 0.95, 11.4), .look = at(-3.45, 0.8, 0), .fov = 60},
          {.t = 8.6 * k, .p = at(4.8, 0.95, 6.4), .look = at(-2, 1.2, 0), .fov = 54},
          {.t = 10.1 * k, .p = at(7, 0.65, 1.9), .look = at(-1.2, 1.25, 0), .fov = 56},
          {.t = seconds, .p = at(2.7, 0.35, 0.55), .look = at(-0.8, 1.45, 0), .fov = 64}};
}
/** Refuses a camera that stops, jerks or races. size = 1 for people and rooms; for bigger things their length in metres / 2.5. Stops the build of the scene with the second where it happens. */
Fly steady(Fly f, double until, double size = 1) {
  Camera a, b, c; for (int i = 1; i + 2 < int(until * 30); i++) {
    f((i - 1) / 30.0, a); f(i / 30.0, b); f((i + 1) / 30.0, c); const vec3 v = (b.pos - a.pos) * 30, n = (c.pos - b.pos) * 30; const double turn = std::acos(clamp(dot(a.forward(), b.forward()), -1, 1)) * 180 / PI * 30, zoom = std::fabs(b.fov - a.fov) * 30; const std::string at = " at second " + std::to_string(i / 30.0);
    if (length(n - v) > 0.3 * size) throw std::runtime_error("camera: it jerks" + at); if (length(v) > 2.6 * size || turn > 75) throw std::runtime_error("camera: it races" + at); if (length(v) / size + turn / 60 + zoom / 40 < 0.015) throw std::runtime_error("camera: it stands still" + at);
  }
  return f;
}
Fly heroPath(const Hero& h = {}, double seconds = 12) { return steady(take(heroStops(h, seconds), seconds, false), seconds, (h.nose - h.tail) / 2.5); }
}
