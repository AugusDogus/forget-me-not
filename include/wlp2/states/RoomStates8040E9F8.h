#ifndef WLP2_STATES_ROOMSTATES8040E9F8_H
#define WLP2_STATES_ROOMSTATES8040E9F8_H

#include "game/State.h"

#ifdef AWL_HOST
#include "game/GameTime.h"
#include "game/MotionPose.h"
#include "game/ResidentSlot.h"
#include "wlp2/RoomCollision.h"

struct RoomStates8040E9F8 : PositionedActor, Task {
    enum Slot { Left, Middle, Right };
    enum Speaker { First = 0x21, Second, Third };

    RoomStates8040E9F8(s32 actor, s32 objectId)
        : PositionedActor(objectId, 1, 0), model(NULL), id(actor), slot(Left), state(0), previous(0),
          hasGift(false), item(0), speaker(objectId), sender(-1), savedHeading(0) {}

    ResidentSlot* model;
    s32 id; // Model and save index. ActorId::id is the interaction target.
    Slot slot;
    s32 state, previous;
    MotionPose path;
    RoomCollision collision;
    GameTime deadline;
    bool hasGift;
    s32 item, speaker, sender, savedHeading;
#else
struct RoomStates8040E9F8 : StateObject<0xCC> {
#endif
    s32 BeginRoomCharacterDefaultIdle();
    s32 fn_3_1F9F8(StateEvent*);
    s32 CheckRoomCharacterDefaultIdleDeadline(StateEvent*);
    s32 fn_3_1FA4C(StateEvent*);
    s32 HandleRoomCharacterInteraction(StateEvent*);
    s32 BeginRoomCharacterInteractionWait();
    s32 fn_3_1FAAC(StateEvent*);
    s32 fn_3_1FAB4(StateEvent*);
    s32 fn_3_1FABC(StateEvent*);
    s32 FinishRoomCharacterInteractionWait(StateEvent*);
    s32 BeginRoomCharacterTurnToPlayer();
    s32 TurnRoomCharacterTowardPlayer(StateEvent*);
    s32 StartRoomDialogueWhenFacingPlayer(StateEvent*);
    s32 fn_3_1FBF4(StateEvent*);
    s32 IgnoreRoomCharacterInteraction(StateEvent*);
    s32 ShowRoomCharacterDialogue();
    s32 fn_3_1FC74(StateEvent*);
    s32 fn_3_1FC7C(StateEvent*);
    s32 FinishRoomCharacterDialogue(StateEvent*);
    s32 BeginRoomCharacterReturnTurn();
    s32 TurnRoomCharacterToSavedHeading(StateEvent*);
    s32 FinishRoomCharacterReturnTurn(StateEvent*);
    s32 fn_3_1FDA8(StateEvent*);
    s32 BeginRoomCharacterIdleMotion8();
    s32 fn_3_1FE08(StateEvent*);
    s32 CheckRoomCharacterIdleMotion8Deadline(StateEvent*);
    s32 fn_3_1FE5C(StateEvent*);
    s32 BeginRoomCharacterIdleMotion12();
    s32 fn_3_1FEBC(StateEvent*);
    s32 CheckRoomCharacterIdleMotion12Deadline(StateEvent*);
    s32 fn_3_1FF10(StateEvent*);
    s32 BeginRoomCharacterIdleMotion15();
    s32 fn_3_1FF70(StateEvent*);
    s32 CheckRoomCharacterIdleMotion15Deadline(StateEvent*);
    s32 fn_3_1FFC4(StateEvent*);
    s32 BeginRoomCharacterIdleMotion7();
    s32 fn_3_20024(StateEvent*);
    s32 CheckRoomCharacterIdleMotion7Deadline(StateEvent*);
    s32 fn_3_20078(StateEvent*);
};

extern StateEntry<RoomStates8040E9F8, 5> roomStates8040E9F8Table[];

#endif
