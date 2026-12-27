#include "game/Rucksack.h"
#include "game/Storage.h"
#include "game/FacilityFlags.h"
#include "game/Field.h"
#include "wlp0/states/MiniObjectFacility.h"

inline FacilityFlag::~FacilityFlag() {}

#ifdef AWL_HOST
#include "game/FacilitySupplies.h"
#else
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
#endif

extern "C" {
FacilityFlag GetRoomPieceFlag(PackedArray*, u32);

#ifndef AWL_HOST
extern SupplySave* gSaveGame;
#endif

s32 SetActorLocation(void*, s32, void*);

#ifdef AWL_HOST
s32 ResetFacilityState(MiniObjectFacility*);

static inline s32 ResetFacility(MiniObjectFacility* self) {
    return ResetFacilityState(self);
}
#else
static inline void ResetFacility(MiniObjectFacility* self) {
    FacilityActor*& actor = FACILITY_ACTOR(self);
    if (actor != NULL) {
        SetRoomObjectAnimationRate(actor, lbl_1_rodata_1E80, 1);
        GetRoomPieceFlag(&actor->flags, FacilityActor::AdvanceAnimation) = true;
    }
    self->state = facilityInteractionConfigs[FACILITY_KIND(self)].initialState;
    (self->*miniObjectFacilityTable[self->state].enter)();
}
#endif

#ifndef AWL_HOST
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
#endif

s32 FinishMiniSupplyInteraction(MiniObjectFacility* self, StateEvent*) {
    SendFacilityInteractionComplete(self, 1);
#ifdef AWL_HOST
    ChoiceMenu*& menu = self->menu;
#else
    SupplyMenu*& menu = Field<SupplyMenu*>(self, 0xD8);
#endif
    delete menu;
    menu = NULL;
    if (SupplyItem(0) == 0) {
#ifdef AWL_HOST
        self->actor->flags[RoomPiece::Visible].Clear();
        SetActorLocation(static_cast<ItemGroup59*>(self), 0, &self->position);
#else
        GetRoomPieceFlag(&FACILITY_ACTOR(self)->flags, FacilityActor::Visible) = false;
        SetActorLocation(self->data + 0x30, 0, self->data + 0x4C);
#endif
    }
    ResetFacility(self);
    return 0;
}
}
