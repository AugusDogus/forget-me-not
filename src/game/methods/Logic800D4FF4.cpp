#include "game/BirdRecord.h"
#include "game/Directions.h"
#include "game/Horse.h"
#include "game/LivestockRecord.h"
#include "game/Memory.h"
#include "game/Task.h"
#include "game/AnimalActors.h"

#ifdef AWL_HOST
#include "game/ObjectPool.h"
#include "game/RideAnimal.h"
#include "sdk/libc.h"
#include <new>

static inline AnimalData* SavedAnimals() {
    return &gSaveGame->animals;
}
#else
struct AnimalGame {
    u8 field00[0x27E60];
    AnimalData animals;

    AnimalData* Animals() {
        return &animals;
    }
};

#define SavedAnimals() gSaveGame->Animals()

struct AnimalIdentity {
    virtual ~AnimalIdentity();
    s32 id;
    s32 type;
    s32 group;
};

template <int Slot> struct AnimalLink : ListNode<AnimalLink<Slot> >, virtual AnimalIdentity {};

struct AnimalLocation : AnimalLink<0>, AnimalLink<1>, AnimalLink<2> {
    s32 field48;
    Vec position;
    Vec direction;
    s32 room;
    f32 facing;
    f32 distance;

    AnimalLocation(s32 id, s32 kind, s32 group);
    virtual ~AnimalLocation();
};

struct AnimalActor : AnimalLocation, ListNode<AnimalActor> {
    bool field84;
    bool field85;
    bool field86;
};

struct AnimalMessage {
    s32 sender;
    s32 kind;
    void* data;
    s32 item;
    s32 target;
    s32 group;
    s32 field18;
    s32 field1C;
    Vec position;
    f32 radius;

    AnimalMessage(s32 target, s32 kind, s32 sender, void* data = NULL)
        : sender(sender), kind(kind), data(data), item(0), target(target), group(-1), field18(-1),
          field1C(0), position(origin), radius(0.0f) {}

    virtual ~AnimalMessage() {}
};
#endif

struct BirdLocation {
    s32 room;
    Vec position;
    Vec direction;
    s32 field1C;
};

struct BirdSpawn {
    f32 x;
    f32 z;
};

extern "C" {
#ifdef AWL_HOST
extern ObjectPool birdActorPool;
extern ObjectPool barnActorPool;
#else
extern u8 birdActorPool[];
extern u8 barnActorPool[];
extern AnimalGame* gSaveGame;
#endif

#pragma push
#pragma section const_type ".data"
extern const char managerFileName[] = "DomesticAnimalObjectManager.cpp";
#pragma pop

BirdSpawn birdSpawns[] = {
    {0.0f, -7.70f},  {-1.17f, -8.62f}, {-2.85f, -6.16f}, {-2.22f, -3.13f},
    {2.92f, -6.81f}, {1.21f, -2.75f},  {2.28f, -1.28f},  {0.62f, -1.50f},
};

#ifndef AWL_HOST
void* AllocateRingBufferSlot(void*, const char*, s32);
#endif
s32 SendActorMessage(AnimalMessage*);
void RollHatchlingTraits(s32*, s32*, s32*);
void QueueLivestockPalette(s32, s32, u8, s32, u8);
void LoadPendingLivestockPalettes();
BirdData* CreateBirdRecord(AnimalData*, s32, s32, s32, s32, s32, s32);
CompanionData* CreateSheepOrGoatRecord(AnimalData*, s32, s32, s32);
Horse* CreateHorseRecord(AnimalData*, s32, s32);
Livestock* CreateCowRecord(AnimalData*, s32, s32, s32);
Livestock* FindCowRecordById(AnimalData*, s32);
void RollCalfTraits(Livestock*, s32, s32, s32);
BirdData* GetBirdRecordByIndex(AnimalData*, s32, u32);
CompanionData* GetSheepOrGoatRecordByIndex(AnimalData*, s32, u32);
Horse* FindHorseRecord(AnimalData*);
Livestock* GetCowRecordByIndex(AnimalData*, u32);
void PlaceBirdAtCoopSpawn(AnimalActors*, s32);
}

