#include "game/ChildStats.h"
#include "game/Field.h"
#include "game/Item.h"

struct AnimalModel;
struct GplInstance;

struct HeldItem {
    HeldItem();
    virtual ~HeldItem();
    s32 actor;
    s32 item;
    GplInstance* instance;
};

extern "C" {
GplInstance* ConfigureResidentHeldItemModel(HeldItem*, s32 actor, s32 id);
u8 IsResidentHeldItemSlotFree(HeldItem*);

u32 GetChildAbilityLimit(const ChildStats*, s32 skill) {
    return childSkillLimits[GetChildSkillLimitTier()][skill].ability;
}

GplInstance* TryAssignResidentHeldItem(u8* manager, s32 actor, s32 item) {
    HeldItem* slot;
    if (actor != -1 && item != NoItem) {
        for (u32 i = 0; i < 2; ++i) {
            slot = &Field<HeldItem>(manager + i * sizeof(HeldItem), 0xE0);
            if (IsResidentHeldItemSlotFree(slot)) {
                return ConfigureResidentHeldItemModel(slot, actor, item);
            }
        }
    }
    return NULL;
}

AnimalModel* GetAnimalModelSlot(u8* manager, s32 actor) {
    return &Field<AnimalModel>(manager + (actor - 39) * 0x198, 0x3D28);
}
}
