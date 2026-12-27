#include "game/AnimalRecord.h"
#include "game/LivestockRecord.h"
#include "game/Field.h"
#include "game/FrameEvents.h"

#ifdef AWL_HOST
void* AnimalPlayback(AnimalDisplay* display) { return &display->playback; }

AnimalBody::~AnimalBody() {}
s32 AnimalBody::Kind() { return pose->room; }
Vec* AnimalBody::Position() { return &pose->position; }
Vec* AnimalBody::Heading() { return &pose->direction; }
#endif

struct RouteRequest {
    const Vec* route;
    u16 point;
    u16 mode;
};

struct Interaction {
    s32 command;
    s32 message;
};

extern "C" {
extern void* gIconManager;

extern const s32 largeAnimalTransitions[5][6] = {
    {4, 0, 1, 0, 3, 59},
    {4, 0, 1, 1, 3, 59},
    {4, 0, 1, 59, 3, 59},
    {4, 0, 1, 59, 3, 59},
    {4, 0, 1, 5, 3, 59},
};

extern u8 barnActorPool[];
extern const Vec largeAnimalBoundsMin = {-1.0f, 0.0f, -1.0f};
extern const Vec largeAnimalBoundsMax = {1.0f, 2.0f, 1.0f};
u8 IsCalfKind(s32);
u8 IsYoungCattleKind(s32);
s32 IsFemaleAnimalKind(s32);
void PlayCowActionMotion(AnimalModel*, s32, s32, bool);
void PlayCowActionMotionAtSpeed(AnimalModel*, s32, s32, bool, f32);
u8 CanGuideLargeAnimal(const LargeAnimal*);
void PrepareCowForNightRest(Livestock*);
u8 IsCowMilkingWindowOpen(Livestock*);
void ResetWaypointPath(AnimalRoute*);
#ifdef AWL_HOST
AnimalRoute* SetWaypointPathData(AnimalRoute*, const Vec*, u32, f32);
#else
void SetWaypointPathData(AnimalRoute*, f32, const Vec*, s32);
#endif
void StartWaypointPath(AnimalRoute*, const Vec*);
void CreateObjectIconForRoom(void*, s32, s32, const Vec*, s32, f32, f32);
void FreeRingBufferSlot(void*, void*);
}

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

inline void LargeAnimal::operator delete(void* memory) {
    FreeRingBufferSlot(barnActorPool, memory);
}

LargeAnimal::LargeAnimal(Livestock* animal)
    : AnimalActor(AllocateAnimalActorId(gAnimalActors, animal->id)), data(animal), state(0), model(NULL),
      paused(false) {
    s32 index = data->Id();
    AnimalSave* save = gSaveGame;
#ifdef AWL_HOST
    ItemGroup59::SetLocation(save->rooms[index], &save->positions[index]);
    direction = save->directions[index];
#else
    AnimalLink<2>::Move(save->Room(index), save->Position(index));
    direction = *save->Direction(index);
#endif
    model = GetAnimalModelSlot(gResidentManager, index);
    LoadLivestockModelSlot(model, index, data->kind, 2);
    collision.ConfigureBySlot(data->kind);
    collision.pose = this;
    collision.Attach();
    SetAnimalMovementObject(&data->movement, &collision);
    SetLargeAnimalState(this, 0);
}

LargeAnimal::~LargeAnimal() {
#ifdef AWL_HOST
    model->Release();
#else
    model->Reset();
#endif
    ReleaseAnimalActorId(gAnimalActors, id);
    collision.Detach();
}

s32 LargeAnimal::Tick(u32 events) {
    if (paused) {
        return 0;
    }
    switch (state) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        if (data->deadline <= *gClock) {
            PrepareCowForNightRest(data);
            SetLargeAnimalState(this, 2);
        }
        break;
    }
    (this->*largeAnimalStateTable[state].tick)();
    return 0;
}

