#ifdef AWL_HOST
#include "game/AnimalActors.h"
#include "game/ObjectPool.h"

static ObjectPool birds;
static ObjectPool livestock;
#else
#include "dolphin/types.h"
#include "game/Singleton.h"

struct AnimalActorLink {
    s32 actor;
    s32 animal;
};

struct AnimalActors;
extern AnimalActors* gAnimalActors;

struct AnimalActors : Singleton<AnimalActors, &gAnimalActors> {
    AnimalActors();
    AnimalActorLink birds[8];
    AnimalActorLink livestock[8];
};
#endif

extern "C" {
#ifndef AWL_HOST
extern u8 birdActorPool[];
extern u8 barnActorPool[];
void InitializeRingBuffer(void*, void*, u32, u32, void*);
#endif
void InitializeAnimalActorLinks(AnimalActors*, AnimalActorLink*, u32, s32);
AnimalActorLink* FindFreeAnimalActorLink(AnimalActors*, AnimalActorLink*, u32);
s32 BindAnimalToActorLink(AnimalActors*, AnimalActorLink*, s32);
}

AnimalActors::AnimalActors() : Singleton<AnimalActors, &gAnimalActors>(this) {
    InitializeAnimalActorLinks(this, birds, 8, 0x30);
    InitializeAnimalActorLinks(this, livestock, 8, 0x28);
#ifdef AWL_HOST
    InitializeRingBuffer(&::birds, NULL, 8, 0x400, NULL);
    InitializeRingBuffer(&::livestock, NULL, 8, 0x400, NULL);
#else
    InitializeRingBuffer(birdActorPool, NULL, 8, 0x400, NULL);
    InitializeRingBuffer(barnActorPool, NULL, 8, 0x400, NULL);
#endif
}

#ifdef AWL_HOST
AnimalActors::~AnimalActors() {
    ReleaseRingBufferStorage(&::birds);
    ReleaseRingBufferStorage(&::livestock);
}
#endif

extern "C" {
s32 AllocateAnimalActorId(AnimalActors* self, s32 animal) {
    switch (animal) {
    default:
        return 0;
    case 0x31:
    case 0x32:
    case 0x33:
    case 0x34:
    case 0x35:
    case 0x36:
    case 0x37:
    case 0x38:
        return BindAnimalToActorLink(self, FindFreeAnimalActorLink(self, self->livestock, 8), animal);
    case 0x39:
    case 0x3A:
    case 0x3B:
    case 0x3C:
    case 0x3D:
    case 0x3E:
    case 0x3F:
    case 0x40:
        return BindAnimalToActorLink(self, FindFreeAnimalActorLink(self, self->birds, 8), animal);
    }
}

void ReleaseAnimalActorId(AnimalActors* self, s32 actor) {
    for (s32 i = 0; i < 8; ++i) {
        if (actor == self->birds[i].actor) {
            self->birds[i].animal = -1;
            return;
        }
    }
    for (s32 i = 0; i < 8; ++i) {
        if (actor == self->livestock[i].actor) {
            self->livestock[i].animal = -1;
            return;
        }
    }
}

s32 GetAnimalIdForActor(AnimalActors* self, s32 actor) {
    AnimalActorLink* link = self->birds;
    for (s32 i = 0; i < 8; ++i, ++link) {
        if (link->actor == actor) {
            return link->animal;
        }
    }
    link = self->livestock;
    for (s32 i = 0; i < 8; ++i, ++link) {
        if (link->actor == actor) {
            return link->animal;
        }
    }
    return -1;
}

s32 GetActorIdForAnimal(AnimalActors* self, s32 animal) {
    AnimalActorLink* link = self->birds;
    for (s32 i = 0; i < 8; ++i, ++link) {
        if (link->animal == animal) {
            return link->actor;
        }
    }
    link = self->livestock;
    for (s32 i = 0; i < 8; ++i, ++link) {
        if (link->animal == animal) {
            return link->actor;
        }
    }
    return 0;
}

AnimalActorLink* FindFreeAnimalActorLink(AnimalActors*, AnimalActorLink* link, u32 count) {
    for (u32 i = 0; i < count; ++i, ++link) {
        if (link->animal == -1) {
            return link;
        }
    }
    return NULL;
}
}

#ifndef AWL_HOST
struct AnimalPool {
    AnimalPool();
    ~AnimalPool();
    u8 state[0x24];
};

static AnimalPool birds;
static AnimalPool livestock;
#endif
