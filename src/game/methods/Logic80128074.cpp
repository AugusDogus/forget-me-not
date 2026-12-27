#include "game/SaveGame.h"

extern "C" bool MatchesEventSeenFlag(u32 bit, u32 invert) {
    const EventFlags& flags = gSaveGame->eventFlags;
    bool completed = flags.completed.Test(bit);
    if (invert) {
        return !completed;
    }
    return completed;
}

extern "C" bool MatchesEventConditionFlag(u32 bit, u32 invert) {
    const EventFlags& flags = gSaveGame->eventFlags;
    bool active = flags.active.Test(bit);
    if (invert) {
        return !active;
    }
    return active;
}
