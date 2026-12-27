#include "game/Field.h"
#include "game/RoomActors.h"

struct ActionPair {
    u8 first;
    u8 second;
};

union PairData {
    ActionPair pair;
    u16 packed;
};

struct ActionTriple {
    PairData data;
    u8 third;
};

struct ActionArgs {
    s32 type;
    ActionPair pair;
    u8 third;
    u8 remaining[17];

    ActionArgs() : type(0) {}

    explicit ActionArgs(const ActionTriple& data) : type(5) {
        ActionTriple local;
        local.data = data.data;
        local.third = data.third;
        pair = local.data.pair;
        third = local.third;
    }
};

extern "C" {
extern PairData defaultActionTriplePair;
extern u8 defaultActionTripleThird;
void* ReplaceResidentAction(s32, void*, void*, void*);
}

#ifdef AWL_HOST
#include "game/ResidentSequence.h"
#include "game/SaveGame.h"

extern "C" {
bool AdvanceResidentSequenceMotion(ResidentSequenceMotion* self, bool option) {
    ActionTriple value = {};
    value.data.pair.first = 1;
    value.third = option;
    ActionArgs args(value);
    Resident* actor = self->resident;
    ReplaceResidentAction(13, actor->mainStorage, actor, &args);
    return true;
}

bool CheckResidentActivityCondition(s32, s32, s32, s32);
void TakeRandomRefrigeratorItemForSpouse(ItemBox*);
void TakeRandomRefrigeratorItemForChild(ItemBox*);

void TryTakeFamilyBoxItem(ResidentSequenceMotion* self, s32 action) {
    Resident* actor = self->resident;
    const s32 id = actor->id;
    if (GetResidentSave(actor)->location != 0x58) return;
    if (id == 1 && CheckResidentActivityCondition(8, id, action, -1)) {
        TakeRandomRefrigeratorItemForChild(&gSaveGame->refrigerator);
    } else if (id >= 2 && id <= 4 && id == gSaveGame->spouse &&
               CheckResidentActivityCondition(11, id, action, -1) && !gSaveGame->childStats.field68) {
        TakeRandomRefrigeratorItemForSpouse(&gSaveGame->refrigerator);
        gSaveGame->childStats.field68 = 1;
    }
}
}
#else
static inline u8* Storage(void* self) {
    return Field<u8*>(self, 8) + 0x1B8;
}

extern "C" s32 AdvanceResidentSequenceMotion(void* self, u8 option) {
    ActionTriple value;
    value.data = defaultActionTriplePair;
    value.third = defaultActionTripleThird;
    value.data.pair.first = 1;
    value.data.pair.second = 0;
    value.third = option;
    ActionArgs args(value);
    u8* storage = Storage(self);
    ReplaceResidentAction(13, storage, Field<void*>(self, 8), &args);
    return 1;
}

struct Class_802AAAF4 {
    Class_802AAAF4(const Class_802AAAF4&);
    virtual ~Class_802AAAF4();
    u8 data04[0x24];
    s16 location;
    u8 data2A[0x124 - 0x2A];
};

extern "C" {
Class_802AAAF4* GetResidentSave(Resident*);
extern u8* gSaveGame;
bool CheckResidentActivityCondition(s32, s32, s32, s32);
void TakeRandomRefrigeratorItemForSpouse(void*);
void TakeRandomRefrigeratorItemForChild(void*);

static inline u8* Save() {
    return gSaveGame;
}

static inline u8* Events(u8* save) {
    return save + 0x1480;
}

static inline s32 ResidentId(const Resident* resident) {
    return resident->id;
}

void TryTakeFamilyBoxItem(void* self, s32 action) {
    Resident* resident = Field<Resident*>(self, 8);
    s32 id = ResidentId(resident);
    Class_802AAAF4 record(*GetResidentSave(resident));
    u8* save = Save();
    s32 location = record.location;
    u8* events = Events(save);
    bool spouse = id == Field<s32>(save, 0x27E54);
    switch (id) {
    case 1:
        if (location == 0x58 && CheckResidentActivityCondition(8, id, action, -1)) {
            TakeRandomRefrigeratorItemForChild(events);
        }
        break;
    case 2:
    case 3:
    case 4:
        if (spouse && location == 0x58 && CheckResidentActivityCondition(11, id, action, -1)) {
            u8& flag = Field<u8>(save, 0x14AD0);
            if (!flag) {
                TakeRandomRefrigeratorItemForSpouse(events);
                flag = 1;
            }
        }
        break;
    }
}
}
#endif
