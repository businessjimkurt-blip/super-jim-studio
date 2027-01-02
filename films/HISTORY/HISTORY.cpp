// THE ENTIRE HISTORY OF THE PHILIPPINES. Shot list: MAP.md. Script: HISTORY_script.txt. Each part lives in HISTORY_pN.cpp.
#include "rk/scene.h"
using namespace rk;
std::vector<Shot> historyPart0(); std::vector<Shot> historyPart1(); std::vector<Shot> historyPart2();
RK_SCENE(HISTORY) {
  std::vector<Shot> all; for (auto part : {historyPart0, historyPart1, historyPart2}) for (auto& s : part()) all.push_back(s);
  Film f = joinShots(all); f.wide = true; return f;
}
