// PAJOTA'S RAID, the 60 second test of ULTRA FAST PACE. Shot list: MAP.md. Every border between two shots lies in the middle of a whip.
#include "PAJOTA_shots.h"

namespace {
// ------------------------------------------------------------------ 0 to 7.25: the pilot, the engine, the camp, "It's broken!"
W cockpitShot() {
  auto w = std::make_shared<World>("dusk"); duskLook(*w, {.far = false, .ground = false}); w->nearShadow = {{0, .5, 0}, 4, 90, .009};
  cockpit(*w, {.ignition = [](double t) { return 1 - ramp(t, 0.84, 0.90); }, .alarm = [](double t) { return t > .89 ? 1. : 0.; }, .shake = [](double) { return 0.4; }, .at = {0, 60, 0}});
  auto a = someone(*w, "pilot", {-.05, 60.10 + sitY("paolo", 0.0), 0}); feels(a, -1, "chew"); bubble(a, -0.35); feels(a, 0.62, "oneBrow");
  nameSign(*w, {.69, 60.41, .552}, 0, .085, -PI / 2); whips(*w, {{.t = 0, .p = {.78, 60.92, .17}, .look = {0, 60.74, .03}, .fov = 60, .drift = {-.10, 0, -.02}}, {.t = .78, .p = {.28, 60.62, .47}, .look = {.72, 60.46, .33}, .fov = 42, .whip = .36, .drift = {.12, -.02, -.04}},
             {.t = 1.45, .p = {.2, 60.7, .4}, .look = {-.9, 60.9, 1.2}, .fov = 46, .whip = .36}}, 1.6);
  return w; }

const vec3 UP{-6, 34, 30};   // where the plane hangs over the camp while its engine dies
P campWay() { return {{.t = 1.05, .p = UP + vec3{2, 2, -14}, .look = UP + vec3{20, 3, -16}, .fov = 46}, {.t = 1.45, .p = UP + vec3{9.5, .6, -7.5}, .look = UP + vec3{3.4, .1, -2.4}, .fov = 42, .whip = .4, .drift = {-.9, .2, .5}},
  {.t = 2.62, .p = {-3, 17, 33}, .look = {0, 1, -9}, .fov = 46, .whip = .55, .drift = {.3, -4.5, -5}}, {.t = 3.48, .p = {-4.6, 4.0, 6.5}, .look = {-9, 6.3, -2.4}, .fov = 42, .whip = .4, .drift = {-.3, .1, -.5}},
  {.t = 4.05, .p = {1.2, 1.45, 7.2}, .look = {1.55, 1.45, 1}, .fov = 32, .whip = .32, .drift = {0, 0, -.35}}, {.t = 5.44, .p = {.55, 1.55, 4.4}, .look = {.95, 1.55, 1.6}, .fov = 30, .whip = .26, .drift = {0, 0, -.18}},
  {.t = 6.72, .p = {2.25, 1.12, 4.2}, .look = {2.35, 1.1, 1.8}, .fov = 25, .whip = .24, .drift = {0, 0, -.2}}, {.t = 7.46, .p = {.8, 1.5, 13.5}, .look = {0, 1.9, 0}, .fov = 42, .whip = .42, .drift = {-.2, 0, -.45}}}; }
void hangingPlane(World& w, PlaneOpt o) { o.place = [](double t) { return mat4::compose(UP + vec3{0, .25 * std::sin(t * 3), 0}, euler(.05 * std::sin(t * 2.3), 0, -.03), {1, 1, 1}); }; o.air = {-16, 0, 0}; plane(w, o); }
W sputterShot() {
  auto w = valley(1.25); hangingPlane(*w, {.spinL = [](double t) { return 1 - ramp(t, 1.05, 1.9); }, .smoke = [](double t) { return ramp(t, 1.15, 1.3) * (1 - ramp(t, 2.1, 2.4)); }}); whips(*w, campWay(), 8); return w; }
/** The two at the gate: one laughs at everything, one believes nothing. */
struct Two { A g, h; }; Two two(World& w) { return {someone(w, "guard", {.95, 0, 1.6}), someone(w, "guard2", {2.15, 0, 1.8})}; }
W campShot() {
  auto w = valley(2.35, {.gate = {.yaw = [](double t) { return -6 + 12 * std::sin(t * 1.3); }, .pitch = [](double t) { return 6 + 4 * std::sin(t); }}}); auto [g, h] = two(*w); auto up = someone(*w, "guard3", {-8.5, 5.35, -2.3}); lookUp(up, 3.3);
  lookUp(g, 3.9, .2, .7); lookUp(h, 4.0, .1, .4); deadpan(g, 4.75); deadpan(h, 4.85); slowBlink(h, 5.0); laugh(g, 5.40, 7.2); talkLine(g, 5.46, 7.15, "happy"); suspicious(h, 5.9, -1);
  nameSign(*w, {3.25, 0, 2.3}, .55, .7, -.15); whips(*w, campWay(), 8); return w; }

// ------------------------------------------------------------------ 7.25: 1945
W yearShot() {
  auto w = valley(7.25); slam(*w, bigWord("1945", 2.6, {.face = "#ffe9b0"}), {0, 0, 3.2}, .08, 7.77, 9.0, 7); dustBurstAt(*w, {0, .05, 2.7}, 7.79, .8);
  const char* who[] = {"prisoner2", "prisoner1", "prisoner4", "prisoner5", "prisoner3", "prisoner6"}; for (int i = 0; i < 6; i++) { auto a = someone(*w, who[i], {-16.6 + i * .95, 0, -1.3 - .7 * (i % 2)}); feels(a, 0, i % 2 ? "sad" : "nervous"); look(a, 9.5 + .2 * i, .5, -.2); slowBlink(a, 9.9 + .25 * i); }
  whips(*w, {campWay()[6], campWay()[7], {.t = 9.10, .p = {-12.2, 1.35, 3.0}, .look = {-14.4, 1.1, -1.6}, .fov = 42, .whip = .42, .drift = {-.35, 0, -.1}}, {.t = 10.45, .p = {-14.7, 1.35, 1.5}, .look = {-14.8, 1.22, -1.3}, .fov = 30, .whip = .3, .drift = {0, 0, -.12}},
             {.t = 11.50, .p = {.55, 1.58, 1.5}, .look = {0, 1.42, .2}, .fov = 30, .whip = .36, .drift = {-.06, 0, -.16}}, {.t = 13.16, .p = {-4, 2, 4}, .look = {-20, 2, 16}, .fov = 42, .whip = .42}}, 13.3);
  shake(*w, 7.77, 1.1); shake(*w, 11.53, .7, .4); return w; }

// ------------------------------------------------------------------ 12.95: the plan
W hutShot() {
  auto w = valley(12.95, {.camp = false}); pajota::hut(*w, {.line = [](double t) { return ramp(t, 14.1, 15.15); }, .pencil = true});
  const vec3 T = TABLE; auto m = someone(*w, "mucci", {T.x - .55, 0, T.z - .95}), r1 = someone(*w, "ranger1", {T.x - 1.6, 0, T.z - .75}), r2 = someone(*w, "ranger2", {T.x + .5, 0, T.z - 1.05}), p = someone(*w, "pajota", {T.x + 1.75, 0, T.z + .15}), r3 = someone(*w, "ranger3", {T.x - 2.3, 0, T.z + .1});
  feels(m, 0, "sure"); feels(r1, 0, "joy"); feels(r2, 0, "proud"); feels(r3, 0, "joy"); feels(p, 0, "deadpan"); look(p, 15.0, -.6, .3); feels(p, 16.4, "clever"); look(p, 18.1, -.8, .7); oneEyebrow(p, 18.6);
  for (auto& a : {m, r1, r2, r3}) { look(a, 18.0, .9, .05); } feels(r1, 18.5, "sweatSmile"); feels(r2, 18.6, "nervous"); feels(m, 18.7, "oneBrow"); feels(p, 19.4, "deadpan"); look(p, 19.45, -.5, 0); talkLine(p, 19.66, 22.55, "calm");
  jawDrop(m, 21.70); jawDrop(r1, 21.74); eyesPop(r2, 21.72); eyesPop(r3, 21.78); slam(*w, bigWord("SUICIDE", .78, {.face = "#ffd23e"}), {T.x - .25, 0.02, T.z + 1.15}, 0, 21.67, 1e9, 3);
  nameSign(*w, {T.x + .75, .70, T.z + .74}, 0, .5); whips(*w, {{.t = 12.7, .p = {T.x + 4, 2, T.z + 6}, .look = {T.x + 20, 2, T.z + 2}, .fov = 42}, {.t = 13.16, .p = {T.x + .5, 1.75, T.z + 4.9}, .look = {T.x - .15, 1.2, T.z - .5}, .fov = 40, .whip = .42, .drift = {-.15, 0, -.5}},
             {.t = 14.05, .p = {T.x + .12, 1.78, T.z + .85}, .look = {T.x + .0, .88, T.z - .12}, .fov = 46, .whip = .32, .drift = {0, -.05, -.06}}, {.t = 15.50, .p = {T.x + 1.55, 1.35, T.z + 3.4}, .look = {T.x + 1.7, 1.28, T.z}, .fov = 29, .whip = .34, .drift = {.02, 0, -.2}},
             {.t = 17.48, .p = {T.x + 1.9, 1.28, T.z + 2.2}, .look = {T.x + 1.75, 1.2, T.z}, .fov = 27, .whip = .25, .drift = {0, 0, -.1}, .kick = .5}, {.t = 18.42, .p = {T.x - .55, 1.55, T.z + 2.4}, .look = {T.x - .6, 1.42, T.z - .9}, .fov = 34, .whip = .28, .drift = {0, 0, -.35}},
             {.t = 19.56, .p = {T.x + 1.6, 1.25, T.z + 2.7}, .look = {T.x + 1.72, 1.24, T.z}, .fov = 27, .whip = .28, .drift = {0, 0, -.22}}, {.t = 21.60, .p = {T.x + .15, 1.65, T.z + 4.6}, .look = {T.x - .05, 1.02, T.z - .3}, .fov = 40, .whip = .3, .drift = {0, -.05, -.35}},
             {.t = 22.87, .p = {T.x + 3, 1.8, T.z + 5}, .look = {T.x + 18, 3, T.z - 6}, .fov = 42, .whip = .44}}, 23.1);
  shake(*w, 21.67, 1, .5); return w; }

// ------------------------------------------------------------------ 22.65: the road, one day of waiting
W roadShot() {
  auto w = valley(22.65, {.field = true}); const char* who[] = {"guard3", "guard4", "guard", "guard2"}; for (int i = 0; i < 14; i++) { auto a = someone(*w, who[(i * 3 + i / 4) % 4], {-9 + i * 1.15, 0, 8.2 + 1.1 * (i % 2)}); carry(a, 0, "rifle"); const double x = -9 + i * 1.15, z = 8.2 + 1.1 * (i % 2); go(a, 22.5, 26.4, {x, 0, z}, {x + 4.2, 0, z}); feels(a, 0, i % 3 ? "stern" : "deadpan"); }
  auto r = someone(*w, "ranger1", {33.2, 0, 20}), q = someone(*w, "pajota", {34.3, 0, 20.2}), s = someone(*w, "ranger3", {35.4, 0, 20}); feels(r, 0, "tired"); feels(s, 0, "tired"); feels(q, 0, "deadpan"); slowBlink(r, 25.2); slowBlink(s, 25.5); slowBlink(q, 25.4);
  for (int k : {0, 1}) { N d = group({mesh(sphereGeo(k ? 5.2 : 6.5, 32, 20), surf(k ? "#fff3d0" : "#ffb02e", {.emit = 1.2, .unlit = true, .fog = false}))}); d->dynamic = true; d->cast = false; Node* n = w->add(d); w->tick([=](double t, World&) { const double a = PI * (1.05 - 1.15 * (t - 24.75) / 1.0) - k * PI; n->visible = t > 24.5; n->pos = vec3{31.5 + 62 * std::cos(a), 3 + 34 * std::sin(a), -62}; }); }
  nameSign(*w, {-.4, 0, 11.7}, .45, .8, -.2); whips(*w, {{.t = 22.4, .p = {-4, 1.5, 16}, .look = {-20, 2, 20}, .fov = 46}, {.t = 22.87, .p = {-3.4, 1.15, 14.2}, .look = {-1.5, 1.25, 9}, .fov = 46, .whip = .44, .drift = {1.5, 0, -.35}}, {.t = 23.95, .p = {10.5, 1.5, 12.4}, .look = {3.5, 1.35, 8.8}, .fov = 34, .whip = .32, .drift = {.8, 0, .1}},
             {.t = 24.72, .p = {34.2, 1.35, 25}, .look = {34.3, 1.75, 19}, .fov = 38, .whip = .36, .drift = {0, 0, -.25}}, {.t = 26.27, .p = {32, 3, 30}, .look = {16, 6, 32}, .fov = 46, .whip = .44}}, 26.4);
  return w; }

// ------------------------------------------------------------------ 26.05: the open field
W fieldShot() {
  auto aim = [](double t) { return ramp(t, 28.45, 28.92); }; const vec3 E{1.2, .75, 27.5}; const double yaw = inDeg(std::atan2(E.x - SEARCH.x, E.z - SEARCH.z)), pit = inDeg(std::atan2(SEARCH.y - E.y, std::hypot(E.x - SEARCH.x, E.z - SEARCH.z)));
  auto body = [](double t) { return vec3{.15, 0, 25.4 - .55 * (t - 27.3)}; };
  auto w = valley(26.05, {.field = true, .gate = {.yaw = [=](double t) { return lerp(-28 + 9 * std::sin(t * 2), yaw, aim(t)); }, .pitch = [=](double t) { return lerp(9., pit, aim(t)); }}, .grass = {.bodies = {body}}});
  auto r = someone(*w, "ranger4", {}, 0, .9); crawl(r, 27.3, 29.8, body(27.3), body(29.8)); feels(r, 27.3, "sus"); eyesPop(r, 28.85); auto [g, h] = two(*w); jawDrop(g, 28.6);
  w->tick([](double t, World& q) { q.flash = .55 * ramp(t, 28.86, 28.95) * (1 - .6 * ramp(t, 28.95, 29.4)); });
  nameSign(*w, {-1.5, 0, 24.2}, 1.1, .8, .2); whips(*w, {{.t = 25.8, .p = {20, 9, 44}, .look = {36, 10, 40}, .fov = 48}, {.t = 26.27, .p = {7, 6.5, 47}, .look = {0, 1.2, 8}, .fov = 46, .whip = .44, .drift = {-.6, -1.1, -4}}, {.t = 27.60, .p = {.9, .42, 21.6}, .look = {.15, .55, 25.4}, .fov = 40, .whip = .4, .drift = {0, 0, -.3}},
             {.t = 28.56, .p = E, .look = {-5.5, 3.6, 0}, .fov = 40, .whip = .36, .drift = {0, 0, -.4}}, {.t = 29.82, .p = {3, 1.2, 28}, .look = {20, 1.5, 36}, .fov = 42, .whip = .44}}, 30);
  return w; }

// ------------------------------------------------------------------ 29.60: they look up. And keep looking
W lookupShot() {
  auto w = valley(29.60, {.field = true}); auto p = someone(*w, "pajota", {40, 0, 24}); feels(p, 0, "deadpan"); carry(p, 0, "binoculars"); feels(p, 30.33, "clever"); look(p, 30.95, .7, -.8);
  plane(*w, {.place = [](double t) { return mat4::compose({12 + 46 * (t - 31.3), 15 + .8 * (t - 31.3), 2}, euler(.12, 0, .04), {1, 1, 1}); }});
  const char* who[] = {"guard3", "guard", "guard2", "guard4"}; for (int i = 0; i < 4; i++) { auto a = someone(*w, who[i], {-1.75 + i * 1.15, 0, 1.6 + .15 * (i % 2)}); feels(a, 0, "stern"); lookUp(a, 32.60 + .07 * i, .3 - .15 * i, 1); }
  nameSign(*w, {1.15, 2.12, .2}, 0, .8, 0); whips(*w, {{.t = 29.35, .p = {39, 1.4, 30}, .look = {20, 1.5, 36}, .fov = 40}, {.t = 29.82, .p = {39.8, 1.25, 27.4}, .look = {40, 1.28, 24}, .fov = 30, .whip = .44, .drift = {0, 0, -.35}}, {.t = 31.12, .p = {24, 2.2, 23}, .look = {12, 12, 4}, .fov = 52, .whip = .36, .glance = {36, 1, 0}},
             {.t = 32.42, .p = {.2, 1.25, 7.2}, .look = {0, 1.42, 1.6}, .fov = 34, .whip = .4, .drift = {0, 0, -.55}}, {.t = 34.32, .p = {1, 1.4, 6}, .look = {12, 3, 2}, .fov = 42, .whip = .4}}, 34.5);
  return w; }

// ------------------------------------------------------------------ 34.12: your whole family
W dinnerShot() {
  auto w = std::make_shared<World>("office"); w->start = 34.12; pajota::dinner(*w); const char* who[] = {"fam_nanay", "fam_lola", "fam_tatay", "fam_bata", "fam_teen"};
  for (int i = 0; i < 5; i++) { const vec3 s = DINNER_SEATS[i]; auto a = someone(*w, who[i], i == 3 ? s : i == 4 ? vec3{1.46, 0, .3} : vec3{s.x, 0, s.z}); feels(a, 0, "joy"); lookUp(a, 34.45 + .10 * i, 0, 1); }
  whips(*w, {{.t = 33.9, .p = {.5, 1.7, 3.2}, .look = {-6, 1.5, 1}, .fov = 46}, {.t = 34.32, .p = {.35, 1.6, 3.5}, .look = {0, 1.05, -.6}, .fov = 42, .whip = .4, .drift = {0, 0, -.3}}, {.t = 35.45, .p = {.25, 2.45, 1.0}, .look = {0, .95, -.45}, .fov = 60, .whip = .34, .drift = {0, .03, -.1}},
             {.t = 36.66, .p = {.2, 2.4, .9}, .look = {6, 3.5, -2}, .fov = 50, .whip = .42}}, 36.8);
  return w; }

// ------------------------------------------------------------------ 36.45: off. On. BANG
W engineShot() {
  auto w = valley(36.45); hangingPlane(*w, {.spinL = [](double t) { return 1 - ramp(t, 37.72, 38.1) + ramp(t, 38.5, 38.95); }, .fire = [](double t) { return t >= 39.17 && t < 39.40 ? 1. : 0.; }, .smoke = [](double t) { return (t > 37.72 && t < 38.3 ? .8 : 0) + (t > 38.45 && t < 38.9 ? .6 : 0); }});
  slam(*w, bigWord("BANG!", 3.2, {.face = "#ffd23e", .side = "#c8281e"}), UP + vec3{1.2, 2.5, -3.6}, PI - .32, 39.20, 1e9, 5); w->tick([](double t, World& q) { q.flash = .8 * std::exp(-std::fabs(t - 39.19) * 18) * (t > 39.13); });
  whips(*w, {{.t = 36.2, .p = UP + vec3{15, -4, -11}, .look = UP + vec3{20, 2, 10}, .fov = 48}, {.t = 36.66, .p = UP + vec3{14, -4.3, -10.5}, .look = UP + vec3{1, .1, 0}, .fov = 46, .whip = .42, .drift = {-1.2, .5, .6}}, {.t = 37.62, .p = UP + vec3{8.2, .6, -6.2}, .look = UP + vec3{4.2, -.05, -2.8}, .fov = 42, .whip = .3, .drift = {-.25, .1, 0}},
             {.t = 38.98, .p = UP + vec3{5.5, 2.0, -14.5}, .look = UP + vec3{.9, 1.0, -4}, .fov = 48, .whip = .3, .drift = {0, 0, -.8}}, {.t = 40.12, .p = UP + vec3{4, -6, -10}, .look = UP + vec3{0, -30, -24}, .fov = 48, .whip = .42}}, 40.3);
  shake(*w, 39.17, 1.3, .6); return w; }

// ------------------------------------------------------------------ 39.65: every guard stares, the grass moves
W grassShot() {
  auto at = [](int i) { return [=](double t) { return vec3{LANES[i % 3] * .42 + .2 * (i / 3), 0, 27.5 + .9 * (i % 2) + 1.9 * (i / 3) - .62 * (std::min(t, 45.15) - 41)}; }; }; std::vector<std::function<vec3(double)>> B; for (int i = 0; i < 4; i++) B.push_back(at(i));
  auto w = valley(39.90, {.field = true, .gate = {.yaw = [](double) { return -20.; }, .pitch = [](double) { return -28.; }}, .grass = {.rustles = {{{0, 0, 19}, 44.9, .5}}, .bodies = B}});
  for (int i = 0; i < 4; i++) { auto r = someone(*w, "ranger" + std::to_string(i + 1), {}, 0, .96); crawl(r, 41, 45.15, at(i)(41), at(i)(45.15)); feels(r, 41, i % 2 ? "sus" : "sure"); eyesPop(r, 45.3 + .05 * i); }
  auto [g, h] = two(*w); auto a = someone(*w, "guard3", {-.3, 0, 1.7}), b = someone(*w, "guard4", {-1.5, 0, 1.8}); int i = 0; for (auto& x : {g, h, a, b}) lookUp(x, 39 + .05 * i++, .2, 1); feels(g, 43.0, "awe"); talkLine(g, 43.12, 44.4, "shout"); lookDown(h, 44.45); suspicious(h, 44.5, -1); talkLine(h, 44.55, 46.15, "worried");
  nameSign(*w, {1.6, 0, 25.2}, .95, .6, PI); nameSign(*w, {-2.5, 0, 2.2}, .45, .6, .1); whips(*w, {{.t = 39.65, .p = {1, 6, 9}, .look = {1, 30, 2}, .fov = 46}, {.t = 40.12, .p = {.5, 1.2, 6.6}, .look = {.35, 1.42, 1.7}, .fov = 36, .whip = .42, .drift = {0, 0, -.25}}, {.t = 41.22, .p = {.45, .62, 22.9}, .look = {0, .52, 27}, .fov = 37, .whip = .46, .drift = {-.12, 0, -.42}, .arc = 2},
             {.t = 43.06, .p = {.7, 1.5, 4.4}, .look = {.98, 1.6, 1.6}, .fov = 30, .whip = .38, .drift = {0, 0, -.2}}, {.t = 44.50, .p = {2.0, 1.1, 4.2}, .look = {2.2, 1.12, 1.8}, .fov = 27, .whip = .26, .drift = {0, 0, -.25}}, {.t = 45.34, .p = {.3, .42, 21.2}, .look = {0, .52, 25}, .fov = 34, .whip = .32, .drift = {0, 0, .1}},
             {.t = 46.42, .p = {1, 1.5, 20}, .look = {14, 3, 10}, .fov = 44, .whip = .42}}, 46.6);
  return w; }

// ------------------------------------------------------------------ 46.20: padlock gone
W gateShot() {
  auto open = [](double t) { return ramp(t, 47.95, 48.3) * 1.02 - .05 * ramp(t, 48.3, 48.5); }; auto w = valley(46.20, {.gate = {.gateL = open, .gateR = open, .lockBreak = 47.78}}); slam(*w, bigWord("7:45", 2.2, {.face = "#ffe9b0"}), {0, 0, 4.2}, -.05, 46.50, 47.05, 6);
  const char* who[] = {"prisoner1", "prisoner2", "prisoner3", "prisoner4", "prisoner5", "prisoner6", "ranger1", "ranger2"}; for (int i = 0; i < 16; i++) { const double x = (i % 4 - 1.5) * .95, z = -2.9 - 1.2 * (i / 4) - .3 * (i % 2), v = 3.6 + .25 * (i % 3); auto a = someone(*w, who[i % 8], {x, 0, z}); go(a, 48.0, 50.55, {x, 0, z}, {x * 1.5, 0, z + 2.55 * v}); feels(a, 0, i % 3 ? "joy" : "haha"); }
  whips(*w, {{.t = 45.95, .p = {3, 1.6, 12}, .look = {-12, 3, 16}, .fov = 44}, {.t = 46.42, .p = {.6, 1.4, 12.2}, .look = {0, 1.7, 0}, .fov = 40, .whip = .42, .drift = {0, 0, -1}}, {.t = 47.36, .p = {.5, 1.56, 1.45}, .look = {0, 1.42, .2}, .fov = 34, .whip = .34, .drift = {-.05, 0, -.12}},
             {.t = 48.22, .p = {.9, 1.25, 6.6}, .look = {0, 1.35, -1}, .fov = 46, .whip = .34, .drift = {.1, .05, .9}}, {.t = 49.42, .p = {-2.0, 1.9, -12}, .look = {2.5, 1.5, -27}, .fov = 50, .whip = .36, .drift = {.2, 0, -.7}}, {.t = 50.42, .p = {2, 2, -14}, .look = {20, 2.5, -6}, .fov = 46, .whip = .42}}, 50.6);
  shake(*w, 47.78, .8, .4); return w; }

// ------------------------------------------------------------------ 50.20: the bridge
W bridgeShot() {
  const double B = 56.12; auto w = std::make_shared<World>("night"); w->start = 50.20; bridgeLook(*w); w->look.expo *= 1.22; auto R = riverBend(*w, {.x0 = 0}); auto b = bridge(*w, B); pajota::sandbags(*w, B); auto c = convoy(*w, {.boom = B}); explosion(*w, BOOM_AT, B, 1.1); riverMirror(*w, {R.banks, R.plants, b.still, b.moving, c[0], c[1]});
  auto fly = [](double t) { return vec3{62 + 50 * (t - 54.3), 15 + 1.2 * std::pow(t - 55.1, 2), 6.5}; }; plane(*w, {.place = [=](double t) { return mat4::compose(fly(t), euler(.10 * std::sin(t * 2), 0, -.10 + .10 * ramp(t, 54.9, 55.5)), {1, 1, 1}); }, .guns = [](double t) { return t > 54.85 && t < 55.6 ? 1. : 0.; }, .aim = {1, -.45, 0}});
  tracers(*w, [=](double t) { return fly(t) + vec3{3, -1.5, 0}; }, [](double t) { return vec3{98 + 22 * (t - 54.9), 0, 10.5}; }, {.t0 = 54.9, .t1 = 55.75, .rate = 26});
  const char* who[] = {"guerrilla1", "pajota", "guerrilla2", "guerrilla3"}; const vec3 at[] = {{75.2, 0, 1.7}, {75.6, 0, 3.0}, {75.0, 0, 4.2}, {75.4, 0, 14.6}}; for (int i = 0; i < 4; i++) { auto a = someone(*w, who[i], at[i]); feels(a, 0, i == 1 ? "clever" : "sus"); if (i != 1) carry(a, 0, "aimR"); }
  nameSign(*w, {80.2, 0, 12.9}, .8, 1.1, -PI / 2); whips(*w, {{.t = 49.95, .p = {82, 1.8, 14}, .look = {70, 2.4, 26}, .fov = 44}, {.t = 50.42, .p = {81.2, 1.55, 6.2}, .look = {75.4, 1.15, 3.0}, .fov = 34, .whip = .42, .drift = {-.35, 0, -.1}}, {.t = 51.56, .p = {70.6, 2.3, 10.6}, .look = {92, .7, 8.8}, .fov = 40, .whip = .36, .drift = {1.0, 0, 0}},
             {.t = 52.66, .p = {98.6, 1.25, 12.6}, .look = {105, 1.15, 9}, .fov = 42, .whip = .36, .drift = {-.2, 0, .1}}, {.t = 53.60, .p = {96, 2.2, 17.5}, .look = {62, 15, 6}, .fov = 46, .whip = .36, .glance = {18, 0, 0}}, {.t = 54.92, .p = {92.5, 5.2, 23.5}, .look = {101, 4.6, 9}, .fov = 50, .whip = .34, .drift = {0, 0, .6}},
             {.t = 55.86, .p = {76.5, 3.4, 18.5}, .look = {91, 1.6, 8.5}, .fov = 48, .whip = .34, .drift = {-.7, .2, .5}}, {.t = 57.40, .p = {74, 2.5, 19}, .look = {58, 2, 26}, .fov = 44, .whip = .44}}, 57.6);
  shake(*w, 51.92, .35, .4); shake(*w, B, 2.2, .7); return w; }

// ------------------------------------------------------------------ 56.95: the getaway car
/** Somebody sits on a cart. The legs are in the straw. */
void ride(A a, int seat, const Path& x, double t0, double t1, double seed = 1) { const vec3 d{0, -.42, 0}; a->key({.t = t0 - .01, .dur = 0, .at = cartSeatAt(x, seat, t0, seed) + d}); a->key({.t = t0, .dur = t1 - t0, .ease = "linear", .at = cartSeatAt(x, seat, t1, seed) + d}); }
W walkShot() {
  auto w = trailWorld([](double) { return 0.0; }); w->start = 57.18; shadowFollows(*w, 7, 13); const char* who[] = {"prisoner6", "prisoner2", "ranger3", "prisoner4", "prisoner5"}; for (int i = 0; i < 5; i++) { const vec3 a{-1.9 + i * 1.02, 0, .25 * (i % 2)}; auto p = someone(*w, who[i], a); go(p, 56.8, 62, a, a + vec3{1.3, 0, 0}); feels(p, 0, i == 2 ? "nervous" : "tired"); p->key({.t = 56.9, .dur = 0, .lean = 9.0 + i}); slowBlink(p, 57.8 + .22 * i); }
  auto r = someone(*w, "ranger1", {7.4, 0, .4}), m = someone(*w, "mucci", {8.5, 0, .3}); feels(r, 0, "sweatSmile"); feels(m, 0, "nervous"); look(r, 59.5, -.9, 0); look(r, 59.9, .9, 0); look(m, 59.7, .9, 0); look(m, 60.1, -.9, 0);
  const Path x = [](double) { return 20.; }; cart(*w, {.x = x, .mark = true, .look = [](double t) { return -.25 * ramp(t, 60.95, 61.1); }}); auto f = someone(*w, "farmer", {20, 1, 0}); ride(f, 0, x, 57, 62); feels(f, 0, "proud"); talkLine(f, 60.75, 61.5, "happy");
  nameSign(*w, {-3.6, 0, -1.9}, .9, .8, 0); whips(*w, {{.t = 56.93, .p = {0, 1.8, 8}, .look = {-16, 2, 14}, .fov = 42}, {.t = 57.40, .p = {.1, 1.35, 6.3}, .look = {.4, 1.05, 0}, .fov = 38, .whip = .44, .drift = {.3, 0, -.4}}, {.t = 58.45, .p = {1.3, 1.15, 3.5}, .look = {1.6, 1.15, 0}, .fov = 32, .whip = .3, .drift = {.25, 0, 0}},
             {.t = 59.42, .p = {7.9, 1.5, 4.4}, .look = {7.95, 1.3, .3}, .fov = 32, .whip = .32, .drift = {0, 0, -.2}}, {.t = 60.66, .p = {27.3, 1.75, 2.5}, .look = {23, 1.55, .1}, .fov = 36, .whip = .36, .drift = {-.9, -.1, -.5}}, {.t = 61.84, .p = {27, 1.6, 4}, .look = {34, 2, -8}, .fov = 44, .whip = .42}}, 62);
  return w; }

// ------------------------------------------------------------------ 61.62: 25, 51, 71
W cartsShot() {
  auto w = trailWorld([](double t) { return ramp(t, 63.5, 68.6); }); w->start = 61.62; const Path x = [](double t) { return 0.9 * (t - 62); }, y = [=](double t) { return x(t) - CART_GAP; };
  auto a = cart(*w, {.x = x, .mark = true}), b = cart(*w, {.x = y, .seed = 2}); auto l = cartLine(*w, 71, x, {.first = 2, .count = [](double t) { return 25 + 26 * ramp(t, 63.7, 64.1) + 20 * ramp(t, 64.8, 65.2); }}); pjMirror(*w, {a.node, a.beast, b.node, b.beast, l}, PADDY_Y);
  N board = counterBoard(*w, {.at = {1.2, -.05, 3.0}, .turn = .08, .numbers = {{-1e9, 0}, {62.66, 25}, {63.82, 51}, {64.92, 71}}}); w->tick([=](double t, World&) { board->visible = t < 67.2; });
  auto f = someone(*w, "farmer", {0, 1, 0}); ride(f, 0, x, 61.6, 71); feels(f, 0, "proud"); const char* who[] = {"prisoner1", "prisoner3", "prisoner2", "prisoner4", "prisoner5", "prisoner6", "ranger2", "prisoner1"}; for (int i = 0; i < 8; i++) { auto p = someone(*w, who[i], {0, 1, 0}, 0, .9); ride(p, 1 + i % 4, i < 4 ? x : y, 61.6, 71, i < 4 ? 1 : 2); feels(p, 0, i % 2 ? "content" : "joy"); if (i % 2) feels(p, 69.9, "joy"); }
  slam(*w, bigWord("516", 5.2, {.face = "#fff3d2"}), {.6, 1.7, -12}, 0, 68.24, 1e9, 9); slam(*w, bigWord("FREE", 5.2, {.face = "#ffd23e"}), {11.6, 1.7, -12}, -.06, 69.86, 1e9, 9);
  w->tick([](double t, World& q) { const bool air = t > 65.3 && t < 67.3; q.nearShadow = air ? ShadowBox{{-12, 0, 0}, 40, 120, .009} : ShadowBox{{.9 * (t - 62) + 2, .8, 0}, 13, 90, .008}; q.farShadow = {{air ? -70. : -20., 0, 0}, air ? 230. : 120., 400, .009}; });
  whips(*w, {{.t = 61.4, .p = {1, 1.6, 9}, .look = {-10, 2, 4}, .fov = 44}, {.t = 61.84, .p = {1.6, 1.3, 8.6}, .look = {1.8, 1.35, 0}, .fov = 42, .whip = .42, .drift = {.6, 0, -.3}, .glance = {.6, 0, 0}}, {.t = 62.62, .p = {2.1, 1.55, 7.0}, .look = {1.25, 1.45, 3}, .fov = 40, .whip = .26, .drift = {-.15, 0, -.18}},
             {.t = 66.05, .p = {17, 13, 13}, .look = {-32, 0, 1}, .fov = 46, .whip = .95, .drift = {-1.5, 1.2, .3}, .kick = 0}, {.t = 67.42, .p = {7.4, 2.0, 3.7}, .look = {5.2, 1.75, 0}, .fov = 36, .whip = .4, .drift = {.9, 0, .2}, .glance = {.9, 0, 0}},
             {.t = 68.16, .p = {5.2, 2.1, 13.5}, .look = {5.4, 2.7, 0}, .fov = 46, .whip = .3, .drift = {.15, .05, .35}}, {.t = 70.94, .p = {6, 2, 14}, .look = {22, 2.5, 8}, .fov = 44, .whip = .42}}, 71.1);
  shake(*w, 68.26, .8, .5); return w; }

// ------------------------------------------------------------------ 70.94: "But your gate is."
W aloneShot() {
  auto w = valley(70.72, {.gate = {.gateL = [](double) { return 1.; }, .gateR = [](double) { return .12; }, .lockBreak = 1, .gateFall = 74.02}}); auto g = someone(*w, "guard", {-.9, 0, 2.4}); feels(g, 0, "nervous"); talkLine(g, 71.0, 72.8, "grave"); hatSlip(g, 72.10, 1e9); auto p = someone(*w, "pajota", {3.3, 0, 3.0}); feels(p, 0, "deadpan"); look(p, 72.9, -.7, -.1); talkLine(p, 73.17, 75.0, "calm"); feels(p, 74.75, "clever"); jawDrop(g, 74.2);
  whips(*w, {{.t = 70.5, .p = {-8, 1.6, 8}, .look = {-22, 2, 2}, .fov = 42}, {.t = 70.94, .p = {-.4, 1.5, 8.4}, .look = {-.3, 1.7, 0}, .fov = 40, .whip = .42, .drift = {-.02, 0, -.75}}, {.t = 73.06, .p = {3.15, 1.25, 5.9}, .look = {3.3, 1.26, 3}, .fov = 28, .whip = .3, .drift = {0, 0, -.1}}, {.t = 74.12, .p = {.6, 1.6, 9.4}, .look = {.7, 1.55, 0}, .fov = 40, .whip = .3}}, 76.2);
  shake(*w, 74.54, 1, .5); return w; }
}  // namespace

RK_SCENE(PAJOTA) {
  Film f = joinShots({{"cockpit", 1.25, cockpitShot}, {"sputter", 1.10, sputterShot}, {"camp", 4.90, campShot}, {"y1945", 5.70, yearShot}, {"hut", 9.70, hutShot}, {"road", 3.40, roadShot}, {"field", 3.55, fieldShot}, {"lookup", 4.52, lookupShot}, {"dinner", 2.33, dinnerShot},
                      {"engine", 3.45, engineShot}, {"grass", 6.30, grassShot}, {"gate", 4.00, gateShot}, {"bridge", 6.98, bridgeShot}, {"walk", 4.44, walkShot}, {"carts", 9.10, cartsShot}, {"alone", 5.15, aloneShot}});
  f.wide = true; return f;
}