#ifdef AWL_HOST
template <class Actor, class Record>
static void ScheduleAnimal(ObjectPool& pool, Record* data, u32 priority = 0x8000) {
    _Static_assert(sizeof(Actor) <= 0x400, "Animal must fit the actor pool slot");
    void* memory = AllocateRingBufferSlot(&pool);
    if (!memory) {
        AwlGameAssert(__FILE__, __LINE__, "Animal actor pool exhausted during spawn or restore");
    }
    gTasks->Scheduler::Schedule(new (memory) Actor(data), priority);
}
#else
struct BirdActor : AnimalActor, Task {
    BirdActor(BirdData*);
    virtual s32 BeginUpdate(u32);

    static void* operator new(size_t, const char* file, s32 line) {
        return AllocateRingBufferSlot(birdActorPool, file, line);
    }
};

struct BarnActor : AnimalActor, Task {
    static void* operator new(size_t, const char* file, s32 line) {
        return AllocateRingBufferSlot(barnActorPool, file, line);
    }
};

struct LargeAnimal : BarnActor {
    LargeAnimal(Livestock*);
    virtual s32 BeginUpdate(u32);
};

struct CompanionActor : BarnActor {
    CompanionActor(CompanionData*);
    virtual s32 BeginUpdate(u32);
};

struct HorseActor : BarnActor {
    HorseActor(Horse*);
    virtual s32 BeginUpdate(u32);
};
#endif

extern "C" {
static inline s32 RegisterBird(AnimalActors* self, BirdData* bird, s32 id) {
#ifdef AWL_HOST
    ScheduleAnimal<SmallAnimal>(birdActorPool, bird);
#else
    BirdActor* actor = new (managerFileName, 177) BirdActor(bird);
    gTasks->Register(actor, 0x8000);
#endif
    s32 target = self->FindActor(id);
    PlaceBirdAtCoopSpawn(self, target);
    return target;
}

s32 SpawnBirdActor(AnimalActors* self, s32 variant, s32 sex, s32 parent, s32 grade) {
    BirdData* bird = CreateBirdRecord(SavedAnimals(), variant, sex, parent, grade, -1, 6);
    s32 id = bird->id;
    return RegisterBird(self, bird, id);
}

void PlaceBirdAtCoopSpawn(AnimalActors*, s32 actor) {
    if (actor != 0) {
        BirdLocation location = {9, origin, unitZ, 0};
        Vec point = {0.0f, 0.0f, 0.0f};
        point.x = birdSpawns[actor - 0x30].x;
        point.z = birdSpawns[actor - 0x30].z;
        location.position = point;
        AnimalMessage event(actor, 31, 0, &location);
        SendActorMessage(&event);
    }
}

static inline s32 HatchBird(AnimalActors* self, s32 parent, s32 variant, s32 sex, s32 grade) {
    s32 id;
    BirdData* bird = CreateBirdRecord(SavedAnimals(), variant, sex, parent, grade, -1, 6);
    id = bird->id;
    return RegisterBird(self, bird, id);
}

s32 HatchBirdActor(AnimalActors* self, s32 parent) {
    s32 variant, sex, grade;
    RollHatchlingTraits(&variant, &sex, &grade);
    return HatchBird(self, parent, variant, sex, grade);
}
}

static inline void SetAnimalState(AnimalRecord* data) {
    s32 kind = data->Kind();
    s32 id = data->Id();
    QueueLivestockPalette(id - 0x31, kind, data->State(), 2, 0);
    LoadPendingLivestockPalettes();
}

