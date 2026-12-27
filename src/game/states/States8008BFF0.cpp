#include "game/FieldEvent.h"
#include "game/FieldTask.inl"
#include "game/states/States8008BFF0.h"

typedef States8008BFF0 Owner;

StateEntry<States8008BFF0, 5> states8008BFF0Table[] = {
    {&Owner::fn_8008B874, {&Owner::fn_8008B878, &Owner::fn_8008B880, &Owner::fn_8008B888, &Owner::BeginLivestockTransferCheck}},
    {&Owner::fn_8008B874, {&Owner::fn_8008B878, &Owner::fn_8008B880, &Owner::fn_8008B888, &Owner::HandleLivestockCheckSignal}},
    {&Owner::OpenLivestockTransferPrompt, {&Owner::fn_8008B91C, &Owner::ResolveLivestockTransferPrompt, &Owner::fn_8008B9B8, &Owner::RejectLivestockTransferEvent}},
    {&Owner::StartLivestockTransferFadeOut, {&Owner::fn_8008BA6C, &Owner::PollLivestockTransferFadeOut, &Owner::fn_8008BADC, &Owner::RejectLivestockTransferEvent}},
    {&Owner::PlayLivestockTransferSound, {&Owner::fn_8008BB28, &Owner::PollLivestockSoundDelay, &Owner::fn_8008BB98, &Owner::RejectLivestockTransferEvent}},
    {&Owner::PlayLivestockTransferSound, {&Owner::fn_8008BB28, &Owner::PollLivestockSoundDelay, &Owner::fn_8008BB98, &Owner::RejectLivestockTransferEvent}},
    {&Owner::RelocateBarnLivestock, {&Owner::fn_8008BDD4, &Owner::PollLivestockTransferFadeIn, &Owner::fn_8008BE44, &Owner::RejectLivestockTransferEvent}},
    {&Owner::fn_8008BE4C, {&Owner::fn_8008BE50, &Owner::fn_8008BE58, &Owner::FinishLivestockTransfer, &Owner::RejectLivestockTransferEvent}},
};

FieldActor80::~FieldActor80() {}

s32 States8008BFF0::FinishLivestockTransfer(StateEvent*) {
    NotifyFieldChange(this);
    state = 0;
    (this->*states8008BFF0Table[state].enter)();
    return 0;
}
