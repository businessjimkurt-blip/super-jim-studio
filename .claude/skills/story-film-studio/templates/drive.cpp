// A drive in one unbroken take with all eight words: wet road, flooded field, rain, sparks, glowing lamps, the camera path the owner liked.
// Change first: the light (lowSun, sky), who rides (who[]), what stands beside the road (land), the length (END).
#include "world/studio.h"
namespace {
constexpr double END = 12, SPEED = 7;
W driveShot() {
  using namespace rk::eight; const vec3 flow{-SPEED, 0, 0}; auto w = world(GOLD, {0.35, 0.36, 0.87}, 1.3); Look& L = w->look;
  // 4 shadows and 8 film: one low sun from the side under a dark sky
  lowSun(*w, {6.5, 0.4, 4.5}, {0.6, 0.6, 0}, {.hour = Hour::Golden, .from = -4, .size = 9, .up = 25}); finish(*w, "golden"); L.sun.k *= 0.82; L.sky = {"#34416a", "#6d7298", "#f2bd8c"}; L.clouds = 0.9; L.dark = 0.45;
  // the land runs past, near things smear, the road streaks
  land(*w, ROAD, SPEED, true); clouds(*w); rush(*w, {-SPEED, 0, 0}); ground(*w, {-45, ROAD + 0.012, -2.45}, {45, ROAD + 0.012, 2.85}, "#6f6263", [](double t) { return -SPEED * t; }, SPEED);
  // 1 bevels and 3 materials are in the model, 2 rigging: springs, wheels that roll as far as the road runs
  const Path way = [](double t) { return SPEED * t; }; N rust = group(); for (int k : {-1, 1}) { const vec3 r{0, k > 0 ? 0 : PI, 0}; rust->add(wearPanel(3.86, 0.8, {-0.61, 0.46, k * 1.05}, {.rot = r, .offset = -6}, 0.2)); rust->add(wearPanel(0.9, 0.66, {1.925, 0.25, k * 1.034}, {.rot = r, .offset = -4}, 0.16)); } N body = group({bake(jeepney(0)), rust, wheel()}); std::vector<vec3> hubs; std::vector<N> stand; for (double x : {AXLE_F, AXLE_B}) for (int k : {-1, 1}) { hubs.push_back({x, ROAD + WHEEL_R, k * 0.9}); stand.push_back(group()); }
  Vehicle v{.s = way, .hubs = hubs, .r = WHEEL_R, .ground = bumps({{9, 0.05, 1.1}, {30, 0.06, 1.2}, {52, 0.05, 1}, {71, 0.05, 1}}, 0.006), .onSpot = true}; N car = rig(*w, body, stand, v); Node* on = body.get(); auto ride = riding(v);
  for (size_t i = 0; i < 4; i++) { N turn = bake(jeepWheel()); stand[i]->add(turn); stand[i]->add(mesh(cylinderGeo(0.35, 0.35, 0.12, 40), surfaced("#17171c"), {0, 0, hubs[i].z < 0 ? 0.04 : -0.04}, euler(PI / 2, 0, 0)));   // stands still behind the blurred wheel, so no lines shine through
     if (hubs[i].z < 0) turn->rot = euler(0, PI, 0); spin(*w, turn, {0, 0, hubs[i].z < 0 ? 1. : -1.}, [=](double t) { return way(t) / WHEEL_R; }, 4); }
  w->ticks.push_back([=](double, World&) { for (auto& s : stand) s->rot = {}; });   // spin() turns the wheels
  for (int s : {-1, 1}) for (int i = 0; i < 13; i++) { N f = group({mesh(coneGeo(0.075, 0.15, 4), surfaced(i % 3 == 0 ? "#f0b52e" : i % 3 == 1 ? "#1f4fa3" : "#d5dbe2"), {0, -0.075, 0}, euler(PI, 0, 0))}); hang(*w, f, {-2.45 + i * 0.38, 1.93, s * 1.1}, {.len = 0.15, .air = 1, .wind = flow}, ride); }
  vec3 at = DRIVER; at.y = sitY("tatay"); auto d = person(*w, "driver", at, PI / 2, on); d->key({.t = 0, .dur = 0, .face = "content", .pose = "relaxed", .gripL = WHEEL + vec3{0.07, 0.03, 0.19}, .gripR = WHEEL + vec3{0.07, 0.03, -0.19}}); d->key({.t = 8.6, .dur = 0.2, .face = "happy", .pop = 0.3});
  const char* who[] = {"estudyante", "lola", "jepoy", "nanay"}; for (int i = 0; i < 4; i++) { auto p = person(*w, who[i], {-2.05 + i * 0.88, sitY(who[i]) + (i == 2 ? 0.16 : 0.07), -0.62}, 0, on); p->key({.t = 0, .dur = 0, .face = i % 2 ? "cheerful" : "content", .pose = "relaxed"}); }
  // 5 reflections: the flooded field beside the road
  water(*w, {car.get()}, {.y = ROAD + 0.03, .area = {Shape::rect(-34, 3.35, 34, 17.5)}, .ripple = 1.0, .mirror = 0.85, .deep = "#3a4050", .murk = 0.34, .rim = 0.25});
  wetRoad(*w, {car.get()}, ROAD + 0.05, {Shape::rect(-22, -2.4, 22, 2.8)}, {{{3.6, 0.47, 0.66}, hex("#ffd28a"), 1.2, 0.14}, {{3.6, 0.47, -0.66}, hex("#ffd28a"), 1.2, 0.14}}, 0.3, "#6a5a58");
  // 6 volumetrics
  mistBanks(*w, {.ground = ROAD, .high = 0.6, .k = 0.25}); sunShafts(*w, {.gaps = skyGaps(*w, {0, ROAD, -8}, 12, 18, 11, 0.55), .k = 2, .ground = ROAD});
  for (int k : {-1, 1}) { const vec3 lamp{3.6, 0.47, k * 0.66}; lightCone(*w, {.at = lamp, .dir = {1, -0.06, 0}, .len = 9, .angle = 11, .k = 0.28, .ground = ROAD, .pool = 0.3, .glow = 0, .specks = 90, .on = on, .power = [](double t) { return 1 - 0.85 * smoothstep(8.8, 10.2, t); }}); glow(*w, {.at = lamp, .face = {1, -0.03, 0}, .r = 0.135, .halo = 2.1, .on = on}); }
  // 7 particles
  for (double x : {AXLE_F, AXLE_B}) spray(*w, vec3{x - 0.1, ROAD + 0.06, 0.92}, flow, 0.8); smoke(*w, vec3{-2.9, ROAD + 0.3, 0.75}, 0.9, {-1.2, 0.3, 0.3}, flow); sparks(*w, vec3{-0.4, ROAD + 0.14, 1.12}, {-1, 0.35, 0.25}, {.n = 150, .speed = 3.6, .ground = ROAD + 0.05, .thick = 0.02, .glow = 14, .flow = flow, .from = 6.2, .to = 7.0});
  w->wind = {-0.8, 0, 0.3}; rain(*w, {{{-6, ROAD + 0.055, -2.4}, {14, 0, 0}, {0, 0, 5.2}, false, flow}, {{-6, ROAD + 0.035, 3.6}, {14, 0, 0}, {0, 0, 7}, true, flow}}, 0.5);
  w->camera = heroPath({}, END); return w;   // it could run you over
}
}
RK_SCENE(drive) { return joinShots({{"drive", END, driveShot}}); }
