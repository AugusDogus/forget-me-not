#ifndef WLP2_STATES_ROOMSTATES8040FB78_H
#define WLP2_STATES_ROOMSTATES8040FB78_H

#include "game/State.h"

#ifdef AWL_HOST
#include "game/ResidentSlot.h"
#include "wlp2/RoomCollision.h"

struct RoomStates8040FB78 : PositionedActor, Task {
    RoomStates8040FB78() : PositionedActor(0x26, 0, 0), model(NULL), state(0) {}

    ResidentSlot* model;
    s32 state;
    RoomCollision collision;
#else
struct RoomStates8040FB78 : StateObject<0xC0> {
#endif
    s32 PlayRoomPropIdleMotion();
    s32 fn_3_2101C(StateEvent*);
    s32 fn_3_21024(StateEvent*);
    s32 fn_3_2102C(StateEvent*);
    s32 HandleRoomPropInteractionRequest(StateEvent*);
    s32 fn_3_21034();
    s32 fn_3_21038(StateEvent*);
    s32 fn_3_21040(StateEvent*);
    s32 fn_3_21048(StateEvent*);
    s32 HandleRoomPropDialogueTrigger(StateEvent*);
    s32 OpenRoomPropDialogue();
    s32 fn_3_21098(StateEvent*);
    s32 PollRoomPropDialogue(StateEvent*);
    s32 fn_3_21108(StateEvent*);
    s32 IgnoreRoomPropInteraction(StateEvent*);
    s32 fn_3_21110();
    s32 fn_3_21114(StateEvent*);
    s32 fn_3_2111C(StateEvent*);
    s32 FinishRoomPropInteraction(StateEvent*);
};

extern StateEntry<RoomStates8040FB78, 5> roomStates8040FB78Table[];

#endif
