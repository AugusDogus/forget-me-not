#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/RoomDialogue.h"
#include "wlp2/states/RoomStates803F907C.h"

struct Text;
struct DialogWindow;
struct EventManager;

namespace Hybrid {
#ifdef AWL_HOST
typedef RoomStates803F907C PlantEvents;
#else
struct Message;

struct Choice {
    s32 phase;
    s32 entry;
    s32 message;
    s16 count;
    s16 score;
    s16 total;
    bool seen;
    bool ended;
};

struct PlantEvents : RoomStates803F907C {
    s32 step;
    s32 fieldE4;
    u8 motion[0x28];
    u8 turn[0x14];
    Choice choice;
    u8 result[0x20];
    s16 parentCount;
};
#endif

extern "C" {
void PrepareHybridClosingMessage(PlantEvents*, Choice*);
s32 ShowHybridDialogueMessage(PlantEvents*, Choice*);
s32 ValidateAndCrossHybridItems(s32* result, s32 first, s32 second, s32 points);
const u8* GetMessageText(Text*, u8 group, u32 number);
Message* AssignTextBufferMessage(Message*, const u8*);
bool TryStartEventById(EventManager*, s32, s32, s32);
const RoomDialogue::Variant* ChooseRoomDialogueVariant(s32 entry);
extern EventManager* gEventManager;
extern DialogWindow* gDialogTask;
extern Text* gMessageBank;
extern GameClock* gClockAlias;

#ifdef AWL_HOST
bool IsDialogueWindowActive();
u8 IsHybridMessageWindowIdle() { return !IsDialogueWindowActive(); }
#else
u8 IsHybridMessageWindowIdle() {
    return Field<s32>(gDialogTask, 0x48) == 0;
}
#endif

void PrepareHybridInspectionRejection(PlantEvents*, Message* text) {
    Text* messages = gMessageBank;
    const RoomDialogue::Variant* line = ChooseRoomDialogueVariant(0x1B);
    AssignTextBufferMessage(text, GetMessageText(messages, line->group, line->number));
}

void ShowHybridClosingMessage(PlantEvents* plant) {
    gClockAlias->running = false;
    PrepareHybridClosingMessage(plant, &plant->choice);
    ShowHybridDialogueMessage(plant, &plant->choice);
}

bool StartFirstHybridParentEvent(PlantEvents* plant) {
    gClockAlias->running = false;
#ifdef AWL_HOST
    ++plant->result.parentCount;
#else
    ++plant->parentCount;
#endif
    return TryStartEventById(gEventManager, 0x18D, 0, 0);
}

bool StartHybridParentReturn(PlantEvents* plant) {
    gClockAlias->running = false;
    plant->step = 0;
    return TryStartEventById(gEventManager, 0x190, plant->step, 0);
}

bool StartHybridInspectionItemEvent() {
    gClockAlias->running = false;
    return TryStartEventById(gEventManager, 0x18D, 0, 0);
}

bool StartHybridCropAppraisalEvent() {
    gClockAlias->running = false;
    return TryStartEventById(gEventManager, 0x18E, 0, 0);
}

s32 CrossHybridItems(s32* result, s32 first, s32 second, s32 points) {
    return ValidateAndCrossHybridItems(result, first, second, points);
}
}
} // namespace Hybrid
