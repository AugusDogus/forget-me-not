#include "game/Motion.h"

extern "C" s32 GetPlayerMotionAction(s32, s32 state) {
    switch (state) {
    default:
    case 0:
        return 0;
    case 1:
        return 2;
    case 2:
        return 3;
    }
}

extern "C" s32 GetHorseMotionAction(s32, s32 state) {
    switch (state) {
    default:
    case 0:
        return 0;
    case 1:
        return 1;
    case 2:
        return 2;
    }
}

extern "C" s32 GetCowMotionAction(s32, s32 state) {
    switch (state) {
    default:
        return 0;
    case 1:
        return 1;
    }
}

extern "C" s32 GetSheepAndGoatMotionAction(s32, s32 state) {
    switch (state) {
    default:
    case 0:
        return 0;
    case 1:
        return 2;
    case 2:
        return 4;
    }
}

extern "C" s32 GetPoultryMotionAction(s32, s32 state) {
    switch (state) {
    default:
        return 0;
    case 1:
        return 1;
    }
}

extern "C" s32 GetDogMotionAction(s32, s32 state) {
    switch (state) {
    default:
    case 0:
        return 0;
    case 1:
        return 1;
    case 2:
        return 7;
    }
}

extern "C" s32 GetHiActorMotionAction(s32, s32 state) {
    switch (state) {
    default:
    case 0:
        return 0;
    case 5:
        return 1;
    }
}

extern "C" s32 GetCatMotionAction(s32, s32 state) {
    switch (state) {
    default:
        return 0;
    case 1:
        return 1;
    }
}

extern "C" s32 GetLizardMotionAction(s32, s32 state) {
    switch (state) {
    default:
        return 0;
    case 1:
        return 1;
    }
}

extern "C" s32 GetMouseMotionAction(s32, s32 state) {
    switch (state) {
    default:
        return 0;
    case 1:
        return 1;
    }
}

extern "C" s32 GetTanukiMotionAction(s32, s32 state) {
    switch (state) {
    default:
        return 0;
    case 1:
        return 1;
    }
}

extern "C" s32 GetTurtleMotionAction(s32, s32 state) {
    switch (state) {
    default:
        return 0;
    case 1:
        return 1;
    }
}

extern "C" {
s32 GetDefaultDarActorMotionAction();

const MotionStep* SelectDarActorMotion() {
    const MotionStep* entry = NULL;
    switch (GetDefaultDarActorMotionAction()) {
    case 0:
        entry = darActorMotionSequences[0];
        break;
    }
    return entry;
}

extern u8 lbl_802ED604[9];

void ResetLivestockPaletteRequests() {
    for (s32 i = 0; i < 9; ++i) {
        lbl_802ED604[i] = 0x2F;
    }
}
}

extern "C" const f32 poultryModelParameters[5][4];

static inline void ReadScale(s32 index, s32 column, f32* out) {
    if (out) {
        *out = poultryModelParameters[index][column];
    }
}

extern "C" f32 GetPoultryModelHeight(s32 index) {
    f32 scale;
    ReadScale(index, 1, &scale);
    return scale;
}

extern "C" const f32 poultryModelParameters[5][4];

extern "C" f32 GetPoultryPreviewScale(s32 index) {
    f32 scale;
    ReadScale(index, 3, &scale);
    return scale;
}
