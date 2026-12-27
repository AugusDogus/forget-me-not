#include "game/BirdRecord.h"
#include "game/Horse.h"
#include "game/LivestockRecord.h"
#include "game/Memory.h"
#include "game/ObjectBoxStorage.h"

void* operator new(size_t, void*);
extern "C" void* memset(void*, int, unsigned long);

struct EmptyAnimal : AnimalRecord {
    EmptyAnimal() : AnimalRecord(29, 6, 0, -1) {}

    virtual bool Sick() const;
    virtual u8 State() const;
    virtual s32 Affection() const;
};

struct Bird : BirdData {
    Bird(s32 variant, s32 sex, s32 id, s32 parent, s32 grade);
    virtual bool Sick() const;
    virtual u8 State() const;
    virtual s32 Affection() const;
};

struct Companion : CompanionData {
    Companion(s32 kind, s32 id);
    virtual bool Sick() const;
    virtual u8 State() const;
    virtual s32 Affection() const;
};

#ifdef AWL_HOST
#include "sdk/libc.h"
#include "game/SaveDataManager.h"

_Static_assert(sizeof(AnimalSlot) == 0x1B4, "ClearAnimalSlotById requires the original slot stride");
_Static_assert(sizeof(Livestock) >= sizeof(Companion) && sizeof(Livestock) >= sizeof(Horse) &&
               sizeof(Livestock) >= sizeof(Bird), "Animal slot must fit each native record");

AnimalSlot::AnimalSlot() : storage(new (__FILE__, __LINE__) u8[sizeof(Livestock)]) {
    if (!storage) {
        AwlGameAssert(__FILE__, __LINE__, "Cannot allocate native animal record");
    }
}

AnimalSlot::~AnimalSlot() { delete[] storage; }

void AnimalSlot::ClearStorage() { memset(storage, 0, sizeof(Livestock)); }
#endif

static inline AnimalSlot* FindEmpty(AnimalSlot* slot, u32 index) {
    for (u32 i = 0; i < 8; ++i, ++slot) {
        if (slot->type == 6 && index-- == 0) {
            return slot;
        }
    }
    return NULL;
}

static inline AnimalSlot* FindById(AnimalSlot* slot, s32 id) {
    for (u32 i = 0; i < 8; ++i, ++slot) {
        if (slot->id == id) {
            return slot;
        }
    }
    return NULL;
}

#ifdef AWL_HOST
typedef SaveStream AnimalStream;
#else
typedef BoxStream AnimalStream;
#endif

