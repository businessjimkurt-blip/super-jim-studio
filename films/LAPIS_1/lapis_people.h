// The people of ANG LAPIS (parts 1 to 3): seventeen in 2007, thirty-four now. The same head, eyes, hair and marks, other clothes.
#pragma once
#include "world/studio.h"
namespace ang_lapis {
using namespace rk;
inline Mix older(const char* who, std::function<void(Mix&)> f) { Mix m = recipe(who); f(m); return m; }
static const bool people_ = [] {
  mix("lee", {.head = "egg", .eyes = "honest", .hair = "curtains", .tint = "black", .marks = "blush", .things = "round_glasses", .ears = 1.25, .body = "slim", .cut = "school", .dye = "white", .temper = "shy", .skin = "wheat"});
  mix("neveah", {.head = "heart", .eyes = "sparkling", .hair = "long_waves", .tint = "blue_black", .marks = "blush beauty_spot", .ears = 0, .body = "dress", .cut = "blouse_skirt", .dye = "white", .temper = "fiery", .skin = "honey"});
  mix("mia", {.head = "wide", .eyes = "lively", .hair = "ponytail", .tint = "chestnut", .marks = "freckles", .ears = 0.8, .body = "small_dress", .cut = "blouse_skirt", .dye = "white", .temper = "sunny", .skin = "tan"});
  mix("justine", {.head = "square", .eyes = "funny", .hair = "spikes", .tint = "dark_brown", .ears = 1.3, .body = "stocky", .cut = "school", .dye = "white", .temper = "clown", .skin = "brown"});
  mix("lee_now", older("lee", [](Mix& m) { m.marks = "bags"; m.whiskers = "stubble"; m.cut = "shirt"; m.fabric = "denim"; m.dye = "midnight"; }));
  mix("neveah_now", older("neveah", [](Mix& m) { m.marks = "beauty_spot"; m.body = "long_dress"; m.cut = "blouse_skirt"; m.fabric = "knit"; m.dye = "green"; }));
  mix("mia_now", older("mia", [](Mix& m) { m.marks = "freckles bags"; m.body = "mother"; m.cut = "duster"; m.fabric = "small_flowers"; m.dye = "yellow"; }));
  mix("justine_now", older("justine", [](Mix& m) { m.whiskers = "chevron"; m.cut = "tee"; m.fabric = "stripes"; m.dye = "orange"; m.body = "belly"; }));
  mix("jayann", {.head = "oval", .eyes = "lively", .hair = "low_bun", .tint = "brown", .marks = "blush", .things = "big_glasses lipstick", .ears = 0, .body = "boxy", .cut = "hoodie", .dye = "sky", .temper = "sunny", .skin = "light"});   // the friend from the museum, part 3
  // five classmates
  mix("klas1", {.head = "tall", .eyes = "small", .hair = "buzz", .things = "square_glasses", .ears = 1.1, .body = "lanky", .cut = "school", .dye = "white", .temper = "icy", .skin = "light"});
  mix("klas2", {.head = "pear", .eyes = "doll", .hair = "plaits", .tint = "dark_brown", .marks = "blush", .ears = 0, .body = "small_dress", .cut = "blouse_skirt", .dye = "white", .temper = "sunny", .skin = "deep"});
  mix("klas3", {.head = "oval", .eyes = "heavy", .hair = "afro", .tint = "black", .ears = 0, .body = "sturdy", .cut = "school", .dye = "white", .temper = "calm", .skin = "dark"});
  mix("klas4", {.head = "tilted", .eyes = "clever", .hair = "slant_bob", .tint = "brown", .things = "big_glasses", .ears = 0, .body = "dress", .cut = "blouse_skirt", .dye = "white", .temper = "nosy", .skin = "fair"});
  mix("klas5", {.head = "block", .eyes = "bushy", .hair = "mullet", .tint = "black", .marks = "plaster", .ears = 1, .body = "broad", .cut = "school", .dye = "white", .temper = "clown", .skin = "tan"});
  return true;
}();
}
