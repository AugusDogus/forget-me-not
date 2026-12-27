#include "game/CropItem.h"
#include "game/Field.h"
#include "game/PackedArray.h"
#include "game/RoomActors.h"
#include "game/Virtual.h"

struct EventSave {
    u8 prefix[0x1CC4];
    s32 heldItem;
    u8 field1CC8[0x207C - 0x1CC8];
    PackedArray flags;
    u8 field2094[0x229C - 0x2094];
    s32 previous;
    s32 current;
};

struct ActorRooms {
    u8 prefix[0x2A290];
    s32 rooms[65];
};

struct AnimalEntry {
    s32 kind;
    s32 field04;
    s32 id;
};

extern "C" {
extern u8* gSaveGame;
extern void* gOrderManager;
extern void* gCropField;
extern void* gSceneController;

bool CheckRequiredEventActors(s32, s32, s32, s32, s32);
bool CheckEventRoomExclusions(s32, s32, s32, s32, s32, bool);
// ProduceId returns the sign-extended 16-bit value in this call.
s32 GetCropProduceId(const CropItem&);
s32 CheckCoopOrderCapacity(s32* used);
bool MeetsPartnerAffectionThreshold(const void* self, s32 level);
AnimalEntry* GetCowRecordByIndex(void* animals, s32 index);
bool IsCalfKind(s32 kind);
bool IsYoungCattleKind(s32 kind);
void* GetMapDropRecord(void* items, u32 index);
bool HasOrderNoticeFlag(void* orders, s32 index);
bool IsAnimalSaleWindowOpen(void* orders);
bool HasCrowdedCrops(void*);
}

static inline bool CheckLevel(u8* save, s32 actor, s32 level) {
    if (Field<s32>(save, 0x122A0)) {
        return false;
    }
    if (Field<s32>(save, 0x1229C)) {
        return false;
    }
    return MeetsPartnerAffectionThreshold(save + 0x14AF0 + actor * 0x20, level);
}

static inline bool FlagSet(EventSave* save, s32 flag) {
    return save->flags.Get(flag) != 0;
}

static inline bool IsTransition(EventSave* data, u8* save) {
    s32 previous;
    s32 current = data->current;
    previous = data->previous;
    if (current && previous && current != previous) {
        s32 actor;
        switch (current) {
        case 1:
            actor = 4;
            break;
        case 2:
            actor = 3;
            break;
        case 3:
            actor = 2;
            break;
        default:
            return false;
        }
        if (Field<s8>(SavedResident(save, actor), 6) != 1) {
            return true;
        }
    }
    return false;
}

static inline void* GetAnimals(u8* save) {
    return save + 0x27E60;
}

static inline void* GameOrders() {
    return gOrderManager;
}

static inline bool HoldsSecondGenerationProduce(EventSave* data) {
    s32 item = data->heldItem;
    CropItem crop(item);
    return item == GetCropProduceId(crop) && crop.record->generation == 2;
}

