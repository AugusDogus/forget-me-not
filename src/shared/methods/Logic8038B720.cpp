#include "game/Field.h"
#include "game/Virtual.h"
#include "wlp0/states/MiniObjectFacility.h"

struct FacilityResource {
    u16 group;
    u16 id;
};

#ifdef AWL_HOST
#include "game/MessagePlayer.h"
typedef ChoiceMenu FacilityMenu;
typedef MenuPoint MenuPosition;
#else
struct MenuPosition {
    f32 x, y;
};

struct FacilityMenu : Polymorphic<0> {
    FacilityMenu();
    virtual ~FacilityMenu();
    s32 selection;
    u8 field08[0x2C];
    u8* state;
    u8 field38[0x114];
};
#endif

#ifdef AWL_HOST
#include "game/Memory.h"
#else
void* operator new(u32, const char*, s32);
#endif

extern "C" {
extern const FacilityResource facilityMenuTree[23];
extern const MenuPosition lbl_1_rodata_1F70;
extern void* gMessageBank;
#ifndef AWL_HOST
extern u8 choiceMenuStateHandlers[];
#endif

#ifdef AWL_HOST
const u8* GetMessageText(void*, u8, u32);
#else
const void* GetMessageText(void*, s32, s32);
#endif
s32 CountMessageLines(const void*);
#ifndef AWL_HOST
void TryOpenChoiceMenu(FacilityMenu*, s32, s32, const void*, s32, s32, s32, f32, f32);
void PositionChoiceMenuAboveAnchor(FacilityMenu*, const MenuPosition*);
#endif

void OpenMiniFacilityTreeMenu(MiniObjectFacility* self) {
    u32& index = FACILITY_SELECTION(self);
    u32 selection = index >> 16;
    index &= 0xFFFF;
    u16 id = facilityMenuTree[index].id;
#ifdef AWL_HOST
    const u8* text = GetMessageText(gMessageBank, 0x33, id);
#else
    const void* text = GetMessageText(gMessageBank, 0x33, id);
#endif
    FacilityMenu*& menu = FACILITY_MENU(self);
    if (menu == NULL) {
        menu = new ("ObjectFacility.cpp", 0xE4A) FacilityMenu;
    }
    TryOpenChoiceMenu(menu, 0, CountMessageLines(text), text, selection, 1, 0, 0.0f, 0.0f);
    MenuPosition position = lbl_1_rodata_1F70;
#ifdef AWL_HOST
    PositionChoiceMenuAboveAnchor(menu, position);
#else
    PositionChoiceMenuAboveAnchor(menu, &position);
#endif
}

static inline void EnterState(MiniObjectFacility* self, s32 next) {
    self->state = next;
    (self->*miniObjectFacilityTable[self->state].enter)();
}

static inline u8 MenuReady(FacilityMenu* menu) {
#ifdef AWL_HOST
    return menu->IsIdle();
#else
    return menu->state == choiceMenuStateHandlers;
#endif
}

s32 HandleMiniFacilityTreeChoice(MiniObjectFacility* self, StateEvent*) {
    FacilityMenu*& menu = FACILITY_MENU(self);
    u8 ready = MenuReady(menu);
    if (!ready) {
        return 0;
    }
    u32& index = FACILITY_SELECTION(self);
    u16 group = facilityMenuTree[index].group;
#ifdef AWL_HOST
    const s32 selection = menu->result;
#else
    const s32 selection = menu->selection;
#endif
    s32 remaining = selection;
    delete menu;
    menu = NULL;

    if (selection == -1) {
        s32 i = static_cast<s32>(index) - 1;
        u32 previous = 0;
        // Only form a pointer after the reverse scan has checked the index.
        unsigned long cursor =
            reinterpret_cast<unsigned long>(facilityMenuTree) + i * sizeof(FacilityResource);
        for (; i >= 0; --i, cursor -= sizeof(FacilityResource)) {
            const FacilityResource* entry = reinterpret_cast<const FacilityResource*>(cursor);
            if (entry->group == group) {
                ++previous;
            } else if (entry->group == group - 1) {
                index = (previous << 16) | i;
                EnterState(self, 0xC);
                return 0;
            }
        }
        EnterState(self, 8);
    } else {
        const FacilityResource* selected = NULL;
        ++index;
        const FacilityResource* entry = &facilityMenuTree[index];
        for (; index < 23; ++index, ++entry) {
            if (entry->group == group + 1 && remaining-- == 0) {
                selected = entry;
                break;
            }
        }
        if (selected == NULL) {
            EnterState(self, 8);
            return 0;
        }
        if (selected->id == 0x99) {
            EnterState(self, 0x12);
            return 0;
        }
        for (u32 i = index; i < 23; ++i, ++entry) {
            if (selected->group < entry->group) {
                EnterState(self, 0xC);
                return 0;
            }
            if (selected->group > entry->group) {
                break;
            }
        }
        EnterState(self, 0xD);
    }
    return 0;
}
}
