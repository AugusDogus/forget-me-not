#include "dolphin/mtx.h"
#include "game/DrawModifier.h"
#include "game/ScheduleController.h"
#include "game/Task.h"
#include "game/Texture.h"

struct EraseFade {
    u32 field00;
    s32 level;
};

#ifdef AWL_HOST
#include "game/EraseManager.h"
#else
struct EraseView : Task {
    Vec local[5];
    Vec world[5];
    f32 distance;
    bool checkTarget;
    Vec target;
    s32 actor;
    s32 mode;
    DrawModifier* projection;
    TexturePalette* palette;
    GXTexObj textures[9];
    bool active;
    u8 field209;
    bool reset;
};
#endif

struct AnimalDistance {
    s32 actor;
    f32 squared;
};

struct DistanceList {
    virtual ~DistanceList();
    u32 count;
    AnimalDistance entries[8];
};

extern "C" {
extern GXTexObj* materialTextureSlots[8];
#ifndef AWL_HOST
extern EraseView* gEraseManager;
#endif

void BeginEraseFade(const EraseFade* self) {
    if (self->level > 0) {
        materialTextureSlots[7] = &gEraseManager->textures[self->level];
        gEraseManager->projection->Begin();
    }
}

s32 GetChildScheduleOptionId(const ScheduleController* self, s32 choice, const GameTime* time) {
    return ComputeChildOptionTextId(&self->choices[choice], time->Chapter());
}

s32 GetChildScheduleMessageId(const ScheduleController* self, s32 choice, const GameTime* time) {
    return ComputeChildChoiceMessageId(&self->choices[choice], time->Chapter());
}

void AppendAnimalDistance(DistanceList* self, const AnimalDistance* entry) {
    self->entries[self->count] = *entry;
    ++self->count;
}
}
