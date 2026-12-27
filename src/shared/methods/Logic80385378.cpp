#ifdef AWL_HOST
#include "game/FacilityStorage.h"
#endif
#include "game/Memory.h"
#include "game/Virtual.h"
#include "game/Field.h"
#include "wlp0/states/MiniObjectFacility.h"

struct FacilityEntry {
    s32 kind;
    s32 state;
    s32 argument;
};

#ifdef AWL_HOST
#include "game/MessagePlayer.h"
typedef ChoiceMenu FacilityMenu;
typedef MenuPoint MenuPosition;
#else
struct FacilityMenu {
    FacilityMenu();
    virtual ~FacilityMenu();

    s32 choice;
    u8 fields[0x144];
};

struct MenuPosition {
    f32 x;
    f32 y;
};
#endif

struct MessageFormat {
    void* vtable;
#ifdef AWL_HOST
    const u8* strings[8];
    s32 numbers[8];
    u32 arguments[8];
#else
    u32 args[3][8];
#endif
    u32 flags;
};

struct MessageBuffer {
    void* vtable;
    u32 capacity;
    void* data;
};

extern "C" {
extern const FacilityEntry facilityInteractionConfigs[];
extern void* gMessageBank;
extern void* gDialogTask;
#ifndef AWL_HOST
extern u8* gSaveGame;
#endif
extern u8 lbl_1_data_7AAC[];

s32 PrepareFacilityDialogue(void*, s32);
s32 FillFacilityMenuOptions(void*, s32, MessageFormat*);
#ifdef AWL_HOST
const u8* GetMessageText(void*, u8, u32);
#else
void* GetMessageText(void*, s32, s32);
#endif
MessageFormat* ConstructMessageFormatter(MessageFormat*);
u32 MeasureFormattedMessageBytes(MessageFormat*, const void*);
void* FormatMessageIntoBuffer(MessageFormat*, void*, const void*);
#ifdef AWL_HOST
u8* GetTextBufferData(MessageBuffer*);
#else
void* GetTextBufferData(MessageBuffer*);
#endif
MessageBuffer* ConstructTemporaryTextBuffer(MessageBuffer*);
MessageBuffer* ConstructSizedTemporaryTextBuffer(MessageBuffer*, u32);
void DestroyTemporaryTextBuffer(MessageBuffer*, s32);
void AssignTemporaryTextMessage(MessageBuffer*, void*);
s32 CountMessageLines(const void*);
#ifdef AWL_HOST
#include "game/DialoguePrompt.h"
#else
s32 TryOpenDialogueWindow(void*, s32, s32, s32, s32, s32, s32, s32);
#endif
void ResetChoiceMenu(FacilityMenu*);
#ifndef AWL_HOST
void TryOpenChoiceMenu(FacilityMenu*, s32, s32, const void*, s32, s32, s32, f32, f32);
void PositionChoiceMenuAboveAnchor(FacilityMenu*, const MenuPosition*);
#endif

static inline void* Messages() {
    return gMessageBank;
}

void OpenMiniLivingMenu(MiniObjectFacility* self) {
    s32 message = PrepareFacilityDialogue(self, facilityInteractionConfigs[FACILITY_KIND(self)].argument);
#ifdef AWL_HOST
    const u8* text = GetMessageText(Messages(), 0x33, message);
#else
    void* text = GetMessageText(Messages(), 0x33, message);
#endif
    FACILITY_MENU(self) = new ("ObjectFacility.cpp", 0x45F) FacilityMenu;
    TryOpenChoiceMenu(FACILITY_MENU(self), 0, CountMessageLines(text), text, 0, 1, 0, 0.0f, 0.0f);
    MenuPosition pos = {0.0f, 50.0f};
#ifdef AWL_HOST
    PositionChoiceMenuAboveAnchor(self->menu, pos);
#else
    PositionChoiceMenuAboveAnchor(FACILITY_MENU(self), &pos);
#endif
}

static inline void FormatText(MessageFormat* format, MessageBuffer* text, const void* source) {
    MessageBuffer temp;
    ConstructSizedTemporaryTextBuffer(&temp, MeasureFormattedMessageBytes(format, source));
    AssignTemporaryTextMessage(text, FormatMessageIntoBuffer(format, GetTextBufferData(&temp), source));
    DestroyTemporaryTextBuffer(&temp, -1);
}

static inline void ClearFormat(MessageFormat* format) {
    if (format) {
        format->vtable = lbl_1_data_7AAC;
    }
}

void OpenMiniFacilityOptionsMenu(MiniObjectFacility* self) {
    s32 choice = 0;
    MessageFormat format;
    ConstructMessageFormatter(&format);
    MessageBuffer text;
    ConstructTemporaryTextBuffer(&text);
    FacilityMenu* menu = FACILITY_MENU(self);
    if (menu != NULL) {
#ifdef AWL_HOST
        choice = menu->result;
#else
        choice = menu->choice;
#endif
    }
    void* resources = Messages();
    s32 argument = facilityInteractionConfigs[FACILITY_KIND(self)].argument;
#ifdef AWL_HOST
    const u8* pattern = GetMessageText(resources, 0x33, FillFacilityMenuOptions(self, argument, &format));
#else
    void* pattern = GetMessageText(resources, 0x33, FillFacilityMenuOptions(self, argument, &format));
#endif
    FormatText(&format, &text, pattern);
    if (FACILITY_MENU(self) == NULL) {
        FACILITY_MENU(self) = new ("ObjectFacility.cpp", 0x604) FacilityMenu;
    } else {
        ResetChoiceMenu(FACILITY_MENU(self));
    }
    TryOpenChoiceMenu(FACILITY_MENU(self), 0, CountMessageLines(GetTextBufferData(&text)),
                GetTextBufferData(&text), choice, 1, 0, 0.0f, 0.0f);
    MenuPosition pos = {0.0f, 50.0f};
#ifdef AWL_HOST
    PositionChoiceMenuAboveAnchor(self->menu, pos);
#else
    PositionChoiceMenuAboveAnchor(FACILITY_MENU(self), &pos);
#endif
    DestroyTemporaryTextBuffer(&text, -1);
    ClearFormat(&format);
}

extern const s32 facilityItemBoxChoices[4];

static inline s32 GetFacilityItem(s32 selection) {
#ifdef AWL_HOST
    return FacilityBoxItem(selection);
#else
    typedef Method1<4, 0x24, s32, s32> Inventory;
    Inventory& inventory = Field<Inventory>(gSaveGame, 0x118C8);
    u32 i = 0;
    s32 count = 0;
    for (; i < 4; ++i) {
        if (inventory.Invoke(facilityItemBoxChoices[i]) && count++ == selection) {
            return facilityItemBoxChoices[i];
        }
    }
    return 0;
#endif
}

static inline s32 CountFacilityItems() {
    s32 count = 0;
    while (GetFacilityItem(count) != 0) {
        ++count;
    }
    return count;
}

void OpenMiniItemBoxMenu(MiniObjectFacility* self) {
    MessageFormat format;
    ConstructMessageFormatter(&format);
    MessageBuffer text;
    ConstructTemporaryTextBuffer(&text);
    void* resources = Messages();
    s32 argument = facilityInteractionConfigs[FACILITY_KIND(self)].argument;
#ifdef AWL_HOST
    const u8* pattern = GetMessageText(resources, 0x33, FillFacilityMenuOptions(self, argument, &format));
#else
    void* pattern = GetMessageText(resources, 0x33, FillFacilityMenuOptions(self, argument, &format));
#endif
    FormatText(&format, &text, pattern);
    FACILITY_MENU(self) = new ("ObjectFacility.cpp", 0x764) FacilityMenu;
    s32 count = CountFacilityItems();
    TryOpenChoiceMenu(FACILITY_MENU(self), 0, count, GetTextBufferData(&text), 0, 1, 0, 0.0f,
                0.0f);
    MenuPosition pos = {0.0f, 50.0f};
#ifdef AWL_HOST
    PositionChoiceMenuAboveAnchor(self->menu, pos);
#else
    PositionChoiceMenuAboveAnchor(FACILITY_MENU(self), &pos);
#endif
    TryOpenDialogueWindow(gDialogTask, 1, 0x33, 0x9F, -1, 0x70, 1, 0);
    DestroyTemporaryTextBuffer(&text, -1);
    ClearFormat(&format);
}
}
