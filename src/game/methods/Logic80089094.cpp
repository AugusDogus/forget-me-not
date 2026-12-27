#include "game/Directions.h"
#include "game/Field.h"
#include "game/MapWorld.h"
#include "game/State.h"
#include "game/FieldActor.h"
#include "game/Item.h"
#include "game/ScreenEffect.h"
#include "game/states/States8008932C.h"
#include "game/states/States8008A3D8.h"
#include "game/states/States8008B098.h"
#include "game/states/States8008BFF0.h"

extern "C" f64 cos(f64);

extern "C" {
extern void* gSceneController;
s32 EnterFieldActor77State(FieldActor<77>*, s32);
s32 EnterFieldActor78State(FieldActor<78>*, s32);
s32 EnterFieldActor79State(FieldActor<79>*, s32);
s32 EnterFieldActor80State(FieldActor80*, s32);
}

template <> FieldActor<77>::FieldActor() : InteractableActor(77) {
    Vec point;
    Vec location = {189.157806f, 0.0f, 118.085098f};
    point = location;
    point.y = gMapWorld->GroundHeight(&point);
    SetLocation(1, &point);
    direction = unitZ;
    cosine = cos(3.1415927f);
    EnterFieldActor77State(this, 0);
}

template <> FieldActor<78>::FieldActor() : InteractableActor(78) {
    Vec point = {165.084869f, 12.4880066f, 118.220589f};
    point.y = gMapWorld->GroundHeight(&point);
    SetLocation(1, &point);
    direction = axisWest;
    rangeSquared = 3.079828f;
    cosine = cos(1.555845f);
    EnterFieldActor78State(this, 0);
}

template <> FieldActor<79>::FieldActor() : InteractableActor(79) {
    Vec point = {180.177795f, 0.0f, 147.692795f};
    point.y = gMapWorld->GroundHeight(&point);
    SetLocation(1, &point);
    direction = unitZ;
    cosine = cos(3.1415927f);
    EnterFieldActor79State(this, 0);
}

FieldActor80::FieldActor80(Vec point, const Vec& heading, f32 radius, f32 angle)
    : InteractableActor(80) {
    Vec location = point;
    location.y = gMapWorld->GroundHeight(&location);
    SetLocation(Field<s32>(gSceneController, 0x68), &location);
    direction = heading;
    if (0.0f != radius) {
        rangeSquared = radius * radius;
    }
    if (0.0f != angle) {
        cosine = cos(angle);
    }
    EnterFieldActor80State(this, 0);
}

namespace {
struct Save {
    u8 field00[0x27E4C];
    s16 itemValues[10];
    u8 animals[0x1B49];
    u8 flag299A9;
    u8 field299AA[5];
    u8 flag299AF;
    u8 flag299B0;
};
} // namespace

extern "C" {
extern Save* gSaveGame;
extern void* gDialogTask;
extern void* gResidentManager;
s32 GetBaseToolId(s32);
void SetActorLocation(void*, s32, Vec*);
const s32* FindAnimalRecord(void*, s32);
u8 IsCalfKind(s32);
void SetDialogueArgument(void*, s32, s32);
s32 TryOpenDialogueWindow(void*, s32, s32, s32, s32, s32, s32, s32);
void* FindSelectedResidentModel(void*, s32, s32);
s32 GetActorMotionForChapter(s32, s32);
void PlayActorMotionSequence(void*, s32);

s32 HandleWaterSourceInteraction(States8008932C* self, StateEvent* event) {
    switch (event->kind) {
    case 1: {
        s32 id = Field<s32>(event, 0xC);
        const ItemInfo* item = &itemTable[id];
        u16 value = Field<u16>(item, 0x16);
        s32 slot = GetBaseToolId(id) - 1260;
        gSaveGame->itemValues[slot] = value;
        self->state = 4;
        (self->*states8008932CTable[self->state].enter)();
        return 0;
    }
    case 10:
        self->state = 1;
        (self->*states8008932CTable[self->state].enter)();
        return 0;
    default:
        return 3;
    }
}

s32 TickPetFoodActor(States8008A3D8* self, StateEvent* event) {
    SetActorLocation(self->data + 0x30, gSaveGame->flag299A9 ? 1 : 0, &Field<Vec>(self, 0x4C));
    return (self->*states8008A3D8Table[self->state].handlers[0])(event);
}

s32 TickCalfFeedActor(States8008B098* self, StateEvent* event) {
    SetActorLocation(self->data + 0x30, gSaveGame->flag299AF ? 1 : 0, &Field<Vec>(self, 0x4C));
    return (self->*states8008B098Table[self->state].handlers[0])(event);
}

s32 OpenCalfFeedDialogue(States8008B098*) {
    Save* save = gSaveGame;
    void* dialogue = gDialogTask;
    void* animals = save->animals;
    s32 message = save->flag299B0 == 0 ? 215 : 214;
    for (s32 id = 49; id < 57; ++id) {
        const s32* animal = FindAnimalRecord(animals, id);
        if (animal && IsCalfKind(*animal)) {
            SetDialogueArgument(dialogue, 0, id - 49);
            break;
        }
    }
    return TryOpenDialogueWindow(dialogue, 1, 51, message, -1, 112, 0, 0);
}

static inline void SetMotion(void* model) {
    PlayActorMotionSequence(model, GetActorMotionForChapter(0, 124));
}

void StartLivestockTransferFadeOut(States8008BFF0*) {
    GXColor black = {0, 0, 0, 255};
    gScreenEffects->fade.Start(black, 0.5f, true, false);
    u8 busy;
    if (Field<s32>(gSaveGame, 0x11CC4) != 0) {
        busy = 1;
    } else if (Field<s32>(gSaveGame, 0x11CC8) != 0) {
        busy = 1;
    } else {
        busy = 0;
    }
    if (!busy) {
        SetMotion(FindSelectedResidentModel(gResidentManager, 0, 0));
    }
}
}
