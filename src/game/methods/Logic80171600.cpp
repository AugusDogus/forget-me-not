#include "game/Field.h"
#include "game/Random.h"
#include "game/Virtual.h"
#include "dolphin/types.h"
#include "game/List.h"

extern "C" {
void SetActorPathHeading(void*, s32);
extern s32 lbl_80348928;
extern s32 lbl_8034892C;
extern s32 lbl_80348930;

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
}

extern "C" void RemoveFishingSessionActor(void* self) {
    typedef Method1<0x100, 0x58, void, s32> Target;
    Target*& target = Field<Target*>(self, 0xC);
    if (target != NULL) {
        target->Invoke(-1);
        target = NULL;
    }
}

extern "C" {
void ApplyRoomPresetToFieldCamera(void*);

void RestoreFishingSessionCamera(void* self) {
    void* target = Field<void*>(Field<void*>(self, 0x4C), 0xC);
    if (target != NULL) {
        ApplyRoomPresetToFieldCamera(target);
    }
}
}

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

struct TaskQueues {
    u8 data[0x4C];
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