extern "C" bool CheckEventSpecificConditions(s32 condition) {
    EventSave* data = reinterpret_cast<EventSave*>(gSaveGame + 0x10000);
    u8* save = gSaveGame;
    switch (condition) {
    case 308:
        return HoldsSecondGenerationProduce(data);
    case 322: {
        s32 used;
        if (CheckCoopOrderCapacity(&used) == 0) {
            return (u32)used <= 6;
        }
        return false;
    }
    case 334:
        switch (Field<u8>(SavedResident(save, 7), 0x24)) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
            return true;
        }
        return false;
    case 6:
        return IsTransition(data, save);
    case 104:
    case 153:
        if (!CheckEventRoomExclusions(5, 0, Field<s32>(save, 0x27E54), -1, -1, false)) {
            return false;
        }
        goto checkResident;
    case 203:
        if (!CheckEventRoomExclusions(6, 0, Field<s32>(save, 0x27E54), -1, -1, false)) {
            return false;
        }
        // fall through
    case 253:
    checkResident:
        return Field<s8>(SavedResident(save, 1), 6) != 1;
    case 32:
        if (CheckRequiredEventActors(31, 0, 9, -1, -1)) {
            switch (Field<u8>(SavedResident(save, 9), 0x24)) {
            case 0:
            case 2:
                return true;
            }
        }
        return false;
    case 358:
        return roomActors->AtLocation(14, 165);
    case 363:
        if (!CheckEventRoomExclusions(10, 0, Field<s32>(save, 0x27E54), -1, -1, false)) {
            return false;
        }
        // fall through
    case 379:
        return !Field<Method0<4, 0x10, bool> >(save, 0x14A8).Invoke();
    case 375: {
        void* animals = GetAnimals(save);
        u32 i = 0;
        u32 count = 0;
        for (; i < 8; ++i) {
            AnimalEntry* animal = GetCowRecordByIndex(animals, i);
            if (animal && !IsCalfKind(animal->kind) && !IsYoungCattleKind(animal->kind) &&
                reinterpret_cast<const ActorRooms*>(save)->rooms[animal->id] == 1) {
                if (++count >= 2) {
                    return true;
                }
            }
        }
        return false;
    }
    case 380: {
        u32 count = 0;
        u32 i;
        void* items = save + 0x27E58;
        for (i = 0; i < 24; ++i) {
            if (GetMapDropRecord(items, i)) {
                if (++count >= 2) {
                    return true;
                }
            }
        }
        return false;
    }
    case 7:
        return CheckLevel(save, 2, 0);
    case 8:
        return CheckLevel(save, 2, 1);
    case 9:
        return CheckLevel(save, 2, 2);
    case 10:
        return CheckLevel(save, 2, 3);
    case 11:
        return CheckLevel(save, 2, 4);
    case 15:
        return CheckLevel(save, 1, 0);
    case 16:
        return CheckLevel(save, 1, 1);
    case 17: {
        bool ready = CheckLevel(save, 1, 2);
        if (ready) {
            return roomActors->AtLocation(3, 165);
        }
        return ready;
    }
    case 18:
        return CheckLevel(save, 1, 3);
    case 19: {
        bool ready = CheckLevel(save, 1, 4);
        if (ready) {
            return CheckEventRoomExclusions(19, 0, 27, -1, -1, false);
        }
        return ready;
    }
    case 23: {
        bool ready = CheckLevel(save, 0, 0);
        if (ready) {
            return CheckRequiredEventActors(42, 0, 29, 30, -1);
        }
        return ready;
    }
    case 24:
        return CheckLevel(save, 0, 1);
    case 25:
        return CheckLevel(save, 0, 2);
    case 26:
        return CheckLevel(save, 0, 3);
    case 27:
        return CheckLevel(save, 0, 4);
    case 58:
        return bool(CheckRequiredEventActors(33, 0, 11, -1, -1) || CheckRequiredEventActors(33, 0, 12, -1, -1));
    case 369:
        return CheckRequiredEventActors(42, 0, 30, -1, -1);
    case 302:
    case 303:
    case 304:
        return !roomActors->AtLocation(7, 165);
    case 317: {
        s32 i;
        void* orders = GameOrders();
        for (i = 0; i <= 8; ++i) {
            if (i != 6 && HasOrderNoticeFlag(orders, i)) {
                return true;
            }
        }
        return false;
    }
    case 325:
        switch (Field<s32>(gSceneController, 0x6C)) {
        case 3:
        case 7:
        case 8:
        case 9:
        case 10:
        case 11:
        case 12:
        case 13:
            for (s32 i = 4; i <= 11; ++i) {
                if (FlagSet(data, i) != 0) {
                    return true;
                }
            }
            for (s32 i = 12; i <= 19; ++i) {
                if (FlagSet(data, i) != 0) {
                    return true;
                }
            }
        }
        return false;
    case 336:
        return HasCrowdedCrops(gCropField);
    case 57:
        return CheckRequiredEventActors(4, 3, Field<s32>(save, 0x27E54), -1, -1);
    case 316:
        return IsAnimalSaleWindowOpen(gOrderManager);
    }
    return true;
}