extern "C" {
s32 SpawnLivestockActor(AnimalActors* self, s32 kind) {
#ifndef AWL_HOST
    TaskManager* tasks = gTasks;
#endif
    s32 id;
    switch (kind) {
    default: {
        Livestock* data = CreateCowRecord(SavedAnimals(), kind, -1, 6);
        SetAnimalState(data);
#ifdef AWL_HOST
        ScheduleAnimal<LargeAnimal>(barnActorPool, data);
        id = data->Id();
#else
        LargeAnimal* actor = new (managerFileName, 285) LargeAnimal(data);
        id = data->Id();
        tasks->Register(actor, 0x8000);
#endif
        break;
    }
    case 24:
    case 25:
    case 26: {
        CompanionData* data = CreateSheepOrGoatRecord(SavedAnimals(), kind, -1, 6);
        SetAnimalState(data);
#ifdef AWL_HOST
        ScheduleAnimal<CompanionActor>(barnActorPool, data);
        id = data->Id();
#else
        CompanionActor* actor = new (managerFileName, 301) CompanionActor(data);
        id = data->Id();
        tasks->Register(actor, 0x8000);
#endif
        break;
    }
    case 27: {
        Horse* data = CreateHorseRecord(SavedAnimals(), -1, 6);
        id = data->Id();
        SetAnimalState(data);
#ifdef AWL_HOST
        ScheduleAnimal<RideAnimal>(barnActorPool, data);
#else
        HorseActor* actor = new (managerFileName, 316) HorseActor(data);
        tasks->Register(actor, 0x8000);
#endif
        break;
    }
    }
    return self->FindActor(id);
}

s32 SpawnCalfActor(AnimalActors* self, s32 parentId) {
    AnimalData* animals = SavedAnimals();
    Livestock* parent = FindCowRecordById(animals, parentId);
    Livestock* calf = CreateCowRecord(animals, 4, -1, 6);
    RollCalfTraits(calf, parent->field1A8, parent->kind, parent->field1A4);
    SetAnimalState(calf);
#ifdef AWL_HOST
    ScheduleAnimal<LargeAnimal>(barnActorPool, calf);
    s32 id = calf->id;
#else
    LargeAnimal* actor = new (managerFileName, 346) LargeAnimal(calf);
    s32 id = calf->id;
    gTasks->Register(actor, 0x8000);
#endif
    return self->FindActor(id);
}

void RestoreAnimalActors(AnimalActors*) {
    AnimalData* animals = SavedAnimals();
    BirdData* chicken;
    for (s32 i = 0; i < 8U; ++i) {
        chicken = GetBirdRecordByIndex(animals, 0, i);
        if (!chicken) {
            break;
        }
#ifdef AWL_HOST
        ScheduleAnimal<SmallAnimal>(birdActorPool, chicken);
#else
        gTasks->Register(new (managerFileName, 370) BirdActor(chicken), 0x8000);
#endif
    }
    BirdData* duck;
    for (s32 i = 0; i < 8U; ++i) {
        duck = GetBirdRecordByIndex(animals, 3, i);
        if (!duck) {
            break;
        }
#ifdef AWL_HOST
        ScheduleAnimal<SmallAnimal>(birdActorPool, duck);
#else
        gTasks->Register(new (managerFileName, 378) BirdActor(duck), 0x8000);
#endif
    }
    CompanionData* sheep;
    for (s32 i = 0; i < 8U; ++i) {
        sheep = GetSheepOrGoatRecordByIndex(animals, 24, i);
        if (!sheep) {
            break;
        }
#ifdef AWL_HOST
        ScheduleAnimal<CompanionActor>(barnActorPool, sheep);
#else
        gTasks->Register(new (managerFileName, 386) CompanionActor(sheep), 0x8000);
#endif
    }
    CompanionData* goat;
    for (s32 i = 0; i < 8U; ++i) {
        goat = GetSheepOrGoatRecordByIndex(animals, 25, i);
        if (!goat) {
            break;
        }
#ifdef AWL_HOST
        ScheduleAnimal<CompanionActor>(barnActorPool, goat);
#else
        gTasks->Register(new (managerFileName, 394) CompanionActor(goat), 0x8000);
#endif
    }
    Horse* horse = FindHorseRecord(animals);
    if (horse) {
#ifdef AWL_HOST
        ScheduleAnimal<RideAnimal>(barnActorPool, horse, 0x5001);
#else
        gTasks->Register(new (managerFileName, 403) HorseActor(horse), 0x5001);
#endif
    }
    Livestock* cow;
    for (s32 i = 0; i < 8U; ++i) {
        cow = GetCowRecordByIndex(animals, i);
        if (!cow) {
            break;
        }
#ifdef AWL_HOST
        ScheduleAnimal<LargeAnimal>(barnActorPool, cow);
#else
        gTasks->Register(new (managerFileName, 411) LargeAnimal(cow), 0x8000);
#endif
    }
}

void DestroyAllAnimalActors(AnimalActors*) {
    for (u32 i = 0; i < 8; ++i) {
        AnimalMessage event(i + 0x28, 42, 0x7B4);
        SendActorMessage(&event);
    }
    for (u32 i = 0; i < 8; ++i) {
        AnimalMessage event(i + 0x30, 42, 0x7B4);
        SendActorMessage(&event);
    }
}
}
