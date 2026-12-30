#pragma once
// Generated from data/stars.json by tools/make-stars.mjs. Do not edit by hand.
#include <stdint.h>

namespace bobsim {

// x, y, z: position from Sol in hundredths of a light year.
// potential: how good a target the star is, 0 to 100 (scored in data/stars.json).
struct Star {
    const char* name;
    int16_t x, y, z;
    uint8_t potential;
};

constexpr Star kStars[] = {
    {"Sol", 0, 0, 0, 76},
    {"Alpha Centauri", -163, -137, -382, 60},
    {"Barnard's Star", -6, -594, 49, 0},
    {"Wolf 359", -754, 215, 96, 10},
    {"Lalande 21185", -652, 164, 488, 0},
    {"Sirius", -161, 808, -247, 30},
    {"Epsilon Eridani", 620, 830, -173, 82},
    {"61 Cygni", 648, -609, 714, 28},
    {"Procyon", -482, 1039, 105, 9},
    {"Groombridge 34", 832, 65, 806, 0},
    {"Epsilon Indi", 570, -317, -996, 49},
    {"Tau Ceti", 1029, 501, -327, 70},
    {"Omicron2 Eridani", 715, 1449, -217, 19},
    {"Altair", 768, -1460, 258, 0},
    {"Eta Cassiopeiae", 1009, 220, 1642, 24},
    {"82 Eridani", 926, 1102, -1345, 65},
    {"Delta Pavonis", 429, -680, -1820, 23},
    {"Beta Hydri", 533, 60, -2370, 6},
    {"Vega", 315, -1923, 1566, 22},
    {"Fomalhaut", 2102, -587, -1241, 29},
    {"Zeta Tucanae", 1185, 103, -2535, 39},
    {"Gamma Leporis", 183, 2683, -1111, 11},
    {"Delta Eridani", 1634, 2405, -500, 12},
    {"Kappa Ceti", 1927, 2280, 176, 31},
    {"Gamma Pavonis", 986, -782, -2745, 0},
    {"Pollux", -1327, 2672, 1588, 4},
};
constexpr int kNumStars = 26;

}  // namespace bobsim
