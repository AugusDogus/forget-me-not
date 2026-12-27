#include "game/GrassRecord.h"

extern "C" s32 SetGrassGrowthStage(GrassRecord* self, s32 stage) {
    switch (stage) {
    case 1:
        self->growth = 150;
        break;
    case 2:
        self->growth = 300;
        break;
    case 3:
        self->growth = 450;
        break;
    default:
        self->growth = 0;
        break;
    }

    u16 growth = self->growth;
    if (growth < 150) {
        return 0;
    }
    if (growth < 300) {
        return 1;
    }
    if (growth < 450) {
        return 2;
    }
    return 3;
}
