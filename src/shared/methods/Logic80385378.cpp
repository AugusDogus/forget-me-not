#include "game/Memory.h"
#include "game/Virtual.h"
#include "game/Field.h"
#include "wlp0/states/MiniObjectFacility.h"

struct FacilityEntry {
    s32 kind;
    s32 state;
    s32 argument;
};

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

struct MessageFormat {
    void* vtable;
    u32 args[3][8];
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
extern u8* gSaveGame;
extern u8 lbl_1_data_7AAC[];

s32 PrepareFacilityDialogue(void*, s32);
s32 FillFacilityMenuOptions(void*, s32, MessageFormat*);
void* GetMessageText(void*, s32, s32);
MessageFormat* ConstructMessageFormatter(MessageFormat*);
u32 MeasureFormattedMessageBytes(MessageFormat*, const void*);
void* FormatMessageIntoBuffer(MessageFormat*, void*, const void*);
void* GetTextBufferData(MessageBuffer*);
MessageBuffer* ConstructTemporaryTextBuffer(MessageBuffer*);
MessageBuffer* ConstructSizedTemporaryTextBuffer(MessageBuffer*, u32);
void DestroyTemporaryTextBuffer(MessageBuffer*, s32);
void AssignTemporaryTextMessage(MessageBuffer*, void*);
s32 CountMessageLines(const void*);
s32 TryOpenDialogueWindow(void*, s32, s32, s32, s32, s32, s32, s32);
void ResetChoiceMenu(FacilityMenu*);
void TryOpenChoiceMenu(FacilityMenu*, s32, s32, const void*, s32, s32, s32, f32, f32);
void PositionChoiceMenuAboveAnchor(FacilityMenu*, const MenuPosition*);

static inline void* Messages() {
    return gMessageBank;
}

void OpenMiniLivingMenu(MiniObjectFacility* self) {
    s32 message = PrepareFacilityDialogue(self, facilityInteractionConfigs[Field<s32>(self, 0xD0)].argument);
    void* text = GetMessageText(Messages(), 0x33, message);
    Field<FacilityMenu*>(self, 0xD8) = new ("ObjectFacility.cpp", 0x45F) FacilityMenu;
    TryOpenChoiceMenu(Field<FacilityMenu*>(self, 0xD8), 0, CountMessageLines(text), text, 0, 1, 0, 0.0f, 0.0f);
    MenuPosition pos = {0.0f, 50.0f};
    PositionChoiceMenuAboveAnchor(Field<FacilityMenu*>(self, 0xD8), &pos);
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
    FacilityMenu* menu = Field<FacilityMenu*>(self, 0xD8);
    if (menu != NULL) {
        choice = menu->choice;
    }
    void* resources = Messages();
    s32 argument = facilityInteractionConfigs[Field<s32>(self, 0xD0)].argument;
    void* pattern = GetMessageText(resources, 0x33, FillFacilityMenuOptions(self, argument, &format));
    FormatText(&format, &text, pattern);
    if (Field<FacilityMenu*>(self, 0xD8) == NULL) {
        Field<FacilityMenu*>(self, 0xD8) = new ("ObjectFacility.cpp", 0x604) FacilityMenu;
    } else {
        ResetChoiceMenu(Field<FacilityMenu*>(self, 0xD8));
    }
    TryOpenChoiceMenu(Field<FacilityMenu*>(self, 0xD8), 0, CountMessageLines(GetTextBufferData(&text)),
                GetTextBufferData(&text), choice, 1, 0, 0.0f, 0.0f);
    MenuPosition pos = {0.0f, 50.0f};
    PositionChoiceMenuAboveAnchor(Field<FacilityMenu*>(self, 0xD8), &pos);
    DestroyTemporaryTextBuffer(&text, -1);
    ClearFormat(&format);
}

extern const s32 facilityItemBoxChoices[4];

static inline s32 GetFacilityItem(s32 selection) {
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
    s32 argument = facilityInteractionConfigs[Field<s32>(self, 0xD0)].argument;
    void* pattern = GetMessageText(resources, 0x33, FillFacilityMenuOptions(self, argument, &format));
    FormatText(&format, &text, pattern);
    Field<FacilityMenu*>(self, 0xD8) = new ("ObjectFacility.cpp", 0x764) FacilityMenu;
    s32 count = CountFacilityItems();
    TryOpenChoiceMenu(Field<FacilityMenu*>(self, 0xD8), 0, count, GetTextBufferData(&text), 0, 1, 0, 0.0f,
                0.0f);
    MenuPosition pos = {0.0f, 50.0f};
    PositionChoiceMenuAboveAnchor(Field<FacilityMenu*>(self, 0xD8), &pos);
    TryOpenDialogueWindow(gDialogTask, 1, 0x33, 0x9F, -1, 0x70, 1, 0);
    DestroyTemporaryTextBuffer(&text, -1);
    ClearFormat(&format);
}
}
