#include "game/Field.h"
#include "game/PackedArray.h"
#include "game/VectorMath.h"

struct RoomActor {
    u8 fields[0xBC];
    void* model;
    u8 fieldC0[4];
    s32 id;

    enum Slot { Left, Middle, Right } slot;

    u8 fieldCC[8];
    s32 map;
    Vec position;
    u8 fieldE4[0x1C];
    Vec direction;
    u8 field10C[0xC];
    s32 heading;
    s32 targetHeading;
    u8 field120[0x48];
    bool field168;
    u8 field169[0xF];
    s32 savedHeading;
};

struct ActorStart {
    s32 map;
    s32 heading;
    Vec position;
};

struct RoomFlag : PackedValue {
    virtual ~RoomFlag() {}
};

extern "C" {
extern const ActorStart lbl_3_rodata_1AE8[3] = {
    {41, 15, {-0.9772f, 0.0f, -2.9473f}},
    {41, 0, {0.1033f, 0.0f, -2.2286f}},
    {41, 330, {1.1801f, 0.0f, -2.72f}},
};
extern u8* gSaveGame;
RoomFlag GetRoomPieceFlagProxy(void*, u32);
void SetActorPathHeading(void*, s32);
s32 CalculateActorPathHeading(void*, Vec);
s32 GetActorMotionForChapter(s32, s32);
void PlayActorMotionSequence(void*, s32);
void SetActorDisplayExpression(void*, s32);
void ShowRoomCharacterGiftReaction(RoomActor*);
void ShowRoomCharacterGreeting(RoomActor*);

void AssignRoomCharacterSlot(RoomActor* self) {
    switch (self->id) {
    case 0x20:
        self->slot = RoomActor::Middle;
        break;
    case 0x22:
        self->slot = RoomActor::Right;
        break;
    case 0x21:
        self->slot = RoomActor::Left;
        break;
    }
}

void InitializeRoomCharacterPlacement(RoomActor* self) {
    s32 index;
    switch (self->slot) {
    case RoomActor::Middle:
        index = 1;
        break;
    case RoomActor::Left:
        index = 0;
        break;
    case RoomActor::Right:
        index = 2;
        break;
    }
    const ActorStart& start = lbl_3_rodata_1AE8[index];
    self->map = start.map;
    Vec position = start.position;
    CopyVector(&self->position, &position);
    SetActorPathHeading(&self->map, start.heading);
}

void SetRoomCharacterInteractionFlag(RoomActor* self) {
    s32 flag = 0x31;
    switch (self->slot) {
    case RoomActor::Middle:
        flag = 0x24;
        break;
    case RoomActor::Left:
        flag = 0x25;
        break;
    case RoomActor::Right:
        flag = 0x26;
        break;
    }
    GetRoomPieceFlagProxy(gSaveGame + 0x12394, flag).value = 1;
}

void BeginRoomCharacterTurnToPlayer(RoomActor* self) {
    self->savedHeading = self->heading;
    Vec position = self->position;
    Vec delta = Field<Vec>(gSaveGame, 0x29C78);
    PSVECSubtract(&delta, &position, &delta);
    Vec direction = delta;
    CopyVector(&self->direction, &direction);
    self->targetHeading = CalculateActorPathHeading(&self->map, direction);
}

void ShowRoomCharacterDialogue(RoomActor* self) {
    void* model = self->model;
    PlayActorMotionSequence(model, GetActorMotionForChapter(self->id, 5));
    SetActorDisplayExpression(self->model, 0);
    if (self->field168) {
        ShowRoomCharacterGiftReaction(self);
    } else {
        ShowRoomCharacterGreeting(self);
    }
}
}

struct RoomPlacement {
    s32 map;
    Vec position;
    Vec heading;
};

struct PlacementEvent {
    u32 field00;
    s32 kind;
    const RoomPlacement* placement;
};

extern "C" {
void SetActorLocation(void*, s32, const Vec*);

s32 HandleRoomPropPlacement(u8* self, const PlacementEvent& event) {
    switch (event.kind) {
    case 0x1F: {
        const RoomPlacement* placement = event.placement;
        u8* const save = gSaveGame;
        Field<s32>(save, 0x2A324) = placement->map;
        CopyVector(&Field<Vec>(save, 0x29E34), &placement->position);
        CopyVector(&Field<Vec>(save, 0x2A140), &placement->heading);
        SetActorLocation(self + 0x30, placement->map, &placement->position);
        CopyVector(&Field<Vec>(self, 0x58), &placement->heading);
        return 0;
    }
    default:
        return 3;
    }
}
}
