#include "wlp2/states/RoomStates8040FB78.h"

typedef RoomStates8040FB78 Owner;

StateEntry<RoomStates8040FB78, 5> roomStates8040FB78Table[] = {
    {&Owner::PlayRoomPropIdleMotion, {&Owner::fn_3_2101C, &Owner::fn_3_21024, &Owner::fn_3_2102C, &Owner::HandleRoomPropInteractionRequest}},
    {&Owner::fn_3_21034, {&Owner::fn_3_21038, &Owner::fn_3_21040, &Owner::fn_3_21048, &Owner::HandleRoomPropDialogueTrigger}},
    {&Owner::OpenRoomPropDialogue, {&Owner::fn_3_21098, &Owner::PollRoomPropDialogue, &Owner::fn_3_21108, &Owner::IgnoreRoomPropInteraction}},
    {&Owner::fn_3_21110, {&Owner::fn_3_21114, &Owner::fn_3_2111C, &Owner::FinishRoomPropInteraction, &Owner::IgnoreRoomPropInteraction}},
};
