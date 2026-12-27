#include "game/Field.h"
#include "game/PackedArray.h"
#include "game/VectorMath.h"
#ifdef AWL_HOST
#include "game/FieldEvent.h"
#include "game/SaveGame.h"
#include "wlp2/states/RoomStates8040E9F8.h"
#include "wlp2/states/RoomStates8040FB78.h"
typedef RoomStates8040E9F8 RoomActor;
#else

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
    bool hasGift;
    u8 field169[0xF];
    s32 savedHeading;
};
#endif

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
#ifndef AWL_HOST
extern u8* gSaveGame;
RoomFlag GetRoomPieceFlagProxy(void*, u32);
#endif
void SetActorPathHeading(void*, s32);
s32 CalculateActorPathHeading(void*, Vec);
#ifdef AWL_HOST
const MotionStep* GetActorMotionForChapter(s32, s32);
void PlayActorMotionSequence(void*, const MotionStep*);
#else
s32 GetActorMotionForChapter(s32, s32);
void PlayActorMotionSequence(void*, s32);
#endif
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
#ifdef AWL_HOST
    self->path.room = start.map;
    self->path.position = start.position;
    SetActorPathHeading(&self->path, start.heading);
#else
    self->map = start.map;
    Vec position = start.position;
    CopyVector(&self->position, &position);
    SetActorPathHeading(&self->map, start.heading);
#endif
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
#ifdef AWL_HOST
    gSaveGame->eventFlags.greetings.Set(flag);
#else
    GetRoomPieceFlagProxy(gSaveGame + 0x12394, flag).value = 1;
#endif
}

void BeginRoomCharacterTurnToPlayer(RoomActor* self) {
#ifdef AWL_HOST
    self->savedHeading = self->path.heading;
    Vec delta;
    PSVECSubtract(&gSaveGame->positions[0], &self->path.position, &delta);
    self->path.targetDirection = delta;
    self->path.targetHeading = CalculateActorPathHeading(&self->path, delta);
#else
    self->savedHeading = self->heading;
    Vec position = self->position;
    Vec delta = Field<Vec>(gSaveGame, 0x29C78);
    PSVECSubtract(&delta, &position, &delta);
    Vec direction = delta;
    CopyVector(&self->direction, &direction);
    self->targetHeading = CalculateActorPathHeading(&self->map, direction);
#endif
}

void ShowRoomCharacterDialogue(RoomActor* self) {
    void* model = self->model;
    PlayActorMotionSequence(model, GetActorMotionForChapter(self->id, 5));
    SetActorDisplayExpression(self->model, 0);
    if (self->hasGift) {
        ShowRoomCharacterGiftReaction(self);
    } else {
        ShowRoomCharacterGreeting(self);
    }
}
}

#ifndef AWL_HOST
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

#endif

extern "C" {
#ifdef AWL_HOST
s32 SetActorLocation(ItemGroup59&, s32, const Vec*);

s32 HandleRoomPropPlacement(RoomStates8040FB78* self, const FieldEvent& event) {
#else
void SetActorLocation(void*, s32, const Vec*);

s32 HandleRoomPropPlacement(u8* self, const PlacementEvent& event) {
#endif
    switch (event.kind) {
    case 0x1F: {
#ifdef AWL_HOST
        const RoomActorPlacement* placement = reinterpret_cast<const RoomActorPlacement*>(event.data);
        gSaveGame->rooms[37] = placement->map;
        gSaveGame->positions[37] = placement->position;
        gSaveGame->directions[37] = placement->heading;
        SetActorLocation(*self, placement->map, &placement->position);
        self->direction = placement->heading;
#else
        const RoomPlacement* placement = event.placement;
        u8* const save = gSaveGame;
        Field<s32>(save, 0x2A324) = placement->map;
        CopyVector(&Field<Vec>(save, 0x29E34), &placement->position);
        CopyVector(&Field<Vec>(save, 0x2A140), &placement->heading);
        SetActorLocation(self + 0x30, placement->map, &placement->position);
        CopyVector(&Field<Vec>(self, 0x58), &placement->heading);
#endif
        return 0;
    }
    default:
        return 3;
    }
}
}
