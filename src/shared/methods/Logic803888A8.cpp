#include "game/DisplayObject.h"
#include "game/FacilityFlags.h"
#include "game/Field.h"
#include "game/Item.h"
#include "wlp0/states/MiniObjectFacility.h"

inline FacilityFlag::~FacilityFlag() {}

struct NearbyItem {
    s32 group;
    s32 index;

    NearbyItem() : group(-1), index(-1) {}
};

struct ItemGroups;
extern ItemGroups* gItemGroups;

extern "C" {
extern void* gSaveGame;
extern const f32 lbl_1_rodata_1EB8;
extern const f32 lbl_1_rodata_1EF8;
extern const f32 lbl_1_rodata_1EFC;

u8 FindNearestActorTarget(ItemGroups*, s32*, s32*, NearbyItem*, Vec*, Vec*, s32*, s32, s32, const Vec*,
               const Vec*, f32, f32, f32);
FacilityFlag GetRoomPieceFlag(PackedArray*, u32);

static inline RoomPieces* GetActors() {
    return gRoomObjects;
}

static inline u8 FindNearby(MiniObjectFacility* self, NearbyItem& item, f32 angle) {
    return FindNearestActorTarget(gItemGroups, NULL, NULL, &item, NULL, NULL, NULL,
                       Field<s32>(Field<void*>(self, 0x14), 0xC), 0, &Field<Vec>(self, 0x4C),
                       &Field<Vec>(self, 0x58), angle, 0.0f, lbl_1_rodata_1EB8);
}

s32 UpdateMiniTargetPulse(MiniObjectFacility* self, StateEvent*) {
    NearbyItem item;
    u8 found = FindNearby(self, item, 0.7853982f);
    RoomPieces* actors = GetActors();
    FacilityActor* first = FindRoomObjectById(actors, 0x79);
    FacilityActor* second = FindRoomObjectById(actors, 0x7A);
    GetRoomPieceFlag(&first->flags, FacilityActor::Visible) = 0;
    GetRoomPieceFlag(&second->flags, FacilityActor::Visible) = 0;
    GetRoomPieceFlag(&first->flags, FacilityActor::ApplyAlpha) = 1;
    GetRoomPieceFlag(&second->flags, FacilityActor::ApplyAlpha) = 1;
    GetRoomPieceFlag(&first->flags, FacilityActor::Shadow) = 0;
    GetRoomPieceFlag(&second->flags, FacilityActor::Shadow) = 0;

    u32& phase = Field<u32>(self, 0x108);
    phase += 8;
    u32 brightness = phase & 0xFF;
    if (phase & 0x80) {
        brightness = 0x100 - brightness;
    }
    u8 alpha = brightness + 0x40;
    if (found) {
        FacilityActor* selected;
        switch (item.group) {
        case 1:
        case 2:
        case 3:
            selected = first;
            break;
        case 13:
        default:
            selected = second;
            break;
        }
        selected->alpha = alpha;
        GetRoomPieceFlag(&selected->flags, FacilityActor::Visible) = 1;
    }
    return 0;
}

void PlaceItemModel(GplInstance**, s32);
s32 PeekLivestockProduct(void*);
void SetItemDisplayModel(const ItemInfo**, GplInstance**);
void PSMTXTrans(Mtx, f32, f32, f32);

static inline void SetStep(MiniObjectFacility* self, const f32& step) {
    FacilityActor*& actor = Field<FacilityActor*>(self, 0xFC);
    if (actor != NULL) {
        SetRoomObjectAnimationRate(actor, step, 1);
        GetRoomPieceFlag(&actor->flags, FacilityActor::AdvanceAnimation) = 1;
    }
}

struct FacilityWithModel : MiniObjectFacility {
    GplInstance* model;
};

s32 UpdateMiniLivestockProductDisplay(FacilityWithModel* self, StateEvent*) {
    NearbyItem item;
    u8 found = FindNearby(self, item, 1.5707964f);
    bool hasItem = Field<s8>(gSaveGame, 0x11A08) != Field<s8>(gSaveGame, 0x11A09);
    if (hasItem && found && item.group == 13) {
        if (IsEmpty(self->model)) {
            PlaceItemModel(&self->model, 0);
            s32 id = PeekLivestockProduct(&Field<u8>(gSaveGame, 0x11960));
            const ItemInfo* info = itemTable;
            info += id;
            SetItemDisplayModel(&info, &self->model);
            Mtx matrix;
            PSMTXTrans(matrix, 5.0f, 0.4f, -5.9f);
            self->model->SetMatrix(matrix);
        }
        SetStep(self, lbl_1_rodata_1EF8);
    } else {
        SetStep(self, lbl_1_rodata_1EFC);
    }

    RoomPieces* actors = GetActors();
    FacilityActor* actor = FindRoomObjectById(actors, 0x7B);
    if (actor != NULL) {
        GetRoomPieceFlag(&actor->flags, FacilityActor::Visible) = hasItem ? 1 : 0;
    }
    actor = FindRoomObjectById(actors, 0x7E);
    if (actor != NULL) {
        GetRoomPieceFlag(&actor->flags, FacilityActor::Visible) = hasItem ? 0 : 1;
    }
    return 0;
}

extern const u8 choiceMenuStateHandlers[];
extern const s32 lbl_1_rodata_1F10;

static inline bool MenuFinished(const void* menu) {
    return Field<const void*>(menu, 0x34) == choiceMenuStateHandlers;
}

s32 PollMiniSupplyChoice(MiniObjectFacility* self, StateEvent*) {
    void* menu = Field<void*>(self, 0xD8);
    u8 done = MenuFinished(menu);
    if (done == false) {
        return 0;
    }
    if (lbl_1_rodata_1F10 == (menu == NULL ? -1 : Field<s32>(menu, 4))) {
        self->state = 0x4A;
        (self->*miniObjectFacilityTable[self->state].enter)();
        return 0;
    }
    ++self->state;
    (self->*miniObjectFacilityTable[self->state].enter)();
    return 0;
}
}
