#include "game/Field.h"

extern "C" {
extern void* gRuntimeState;
extern void* gSaveGame;
}

extern "C" bool IsEventGroupEnabled(s32 group) {
    switch (group) {
    case 0:
    case 7:
    case 8:
        if (Field<u8>(gRuntimeState, 0x3F0)) {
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
    u8* save = static_cast<u8*>(gSaveGame) + 0x10000;
    if (allowCarrying) {
        return true;
    }
    return static_cast<bool>(!Field<s32>(save, 0x1CC4) && !Field<s32>(save, 0x1CC8));
}
