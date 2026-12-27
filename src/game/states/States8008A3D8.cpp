#include "game/FieldEvent.h"
#include "game/FieldTask.inl"
#include "game/states/States8008A3D8.h"

typedef States8008A3D8 Owner;

StateEntry<States8008A3D8, 5> states8008A3D8Table[] = {
    {&Owner::SyncPetFoodAvailability, {&Owner::fn_8008A014, &Owner::fn_8008A00C, &Owner::fn_8008A01C, &Owner::HandlePetFoodInteraction}},
    {&Owner::fn_8008A024, {&Owner::fn_8008A030, &Owner::fn_8008A028, &Owner::fn_8008A038, &Owner::HandlePetFoodDialogueRequest}},
    {&Owner::OpenPetFoodDialogue, {&Owner::WaitForPetFoodDialogue, &Owner::fn_8008A094, &Owner::fn_8008A0F8, &Owner::fn_8008A244}},
    {&Owner::fn_8008A100, {&Owner::fn_8008A10C, &Owner::fn_8008A104, &Owner::NotifyPetFoodInteractionComplete, &Owner::fn_8008A244}},
    {&Owner::MarkPetFoodAvailable, {&Owner::fn_8008A208, &Owner::fn_8008A200, &Owner::fn_8008A210, &Owner::FinishPetFoodChange}},
    {&Owner::ClearPetFoodAvailability, {&Owner::fn_8008A234, &Owner::fn_8008A22C, &Owner::fn_8008A23C, &Owner::FinishPetFoodChange}},
};

template <> FieldActor<78>::~FieldActor() {}

s32 States8008A3D8::NotifyPetFoodInteractionComplete(StateEvent*) {
    if (NotifyFieldChange(this) == 1) {
        state = 0;
        (this->*states8008A3D8Table[state].enter)();
    }
    return 0;
}
