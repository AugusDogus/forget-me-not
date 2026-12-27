#include "game/FieldActor.h"
#include "game/ResidentSlot.h"

#ifdef AWL_HOST
#include "game/ResidentSlots.h"
typedef SmallResidentSlot AnimalModelSlot;
typedef LargeResidentSlot CatModelSlot;
typedef RingBuffer CharacterPool;
typedef ResidentSlots ResidentManager;
#else
struct AnimalModelSlot : ResidentSlot {
    u8 expression[0x18];
    void* storage;
};

struct CatModelSlot : ResidentSlot {
    u8 expression[0x2C];
    void* storage;
};

struct CharacterPool {
    u8** slots;
    u32 capacity;
    u32 stride;
    u8* storage;
    u8 fields[0x14];
};

struct ResidentManager {
    u8 fields[0x4C];
    ResidentSlot residents[39];
    ResidentSlot variants[2];
    AnimalModelSlot animals[27];
    AnimalModelSlot fallback;
    CatModelSlot primary;
    CatModelSlot* extras[2];
    u8* catStorage;
    u8* extraStorage[2];
    u8* dogStorage;
    CharacterPool pools[2];
    bool allocated;
};
#endif

struct EventModel;

struct EventActor : PositionedActor, Task, ListNode<EventActor> {
    s32 id;
    EventModel* model;
};

extern "C" {
s32 SetActorPosition(ItemGroup59&, const Vec*);
void ReleaseCharacterModel(ResidentResources*);
void SetActorDisplayExpression(EventModel*, s32);
void SetActorDisplayEyes(EventModel*, u32);
void SetActorDisplayMouth(EventModel*, u32);
void UpdateCatModelSlots(CatModelSlot*, s32);
void UpdateAnimalModelSlots(AnimalModelSlot*, s32);
void UpdateResidentModelSlots(ResidentSlot*, s32);
void ClearEventActorPath(EventActor*);
s32 EnterEventActorState(EventActor*, s32);
void ReleaseRingBufferStorage(CharacterPool*);
bool FreeRingBufferSlot(CharacterPool*, u8*);
void ReleaseMotionModels(ResidentPlayback*);
void UpdateMotionSequence(ResidentPlayback*);
}

void StoredResidentSlot::Release() {
    if (active) {
        ReleaseCharacterModel(&resources);
        active = false;
        id = -1;
        variant = -1;
        ReleaseMotionModels(&playback);
    }
}

void StoredResidentSlot::Advance() {
    UpdateMotionSequence(&playback);
}

extern "C" {
CatModelSlot* GetCatModelSlot(ResidentManager* self, s32 actor) {
    switch (actor) {
    default:
        return &self->primary;
    case 41:
        return self->extras[0];
    case 42:
        return self->extras[1];
    }
}

void FreeAnimalModelStorage(ResidentManager* self) {
    if (self->allocated) {
        self->allocated = false;
        ReleaseRingBufferStorage(&self->pools[0]);
        ReleaseRingBufferStorage(&self->pools[1]);
        delete[] self->catStorage;
        delete[] self->dogStorage;
    }
}

void ReleaseLivestockModelStorage(ResidentManager* self, u8* storage) {
    FreeRingBufferSlot(&self->pools[0], storage);
}

void ReleaseBirdModelStorage(ResidentManager* self, u8* storage) {
    FreeRingBufferSlot(&self->pools[1], storage);
}

s32 BeginResidentModelUpdate(ResidentManager* self) {
    UpdateResidentModelSlots(self->residents, 39);
    UpdateResidentModelSlots(self->variants, 2);
    UpdateAnimalModelSlots(self->animals, 27);
    UpdateAnimalModelSlots(&self->fallback, 1);
    UpdateCatModelSlots(&self->primary, 1);
    if (self->extras[0] != NULL) {
        UpdateCatModelSlots(self->extras[0], 1);
    }
    if (self->extras[1] != NULL) {
        UpdateCatModelSlots(self->extras[1], 1);
    }
    return 0;
}

void DisableEventActor(EventActor* self) {
    EnterEventActorState(self, 0);
}

void ResetEventActorMovement(EventActor* self) {
    ClearEventActorPath(self);
    EnterEventActorState(self, 1);
}

void SetEventActorPosition(EventActor* self, const Vec& position) {
    SetActorPosition(*self, &position);
}

void SetEventActorDirection(EventActor* self, Vec& direction) {
    self->direction = direction;
}

void PlaceEventActor(EventActor* self, const Vec& position) {
    EnterEventActorState(self, 1);
    SetActorPosition(*self, &position);
}

void SetEventActorExpression(EventActor* self, s32 expression) {
    SetActorDisplayExpression(self->model, expression);
}

void SetEventActorEyes(EventActor* self, u32 eyes) {
    SetActorDisplayEyes(self->model, eyes);
}

void SetEventActorMouth(EventActor* self, u32 mouth) {
    SetActorDisplayMouth(self->model, mouth);
}
}
