#include "game/CropItem.h"
#include "game/Random.h"

struct HybridRule {
    s32 species;
    bool (*matches)(u16, u16);
    bool (*roll)(u32, u32);
};

struct HybridResult {
    s32 species;
    s32 quality;
};

extern "C" {
bool RollStandardHybridRule(u32 quality, u32 points);
bool RollSquareRootHybridRule(u32 quality, u32 points);
bool MatchesHybridSpecies19(u16 first, u16 second);
bool MatchesHybridSpecies50(u16 first, u16 second);
bool MatchesHybridSpecies20(u16 first, u16 second);
bool MatchesHybridSpecies51(u16 first, u16 second);
bool MatchesHybridSpecies21(u16 first, u16 second);
bool MatchesHybridSpecies52(u16 first, u16 second);
bool MatchesHybridSpecies22(u16 first, u16 second);
bool MatchesHybridSpecies53(u16 first, u16 second);
bool MatchesHybridSpecies23(u16 first, u16 second);
bool MatchesHybridSpecies54(u16 first, u16 second);
bool MatchesHybridSpecies24(u16 first, u16 second);
bool MatchesHybridSpecies55(u16 first, u16 second);
bool MatchesHybridSpecies25(u16 first, u16 second);
bool MatchesHybridSpecies56(u16 first, u16 second);
bool MatchesHybridSpecies26(u16 first, u16 second);
bool MatchesHybridSpecies57(u16 first, u16 second);
bool MatchesHybridSpecies27(u16 first, u16 second);
bool MatchesHybridSpecies58(u16 first, u16 second);
bool MatchesHybridSpecies28(u16 first, u16 second);
bool MatchesHybridSpecies59(u16 first, u16 second);
bool MatchesHybridSpecies29(u16 first, u16 second);
bool MatchesHybridSpecies60(u16 first, u16 second);
bool MatchesHybridSpecies30(u16 first, u16 second);
bool MatchesHybridSpecies31(u16 first, u16 second);
bool MatchesHybridSpecies76(u16 first, u16 second);
bool MatchesHybridSpecies77(u16 first, u16 second);
bool MatchesHybridSpecies78(u16 first, u16 second);
bool MatchesHybridSpecies79(u16 first, u16 second);
bool MatchesHybridSpecies80(u16 first, u16 second);
bool MatchesHybridSpecies81(u16 first, u16 second);
bool MatchesHybridSpecies82(u16 first, u16 second);
bool MatchesHybridSpecies83(u16 first, u16 second);
bool MatchesHybridSpecies84(u16 first, u16 second);

// The first matching pair whose roll succeeds determines the offspring.
HybridRule lbl_3_data_4508[33] = {
    {19, MatchesHybridSpecies19, RollSquareRootHybridRule},
    {20, MatchesHybridSpecies20, RollStandardHybridRule},
    {21, MatchesHybridSpecies21, RollSquareRootHybridRule},
    {22, MatchesHybridSpecies22, RollStandardHybridRule},
    {23, MatchesHybridSpecies23, RollSquareRootHybridRule},

    {50, MatchesHybridSpecies50, RollStandardHybridRule},
    {51, MatchesHybridSpecies51, RollStandardHybridRule},
    {52, MatchesHybridSpecies52, RollStandardHybridRule},
    {53, MatchesHybridSpecies53, RollStandardHybridRule},

    {24, MatchesHybridSpecies24, RollStandardHybridRule},
    {25, MatchesHybridSpecies25, RollStandardHybridRule},
    {26, MatchesHybridSpecies26, RollStandardHybridRule},
    {27, MatchesHybridSpecies27, RollSquareRootHybridRule},

    {54, MatchesHybridSpecies54, RollStandardHybridRule},
    {55, MatchesHybridSpecies55, RollStandardHybridRule},
    {56, MatchesHybridSpecies56, RollStandardHybridRule},
    {57, MatchesHybridSpecies57, RollSquareRootHybridRule},

    {28, MatchesHybridSpecies28, RollStandardHybridRule},
    {29, MatchesHybridSpecies29, RollSquareRootHybridRule},
    {30, MatchesHybridSpecies30, RollStandardHybridRule},
    {31, MatchesHybridSpecies31, RollStandardHybridRule},

    {58, MatchesHybridSpecies58, RollStandardHybridRule},
    {59, MatchesHybridSpecies59, RollStandardHybridRule},
    {60, MatchesHybridSpecies60, RollStandardHybridRule},

    {76, MatchesHybridSpecies76, RollSquareRootHybridRule},
    {77, MatchesHybridSpecies77, RollStandardHybridRule},
    {78, MatchesHybridSpecies78, RollStandardHybridRule},
    {79, MatchesHybridSpecies79, RollSquareRootHybridRule},
    {80, MatchesHybridSpecies80, RollStandardHybridRule},
    {81, MatchesHybridSpecies81, RollStandardHybridRule},
    {82, MatchesHybridSpecies82, RollStandardHybridRule},
    {83, MatchesHybridSpecies83, RollStandardHybridRule},
    {84, MatchesHybridSpecies84, RollStandardHybridRule},
};

bool TryApplyHybridSpeciesRule(HybridResult* result, const CropItem& a, const CropItem& b, u32 points) {
    u16 first = a.Code();
    u16 second = b.Code();
    if (!(first & 0x8000) && !(second & 0x8000)) {
        for (u32 i = 0; i < 33; ++i) {
            if (lbl_3_data_4508[i].matches(first, second) &&
                lbl_3_data_4508[i].roll(a.Quality() + b.Quality() + 2, points)) {
                result->species = lbl_3_data_4508[i].species;
                result->quality = 0;
                return true;
            }
        }
    }
    return false;
}
}

static inline bool HybridRoll(u32 quality, u32 points, f32 multiplier, u32 divisor) {
    --quality;
    s32 chance = multiplier * (static_cast<f32>(points / divisor) + quality * (quality * quality));
    if (chance < 0) {
        chance = 0;
    } else if (chance > 100) {
        chance = 100;
    }
    return NextRandom() % 100 <= static_cast<u32>(chance);
}

extern "C" bool RollScaledFirstGenerationHybrid(u32 quality, u32 points, f32 multiplier) {
    return HybridRoll(quality, points, multiplier, 12000);
}

extern "C" bool RollScaledStandardHybridRule(u32 quality, u32 points, f32 multiplier) {
    return HybridRoll(quality, points, multiplier, 10000);
}
