#include "game/Dialogue.h"
#include "game/Field.h"
#include "game/Random.h"
#include "game/RoomActors.h"
#include "game/Task.h"

extern "C" {
extern DialogueTopic residentDialogueTopics[];
extern void* gSaveGame;
extern u8 residentDialogueBlocked;

void MarkResidentIntroduced(ResidentSave*);
void MarkResidentGreeted(ResidentSave*);
s32 SelectResidentTopicLine(s32 actor, s32 topic, s32* bank, s32* message);
}

static inline u32 RandomThreshold(const u32& low, const u32& high) {
    return low + NextRandom() % (high - low + 1);
}

static inline u8 IsPending(u32 offset, u32 bit) {
    return Field<PackedArray>(gSaveGame, offset).Get(bit) ? 1 : 0;
}

static inline void ClearPending(const PriorityBit& bit) {
    const_cast<PriorityBit&>(bit).value = 0;
}

static inline u32 Affinity(s32 actor) {
    return Field<u8>(SavedResident(gSaveGame, actor), 7);
}

extern "C" s32 SelectResidentOpeningDialogue(s32 actor, s32* bank, s32* message) {
    u32 score;
    s32 result = -1;
    u32 affinity = Affinity(actor);
    score = Field<u32>(SavedResident(gSaveGame, actor), 8);
    if (affinity < RandomThreshold(1, 30)) {
        if (score < RandomThreshold(70000, 100000)) {
            result = SelectResidentTopicLine(actor, 5, bank, message);
        } else {
            result = SelectResidentTopicLine(actor, 6, bank, message);
        }
    } else if (!Field<u8>(SavedResident(gSaveGame, actor), 0xC)) {
        result = SelectResidentTopicLine(actor, 4, bank, message);
        MarkResidentIntroduced(SavedResident(gSaveGame, actor));
        MarkResidentGreeted(SavedResident(gSaveGame, actor));
    } else if (actor == 36 && IsPending(0x123B4, 0) &&
               Field<u8>(SavedResident(gSaveGame, actor), 0x12) < 10) {
        u8& count = Field<u8>(SavedResident(gSaveGame, actor), 0x12);
        if (count < 10) {
            ++count;
        }
        result = SelectResidentTopicLine(actor, 156, bank, message);
        if (result != -1) {
            ClearPending(Field<PriorityMask>(gSaveGame, 0x123B4)[0]);
            Field<PriorityMask>(gSaveGame, 0x12394)[0].Set();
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
