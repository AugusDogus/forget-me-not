#ifdef AWL_HOST
#include "game/FacilityStorage.h"
#endif
#include "game/Barn.h"
#include "game/Field.h"
#include "game/ObjectBoxStorage.h"
#include "wlp0/states/MiniObjectFacility.h"

struct FacilityPrompt {
    s32 kind;
    s32 action;
};

extern "C" {
#ifndef AWL_HOST
extern u8* gSaveGame;
#endif
extern s32 lbl_1_data_79BC;
#ifdef AWL_HOST
bool IsPoultryOrderKind(s32);

static inline s32 PairPrompt(const SaveGame* save) {
    s8 first = save->storage.head;
    s8 second = save->storage.tail;
#else
u32 CountBirds(void*);
s32 IsPoultryOrderKind(s32);

static inline s32 PairPrompt(const u8* save) {
    s8 first = Field<s8>(save, 0x11A08);
    s8 second = Field<s8>(save, 0x11A09);
#endif
    s32 option = 0x39;
    if (first != second) {
        option = 0x38;
    }
    return option;
}

static inline s32 StallPrompt(const MiniObjectFacility* self, u32 first) {
#ifdef AWL_HOST
    bool available = GetEventBarn(gSaveGame)->HasSpace(self->actor->id - first);
#else
    u32 actorId = Field<u32>(Field<void*>(self, 0xFC), 0x60);
    bool available = Field<Barn>(gSaveGame, 0x123D0).HasSpace(actorId - first);
#endif
    s32 option = 0x3C;
    if (!available) {
        option = 0x3D;
    }
    return option;
}

#ifdef __MWERKS__
#pragma push
#pragma opt_propagation off
#endif
void DescribeMiniFacilityPrompt(MiniObjectFacility* self, FacilityPrompt* prompt) {
#ifdef AWL_HOST
    SaveGame* save;
#else
    u8* save;
#endif
    s32 kind;
    s32 action = 0x31;
    switch (FACILITY_KIND(self)) {
    case 10:
        kind = 0x23;
        break;
    case 11:
        kind = 0x22;
        break;
    case 4:
        kind = 0x20;
        break;
    case 14: {
        kind = 0x21;
#ifdef AWL_HOST
        bool empty = gSaveGame->collectionBox.Empty();
#else
        bool empty = reinterpret_cast<const ObjectBoxStorage*>(gSaveGame + 0x118C8)->Empty();
#endif
        s32 option = 0x32;
        if (!empty) {
            option = 0x33;
        }
        action = option;
        break;
    }
    case 17:
        kind = 0x27;
        action = PairPrompt(gSaveGame);
        break;
    case 19:
    case 20:
        kind = 0x29;
        action = StallPrompt(self, 0x46);
        break;
    case 21:
        kind = 0x29;
        action = StallPrompt(self, 0x4E);
        break;
    case 22: {
        kind = 0x2A;
#ifdef AWL_HOST
        s32 level = FacilityFeedLevel();
#else
        s32 level = Field<FeedStock>(gSaveGame, 0x124A4).Level();
#endif
        s32 option = 0x3F;
        if (level != 3) {
            option = 0x3E;
        }
        action = option;
        break;
    }
    case 23:
        kind = 0x24;
        break;
    case 24: {
        kind = 0x1B;
#ifdef AWL_HOST
        s16 amount = gSaveGame->field27E40.value;
#else
        s16 amount = Field<s16>(gSaveGame, 0x27E40);
#endif
        s32 option = 0x32;
        if (amount != lbl_1_data_79BC) {
            option = 0x33;
        }
        action = option;
        break;
    }
    case 25: {
        kind = 0x28;
        save = gSaveGame;
        action = 0x3B;
#ifdef AWL_HOST
        if (save->incubator.active) {
#else
        if (save[0x124C0] != 0) {
#endif
            action = 0x3A;
            break;
        }
#ifdef AWL_HOST
        u32 count = CountBirds(&save->animals);
#else
        u32 count = CountBirds(save + 0x27E60);
#endif
        if (count >= 8) {
            action = 0x3A;
            break;
        }
#ifdef AWL_HOST
        if (count >= 7 && (IsPoultryOrderKind(save->orderSelection.data.purchase) ||
                           IsPoultryOrderKind(save->statement.orders.data.purchase))) {
#else
        if (count >= 7 &&
            (static_cast<u8>(IsPoultryOrderKind(Field<u8>(Field<void*>(save, 0x111DC), 0x2E))) ||
             static_cast<u8>(IsPoultryOrderKind(save[0x11536])))) {
#endif
            action = 0x3A;
        }
        break;
    }
    case 26:
        kind = 0x25;
        break;
    case 27:
        kind = 0x26;
        break;
    case 15:
        kind = 0x2B;
        break;
    case 28:
        kind = 0x2E;
        break;
    case 29:
        kind = 0x31;
        break;
    default:
        kind = 0x32;
        break;
    }
    prompt->kind = kind;
    prompt->action = action;
}
#ifdef __MWERKS__
#pragma pop
#endif
}
