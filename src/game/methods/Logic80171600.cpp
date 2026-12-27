#include "game/Field.h"
#include "game/Random.h"
#include "game/Virtual.h"
#include "dolphin/types.h"
#include "game/List.h"
#ifdef AWL_HOST
#include "game/FishingTask.h"
#endif

extern "C" {
void SetActorPathHeading(void*, s32);
extern s32 lbl_80348928;
extern s32 lbl_8034892C;
extern s32 lbl_80348930;

#ifdef AWL_HOST
void BeginHookedFishMotion(FishingTask* self) {
    self->mode = 3;
    self->phase = 0;
    self->wait = lbl_80348928 + NextRandom() % (lbl_8034892C - lbl_80348928 + 1) + 10;
    self->turn = NextRandom() % (lbl_80348930 + 1) != 0;
    SetActorPathHeading(&self->motion, (self->motion.angle + 180) % 360);
}
#else
void BeginHookedFishMotion(u8* self) {
    Field<s32>(self, 0x26C) = 3;
    Field<s32>(self, 0x310) = 0;
    s32 minimum = lbl_80348928;
    s32 delay = minimum + NextRandom() % (lbl_8034892C - minimum + 1);
    Field<s32>(self, 0x314) = delay + 10;
    Field<bool>(self, 0x318) = NextRandom() % (lbl_80348930 + 1) != 0;
    s32 angle = Field<s32>(self, 0x2C8);
    angle += 180;
    if (angle >= 360) {
        angle -= 360;
    }
    SetActorPathHeading(self + 0x284, angle);
}
#endif

}

#ifdef AWL_HOST
#include "game/FishingSession.h"

extern "C" void RemoveFishingSessionActor(FishingData* data) {
    if (data->actor) {
        // The room view lives in the game's static storage.
        data->actor->~Task();
        data->actor = NULL;
    }
}
#else
extern "C" void RemoveFishingSessionActor(void* self) {
    typedef Method1<0x100, 0x58, void, s32> Target;
    Target*& target = Field<Target*>(self, 0xC);
    if (target != NULL) {
        target->Invoke(-1);
        target = NULL;
    }
}
#endif

extern "C" {
void ApplyRoomPresetToFieldCamera(void*);

#ifdef AWL_HOST
void RestoreFishingSessionCamera(FishingSession* self) {
    Task* target = self->current->actor;
#else
void RestoreFishingSessionCamera(void* self) {
    void* target = Field<void*>(Field<void*>(self, 0x4C), 0xC);
#endif
    if (target != NULL) {
        ApplyRoomPresetToFieldCamera(target);
    }
}
}

#ifdef AWL_HOST
#include "game/Preload.h"

extern "C" PreloadTexture* GetPreloadedTexture(PreloadManager* self, s32 group, s32 index) {
    return &self->groups[group].textures[index];
}
#else
struct PreloadRecord {
    u8 data[0x3C];
};

struct PreloadGroup {
    s32 count;
    PreloadRecord* records;
};

struct PreloadGroups {
    void* vtable;
    PreloadGroup groups[7];
};

extern "C" PreloadRecord* GetPreloadedTexture(PreloadGroups* self, s32 group, s32 index) {
    return &self->groups[group].records[index];
}
#endif

#ifdef AWL_HOST
#include "game/Task.h"
struct TaskQueues : Task {
#else
struct TaskQueues {
    u8 data[0x4C];
#endif
    s32 current;
    IntrusiveList<void> queues[2];
    s32 counts[2];
};

extern "C" {
void ClearTaskQueueLinks(IntrusiveList<void>*);

void ResetTaskQueues(TaskQueues* self) {
    self->current = 0;
    for (u32 i = 0; i < 2; ++i) {
        ClearTaskQueueLinks(&self->queues[i]);
        self->counts[i] = 0;
    }
}
}
