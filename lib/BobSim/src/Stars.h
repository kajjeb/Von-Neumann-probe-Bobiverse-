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
    {"Luyten's Star", -457, 1137, 112, 15},
    {"Ross 128", -1098, 58, 15, 3},
    {"Teegarden's Star", 872, 819, 363, 9},
    {"Kapteyn's Star", 190, 885, -905, 0},
    {"70 Ophiuchi", 39, -1668, 72, 32},
    {"Sigma Draconis", 257, -601, 1763, 24},
    {"Gliese 570", -1277, -1251, -701, 29},
    {"36 Ophiuchi", -334, -1702, -869, 25},
    {"HR 7703", 859, -1330, -1155, 11},
    {"Gliese 581", -1311, -1552, -275, 42},
    {"HD 219134", 1131, -234, 1790, 51},
    {"Xi Bootis", -1523, -1415, 720, 37},
    {"Gliese 667", -342, -1903, -1353, 20},
    {"107 Piscium", 2097, 1007, 859, 30},
    {"TW Piscis Austrini", 2032, -579, -1298, 30},
    {"Mu Cassiopeiae", 1373, 422, 2046, 6},
    {"Pi3 Orionis", 787, 2489, 319, 16},
    {"Mu Herculis", -145, -2403, 1265, 18},
    {"Beta Canum Venaticorum", -2050, -303, 1823, 24},
    {"61 Virginis", -2485, -887, -874, 72},
    {"Chi1 Orionis", 63, 2663, 984, 29},
    {"Xi Ursae Majoris", -2389, 443, 1490, 20},
    {"Beta Comae Berenices", -2522, -819, 1403, 32},
    {"HD 102365", -2308, 133, -1974, 20},
    {"61 Ursae Majoris", -2571, 216, 1754, 29},
    {"12 Ophiuchi", -1149, -3016, -131, 31},
    {"Iota Persei", 1517, 1641, 2628, 33},
    {"Gliese 86", 1869, 1193, -2721, 26},
    {"Arcturus", -2877, -1933, 1205, 0},
    {"TRAPPIST-1", 3945, -936, -357, 19},
};
constexpr int kNumStars = 56;

}  // namespace bobsim
