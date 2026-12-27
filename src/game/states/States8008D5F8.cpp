#include "game/Directions.h"
#include "game/FieldEvent.h"
#include "game/FieldTask.inl"
#include "game/states/States8008D5F8.h"

Vec States8008D5F8North = axisNorth;
Vec States8008D5F8South = axisSouth;
Vec States8008D5F8West = axisWest;
Vec States8008D5F8East = axisEast;

typedef States8008D5F8 Owner;

StateEntry<States8008D5F8, 5> states8008D5F8Table[] = {
    {&Owner::fn_8008CC98, {&Owner::fn_8008CCA4, &Owner::fn_8008CC9C, &Owner::fn_8008CCAC, &Owner::HandleIdleDoorEvent}},
    {&Owner::CheckDoorAccess, {&Owner::fn_8008CCF8, &Owner::fn_8008CCF0, &Owner::fn_8008CD00, &Owner::AdvanceDoorInteraction}},
    {&Owner::ShowDoorAccessDialogue, {&Owner::fn_8008CD7C, &Owner::fn_8008CD74, &Owner::FinishDoorAccessDialogue, &Owner::IgnoreBusyDoorEvent}},
    {&Owner::fn_8008CE6C, {&Owner::fn_8008CE78, &Owner::fn_8008CE70, &Owner::fn_8008CE80, &Owner::AdvanceDoorInteraction}},
    {&Owner::BeginDoorTransition, {&Owner::RequestDoorDestination, &Owner::fn_8008CF20, &Owner::fn_8008D004, &Owner::IgnoreBusyDoorEvent}},
    {&Owner::fn_8008D00C, {&Owner::UpdateDoorSwing, &Owner::fn_8008D010, &Owner::fn_8008D204, &Owner::IgnoreBusyDoorEvent}},
};

DoorActor::~DoorActor() {}

struct MessageWindow {
    u8 field00[0x48];
    s32 state;
};

extern "C" MessageWindow* gDialogTask;
#ifdef AWL_HOST
extern "C" bool IsDialogueWindowActive();
#endif

s32 States8008D5F8::FinishDoorAccessDialogue(StateEvent*) {
#ifdef AWL_HOST
    if (IsDialogueWindowActive())
        return 0;
    FieldEvent(1, 28, id).Send();
#else
    if (gDialogTask->state != 0)
        return 0;
    NotifyFieldChange(this);
#endif
    state = 0;
    (this->*states8008D5F8Table[state].enter)();
    return 0;
}
