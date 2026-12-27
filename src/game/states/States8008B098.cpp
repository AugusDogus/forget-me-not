#include "game/FieldEvent.h"
#include "game/FieldTask.inl"
#include "game/states/States8008B098.h"

typedef States8008B098 Owner;

StateEntry<States8008B098, 5> states8008B098Table[] = {
    {&Owner::fn_8008ACBC, {&Owner::fn_8008ACC8, &Owner::fn_8008ACC0, &Owner::fn_8008ACD0, &Owner::HandleCalfAreaInteraction}},
    {&Owner::fn_8008ACD8, {&Owner::fn_8008ACE4, &Owner::fn_8008ACDC, &Owner::fn_8008ACEC, &Owner::AwaitCalfFeedDialogueTrigger}},
    {&Owner::OpenCalfFeedDialogue, {&Owner::AwaitCalfFeedDialogue, &Owner::fn_8008ADB4, &Owner::fn_8008AE18, &Owner::fn_8008AF38}},
    {&Owner::fn_8008AE20, {&Owner::fn_8008AE2C, &Owner::fn_8008AE24, &Owner::NotifyCalfFeedDialogueEnd, &Owner::fn_8008AF38}},
    {&Owner::QueueCalfFeed, {&Owner::fn_8008AF28, &Owner::fn_8008AF20, &Owner::fn_8008AF30, &Owner::FinishCalfFeedPlacement}},
};

template <> FieldActor<79>::~FieldActor() {}

s32 States8008B098::NotifyCalfFeedDialogueEnd(StateEvent*) {
    if (NotifyFieldChange(this) == 1) {
        state = 0;
        (this->*states8008B098Table[state].enter)();
    }
    return 0;
}
