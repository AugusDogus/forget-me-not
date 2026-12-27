#include "game/PlayerStateEvent.h"
#include "game/states/ObjectSyosakuState.h"

namespace {
#ifdef AWL_HOST
typedef PlayerStatus SyosakuStatus;
#else
struct SyosakuStatus {
    u8 data[0x144];
    s32 item;
    s32 carried;
};
#endif
}

extern "C" {
s32 ChangePlayerState(ObjectSyosakuState*, s32);
s32 AdvancePlayerState(ObjectSyosakuState*);
s32 PlaySoundEffect(void*, u16, s32);
void ClearMotionChildAttachment(void*);
extern void* gSoundManager;

void ReleasePlayerStorageItem(ObjectSyosakuState* self) {
    if (PLAYER_FIELD(self, timer, s32, 0x1368) >= 10) {
        ClearMotionChildAttachment(PLAYER_PLAYBACK(self));
        PLAYER_FIELD(self, status, SyosakuStatus*, 0x135C)->item = 0;
        PlaySoundEffect(gSoundManager, 0x107, 0);
        AdvancePlayerState(self);
    }
}

s32 HandlePlayerControlEvent(ObjectSyosakuState* self, const PlayerStateEvent* event) {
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
        PLAYER_FIELD(self, target, s32, 0x1388) = PLAYER_EVENT_SENDER(event);
        PLAYER_FIELD(self, targetId.kind, s32, 0x138C) = 0x10;
        const SyosakuStatus* status = PLAYER_FIELD(self, status, SyosakuStatus*, 0x135C);
        if (status->item == 0 && status->carried == 0) {
            ChangePlayerState(self, 0xD2);
        } else {
            ChangePlayerState(self, 0xD5);
        }
        result = 0;
        break;
    }
    case 49:
        ChangePlayerState(self, static_cast<s32>(event->data));
        result = 0;
        break;
    }
    return result;
}
}
