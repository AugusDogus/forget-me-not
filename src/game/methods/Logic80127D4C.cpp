#include "game/Field.h"

#ifdef AWL_HOST
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#else
extern "C" {
extern void* gRuntimeState;
extern void* gSaveGame;
}
#endif

extern "C" bool IsEventGroupEnabled(s32 group) {
    switch (group) {
    case 0:
    case 7:
    case 8:
#ifdef AWL_HOST
        if (gRuntimeState->field3F0) {
#else
        if (Field<u8>(gRuntimeState, 0x3F0)) {
#endif
            return false;
        }
        break;
    }
    return true;
}

extern "C" bool MatchesEventTriggerPair(s32, u32 first, u32 requiredFirst, u32 second, u32 requiredSecond) {
    return (requiredFirst == 0xFF || first == requiredFirst) &&
           (requiredSecond == 0xFF || second == requiredSecond);
}

extern "C" bool MatchesEventCarryRestriction(u32 allowCarrying) {
#ifdef AWL_HOST
    return allowCarrying || (!gSaveGame->player.item && !gSaveGame->player.carried);
#else
    u8* save = static_cast<u8*>(gSaveGame) + 0x10000;
    if (allowCarrying) {
        return true;
    }
    return static_cast<bool>(!Field<s32>(save, 0x1CC4) && !Field<s32>(save, 0x1CC8));
#endif
}
