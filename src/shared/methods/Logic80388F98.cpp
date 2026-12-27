#include "game/Field.h"
#include "game/Memory.h"
#include "game/Rucksack.h"
#include "game/Storage.h"
#include "wlp0/states/MiniObjectFacility.h"

#ifdef AWL_HOST
#include "game/FacilitySupplies.h"
#include "game/MessagePlayer.h"
#include "game/TextBuffer.h"
typedef MiniObjectFacility SupplyFacility;
typedef ChoiceMenu SupplyMenu;
typedef MenuPoint MenuPosition;
typedef MessageFormatter SupplyFormatter;
typedef TemporaryTextBuffer MenuText;
#else
struct SupplyInventory {
    u8 data[0x50];
    Rucksack pack;
    u8 other[0x118B4 - 0x50 - sizeof(Rucksack)];
    AnimalSupplies supplies;
};

struct SupplyFormatter {
    SupplyFormatter();

    virtual ~SupplyFormatter() {}

    const u8* strings[8];
    s32 numbers[8];
    u32 fields[8];
    s32 count;
};

struct MenuText {
    MenuText();
    MenuText(u32 length);
    virtual ~MenuText();
    u32 size;
    u8* data;
};

struct SupplyMenu {
    SupplyMenu();
    virtual ~SupplyMenu();
    s32 selection;
    u8 fields[0x144];
};

struct MenuPosition {
    f32 x;
    f32 y;
};

struct SupplyFacility : MiniObjectFacility {
    SupplyMenu* menu;
};
#endif

