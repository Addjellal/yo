// PoliceHershey.h — la police de traits qui écrit les textes d'une figure
// tramée (ToileImage.cpp), sans police du système ni bibliothèque.
#pragma once

namespace matlibre {

struct GlypheHershey {
    char32_t code;
    const char* donnees;
};

// Le glyphe d'un caractère, dans le codage de la distribution Hershey
// (voir PoliceHershey.cpp), ou nul s'il n'y en a pas.
const char* glypheHershey(char32_t c);

}  // namespace matlibre
