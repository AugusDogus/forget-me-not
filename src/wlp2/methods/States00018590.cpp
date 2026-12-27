#include "game/Field.h"
#include "game/State.h"
#include "wlp2/states/RoomObjectFacility.h"
#include "wlp2/states/RoomStates8040E9F8.h"

extern "C" {
extern void* gDialogTask;

s32 StartRoomFacilityQuarterTurn(RoomObjectFacility* self, StateEvent* event) {
    if (event->kind != 0x1C) {
        return 3;
    }
    Field<s32>(self, 0x108) = Field<s32>(event, 8);
    ++self->state;
    (self->*roomObjectFacilityTable[self->state].enter)();
    return 0;
}

s32 AdvanceRoomFacilityOnCompletion(RoomObjectFacility* self, StateEvent* event) {
    if (event->kind != 0x1C) {
        return 3;
    }
    ++self->state;
    (self->*roomObjectFacilityTable[self->state].enter)();
    return 0;
}

s32 AdvanceRoomFacilityAfterItemAction(RoomObjectFacility* self, StateEvent* event) {
    if (event->kind != 0x1C) {
        return 3;
    }
    ++self->state;
    (self->*roomObjectFacilityTable[self->state].enter)();
    return 1;
}

s32 PollRoomFacilityTreeDialogue(RoomObjectFacility* self) {
    if (Field<s32>(gDialogTask, 0x48) != 0) {
        return 0;
    }
    self->state = 8;
    (self->*roomObjectFacilityTable[self->state].enter)();
    return 0;
}

s32 TickRoomCharacter(RoomStates8040E9F8* self, StateEvent* event) {
    return (self->*roomStates8040E9F8Table[self->state].handlers[1])(event);
}

s32 EndRoomCharacterUpdate(RoomStates8040E9F8* self, StateEvent* event) {
    return (self->*roomStates8040E9F8Table[self->state].handlers[2])(event);
}

s32 AdvanceRoomCharacterState(RoomStates8040E9F8* self) {
    ++self->state;
    return (self->*roomStates8040E9F8Table[self->state].enter)();
}
}
