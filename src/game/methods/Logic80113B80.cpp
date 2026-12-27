#include "game/Dialogue.h"
#include "game/Field.h"
#include "game/Random.h"
#include "game/RoomActors.h"
#include "game/Task.h"
#ifdef AWL_HOST
#include "game/SaveGame.h"
#endif

extern "C" {
extern DialogueTopic residentDialogueTopics[];
#ifndef AWL_HOST
extern void* gSaveGame;
#endif
extern u8 residentDialogueBlocked;

void MarkResidentIntroduced(ResidentSave*);
void MarkResidentGreeted(ResidentSave*);
s32 SelectResidentTopicLine(s32 actor, s32 topic, s32* bank, s32* message);
}

static inline u32 RandomThreshold(const u32& low, const u32& high) {
    return low + NextRandom() % (high - low + 1);
}

#ifndef AWL_HOST
static inline u8 IsPending(u32 offset, u32 bit) {
    return Field<PackedArray>(gSaveGame, offset).Get(bit) ? 1 : 0;
}

static inline void ClearPending(const PriorityBit& bit) {
    const_cast<PriorityBit&>(bit).value = 0;
}

static inline u32 Affinity(s32 actor) {
    return Field<u8>(SavedResident(gSaveGame, actor), 7);
}
#endif

extern "C" s32 SelectResidentOpeningDialogue(s32 actor, s32* bank, s32* message) {
    u32 score;
    s32 result = -1;
#ifdef AWL_HOST
    ResidentRecord& resident = *SavedResident(gSaveGame, actor);
    u32 affinity = resident.mood;
    score = resident.energy;
#else
    u32 affinity = Affinity(actor);
    score = Field<u32>(SavedResident(gSaveGame, actor), 8);
#endif
    if (affinity < RandomThreshold(1, 30)) {
        if (score < RandomThreshold(70000, 100000)) {
            result = SelectResidentTopicLine(actor, 5, bank, message);
        } else {
            result = SelectResidentTopicLine(actor, 6, bank, message);
        }
#ifdef AWL_HOST
    } else if (!resident.introduced) {
#else
    } else if (!Field<u8>(SavedResident(gSaveGame, actor), 0xC)) {
#endif
        result = SelectResidentTopicLine(actor, 4, bank, message);
        MarkResidentIntroduced(SavedResident(gSaveGame, actor));
        MarkResidentGreeted(SavedResident(gSaveGame, actor));
#ifdef AWL_HOST
    } else if (actor == 36 && gSaveGame->eventFlags.pending.Test(0) && resident.field12 < 10) {
        ++resident.field12;
#else
    } else if (actor == 36 && IsPending(0x123B4, 0) &&
               Field<u8>(SavedResident(gSaveGame, actor), 0x12) < 10) {
        u8& count = Field<u8>(SavedResident(gSaveGame, actor), 0x12);
        if (count < 10) {
            ++count;
        }
#endif
        result = SelectResidentTopicLine(actor, 156, bank, message);
        if (result != -1) {
#ifdef AWL_HOST
            gSaveGame->eventFlags.pending.Set(0, false);
            gSaveGame->eventFlags.greetings.Set(0);
#else
            ClearPending(Field<PriorityMask>(gSaveGame, 0x123B4)[0]);
            Field<PriorityMask>(gSaveGame, 0x12394)[0].Set();
#endif
        }
    }
    return result;
}

extern "C" void ResolveThirdDialogueReply(s32 actor, u32 selection, s32* bank, s32* message) {
    s32 topic = selection / 6;
    const DialogueEntry* entries = residentDialogueTopics[topic].initial;
    s32 index = selection % 6 % 3;
    u32 action = entries[index].action[3];
    if (action >= 12 && action <= 46 && residentDialogueBlocked) {
        SelectResidentTopicLine(actor, 157, bank, message);
        return;
    }
    *bank = residentDialogueTopics[topic].initial[index].line[3].bank;
    if (residentDialogueTopics[topic].initial[index].line[3].id == 0xFFFF) {
        *message = 0;
    } else {
        *message = residentDialogueTopics[topic].initial[index].line[3].id;
    }
}
