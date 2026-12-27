#ifndef GAME_ANIMAL_DATA_H
#define GAME_ANIMAL_DATA_H

#include "game/GameTime.h"
#include "game/SaveRecord.h"

extern "C" GameTime* CopyCurrentGameTime(GameTime*);

struct AnimalDate : GameTime {
    virtual ~AnimalDate();

    virtual u32 Days(const GameTime*);
};

enum AnimalId { LastAnimalId = 64 };

struct AnimalRecord {
    s32 kind;
    s32 variant;
    s32 id;
    s32 sex;
    AnimalDate birthday;
    AnimalDate created;

    AnimalRecord(s32 type, s32 breed, s32 sex, s32 index)
        : kind(type), variant(breed), id(index), sex(sex) {
        CopyCurrentGameTime(&created);
    }

    s32 Id() const { return id; }
    AnimalId ModelId() const { return static_cast<AnimalId>(id); }
    s32 Kind() const { return kind; }
    s32 Variant() const { return variant; }

    // CodeWarrior stores the virtual table pointer after the two dates at 0x20.
    virtual bool Sick() const = 0;
    virtual u8 State() const = 0;
    virtual s32 Affection() const = 0;
};

struct AnimalSlot {
#ifdef AWL_HOST
    // A native Livestock is larger than the console payload. Keep the slot
    // stride and the type/id offsets used by the save and removal routines.
    u8* storage __attribute__((packed, aligned(4)));
    u8 reserved[0x1AC - sizeof(u8*)];

    AnimalSlot();
    ~AnimalSlot();
    void ClearStorage();

private:
    AnimalSlot(const AnimalSlot&);
    AnimalSlot& operator=(const AnimalSlot&);

public:
#else
    u8 storage[0x1AC];
#endif
    s32 type;
    s32 id;

    AnimalRecord* Record() {
        return reinterpret_cast<AnimalRecord*>(storage);
    }
};

struct AnimalData : SaveRecord {
    AnimalData();
    virtual ~AnimalData() {}
    virtual void Transfer(void*);

    AnimalSlot birds[8];
    AnimalSlot livestock[8];
};

extern "C" {
u32 CountBirds(AnimalData*);
u32 CountLivestock(AnimalData*);
AnimalRecord* FindAnimalRecord(AnimalData*, s32 id);
AnimalSlot* FindNthAnimalSlotOfType(AnimalData*, AnimalSlot*, u32 count, s32 type, u32 index);
AnimalSlot* FindAnimalSlotByTypeAndId(AnimalData*, AnimalSlot*, u32 count, s32 type, s32 id);
}

#endif
