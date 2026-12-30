#pragma once
// Generated from data/stars.json by tools/make-stars.mjs. Do not edit by hand.
#include <stdint.h>

namespace bobsim {

// x, y, z: position from Sol in hundredths of a light year.
// promise: how good the star looks from Earth, 0 to 100 (belts, planets, metals: see tools/make-stars.mjs).
struct Star {
    const char* name;
    int16_t x, y, z;
    uint8_t promise;
};

constexpr Star kStars[] = {
    {"Sol", 0, 0, 0, 81},
    {"Alpha Centauri", -163, -137, -382, 50},
    {"Barnard's Star", -6, -594, 49, 19},
    {"Wolf 359", -754, 215, 96, 30},
    {"Lalande 21185", -652, 164, 488, 19},
    {"Sirius", -161, 808, -247, 45},
    {"Epsilon Eridani", 620, 830, -173, 67},
    {"61 Cygni", 648, -609, 714, 18},
    {"Procyon", -482, 1039, 105, 19},
    {"Groombridge 34", 832, 65, 806, 18},
    {"Epsilon Indi", 570, -317, -996, 19},
    {"Tau Ceti", 1029, 501, -327, 55},
    {"Omicron2 Eridani", 715, 1449, -217, 9},
    {"Altair", 768, -1460, 258, 14},
    {"Eta Cassiopeiae", 1009, 220, 1642, 14},
    {"82 Eridani", 926, 1102, -1345, 70},
    {"Delta Pavonis", 429, -680, -1820, 33},
    {"Beta Hydri", 533, 60, -2370, 16},
    {"Vega", 315, -1923, 1566, 52},
    {"Fomalhaut", 2102, -587, -1241, 59},
    {"Zeta Tucanae", 1185, 103, -2535, 59},
    {"Gamma Leporis", 183, 2683, -1111, 16},
    {"Delta Eridani", 1634, 2405, -500, 22},
    {"Kappa Ceti", 1927, 2280, 176, 21},
    {"Gamma Pavonis", 986, -782, -2745, 0},
    {"Pollux", -1327, 2672, 1588, 24},
};
constexpr int kNumStars = 26;

}  // namespace bobsim
