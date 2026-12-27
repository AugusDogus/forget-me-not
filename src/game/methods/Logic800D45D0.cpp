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

extern "C" {
void SerializeHorseRecord(void*, BoxStream*);
void SerializeCompanionRecord(void*, BoxStream*);
void SerializeBirdRecord(void*, BoxStream*);
void SerializeCowRecord(void*, BoxStream*);
BirdData* CreateBirdRecord(AnimalData*, s32, s32, s32, s32, s32, s32);
CompanionData* CreateSheepOrGoatRecord(AnimalData*, s32, s32, s32);
Horse* CreateHorseRecord(AnimalData*, s32, s32);
Livestock* CreateCowRecord(AnimalData*, s32, s32, s32);

void LoadAnimalRecords(AnimalData* self, BoxStream* stream) {
    s32 type;
    s32 id;
    for (u32 i = 0; i < 8; ++i) {
        stream->Transfer(&type, sizeof(type));
        stream->Transfer(&id, sizeof(id));
        switch (type) {
        case 0:
        case 1:
        case 6:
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
    }
    for (u32 i = 0; i < 8; ++i) {
        stream->Transfer(&type, sizeof(type));
        stream->Transfer(&id, sizeof(id));
        switch (type) {
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
            break;
        case 0:
        case 1:
            SerializeBirdRecord(CreateBirdRecord(self, 0, 0, -1, 1, id, type), stream);
            break;
        }
    }
}

void SaveAnimalRecords(AnimalData* self, BoxStream* stream) {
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
    memset(slot->storage, 0, sizeof(slot->storage));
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
