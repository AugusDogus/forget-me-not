#include "game/AnimalRecord.h"
#include "game/BirdRecord.h"

static const Vec birdBoundsMin = {-1.0f, 0.0f, -1.0f};
static const Vec birdBoundsMax = {1.0f, 2.0f, 1.0f};

extern "C" {
extern u8 birdActorPool[];
void FreeRingBufferSlot(void*, void*);
f32 GetPoultryModelScale(s32);
void PlayBirdActionMotionAtSpeed(AnimalModel*, s32, s32, bool, u8, f32);
}

inline BirdMotion::BirdMotion()
    : position(origin), velocity(origin), offset(origin), speed(0.2f), active(true), field2C(0),
      field30(0) {}

extern "C" f64 cos(f64);

#ifndef AWL_HOST
inline AnimalEventListener::~AnimalEventListener() {}

inline AnimalIdentity::~AnimalIdentity() {}
#endif

inline AnimalActor::AnimalActor(s32 id)
    : AnimalLocation(id, 9, 0), removed(false), hidden(false), disabled(false) {
    cosine = cos(3.1415927f);
    rangeSquared = 4.0f;
}

inline TaskLinks::~TaskLinks() {}

inline void SmallAnimal::operator delete(void* memory) {
    FreeRingBufferSlot(birdActorPool, memory);
}

SmallAnimal::SmallAnimal(BirdData* animal)
    : AnimalActor(AllocateAnimalActorId(gAnimalActors, animal->id)), data(animal), state(6), model(NULL) {
    s32 index = data->Id();
    AnimalSave* save = gSaveGame;
#ifdef AWL_HOST
    ItemGroup59::SetLocation(save->rooms[index], &save->positions[index]);
    direction = save->directions[index];
#else
    AnimalLink<2>::Move(save->rooms[index], &save->positions[index]);
    direction = *save->Direction(index);
#endif
    model = GetAnimalModelSlot(gResidentManager, index);
    LoadBirdModelSlot(model, data->variant);
    collision.ConfigureSmall(data->variant);
    collision.pose = this;
    collision.Attach();
    SetAnimalMovementObject(&data->movement, &collision);
    u8 ready = !IsGameTimeUnset(&data->incubationTimer);
    if (ready) {
        SetBirdState(this, 5);
    } else {
        SetBirdState(this, 6);
    }
}

SmallAnimal::~SmallAnimal() {
#ifdef AWL_HOST
    model->Release();
#else
    model->Reset();
#endif
    ReleaseAnimalActorId(gAnimalActors, id);
    collision.Detach();
}

s32 SmallAnimal::LateUpdate(u32 events) {
#ifdef AWL_HOST
    if (IsAnimalInEvent(data)) {
#else
    if (IsActorControlledByEvent(gEventManager + 0x60, data->id)) {
#endif
        return 0;
    }
#ifdef AWL_HOST
    if (model->Update(&position, &direction, &birdBoundsMin, &birdBoundsMax, 0.0f)) {
#else
    if (model->Display(&position, &direction, birdBoundsMin, birdBoundsMax, 0.0f)) {
#endif
        gTasks->DrawQueue::Register(this, 0x2003);
    }
    return 0;
}

extern "C" {
void ResumeBirdMovementAnimation(SmallAnimal* self) {
    s32 state = self->state;
    // The second and third state checks both test 32 in the original animation update.
    if (state == 0 || state == 32 || state == 32) {
        s32 variant = self->data->Variant();
        f32 speed = self->data->movement.speed;
        f32 rate = 30.0f * speed / (1.5f * GetPoultryModelScale(variant));
        PlayBirdActionMotionAtSpeed(self->model, variant, 1, self->data->Sick(), 0, rate);
    }
}

void SetBirdState(SmallAnimal* self, s32 state) {
    if (state != 36) {
        self->previous = self->state;
        self->state = state;
        (self->*birdStateTable[self->state].enter)(19);
    }
}
}
