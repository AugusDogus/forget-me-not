#ifndef GAME_PLAYER_COMMANDS_INL
#define GAME_PLAYER_COMMANDS_INL

#include "game/PlayerFields.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#include "game/TargetEvent.h"

extern "C" {
s32 GetBaseToolId(s32);
void StopPlayerMovement(PlayerActor*, u8);
s32 ChangePlayerState(PlayerActor*, s32);
void UpdateCommandSlotIcon(SlotDisplay::Screen*, s32, s32);
void SetMotionSequenceSpeed(MotionSequence*, f32);
}

namespace PlayerCommands {
inline void SetCommand(PlayerActor* self, s32 slot, u32 command) {
    self->overlay.slots[slot] = command;
    UpdateCommandSlotIcon(&self->overlay, slot, command);
}

inline void Advance(PlayerActor* self, s32 next) {
    StopPlayerMovement(self, 1);
    SetMotionSequenceSpeed(&self->display->playback, 1.0f);
    ChangePlayerState(self, next);
}

inline void SetPlacement(PlayerActor* self, Placement& pose) {
    pose.room = self->room;
    PSVECScale(&self->direction, &pose.position, 0.65f);
    PSVECAdd(&pose.position, &self->position, &pose.position);
    pose.heading = self->direction;
}

inline s32 Count(s32 item) {
    return gSaveGame->counts[GetBaseToolId(item) - 0x4EC];
}
} // namespace PlayerCommands

#endif
