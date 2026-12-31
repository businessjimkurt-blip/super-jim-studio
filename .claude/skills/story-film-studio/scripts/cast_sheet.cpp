#include "world/studio.h"
#include <cstring>
// Drawn by scripts/cast.py: people on one page.
static const double ZOOM = getenv("BIG") ? atof(getenv("BIG")) : 1;
static void figure(Canvas& c, const std::string& who, const Key& k, double x, double y, double s, bool dark) {
  auto [a, b] = inkFor(who); people::INK = a; people::INK_FAR = b; FaceLight f; f.key = "#ffffff"; f = skin(f, who);
  if (!dark) { Lend l(who); drawPerson(c, "leo", k, x, y, s, false, f); return; }
  Canvas t(c.w, c.h); { Lend l(who); drawPerson(t, "leo", k, x, y, s, false, f); } for (size_t i = 0; i < t.px.size(); i += 4) { double al = t.px[i + 3] / 255.0; const int q[3] = {52, 40, 48}; for (int j = 0; j < 3; j++) c.px[i + j] = uint8_t(c.px[i + j] * (1 - al) + q[j] * al); }
}
// one part changes, the rest of the person stays the same
static int parts(char** v) {
  const std::string what = v[3]; const int cols = atoi(v[4]), cw = atoi(v[5]), ch = atoi(v[6]); const double sc = atof(v[7]);
  Mix base{.head = "round", .eyes = "honest", .hair = "buzz", .body = "slim", .cut = "shirt", .dye = "teal"}; std::vector<std::pair<std::string, Mix>> out; bool heads = true;
  auto each = [&](auto& a, auto set) { for (auto& [k, q] : a) { Mix m = base; set(m, k); out.push_back({k, m}); } };
  if (what == "heads") each(face::heads(), [](Mix& m, const std::string& k) { m.head = k; m.hair = "bald"; });
  if (what == "eyes") each(face::eyes(), [](Mix& m, const std::string& k) { m.eyes = k; });
  if (what == "hair") each(face::hairs(), [](Mix& m, const std::string& k) { m.hair = k; if (k == "bald_puffs") m.tint = "white"; if (k == "long_waves" || k == "low_bun" || k == "slant_bob" || k == "perm" || k == "plaits") m.ears = 0; });
  if (what == "tints") each(face::tints(), [](Mix& m, const std::string& k) { m.tint = k; m.hair = "curtains"; });
  if (what == "skins") each(face::skins(), [](Mix& m, const std::string& k) { m.skin = k; });
  if (what == "extras") { for (auto& k : face::whiskers()) { Mix m = base; m.whiskers = k; out.push_back({k, m}); } for (auto& k : face::marks()) { Mix m = base; m.marks = k; out.push_back({k, m}); } for (auto& k : face::things()) { Mix m = base; m.things = k; out.push_back({k, m}); } }
  if (what == "fabrics") { heads = false; const char* dy[] = {"sky", "teal", "brick", "wine", "royal", "olive", "mustard", "grape", "indigo", "orange", "green", "violet"}; int i = 0; each(face::fabrics(), [&](Mix& m, const std::string& k) { m.fabric = k; m.cut = "shirt"; m.dye = dy[i++ % 12]; m.hair = "curtains"; }); }
  if (what == "cuts") { heads = false; const char* dy[] = {"mustard", "white", "pink", "violet", "steel", "indigo", "royal", "midnight", "sky", "orange", "white", "red", "teal", "midnight", "red", "teal", "olive", "sand"}; int i = 0; each(face::cuts(), [&](Mix& m, const std::string& k) { m.cut = k; m.dye = dy[i++ % 18]; if (k == "apron" || k == "duster" || k == "blouse_skirt") { m.body = "dress"; m.hair = "ponytail"; } if (k == "tee") m.word = "TARA"; }); }
  if (what == "bodies") { heads = false; each(face::bodies(), [](Mix& m, const std::string& k) { m.body = k; m.cut = k.find("dress") != std::string::npos || k == "mother" || k == "girl" ? "blouse_skirt" : "tee"; m.dye = "orange"; }); }
  if (what == "tempers") { for (auto& [k, q] : face::tempers()) for (const char* f : {q.rest, q.joy, q.anger, q.hurt, q.fear}) { Mix m = base; m.temper = k; m.word = f; m.fabric = "cotton"; out.push_back({k + ": " + f, m}); } }
  const int rows = (out.size() + cols - 1) / cols; Canvas c(cols * cw, rows * ch); c.fillStyle(Rgba("#efe6d4")); c.fillRect(0, 0, c.w, c.h); int i = 0;
  for (auto& [k, m] : out) { Mix q = m; std::string f = "content"; if (what == "tempers") { f = m.word; q.word = ""; } mix("probe", q); const Cast& p = looks().at("probe"); const double x = (i % cols + 0.5) * cw, y = (i / cols + 1) * ch - 32 * ZOOM, s = heads ? sc : sc * p.h; Canvas t(cw, ch - 30 * ZOOM); figure(t, "probe", {.face = f, .pose = "relaxed"}, cw / 2., heads ? ch * 0.5 + (p.legs + p.body.h + 95) * s : ch - 34. * ZOOM, s, false);
    { const int ox = i % cols * cw, oy = i / cols * ch; for (int yy = 0; yy < t.h; yy++) for (int xx = 0; xx < t.w; xx++) { const uint8_t* a = &t.px[(yy * t.w + xx) * 4]; uint8_t* b = &c.px[((yy + oy) * c.w + xx + ox) * 4]; for (int j = 0; j < 3; j++) b[j] = uint8_t(std::min(255.0, lerp(b[j], a[j], a[3] / 255.0))); } } c.fillStyle(Rgba("#4a3a38")); c.font("ArchivoNarrow-Bold", 20 * ZOOM); c.textAlign("center"); c.fillText(k, x, y + 22 * ZOOM); i++; }
  savePNG(v[1], c.w, c.h, c.px.data(), true); return 0;
}
// sheet OUT parts WHAT cols cw ch scale | sheet OUT crowd SEED N cols cw ch scale "kinds" | sheet OUT mode cols cw ch scale names...   mode: front, turn, faces, shadow
int main(int n, char** v) {
  if (!strcmp(v[2], "check")) { int made = 0, worst = 99, twins = 0, pairs = 0; for (int s = 1; s <= 40; s++) { std::vector<std::string> q = crowd(12, s, "", {"paolo", "tatay_ben"}); made += q.size(); q.push_back("paolo"); q.push_back("tatay_ben"); for (size_t i = 0; i < q.size(); i++) for (size_t j = 0; j < i; j++) { const int a = face::apart(recipe(q[i]), recipe(q[j])); worst = std::min(worst, a); pairs++; twins += recipe(q[i]).hair == recipe(q[j]).hair; } }
    printf("%d strangers in 40 crowds; the closest pair differs in %d of 9 points; %d of %d pairs share a hairstyle\n", made, worst, twins, pairs); return 0; }
  if (!strcmp(v[2], "parts")) return parts(v); static std::vector<std::string> keep; const char* view = getenv("VIEW") ? getenv("VIEW") : "front"; static std::vector<char*> w; if (!strcmp(v[2], "crowd")) { keep = {"sheet", v[1], view, v[5], v[6], v[7], v[8]}; for (auto& q : crowd(atoi(v[4]), atoi(v[3]), n > 9 ? v[9] : "")) keep.push_back(q); for (auto& q : keep) w.push_back(q.data()); v = w.data(); n = w.size(); }
  std::string mode = v[2]; int cols = atoi(v[3]), cw = atoi(v[4]), ch = atoi(v[5]); double sc = atof(v[6]); std::vector<std::string> who(v + 7, v + n);
  struct Cell { std::string who, label; Key k; bool dark = false; }; std::vector<Cell> cells; for (auto& q : who) if (!looks().count(q)) { std::string h; for (auto& l : looks()) h += " " + l.first; fprintf(stderr, "Nobody is called '%s'. There are:%s\n", q.c_str(), h.c_str()); return 1; }
  for (auto& w : who) { if (mode == "front") cells.push_back({w, w, {.face = "content", .pose = "relaxed"}}); if (mode == "shadow") cells.push_back({w, w, {.face = "content", .pose = "relaxed"}, true});
    if (mode == "turn") for (double y : {-0.75, 0.0, 0.75}) cells.push_back({w, w, {.face = "deadpan", .pose = "relaxed", .yaw = y}});
    if (mode == "faces") for (const char* f : {"content", "laugh", "surprised", "rage", "wail", "cry"}) { Key k{.face = f, .pose = "relaxed"}; k.yaw = 0.25; if (!strcmp(f, "wail") || !strcmp(f, "cry") || !strcmp(f, "rage")) k.tears = 0.9; cells.push_back({w, w + " " + f, k}); } }
  int rows = (cells.size() + cols - 1) / cols; Canvas c(cols * cw, rows * ch); c.fillStyle(Rgba("#efe6d4")); c.fillRect(0, 0, c.w, c.h);
  const bool heads = mode == "turn" || mode == "faces";
  for (size_t i = 0; i < cells.size(); i++) { double x = (i % cols + 0.5) * cw, y = (i / cols + 1) * ch - 34 * ZOOM; auto& q = cells[i]; const Cast& p = looks().at(q.who); double s = heads ? sc : sc * p.h, foot = heads ? y - ch * 0.5 + (p.legs + p.body.h + 95) * s + 20 * ZOOM : y; c.save(); c.beginPath(); c.rect((i % cols) * cw, (i / cols) * ch, cw, ch); c.clip(); figure(c, q.who, q.k, x, foot, s, q.dark); c.restore(); c.fillStyle(Rgba("#efe6d4")); if (heads) c.fillRect((i % cols) * cw, y + 6 * ZOOM, cw, 30 * ZOOM); c.font("ArchivoNarrow-Bold", 20 * ZOOM); c.textAlign("center"); c.fillStyle(Rgba("#3a2a28")); c.fillText(q.label, x, y + 24 * ZOOM); }
  savePNG(v[1], c.w, c.h, c.px.data(), true);
}
