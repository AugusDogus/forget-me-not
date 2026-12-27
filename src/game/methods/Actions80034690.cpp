#include "game/FieldEvent.h"
#include "game/FrameEvents.h"
#include "game/states/ObjectSyosakuState.h"

extern "C" {
void StopPlayerMovement(ObjectSyosakuState*, u8 resetAction);
s32 ChangePlayerState(ObjectSyosakuState*, s32 state);
void PlayPlayerConditionAction(ObjectSyosakuState*, const s32* params);
s32 PlaySoundEffect(u8*, s32, s32);
extern u8* gSoundManager;
extern GameClock* gClockAlias;

s32 BeginPlayerStaminaRest(ObjectSyosakuState* self) {
    StopPlayerMovement(self, 1);
    PlayPlayerConditionAction(self, &Field<s32>(self, 0x1498));
    Field<s8>(Field<void*>(self, 0x135C), 0x16C) = 1;
    return PlaySoundEffect(gSoundManager, 0xFD, 0);
}

s32 ReturnPlayerToIdleOnCompletion(ObjectSyosakuState* self, FieldEvent* event) {
    if (event->sender == Field<ActorId*>(self, 0x14)->id) {
        return 3;
    }
    if (event->kind == 0x1C) {
        gClockAlias->running = true;
        ChangePlayerState(self, 0);
        return 1;
    }
    return 3;
}

s32 HandlePlayerStateRequest(ObjectSyosakuState* self, FieldEvent* event) {
    if (event->sender == Field<ActorId*>(self, 0x14)->id) {
        return 3;
    }
    if (event->kind == 0x31) {
        ChangePlayerState(self, event->data);
        return 0;
    }
    return 3;
}

s32 ResumeCarryingChildOnCompletion(ObjectSyosakuState* self, FieldEvent* event) {
    if (event->sender == Field<ActorId*>(self, 0x14)->id) {
        return 3;
    }
    if (event->kind == 0x1C) {
        gClockAlias->running = true;
        ChangePlayerState(self, 0xB0);
        return 1;
    }
    return 3;
}
}
