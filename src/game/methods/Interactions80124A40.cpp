#include "game/DialogueTables.h"
#include "game/FrameEvents.h"
#include "game/Field.h"

struct DiscStream;
struct SoundManager;

struct StreamBlocks {
    u8 firstLength, firstOffset;
    u8 secondLength, secondOffset;
};

extern "C" {
u32 GetGameTimeHour(const GameTime*);
u32 GetGameTimeMinute(const GameTime*);
extern GameClock* gClockAlias;
s32 FindChildDialogueActorIndex(s32 actor);
bool RequestDiscStreamPlayback(DiscStream*, const char*, u32, u32, const char*, u32, u32);
#ifdef AWL_HOST
DiscStream* GetEventDiscStream(SoundManager*);
#endif
extern const StreamBlocks lbl_802545B8[];
extern const char* discStreamFiles[];

static inline u16 ChildMessage(const ChildDialogueRow* lines, s32 actor, s32* bank, s32* message) {
    u32 chapter = gClock->Chapter();
    u8 group = 47;
    if (chapter <= 1) {
        group = 45;
    }
    *bank = group;
    u16 id = lines[chapter][FindChildDialogueActorIndex(actor)];
    *message = id;
    return id;
}

u16 SelectChildOtherResidentLineA(s32 actor, s32* bank, s32* message) {
    return ChildMessage(childOtherLinesA, actor, bank, message);
}

u16 SelectChildOtherResidentLineB(s32 actor, s32* bank, s32* message) {
    return ChildMessage(childOtherLinesB, actor, bank, message);
}

u16 SelectChildOtherResidentLineC(s32 actor, s32* bank, s32* message) {
    return ChildMessage(childOtherLinesC, actor, bank, message);
}

u16 SelectChildPreferredResidentLineA(s32 actor, s32* bank, s32* message) {
    return ChildMessage(childPreferredLinesA, actor, bank, message);
}

u16 SelectChildPreferredResidentLineB(s32 actor, s32* bank, s32* message) {
    return ChildMessage(childPreferredLinesB, actor, bank, message);
}

bool MatchesEventHourWindow(u32 startHour, u32 duration) {
    if (startHour >= 24) {
        return true;
    }
    const GameTime* clock = gClockAlias;
    u32 hour = GetGameTimeHour(clock);
    if (duration == 0) {
        u8 exactHour = 0;
        if (startHour == hour && GetGameTimeMinute(clock) == 0) {
            exactHour = 1;
        }
        return exactHour;
    }
    u32 endHour = startHour + duration;
    if (startHour <= hour && hour < endHour) {
        return true;
    }
    if (endHour >= 24) {
        return hour < endHour - 24;
    }
    return false;
}

bool RequestDiscStreamByIndex(SoundManager* manager, s32 index) {
#ifdef AWL_HOST
    if (!manager || index < 0 || index >= 24) return false;
#endif
    const char* file = discStreamFiles[index];
    const StreamBlocks& blocks = lbl_802545B8[index];
#ifdef AWL_HOST
    DiscStream* stream = GetEventDiscStream(manager);
#else
    DiscStream* stream = &Field<DiscStream>(manager, 0x80);
#endif
    return RequestDiscStreamPlayback(stream, file, blocks.firstLength << 15, blocks.firstOffset << 15,
                                     file, blocks.secondLength << 15, blocks.secondOffset << 15);
}
}
