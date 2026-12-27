#include "game/FieldEvent.h"
#include "game/states/ObjectSyosakuState.h"

namespace {
struct SyosakuStatus {
    u8 data[0x144];
    s32 primary;
    s32 secondary;
};
}

extern "C" {
s32 ChangePlayerState(ObjectSyosakuState*, s32);
s32 AdvancePlayerState(ObjectSyosakuState*);
s32 PlaySoundEffect(void*, u16, s32);
void ClearMotionChildAttachment(void*);
extern void* gSoundManager;

void ReleasePlayerStorageItem(ObjectSyosakuState* self) {
    if (Field<s32>(self, 0x1368) >= 10) {
        ClearMotionChildAttachment(Field<u8*>(self, 0xBC) + 0x54);
        Field<SyosakuStatus*>(self, 0x135C)->primary = 0;
        PlaySoundEffect(gSoundManager, 0x107, 0);
        AdvancePlayerState(self);
    }
}

s32 HandlePlayerControlEvent(ObjectSyosakuState* self, const FieldEvent* event) {
    s32 result = 3;
    switch (event->kind) {
    case 25:
        ChangePlayerState(self, 0xCF);
        result = 0;
        break;
    case 26:
        ChangePlayerState(self, 0xD0);
        result = 0;
        break;
    case 6: {
        Field<s32>(self, 0x1388) = event->sender;
        Field<s32>(self, 0x138C) = 0x10;
        const SyosakuStatus* status = Field<SyosakuStatus*>(self, 0x135C);
        if (status->primary == 0 && status->secondary == 0) {
            ChangePlayerState(self, 0xD2);
        } else {
            ChangePlayerState(self, 0xD5);
        }
        result = 0;
        break;
    }
    case 49:
        ChangePlayerState(self, event->data);
        result = 0;
        break;
    }
    return result;
}
}
