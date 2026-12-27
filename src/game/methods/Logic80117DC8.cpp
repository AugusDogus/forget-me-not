#include "game/Dialogue.h"
#include "game/DialogueTables.h"
#include "game/Field.h"
#include "game/RoomActors.h"
#include "game/Task.h"

extern "C" {
extern DialogueTopic residentDialogueTopics[];
extern void* gSaveGame;
u8 HasResidentSeenGreeting(ResidentSave*, s32 index);
u32 ResidentProfileValue(const ResidentSave*, s32 index);
void IncrementResidentTalkCount(ResidentSave*);
void MarkResidentGreetingLineSeen(ResidentSave*, s32 index);
s32 SelectResidentTopicLine(s32 actor, s32 topic, s32* bank, s32* message);
void SetResidentDialogueArguments(s32 actor, s32 topic);
}

static inline void SelectGreetingLine(s32 actor, s32 topic, s32* bank, s32* message, s32 index,
                                      s32& result) {
    result = topic * 6 + index;
    *bank = residentDialogueTopics[topic].initial[index].line[0].bank;
    if (residentDialogueTopics[topic].initial[index].line[0].id == 0xFFFF) {
        *message = -1;
    } else {
        *message = residentDialogueTopics[topic].initial[index].line[0].id;
        MarkResidentGreetingLineSeen(SavedResident(gSaveGame, actor), index);
    }
}

extern "C" s32 SelectResidentGreeting(s32 actor, s32 topic, s32* bank, s32* message) {
    s32 result = -1;
    if (!HasResidentSeenGreeting(SavedResident(gSaveGame, actor), 0)) {
        SelectGreetingLine(actor, topic, bank, message, 0, result);
    } else if (!HasResidentSeenGreeting(SavedResident(gSaveGame, actor), 1)) {
        if (ResidentProfileValue(SavedResident(gSaveGame, actor), 0) >= 70) {
            SelectGreetingLine(actor, topic, bank, message, 1, result);
        } else {
            *message = -1;
        }
    } else if (!HasResidentSeenGreeting(SavedResident(gSaveGame, actor), 2)) {
        if (ResidentProfileValue(SavedResident(gSaveGame, actor), 0) >= 80) {
            SelectGreetingLine(actor, topic, bank, message, 2, result);
        } else {
            *message = -1;
        }
    } else {
        *message = -1;
    }

    if (*bank >= 70 || *message == -1) {
        *bank = 42;
        result = -1;
        *message = 0;
    }
    if (result != -1) {
        IncrementResidentTalkCount(SavedResident(gSaveGame, actor));
        SetResidentDialogueArguments(actor, topic);
    } else {
        *bank = 42;
        *message = 0;
    }
    return result;
}

static inline u8 EventFlag(u32 bit) {
    return Field<PackedArray>(gSaveGame, 0x1213C).Get(bit) ? 1 : 0;
}

static inline void ClearPending(const PriorityBit& bit) {
    const_cast<PriorityBit&>(bit).value = 0;
}

extern "C" s32 SelectResidentEventDialogue(s32 actor, s32* bank, s32* message) {
    s32 i;
    s32 result = -1;
    for (i = 0; i < 41; ++i) {
        if (eventDialogue[i].flag >= 323) {
            break;
        }
        if (EventFlag(eventDialogue[i].flag) && actor == eventDialogue[i].actor) {
            result = SelectResidentTopicLine(actor, eventDialogue[i].topic, bank, message);
            break;
        }
    }

    if (*bank >= 70 || *message == -1) {
        *bank = 42;
        result = -1;
        *message = 0;
    }
    if (result != -1) {
        IncrementResidentTalkCount(SavedResident(gSaveGame, actor));
        SetResidentDialogueArguments(actor, eventDialogue[i].topic);
        s32 flag = Field<s32>(&eventDialogue[i], 0);
        switch (flag) {
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
            ClearPending(Field<PriorityMask>(gSaveGame, 0x1213C)[flag]);
            break;
        default:
            if (flag >= 255 && flag <= 286) {
                ClearPending(Field<PriorityMask>(gSaveGame, 0x1213C)[eventDialogue[i].flag]);
            }
            break;
        }
    } else {
        *bank = 42;
        *message = 0;
    }
    return result;
}
