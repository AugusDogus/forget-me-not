#include "game/DialogueTables.h"
#include "game/Field.h"
#include "game/PackedArray.h"
#include "game/RoomActors.h"
#ifdef AWL_HOST
#include "game/SaveGame.h"
#endif

extern "C" {
#ifndef AWL_HOST
extern void* gSaveGame;
void IncrementResidentTalkCount(ResidentSave* resident);
#endif
s32 SelectChildMessage(s32 topic, s32* bank, s32* message);
void OnChildDialogueTopicSelected(s32 topic);
}

static inline u8 EventFlag(u32 flag) {
#ifdef AWL_HOST
    return gSaveGame->eventFlags.active.Test(flag);
#else
    return Field<PackedArray>(gSaveGame, 0x1213C).Get(flag) ? 1 : 0;
#endif
}

#ifdef __MWERKS__
#pragma push
#pragma opt_propagation off
#endif

extern "C" s32 SelectChildEventDialogue(s32* bank, s32* message) {
    s32 result = -1;
    s32 topic;
    for (s32 i = 0; i < 2; ++i) {
        if (EventFlag(childEvents[i].flag)) {
            result = SelectChildMessage(childEvents[i].group, bank, message);
            topic = childEvents[i].group;
            break;
        }
    }
    if (*bank >= 70 || *message == -1) {
        *bank = 42;
        result = -1;
        *message = 0;
    }
    if (result != -1) {
        void* save = gSaveGame;
        IncrementResidentTalkCount(SavedResident(save, 1));
        OnChildDialogueTopicSelected(topic);
    } else {
        *bank = 42;
        *message = 0;
    }
    return result;
}

#ifdef __MWERKS__
#pragma pop
#endif
