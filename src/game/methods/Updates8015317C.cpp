#include "game/WildPlant.h"

struct MapWorld;

#ifndef AWL_HOST
struct TargetId {
    s32 kind;
    s32 index;
};
#endif

extern "C" {
bool IsPointInFarm(MapWorld*, s32, const Vec*);
extern MapWorld* gMapWorldAlias;

void DescribeWildPlantInteraction(const WildPlant* plant, TargetId* target) {
    if (plant->plantType == 15) {
        target->kind = 0x18;
        target->index = -1;
        return;
    }
    target->kind = 0x17;
    target->index = 0x2D;
}

void DescribeCatInteraction(void*, TargetId* target) {
    const FieldPlacementSave* save = gSaveGame;
    if (!IsPointInFarm(gMapWorldAlias, save->rooms[0], &save->positions[0]) && save->rooms[0] == 1) {
        target->kind = -1;
        target->index = 0x44;
        return;
    }
    target->kind = 0xC;
    target->index = 0x44;
}
}

#ifdef AWL_HOST
void WildPlant::GetTarget(TargetId* target) {
    DescribeWildPlantInteraction(this, target);
}
#endif
