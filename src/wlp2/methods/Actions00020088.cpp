#include "game/FieldEvent.h"
#include "game/State.h"

struct RoomCharacter {
    u8 fields[0x168];
    bool hasGift;
    s32 item;
    s32 speaker;
    s32 sender;
};

struct RoomModel;

struct RoomProp {
    u8 fields[0xBC];
    RoomModel* model;
};

struct DialogTask;

extern "C" {
s32 AdvanceRoomCharacterState(RoomCharacter*);
void SetTimedRoomCharacterState(RoomCharacter*, s32);
void SetRoomCharacterInteractionFlag(RoomCharacter*);
void DrawActorDisplay(RoomModel*);
void PlayActorStateMotion(RoomModel*, s32, s32, s32, s32);
bool TryOpenDialogueWindow(DialogTask*, s32, s32, u32, s32, s32, u8, void (*)(u32));
extern DialogTask* gDialogTask;
extern void* gSaveGame;

s32 HandleRoomCharacterInteraction(RoomCharacter* self, FieldEvent* event) {
    if (event->kind != 6) {
        return 3;
    }
    self->item = Field<s32>(gSaveGame, 0x11CC4);
    self->hasGift = self->item != 0;
    Field<u8>(gSaveGame, 0x11CFD) = 0;
    SetRoomCharacterInteractionFlag(self);
    self->sender = event->sender;
    self->speaker = event->target;
    SetTimedRoomCharacterState(self, 1);
    return 0;
}

s32 FinishRoomCharacterInteractionWait(RoomCharacter* self, const StateEvent* event) {
    if (event->kind != 0x1C) {
        return 3;
    }
    AdvanceRoomCharacterState(self);
    return 0;
}

s32 DrawRoomProp(RoomProp* self) {
    DrawActorDisplay(self->model);
    return 0;
}

void PlayRoomPropIdleMotion(RoomProp* self) {
    PlayActorStateMotion(self->model, 0x25, 0, 0, 0);
}

bool OpenRoomPropDialogue() {
    return TryOpenDialogueWindow(gDialogTask, 1, 0x33, 0x1F7, -1, 0x70, 0, NULL);
}
}
