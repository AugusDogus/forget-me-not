#include "game/EventFlags.h"
#include "game/Scene.h"

void EventFlags::Clear() {
    for (u32 i = 0; i < FlagGroupCount; ++i) {
        (this->*groups[i]).FillBytes(0);
    }
    // A reset leaves the last 56 counters intact. All 128 are serialized.
    s32* counter = counters;
    for (u32 i = 0; i < ResetCounterCount; ++i) {
        *counter++ = 0;
    }
}

extern "C" {
extern SceneController* gSceneController;

void ResetScenePairEventFlags(EventFlags* flags) {
    ClearActiveEventFlagRange(flags, 223, 254);
    if (gSceneController->lastMode == 10) {
        flags->active.Set(48);
    }
}

void ClearActiveEventFlagRange(EventFlags* flags, s32 beforeFirst, s32 end) {
    for (s32 i = beforeFirst + 1; i < end; ++i) {
        flags->active.Set(i, false);
    }
}

void IncrementEventCounterRange(EventFlags* flags, s32 beforeFirst, s32 end, bool includeZero) {
    for (s32 i = beforeFirst + 1; i < end; ++i) {
        s32& counter = flags->counters[i];
        const s32 count = counter;
        if (includeZero || count != 0) {
            counter = counter + 1;
        }
    }
}
}
