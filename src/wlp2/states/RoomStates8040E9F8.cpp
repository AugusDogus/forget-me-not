#include "wlp2/states/RoomStates8040E9F8.h"

typedef RoomStates8040E9F8 Owner;

StateEntry<RoomStates8040E9F8, 5> roomStates8040E9F8Table[] = {
    {&Owner::BeginRoomCharacterDefaultIdle, {&Owner::fn_3_1F9F8, &Owner::CheckRoomCharacterDefaultIdleDeadline, &Owner::fn_3_1FA4C, &Owner::HandleRoomCharacterInteraction}},
    {&Owner::BeginRoomCharacterInteractionWait, {&Owner::fn_3_1FAAC, &Owner::fn_3_1FAB4, &Owner::fn_3_1FABC, &Owner::FinishRoomCharacterInteractionWait}},
    {&Owner::BeginRoomCharacterTurnToPlayer, {&Owner::TurnRoomCharacterTowardPlayer, &Owner::StartRoomDialogueWhenFacingPlayer, &Owner::fn_3_1FBF4, &Owner::IgnoreRoomCharacterInteraction}},
    {&Owner::ShowRoomCharacterDialogue, {&Owner::fn_3_1FC74, &Owner::fn_3_1FC7C, &Owner::FinishRoomCharacterDialogue, &Owner::IgnoreRoomCharacterInteraction}},
    {&Owner::BeginRoomCharacterReturnTurn, {&Owner::TurnRoomCharacterToSavedHeading, &Owner::FinishRoomCharacterReturnTurn, &Owner::fn_3_1FDA8, &Owner::IgnoreRoomCharacterInteraction}},
    {&Owner::BeginRoomCharacterIdleMotion8, {&Owner::fn_3_1FE08, &Owner::CheckRoomCharacterIdleMotion8Deadline, &Owner::fn_3_1FE5C, &Owner::HandleRoomCharacterInteraction}},
    {&Owner::BeginRoomCharacterIdleMotion12, {&Owner::fn_3_1FEBC, &Owner::CheckRoomCharacterIdleMotion12Deadline, &Owner::fn_3_1FF10, &Owner::HandleRoomCharacterInteraction}},
    {&Owner::BeginRoomCharacterIdleMotion15, {&Owner::fn_3_1FF70, &Owner::CheckRoomCharacterIdleMotion15Deadline, &Owner::fn_3_1FFC4, &Owner::HandleRoomCharacterInteraction}},
    {&Owner::BeginRoomCharacterIdleMotion7, {&Owner::fn_3_20024, &Owner::CheckRoomCharacterIdleMotion7Deadline, &Owner::fn_3_20078, &Owner::IgnoreRoomCharacterInteraction}},
};