s32 LargeAnimal::LateUpdate(u32 events) {
#ifdef AWL_HOST
    if (IsAnimalInEvent(data)) {
#else
    if (IsActorControlledByEvent(gEventManager + 0x60, data->id)) {
#endif
        return 0;
    }
#ifdef AWL_HOST
    if (model->Update(&position, &direction, &largeAnimalBoundsMin, &largeAnimalBoundsMax, 0.0f)) {
#else
    if (model->Display(&position, &direction, largeAnimalBoundsMin, largeAnimalBoundsMax, 0.0f)) {
#endif
        gTasks->DrawQueue::Register(this, 0x2003);
    }
    return 0;
}

extern "C" {
void ResumeLargeAnimalWalkMotion(LargeAnimal* self) {
    if (self->state == 4) {
        s32 kind = self->data->kind;
        f32 speed = self->data->movement.speed;
        f32 rate = 30.0f * speed / (1.5f * GetLivestockModelScale(kind));
        PlayCowActionMotionAtSpeed(self->model, kind, 1, self->data->Sick(), rate);
    }
}

s32 DispatchLargeAnimalEvent(LargeAnimal* self, AnimalMessage* event) {
    s32 result = HandleAnimalLifecycleEvent(self, event, self->data->id);
    if (result != 3) {
        return result;
    }
    result = HandleAnimalPlacementEvent(self, event, self->data->id);
    if (result != 3) {
        ResetAnimalMovement(&self->data->movement);
        if (self->state == 4) {
            SetLargeAnimalState(self, 4);
        }
        return result;
    }
    if (event->kind == 48) {
#ifdef AWL_HOST
        const RouteRequest* request = reinterpret_cast<const RouteRequest*>(event->data);
#else
        const RouteRequest* request = Field<const RouteRequest*>(event, 8);
#endif
        ResetWaypointPath(&self->route);
#ifdef AWL_HOST
        SetWaypointPathData(&self->route, request->route, request->point, 30.0f * self->data->movement.speed);
#else
        SetWaypointPathData(&self->route, 30.0f * self->data->movement.speed, request->route, request->point);
#endif
        StartWaypointPath(&self->route, request->route);
        if (request->mode == 1) {
            SetLargeAnimalState(self, 15);
        } else {
            SetLargeAnimalState(self, 13);
        }
        return 0;
    }
    return (self->*largeAnimalStateTable[self->state].event)(event);
}

void SetLargeAnimalState(LargeAnimal* self, s32 state) {
    if (state == 59) {
        return;
    }
    if (state == 0 && self->room == 8) {
        state = 14;
    }
    switch (state) {
    case 16:
    case 18:
    case 21:
    case 24:
    case 26:
    case 28:
    case 30:
    case 33:
    case 36:
    case 38:
    case 40:
    case 42:
    case 44:
    case 46:
    case 47:
    case 49:
    case 52:
    case 55:
        self->previous = self->state;
        break;
    }
    self->state = state;
    (self->*largeAnimalStateTable[self->state].enter)(32);
}

void DispatchLargeAnimalCommand(LargeAnimal* self, s32 command) {
    if (command == 7) {
        return;
    }
#ifdef AWL_HOST
    s32 next = largeAnimalTransitions[self->state][command];
#else
    s32 next = largeAnimalTransitions[Field<s32>(self, 0xD4)][command];
#endif
    s32 mode;
    switch (command) {
    default:
    case 0:
        mode = 1;
        break;
    case 1:
        mode = 0;
        break;
    case 5:
        mode = 4;
        break;
    case 2:
        mode = 2;
        break;
    case 4:
        mode = 2;
        break;
    case 3:
        mode = 24;
        break;
    }
    if (next != 59) {
        self->previous = self->state;
        self->state = next;
    }
    (self->*largeAnimalStateTable[self->state].enter)(mode);
}

void PlayLargeAnimalAction(LargeAnimal* self, const AnimalAction* action) {
    s32 kind;
    s32 room;
    void* effects;
    Vec* position;
    if (action->motion != 32) {
        kind = self->data->kind;
        PlayCowActionMotion(self->model, kind, action->motion, self->data->Sick());
    }
    SetLivestockModelTextureFrame(self->model, self->data->kind, action->mode);
    position = &self->position;
    PlayAnimalSoundInCurrentRoom(action->sound, self->room, position, 127, 0, 0, 60.0f);
    room = self->room;
    effects = gIconManager;
    CreateObjectIconForRoom(effects, action->effect, room, position, 1, GetLivestockModelHeight(self->data->kind), 1.0f);
}

void GetLargeAnimalInteraction(LargeAnimal* self, Interaction* result) {
    s32 command;
    if (IsCalfKind(self->data->kind)) {
        command = 1;
    } else if (IsYoungCattleKind(self->data->kind)) {
        command = 3;
    } else {
        command = 2;
    }
    s32 message;
    if (!CanGuideLargeAnimal(self)) {
        message = -1;
    } else if (!IsFemaleAnimalKind(self->data->kind) || IsCalfKind(self->data->kind) ||
               IsYoungCattleKind(self->data->kind) || self->state == 2 || self->state == 3 ||
               self->data->Sick() || !IsCowMilkingWindowOpen(self->data)) {
        message = 71;
    } else {
        message = 70;
    }
    result->command = command;
    result->message = message;
}
}
