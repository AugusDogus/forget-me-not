#include "dolphin/types.h"

extern "C" {
extern const char dog0NArchivePath[];
extern const char dog1NArchivePath[];
}

extern const char* const dogArchives[2] = {dog0NArchivePath, dog1NArchivePath};

extern const s32 companionStat128Maximum = 99;
extern const f32 companionSearchLimit = 1.0f / 0.0f;
extern const s32 companionStat140Default = 30;
extern const s32 companionStat14CDefault = 2;

extern const f32 birdParentRadius = 5.0f;
extern const f32 birdItemSearchRadius = 5.0f;
extern const s32 calfGrowthDelayMaximum = 4;
