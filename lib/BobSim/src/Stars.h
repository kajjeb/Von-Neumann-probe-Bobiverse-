#pragma once
// Generated from data/stars.json by tools/make-stars.mjs. Do not edit by hand.
#include <stdint.h>

namespace bobsim {

// x, y, z: position from Sol in hundredths of a light year.
struct Star {
    const char* name;
    int16_t x, y, z;
};

constexpr Star kStars[] = {
    {"Sol", 0, 0, 0},
    {"Alpha Centauri", -163, -137, -382},
    {"Barnard's Star", -6, -594, 49},
    {"Wolf 359", -754, 215, 96},
    {"Lalande 21185", -652, 164, 488},
    {"Sirius", -161, 808, -247},
    {"Epsilon Eridani", 620, 830, -173},
    {"61 Cygni", 648, -609, 714},
    {"Procyon", -482, 1039, 105},
    {"Groombridge 34", 832, 65, 806},
    {"Epsilon Indi", 570, -317, -996},
    {"Tau Ceti", 1029, 501, -327},
    {"Omicron2 Eridani", 715, 1449, -217},
    {"Altair", 768, -1460, 258},
    {"Eta Cassiopeiae", 1009, 220, 1642},
    {"82 Eridani", 926, 1102, -1345},
    {"Delta Pavonis", 429, -680, -1820},
    {"Beta Hydri", 533, 60, -2370},
    {"Vega", 315, -1923, 1566},
    {"Fomalhaut", 2102, -587, -1241},
    {"Zeta Tucanae", 1185, 103, -2535},
    {"Gamma Leporis", 183, 2683, -1111},
    {"Delta Eridani", 1634, 2405, -500},
    {"Kappa Ceti", 1927, 2280, 176},
    {"Gamma Pavonis", 986, -782, -2745},
    {"Pollux", -1327, 2672, 1588},
};
constexpr int kNumStars = 26;

}  // namespace bobsim
