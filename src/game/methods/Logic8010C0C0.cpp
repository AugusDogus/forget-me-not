#include "game/SaveDataManager.h"
#include "game/SaveGame.h"

extern const s16 chapterStartEvents[6] = {1, 51, 101, 151, 201, 251};
extern const s16 chapterEndEvents[6] = {3, 52, 102, 152, 202, 252};
extern const s32 temporaryActors[3] = {32, 33, 34};

// The table points to the PackedArray base at the start of each EventBits
// member. The different storage sizes only affect the trailing buffer.
const EventFlags::FlagMember EventFlags::groups[FlagGroupCount + 1] = {
    reinterpret_cast<FlagMember>(&EventFlags::story),
    reinterpret_cast<FlagMember>(&EventFlags::completed),
    reinterpret_cast<FlagMember>(&EventFlags::active),
    reinterpret_cast<FlagMember>(&EventFlags::greetings),
    reinterpret_cast<FlagMember>(&EventFlags::pending),
    NULL,
};

extern "C" s32 CountPendingBirdHatches(const EventFlags* flags) {
    s32 count = 0;
    for (u32 i = 0; i < 8; ++i) {
        u8 pending = flags->story.Test(i + 28);
        if (pending) {
            ++count;
        }
    }
    return count;
}

void EventFlags::Serialize(void* data) {
    for (u32 i = 0; i < FlagGroupCount; ++i) {
        static_cast<SaveStream*>(data)->TransferBits(&(this->*groups[i]));
    }
    static_cast<SaveStream*>(data)->Transfer(counters, sizeof(counters));
}

extern "C" s32 FindFlaggedAnimalId(s32 first, s32 last, s32 base) {
    const EventFlags& flags = gSaveGame->eventFlags;
    for (s32 index = first; index <= last; ++index) {
        u8 flagged = flags.story.Test(index);
        if (flagged) {
            return base + index - first;
        }
    }
    return -1;
}
