#include "game/Barn.h"
#include "game/Field.h"
#include "game/Item.h"
#include "game/ObjectBoxStorage.h"
#include "game/Singleton.h"
#include "game/Virtual.h"
#include "wlp0/states/MiniObjectFacility.h"

struct FacilityOrder {
    u8 data[0x1B];
    s8 id;
    u8 data1C[0x10];
    s8 pair[2];
};

struct FacilitySaveData {
    u8 data[0x111DC];
    FacilityOrder* current;
    u8 field111E0[0x328];
    FacilityOrder pending;
};

struct MessageContext {
    void* dialog;
    void* choices;
};

extern "C" {
extern u8* gSaveGame;
extern void* gDialogTask;
extern void* gMessageBank;
extern const s32 facilityItemBoxChoices[4];
u8 IsBarnActorId(s32);
s32 IsAnimalInBreedingOrder(void*, s32);
s32 CountQueuedLivestockProducts(void*);
s32 GetEggIncubationMinutesRemaining(void*);
s32 IsCowPregnant(u8*);
s32 GetCowPregnancyDays(void*);
u32 CountBirds(void*);
Method0<0x20, 8, u8>* FindAnimalRecord(void*, s32);
u8* FindCowRecordById(void*, s32);
const char* GetMessageText(void*, u8, u32);
void* SetDialogueString(void*, s32, const char*);
void* SetDialogueNumber(void*, s32, s32);
void* SetDialogueArgument(void*, s32, s32);
s32 GetPartnerAffectionLevel(void*);

static inline void* CurrentDialog() {
    return gDialogTask;
}

static inline s32 FindOption(s32 index, const ObjectBoxStorage& items) {
    u32 i = 0;
    s32 count = 0;
    for (; i < 4; ++i) {
        if (items.Quantity(facilityItemBoxChoices[i]) && count++ == index) {
            return facilityItemBoxChoices[i];
        }
    }
    return 0;
}

#ifdef __MWERKS__
#pragma push
#pragma opt_dead_assignments off
#endif
s32 PrepareFacilityDialogue(MiniObjectFacility* self, s32 message) {
    MessageContext context;
    u8* save = Singleton<u8, &gSaveGame>::Instance();
    context.dialog = CurrentDialog();
    switch (message) {
    case 0x95:
        return save[0x299AB] ? 0x97 : 0x96;
    case 0xA0: {
        struct ItemList {
            const ObjectBoxStorage* items;
            void* text;
        } list;

        list.text = gMessageBank;
        for (s32 i = 0;; ++i) {
            list.items = reinterpret_cast<const ObjectBoxStorage*>(gSaveGame + 0x118C8);
            s32 item = FindOption(i, *list.items);
            if (item == 0) {
                break;
            }
            SetDialogueString(context.dialog, i, GetMessageText(list.text, 0x44, item));
        }
        return message;
    }
    case 0xBD:
        SetDialogueNumber(context.dialog, 0, CountQueuedLivestockProducts(save + 0x11960));
        return message;
    case 0xC5:
        SetDialogueNumber(context.dialog, 0, Field<s16>(save, 0x27E40));
        return message;
    case 0xCB: {
        u8* stock;
        s32 item = Field<s32>(self, 0x108);
        const ItemInfo* info = &itemTable[item];
        stock = save + 0x124B4;
        if (stock[0xC]) {
            return GetEggIncubationMinutesRemaining(stock) <= 360 ? 7 : 8;
        }
        if (static_cast<s32>(info->category) != 0x1D) {
            return 9;
        }
        switch (item) {
        case 0x1E:
            return CountBirds(save + 0x27E60) >= 8 ? 11 : 12;
        default:
            return 10;
        }
    }
    case 0xDA: {
        u32 base;
        u32 id = Field<u32>(Field<void*>(self, 0xFC), 0x60);
        base = 0x4E;
        if (id < 0x4E) {
            base = 0x46;
        }
        u32 slot = id - base;
        SetDialogueArgument(context.dialog, 0,
                    reinterpret_cast<const Barn*>(save + 0x123D0)->Animal(slot) - 0x31);
        if (Field<Barn>(gSaveGame, 0x123D0).HasSpace(slot)) {
            return message;
        }
        return 0xD9;
    }
    case 0xDC:
        return Field<FeedStock>(save, 0x124A4).Level() == 3 ? message : 0xDB;
    case 0xDF: {
        u32 slot;
        const Barn* barn = reinterpret_cast<const Barn*>(save + 0x123D0);
        slot = 0;
        for (; slot < 8; ++slot) {
            if (barn->Enabled(slot)) {
                context.dialog = gDialogTask;
                SetDialogueArgument(context.dialog, 0,
                            reinterpret_cast<const Barn*>(gSaveGame + 0x123D0)->Animal(slot) -
                                0x31);
                return 0xDF;
            }
        }
        return 0xE0;
    }
    case 0x123: {
        context.choices = gMessageBank;
        const Barn& barn = Field<Barn>(save, 0x123D0);
        s32 count;
        s32 animal;
        u32 slot;
        slot = 0;
        count = 0;
        for (; slot < 8; ++slot) {
            animal = barn.Animal(slot);
            if (!IsBarnActorId(animal)) {
                continue;
            }
            SetDialogueArgument(context.dialog, count, animal - 0x31);
            FacilitySaveData* state = reinterpret_cast<FacilitySaveData*>(save);
            s32 status = 0xFD;
            if (state->current->id == animal) {
                status = 0x100;
            } else if (static_cast<u8>(IsAnimalInBreedingOrder(&state->pending, animal))) {
                status = 0x103;
            } else if (static_cast<u8>(IsAnimalInBreedingOrder(state->current, animal))) {
                status = 0x103;
            } else if (barn.Enabled(barn.Find(animal))) {
                status = 0x102;
            } else if (FindAnimalRecord(save + 0x27E60, animal)->Invoke()) {
                status = 0xFE;
            } else {
                u8* record = FindCowRecordById(save + 0x27E60, animal);
                if (record != NULL && static_cast<u8>(IsCowPregnant(record))) {
                    if (GetCowPregnancyDays(record) > 3U) {
                        status = 0xFF;
                    } else if (record[0x178]) {
                        status = 0x101;
                    }
                }
            }
            SetDialogueString(context.dialog, count, GetMessageText(context.choices, 0x41, status));
            ++count;
        }
        return count == 0 ? 0x12C : count + 0x123;
    }
    case 0x12D:
    case 0x12E:
    case 0x12F: {
        void* record;
        switch (message) {
        case 0x12D:
        default:
            record = save + 0x14AF0;
            break;
        case 0x12E:
            record = save + 0x14B10;
            break;
        case 0x12F:
            record = save + 0x14B30;
            break;
        }
        switch (GetPartnerAffectionLevel(record)) {
        case 0:
            return 0x134;
        case 1:
            return 0x133;
        case 2:
            return 0x132;
        case 3:
            return 0x131;
        default:
            return 0x130;
        }
    }
    default:
        return message;
    }
}
#ifdef __MWERKS__
#pragma pop
#endif
}
