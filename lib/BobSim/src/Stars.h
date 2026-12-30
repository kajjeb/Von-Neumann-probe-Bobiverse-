#pragma once
// Generated from data/stars.json by tools/make-stars.mjs. Do not edit by hand.
#include <stdint.h>

namespace bobsim {

// x, y, z: position from Sol in hundredths of a light year.
// potential: how good a target the star is, 0 to 100 (scored in data/stars.json).
// code: short form of the name, the first half of a probe's ID (SOL-1 = first probe born at Sol).
struct Star {
    const char* name;
    const char* code;
    int16_t x, y, z;
    uint8_t potential;
};

constexpr Star kStars[] = {
    {"Sol", "SOL", 0, 0, 0, 76},
    {"Alpha Centauri", "ACEN", -163, -137, -382, 60},
    {"Barnard's Star", "BARN", -6, -594, 49, 0},
    {"Wolf 359", "WOLF359", -754, 215, 96, 10},
    {"Lalande 21185", "LAL21185", -652, 164, 488, 0},
    {"Sirius", "SIRI", -161, 808, -247, 30},
    {"Epsilon Eridani", "EPSERI", 620, 830, -173, 82},
    {"61 Cygni", "61CYG", 648, -609, 714, 28},
    {"Procyon", "PROC", -482, 1039, 105, 9},
    {"Groombridge 34", "GRB34", 832, 65, 806, 0},
    {"Epsilon Indi", "EPSIND", 570, -317, -996, 49},
    {"Tau Ceti", "TAUCET", 1029, 501, -327, 70},
    {"Omicron2 Eridani", "OMIERI", 715, 1449, -217, 19},
    {"Altair", "ALTAIR", 768, -1460, 258, 0},
    {"Eta Cassiopeiae", "ETACAS", 1009, 220, 1642, 24},
    {"82 Eridani", "82ERI", 926, 1102, -1345, 65},
    {"Delta Pavonis", "DELPAV", 429, -680, -1820, 23},
    {"Beta Hydri", "BETHYI", 533, 60, -2370, 6},
    {"Vega", "VEGA", 315, -1923, 1566, 22},
    {"Fomalhaut", "FOMAL", 2102, -587, -1241, 29},
    {"Zeta Tucanae", "ZETTUC", 1185, 103, -2535, 39},
    {"Gamma Leporis", "GAMLEP", 183, 2683, -1111, 11},
    {"Delta Eridani", "DELERI", 1634, 2405, -500, 12},
    {"Kappa Ceti", "KAPCET", 1927, 2280, 176, 31},
    {"Gamma Pavonis", "GAMPAV", 986, -782, -2745, 0},
    {"Pollux", "POLLUX", -1327, 2672, 1588, 4},
    {"Luyten's Star", "LUYTEN", -457, 1137, 112, 15},
    {"Ross 128", "ROSS128", -1098, 58, 15, 3},
    {"Teegarden's Star", "TEEGAR", 872, 819, 363, 9},
    {"Kapteyn's Star", "KAPTEYN", 190, 885, -905, 0},
    {"70 Ophiuchi", "70OPH", 39, -1668, 72, 32},
    {"Sigma Draconis", "SIGDRA", 257, -601, 1763, 24},
    {"Gliese 570", "GL570", -1277, -1251, -701, 29},
    {"36 Ophiuchi", "36OPH", -334, -1702, -869, 25},
    {"HR 7703", "HR7703", 859, -1330, -1155, 11},
    {"Gliese 581", "GL581", -1311, -1552, -275, 42},
    {"HD 219134", "HD219134", 1131, -234, 1790, 51},
    {"Xi Bootis", "XIBOO", -1523, -1415, 720, 37},
    {"Gliese 667", "GL667", -342, -1903, -1353, 20},
    {"107 Piscium", "107PSC", 2097, 1007, 859, 30},
    {"TW Piscis Austrini", "TWPSA", 2032, -579, -1298, 30},
    {"Mu Cassiopeiae", "MUCAS", 1373, 422, 2046, 6},
    {"Pi3 Orionis", "PI3ORI", 787, 2489, 319, 16},
    {"Mu Herculis", "MUHER", -145, -2403, 1265, 18},
    {"Beta Canum Venaticorum", "BETCVN", -2050, -303, 1823, 24},
    {"61 Virginis", "61VIR", -2485, -887, -874, 72},
    {"Chi1 Orionis", "CHI1ORI", 63, 2663, 984, 29},
    {"Xi Ursae Majoris", "XIUMA", -2389, 443, 1490, 20},
    {"Beta Comae Berenices", "BETCOM", -2522, -819, 1403, 32},
    {"HD 102365", "HD102365", -2308, 133, -1974, 20},
    {"61 Ursae Majoris", "61UMA", -2571, 216, 1754, 29},
    {"12 Ophiuchi", "12OPH", -1149, -3016, -131, 31},
    {"Iota Persei", "IOTPER", 1517, 1641, 2628, 33},
    {"Gliese 86", "GL86", 1869, 1193, -2721, 26},
    {"Arcturus", "ARCTUR", -2877, -1933, 1205, 0},
    {"TRAPPIST-1", "TRAP1", 3945, -936, -357, 19},
};
constexpr int kNumStars = 56;

}  // namespace bobsim
