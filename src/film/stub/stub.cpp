// Stand-in for the film when only some assets are compiled (asset viewer builds).
#include "../film.h"
int Film::shotOf(int) { return 0; }
const char* Film::shotName(int) { return "none"; }
Scene& Film::at(double) { if (!sc) sc = std::make_unique<Scene>(); return *sc; }
bool synthSoundtrack(const std::string&) { return false; }
