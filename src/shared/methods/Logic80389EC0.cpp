#include "game/Rucksack.h"
#include "game/Storage.h"
#include "game/FacilityFlags.h"
#include "game/Field.h"
#include "wlp0/states/MiniObjectFacility.h"

inline FacilityFlag::~FacilityFlag() {}

struct SupplySave {
    u8 header[0x50];
    Rucksack bag;

    const Rucksack& Bag() const {
        return bag;
    }

    const AnimalSupplies& Supplies() const {
        return Field<AnimalSupplies>(this, 0x118B4);
    }
};

extern "C" {
FacilityFlag GetRoomPieceFlag(PackedArray*, u32);

extern SupplySave* gSaveGame;

s32 SetActorLocation(void*, s32, void*);

static inline void ResetFacility(MiniObjectFacility* self) {
    FacilityActor*& actor = Field<FacilityActor*>(self, 0xFC);
    if (actor != NULL) {
        SetRoomObjectAnimationRate(actor, lbl_1_rodata_1E80, 1);
        GetRoomPieceFlag(&actor->flags, FacilityActor::AdvanceAnimation) = true;
    }
    self->state = facilityInteractionConfigs[Field<s32>(self, 0xD0)].initialState;
    (self->*miniObjectFacilityTable[self->state].enter)();
}

static inline u32 SupplyIndex(u32 i) {
    return facilitySupplySlotOrder[i];
}

static inline s32 SupplyItem(s32 selection) {
    const SupplySave* save = gSaveGame;
    u32 i = 0;
    s32 available = 0;
    for (; i < 3; ++i) {
        const u32 slot = SupplyIndex(i);
        if (!save->Supplies().Depleted(slot) && available++ == selection) {
            return save->Supplies().Item(slot);
        }
    }
    return 0;
}

s32 FinishMiniSupplyInteraction(MiniObjectFacility* self, StateEvent*) {
    SendFacilityInteractionComplete(self, 1);
    SupplyMenu*& menu = Field<SupplyMenu*>(self, 0xD8);
    delete menu;
    menu = NULL;
    if (SupplyItem(0) == 0) {
        GetRoomPieceFlag(&Field<FacilityActor*>(self, 0xFC)->flags, FacilityActor::Visible) = false;
        SetActorLocation(self->data + 0x30, 0, self->data + 0x4C);
    }
    ResetFacility(self);
    return 0;
}
}
