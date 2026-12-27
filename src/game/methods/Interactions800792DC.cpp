#include "game/ChildStats.h"
#include "game/Field.h"
#include "game/Item.h"

#ifdef AWL_HOST
#include "game/ResidentSlots.h"
#else
struct AnimalModel;
#endif
struct GplInstance;

#ifdef AWL_HOST
#include "game/RoomActors.h"
typedef ResidentHeldItem HeldItem;
#else
struct HeldItem {
    HeldItem();
    virtual ~HeldItem();
    s32 actor;
    s32 item;
    GplInstance* instance;
};
#endif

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
#ifdef AWL_HOST
            slot = &reinterpret_cast<RoomActors*>(manager)->items[i];
#else
            slot = &Field<HeldItem>(manager + i * sizeof(HeldItem), 0xE0);
#endif
            if (IsResidentHeldItemSlotFree(slot)) {
                return ConfigureResidentHeldItemModel(slot, actor, item);
            }
        }
    }
    return NULL;
}

#ifdef AWL_HOST
SmallResidentSlot* GetAnimalModelSlot(ResidentSlots* manager, s32 actor) {
    return &manager->animals[actor - 39];
}
#else
AnimalModel* GetAnimalModelSlot(u8* manager, s32 actor) {
    return &Field<AnimalModel>(manager + (actor - 39) * 0x198, 0x3D28);
}
#endif
}