extern "C" {
void SerializeHorseRecord(void*, AnimalStream*);
void SerializeCompanionRecord(void*, AnimalStream*);
void SerializeBirdRecord(void*, AnimalStream*);
void SerializeCowRecord(void*, AnimalStream*);
BirdData* CreateBirdRecord(AnimalData*, s32, s32, s32, s32, s32, s32);
CompanionData* CreateSheepOrGoatRecord(AnimalData*, s32, s32, s32);
Horse* CreateHorseRecord(AnimalData*, s32, s32);
Livestock* CreateCowRecord(AnimalData*, s32, s32, s32);
void ResetAnimalSlot(AnimalData*, AnimalSlot*);

void LoadAnimalRecords(AnimalData* self, AnimalStream* stream) {
    s32 type;
    s32 id;
    for (u32 i = 0; i < 8; ++i) {
        stream->Transfer(&type, sizeof(type));
        stream->Transfer(&id, sizeof(id));
#ifdef AWL_HOST
        if (id != self->livestock[i].id || type < 2 || type > 6) return stream->Reject();
#endif
        switch (type) {
        case 0:
        case 1:
        case 6:
#ifdef AWL_HOST
            if (self->livestock[i].type != 6) ResetAnimalSlot(self, &self->livestock[i]);
#endif
            break;
        case 2:
        case 3:
            SerializeCompanionRecord(CreateSheepOrGoatRecord(self, 24, id, type), stream);
            break;
        case 4:
            SerializeCowRecord(CreateCowRecord(self, 0, id, type), stream);
            break;
        case 5:
            SerializeHorseRecord(CreateHorseRecord(self, id, type), stream);
            break;
        }
#ifdef AWL_HOST
        if (type != 6 && self->livestock[i].Record()->id != id) return stream->Reject();
#endif
    }
    for (u32 i = 0; i < 8; ++i) {
        stream->Transfer(&type, sizeof(type));
        stream->Transfer(&id, sizeof(id));
#ifdef AWL_HOST
        if (id != self->birds[i].id || (type != 0 && type != 1 && type != 6)) return stream->Reject();
#endif
        switch (type) {
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
#ifdef AWL_HOST
            if (self->birds[i].type != 6) ResetAnimalSlot(self, &self->birds[i]);
#endif
            break;
        case 0:
        case 1:
            SerializeBirdRecord(CreateBirdRecord(self, 0, 0, -1, 1, id, type), stream);
            break;
        }
#ifdef AWL_HOST
        if (type != 6 && self->birds[i].Record()->id != id) return stream->Reject();
#endif
    }
}

void SaveAnimalRecords(AnimalData* self, AnimalStream* stream) {
    AnimalSlot* slot;
    for (u32 i = 0; i < 8; ++i) {
        slot = &self->livestock[i];
        stream->Transfer(&slot->type, sizeof(slot->type));
        stream->Transfer(&slot->id, sizeof(slot->id));
        switch (slot->type) {
        case 0:
        case 1:
        case 6:
            break;
        case 2:
        case 3:
            SerializeCompanionRecord(slot->storage, stream);
            break;
        case 4:
            SerializeCowRecord(slot->storage, stream);
            break;
        case 5:
            SerializeHorseRecord(slot->storage, stream);
            break;
        }
    }
    for (u32 i = 0; i < 8; ++i) {
        slot = &self->birds[i];
        stream->Transfer(&slot->type, sizeof(slot->type));
        stream->Transfer(&slot->id, sizeof(slot->id));
        switch (slot->type) {
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
            break;
        case 0:
        case 1:
            SerializeBirdRecord(slot->storage, stream);
            break;
        }
    }
}

void ResetAnimalSlot(AnimalData*, AnimalSlot* slot) {
#ifdef AWL_HOST
    slot->ClearStorage();
#else
    memset(slot->storage, 0, sizeof(slot->storage));
#endif
    new (slot->storage) EmptyAnimal;
    slot->type = 6;
}

BirdData* CreateBirdRecord(AnimalData* self, s32 variant, s32 sex, s32 parent, s32 grade, s32 id,
                           s32 type) {
    AnimalSlot* slot;
    if (id == -1) {
        slot = FindEmpty(self->birds, 0);
        switch (variant) {
        case 0:
        case 1:
        case 2:
        default:
            slot->type = 0;
            break;
        case 3:
        case 4:
            slot->type = 1;
            break;
        }
    } else {
        slot = FindById(self->birds, id);
        slot->type = type;
    }
    return new (slot->storage) Bird(variant, sex, slot->id, parent, grade);
}

CompanionData* CreateSheepOrGoatRecord(AnimalData* self, s32 kind, s32 id, s32 type) {
    AnimalSlot* slot;
    if (id == -1) {
        slot = FindEmpty(self->livestock, 0);
        switch (kind) {
        case 24:
        default:
            slot->type = 3;
            break;
        case 25:
        case 26:
            slot->type = 2;
            break;
        }
    } else {
        slot = FindById(self->livestock, id);
        slot->type = type;
    }
    return new (slot->storage) Companion(kind, slot->id);
}

Horse* CreateHorseRecord(AnimalData* self, s32 id, s32 type) {
    AnimalSlot* slot;
    if (id == -1) {
        slot = FindEmpty(self->livestock, 0);
        slot->type = 5;
    } else {
        slot = FindById(self->livestock, id);
        slot->type = type;
    }
    return new (slot->storage) Horse(slot->id);
}

Livestock* CreateCowRecord(AnimalData* self, s32 kind, s32 id, s32 type) {
    AnimalSlot* slot;
    if (id == -1) {
        slot = FindEmpty(self->livestock, 0);
        slot->type = 4;
    } else {
        slot = FindById(self->livestock, id);
        slot->type = type;
    }
    return new (slot->storage) Livestock(kind, slot->id);
}
}

bool EmptyAnimal::Sick() const {
    return false;
}

u8 EmptyAnimal::State() const {
    return 0;
}

s32 EmptyAnimal::Affection() const {
    return 0;
}
