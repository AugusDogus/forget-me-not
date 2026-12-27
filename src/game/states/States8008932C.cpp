#include "game/FieldEvent.h"
#include "game/FieldTask.inl"
#include "game/states/States8008932C.h"

typedef States8008932C Owner;

StateEntry<States8008932C, 5> states8008932CTable[] = {
    {&Owner::fn_80089460, {&Owner::fn_8008946C, &Owner::fn_80089464, &Owner::fn_80089474, &Owner::HandleWaterSourceInteraction}},
    {&Owner::fn_8008947C, {&Owner::fn_80089488, &Owner::fn_80089480, &Owner::fn_80089490, &Owner::HandleWaterSourceCheckSignal}},
    {&Owner::OpenWaterSourceDialogue, {&Owner::PollWaterSourceDialogue, &Owner::fn_800894D8, &Owner::fn_8008953C, &Owner::RejectWaterSourceEvent}},
    {&Owner::fn_80089544, {&Owner::fn_80089550, &Owner::fn_80089548, &Owner::FinishWaterSourceCheck, &Owner::RejectWaterSourceEvent}},
    {&Owner::fn_80089630, {&Owner::fn_8008963C, &Owner::fn_80089634, &Owner::fn_80089644, &Owner::FinishWateringCanRefill}},
};

template <> FieldActor<77>::~FieldActor() {}

s32 States8008932C::FinishWaterSourceCheck(StateEvent*) {
    if (NotifyFieldChange(this) == 1) {
        state = 0;
        (this->*states8008932CTable[state].enter)();
    }
    return 0;
}

template <> void FieldActor<77>::GetTarget(TargetId* target) {
    target->kind = 28;
    target->index = -1;
}