extern "C" {
extern void* gDialogTask;
#ifndef AWL_HOST
extern SupplyInventory* gSaveGame;
extern const u8 facilitySupplySlotOrder[];
#endif

#ifdef AWL_HOST
#include "game/DialoguePrompt.h"
#else
s32 TryOpenDialogueWindow(void*, s32, s32, s32, s32, s32, s32, s32);
#endif
void SetDialogueArgument(void*, s32, s32);

#ifndef AWL_HOST
static inline AnimalSupplies& GetSupplies() {
    SupplyInventory* game = gSaveGame;
    return game->supplies;
}

static inline s32 SupplyItem(s32 selection) {
    AnimalSupplies& supplies = GetSupplies();
    s32 slot;
    u32 i = 0;
    s32 available = 0;
    // The menu only counts stocked slots, in display order.
    for (; i < 3; ++i) {
        slot = facilitySupplySlotOrder[i];
        if (!supplies.Depleted(slot) && available++ == selection) {
            return supplies.Item(slot);
        }
    }
    return NoItem;
}

static inline s32 SelectedSupply(SupplyFacility* self) {
    SupplyMenu* menu = self->menu;
    return SupplyItem(menu == NULL ? -1 : menu->selection);
}
#endif

static inline void* GetDialog() {
    return gDialogTask;
}

static inline Rucksack& GetRucksack() {
#ifdef AWL_HOST
    return gSaveGame->rucksack;
#else
    return gSaveGame->pack;
#endif
}

s32 OpenMiniSupplyWithdrawalConfirmation(SupplyFacility* self) {
    void* dialog = GetDialog();
    SetDialogueArgument(dialog, 0, SelectedSupply(self));
    return TryOpenDialogueWindow(dialog, 1, 0x33, 0x1EE, -1, 0x70, 0, 0);
}

s32 OpenMiniSupplyQuantityPrompt(SupplyFacility* self, StateEvent*) {
    void* dialog = GetDialog();
    SetDialogueArgument(dialog, 0, SelectedSupply(self));
    TryOpenDialogueWindow(dialog, 1, 0x33, 0x1F1, -1, 0x70, 0, 0);
    return 0;
}

s32 PollMiniSupplyWithdrawalResult(SupplyFacility* self, StateEvent*) {
    if (FacilityDialogueBusy(gDialogTask)) {
        return 0;
    }

    delete self->menu;
    self->menu = NULL;
    if (SupplyItem(0) != NoItem) {
        self->state = 0x45;
        (self->*miniObjectFacilityTable[self->state].enter)();
        return 0;
    }
    ++self->state;
    (self->*miniObjectFacilityTable[self->state].enter)();
    return 0;
}

s32 PollMiniSupplyWithdrawalConfirmation(SupplyFacility* self, StateEvent*) {
    if (FacilityDialogueBusy(gDialogTask)) {
        return 0;
    }
    if (FacilityAnswer(gDialogTask) != 0) {
        self->state = 0x45;
        (self->*miniObjectFacilityTable[self->state].enter)();
        return 0;
    }
    if (!GetRucksack().CanChange(SelectedSupply(self), 1)) {
        self->state = 0x4B;
        (self->*miniObjectFacilityTable[self->state].enter)();
        return 0;
    }
    ++self->state;
    (self->*miniObjectFacilityTable[self->state].enter)();
    return 0;
}

#ifndef AWL_HOST
static inline s32 SupplyCount(s32 selection) {
    AnimalSupplies& supplies = GetSupplies();
    return supplies.Quantity(supplies.Find(SupplyItem(selection)));
}
#endif

extern const char lbl_1_data_7A28[];
extern const u8 lbl_1_rodata_1F00[];
extern const u8 lbl_1_rodata_1F04[];
extern const MenuPosition lbl_1_rodata_1F08;

const u8* GetItemName(s32);
void CopyMessageTokens(u8*, const u8*, s32);
u32 CountMessageBytes(const u8*);
void* memset(void*, int, size_t);
u32 MeasureFormattedMessageBytes(SupplyFormatter*, const u8*);
u8* FormatMessageIntoBuffer(SupplyFormatter*, u8*, const u8*);
u8* GetTextBufferData(const MenuText*);
void AssignTemporaryTextMessage(MenuText*, const u8*);
s32 CountMessageLines(const u8*);
void ResetChoiceMenu(SupplyMenu*);
#ifndef AWL_HOST
void TryOpenChoiceMenu(SupplyMenu*, s32, s32, const u8*, s32, s32, s32, f32, f32);
void PositionChoiceMenuAboveAnchor(SupplyMenu*, const MenuPosition*);
#endif

void OpenMiniSupplyChoiceMenu(SupplyFacility* self) {
    s32 selection = 0;
    SupplyFormatter formatter;
    u8 message[3 * 22];
    MenuText text;
    if (self->menu != NULL) {
#ifdef AWL_HOST
        selection = self->menu->result;
#else
        selection = self->menu->selection;
#endif
    }

    u8* cursor = message;
    for (s32 i = 0; i < 3; ++i) {
        s32 item = SupplyItem(i);
        if (item == NoItem) {
            break;
        }

        const u8* name = GetItemName(item);
        CopyMessageTokens(cursor, name, 0);
        u32 length = CountMessageBytes(name) - 1;
        cursor += length;
        u32 padding = (15 - length) / 2 + 1;
        memset(cursor, 2, padding);
        cursor += padding;
        CopyMessageTokens(cursor, lbl_1_rodata_1F00, 0);
        cursor += 2;
        CopyMessageTokens(cursor, lbl_1_rodata_1F04, 0);
        cursor[1] = i;
        formatter.numbers[i] = SupplyCount(i);
        cursor[3] = 1;
        cursor += 4;
    }
    // The menu assumes at least one supply and replaces the last row separator.
    cursor[-1] = 0;

    {
        MenuText buffer(MeasureFormattedMessageBytes(&formatter, message));
        AssignTemporaryTextMessage(&text, FormatMessageIntoBuffer(&formatter, GetTextBufferData(&buffer), message));
    }

    if (self->menu == NULL) {
        self->menu = new (lbl_1_data_7A28, 2879) SupplyMenu;
    } else {
        ResetChoiceMenu(self->menu);
    }
    TryOpenChoiceMenu(self->menu, 0, CountMessageLines(GetTextBufferData(&text)), GetTextBufferData(&text), selection, 1, 0,
                0.0f, 0.0f);
    MenuPosition position = lbl_1_rodata_1F08;
#ifdef AWL_HOST
    PositionChoiceMenuAboveAnchor(self->menu, position);
#else
    PositionChoiceMenuAboveAnchor(self->menu, &position);
#endif
}
}
