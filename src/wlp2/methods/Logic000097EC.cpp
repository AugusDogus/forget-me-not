#include "dolphin/types.h"

#ifdef AWL_HOST
#include "wlp2/HybridPlant.h"
typedef Hybrid::Choice RoomChoice;
#else
struct RoomChoice {
    s32 field00;
    s32 entry;
    s32 message;
    s16 field0C;
    s16 score;
};
#endif

extern "C" {
s32 SetHybridDialogueMessage(void*, RoomChoice*, s32);
s32 SetHybridDialogueEntry(void*, RoomChoice*, s32);
s32 BeginHybridCrossing(void*, RoomChoice*);
s32 BeginHybridCropInspection(void*, RoomChoice*);
#ifdef AWL_HOST
s16 GetRoomDialogueOptionAction(s32, s32);
#else
s32 GetRoomDialogueOptionAction(s32, s32);
#endif
s16 GetRoomDialogueOptionValue(s32, s32);

inline s32 AddHybridDialogueScore(void*, RoomChoice* choice, s32 amount) {
    choice->score += amount;
    return 1;
}

inline void ClearHybridDialogueSelection(RoomChoice* choice) {
    choice->entry = 0x31;
    choice->message = 0x5E;
}

#pragma push
#pragma inline_depth(3)

s32 ResolveHybridDialogueChoice(void* self, RoomChoice* choice, s32 index) {
    switch (GetRoomDialogueOptionAction(choice->message, index)) {
    case 0:
        return AddHybridDialogueScore(self, choice, GetRoomDialogueOptionValue(choice->message, index));
    case 1:
        return ResolveHybridDialogueChoice(self, choice, index);
    case 2:
        return SetHybridDialogueMessage(self, choice, GetRoomDialogueOptionValue(choice->message, index));
    case 3:
        return SetHybridDialogueEntry(self, choice, GetRoomDialogueOptionValue(choice->message, index));
    case 4:
        return BeginHybridCrossing(self, choice);
    case 5:
        return BeginHybridCropInspection(self, choice);
    default:
        ClearHybridDialogueSelection(choice);
        return 1;
    }
}

#pragma pop
}
