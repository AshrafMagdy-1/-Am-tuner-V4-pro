#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <vector>

namespace amtuner {

enum CellState : uint8_t { CELL_OFF = 0, CELL_SCALE = 1, CELL_BYPASS = 2 };

struct MaqamPreset {
    const char* id;
    const char* family;
    const char* en;
    int rootIndex;
    bool halfFlat;
    std::vector<int> intervals; // 24-TET quarter-tone steps from root (0..23)
};

inline const std::vector<MaqamPreset>& getBuiltinMaqamat() {
    static const std::vector<MaqamPreset> presets = {
        // Sikah family
        { "sikah",        "Sikah",      "Sikah (Main)",       4,  true,  {0, 3, 7, 11, 14, 17, 21} },
        { "huzam",        "Sikah",      "Huzam",              4,  true,  {0, 3, 7, 9, 15, 17, 21} },
        { "iraq",         "Sikah",      "Iraq",               11, true,  {0, 3, 7, 10, 13, 17, 21} },
        { "bastanikar",   "Sikah",      "Bastanikar",         11, true,  {0, 3, 7, 10, 13, 15, 21, 23} },
        { "rahatArwah",   "Sikah",      "Rahat al-Arwah",     11, true,  {0, 3, 7, 9, 15, 17, 21} },
        { "mustaar",      "Sikah",      "Musta'ar",           4,  true,  {0, 5, 7, 11, 14, 17, 21} },

        // Rast family
        { "rast",         "Rast",       "Rast (Main)",        0,  false, {0, 4, 7, 10, 14, 18, 21} },
        { "suznak",       "Rast",       "Suznak",             0,  false, {0, 4, 7, 10, 14, 16, 22} },
        { "nairuz",       "Rast",       "Nairuz",             0,  false, {0, 4, 7, 10, 14, 17, 20} },
        { "kirdan",       "Rast",       "Kirdan",             0,  false, {0, 4, 7, 10, 14, 18, 22} },
        { "mahur",        "Rast",       "Mahur",              0,  false, {0, 4, 7, 10, 14, 18, 22} },
        { "yakah",        "Rast",       "Yakah",              7,  false, {0, 4, 7, 10, 14, 17, 21} },

        // Bayati family
        { "bayati",       "Bayati",     "Bayati (Main)",      2,  false, {0, 3, 6, 10, 14, 16, 20} },
        { "shuri",        "Bayati",     "Bayati Shuri",       2,  false, {0, 3, 6, 10, 12, 18, 20} },
        { "hussaini",     "Bayati",     "Hussaini",           2,  false, {0, 3, 6, 10, 14, 17, 20} },
        { "muhayyar",     "Bayati",     "Muhayyar",           2,  false, {0, 3, 6, 10, 14, 17, 20} },
        { "ushshaq",      "Bayati",     "Ushshaq",            2,  false, {0, 3, 6, 10, 14, 16, 20} },

        // Saba family
        { "saba",         "Saba",       "Saba (Main)",        2,  false, {0, 3, 6, 8, 14, 16, 20, 22} },
        { "sabaZamzam",   "Saba",       "Saba Zamzam",        2,  false, {0, 2, 6, 8, 14, 16, 20, 22} },

        // Hijaz family
        { "hijaz",        "Hijaz",      "Hijaz (Main)",       2,  false, {0, 2, 8, 10, 14, 17, 20} },
        { "hijazKar",     "Hijaz",      "Hijaz Kar",          0,  false, {0, 2, 8, 10, 14, 16, 22} },
        { "shaddAraban",  "Hijaz",      "Shadd Araban",       7,  false, {0, 2, 8, 10, 14, 16, 22} },
        { "suzidil",      "Hijaz",      "Suzidil",            9,  false, {0, 2, 8, 10, 14, 16, 22} },
        { "zanjiran",     "Hijaz",      "Zanjiran",           0,  false, {0, 2, 8, 10, 14, 18, 20} },

        // Nahawand family
        { "nahawand",     "Nahawand",   "Nahawand (Main)",    0,  false, {0, 4, 6, 10, 14, 16, 22} },
        { "farahfaza",    "Nahawand",   "Farahfaza",          7,  false, {0, 4, 6, 10, 14, 16, 20} },
        { "sunbula",      "Nahawand",   "Sunbula",            0,  false, {0, 4, 6, 10, 12, 16, 22} },
        { "ushshaqMasri", "Nahawand",   "Ushshaq Masri",      2,  false, {0, 4, 6, 10, 14, 17, 20} },

        // Kurd family
        { "kurd",         "Kurd",       "Kurd (Main)",        2,  false, {0, 2, 6, 10, 14, 16, 20} },
        { "atharKurd",    "Kurd",       "Athar Kurd",         0,  false, {0, 2, 6, 12, 14, 16, 22} },
        { "lami",         "Kurd",       "Lami",               2,  false, {0, 2, 6, 10, 12, 16, 20} },
        { "hijazKarKurd", "Kurd",       "Hijaz Kar Kurd",     0,  false, {0, 2, 6, 10, 14, 16, 20} },

        // Ajam family
        { "ajam",         "Ajam",       "Ajam (Main)",        10, false, {0, 4, 8, 10, 14, 18, 22} },
        { "ajamUshairan", "Ajam",       "Ajam Ushairan",      10, false, {0, 4, 8, 10, 14, 18, 22} },
        { "jiharkah",     "Ajam",       "Jiharkah",           5,  false, {0, 4, 8, 10, 14, 18, 21} },
        { "shawqAfza",    "Ajam",       "Shawq Afza",         0,  false, {0, 4, 8, 10, 14, 16, 22} },

        // Nawa Athar family
        { "nawaAthar",    "Nawa Athar", "Nawa Athar (Main)",  0,  false, {0, 4, 6, 12, 14, 16, 22} },
        { "nikriz",       "Nawa Athar", "Nikriz",             0,  false, {0, 4, 6, 12, 14, 18, 20} },
        { "hisar",        "Nawa Athar", "Hisar",              2,  false, {0, 4, 6, 12, 14, 16, 22} },

        // Chromatic
        { "chromatic12",  "Chromatic",  "Chromatic 12-TET",   0,  false, {0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22} },
        { "chromatic24",  "Chromatic",  "Chromatic 24-TET",   0,  false, {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23} }
    };
    return presets;
}

struct SnapResult {
    double deltaCents = 0.0;
    int nearestCell = -1;
    bool isBypassed = true;
};

inline double freqToCents(double freqHz, double tuningHz = 440.0) {
    if (freqHz <= 0.0 || tuningHz <= 0.0) return 0.0;
    return 6900.0 + 1200.0 * std::log2(freqHz / tuningHz);
}

inline SnapResult findNearestScaleTarget(
    double inputCents,
    int rootIndex,
    bool halfFlat,
    const std::array<uint8_t, 24>& cellStates,
    const std::array<int8_t, 24>& centOffsets)
{
    const double rootCents = rootIndex * 100.0 - (halfFlat ? 50.0 : 0.0);
    const double rel = inputCents - rootCents;

    int nearestCell = static_cast<int>(std::llround(rel / 50.0)) % 24;
    if (nearestCell < 0) nearestCell += 24;
    if (cellStates[static_cast<size_t>(nearestCell)] == CELL_BYPASS) {
        return { 0.0, nearestCell, true };
    }

    double bestTarget = inputCents;
    double minDist = std::numeric_limits<double>::infinity();
    int bestCell = -1;
    const double baseOctave = std::floor(rel / 1200.0);

    for (int cell = 0; cell < 24; ++cell) {
        if (cellStates[static_cast<size_t>(cell)] != CELL_SCALE) continue;
        const double off = static_cast<double>(centOffsets[static_cast<size_t>(cell)]);
        for (int oct = -1; oct <= 1; ++oct) {
            const double target = rootCents + (baseOctave + oct) * 1200.0 + cell * 50.0 + off;
            const double d = std::abs(target - inputCents);
            if (d < minDist) {
                minDist = d;
                bestTarget = target;
                bestCell = cell;
            }
        }
    }

    if (bestCell < 0) return { 0.0, -1, true };
    return { bestTarget - inputCents, bestCell, false };
}

} // namespace amtuner
