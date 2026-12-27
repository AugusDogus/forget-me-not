#include "game/Field.h"
#ifdef AWL_HOST
#include "wlp1/Calendar.h"
#include "wlp1/StallMenu.h"
#include "wlp1/ToolShelf.h"
#endif

struct Agc;
struct AgcHeader;
struct AgcFrame;
struct TexturePalette;
struct FileManager;
struct DestructorEntry;

namespace {
struct Transition {
    s32 scene, mode, status;
    s32 first, second, third;
};

struct MessageBuffer {
    void* vtable;
    u32 capacity;
    u8* data;
};

#ifndef AWL_HOST
struct StallMenuSlot {
    u8 icon[0x154];
    u8 marker[0x154];
    u8 pending;
    u8 visible;
};
#endif
}

extern "C" {
void __dl__FPv(void*);
#ifndef AWL_HOST
void OpenStallSelectionDialog(void*);
#endif
void DestroyConsoleAgc(void*, s32);
void* RegisterConsoleModuleDestructor(void*, void (*)(void*, s32), DestructorEntry*);
void OnMenuGraphicsLoaded();
void ReleaseAlternateMenuGraphics();
void ConstructConsoleItem(void*, Agc*, u16, u16, u8, AgcFrame*);
void DestroyConsoleItem(void*, s16);
void UpdateConsoleItemAnimation(void*);
void ShowClippedLabel(void*);
void SetClippedLabelItem(void*, s32);
#ifdef AWL_HOST
void SetMenuCaptionName(NamedLabel*, const MenuTextBuffer*);
#else
void SetMenuCaptionName(void*, const MessageBuffer*);
#endif
void ApplyMenuCaptionName(void*);
void UpdateMenuArrowAnimation(void*);
const u8* GetMessageText(void*, u32, u32);
MessageBuffer* ConstructTemporaryTextBufferFromMessage(MessageBuffer*, const u8*);
void DestroyTemporaryTextBuffer(MessageBuffer*, s16);
Agc* ConstructAgcResource(Agc*);
void SetAgcResources(Agc*, AgcHeader*, TexturePalette*);
AgcHeader* LoadManagedFile(FileManager*, const char*);
void ReleaseManagedFile(FileManager*, void*);
void LoadDisplayTexturePalette(TexturePalette**, const char*);
void CloseDisplayTexturePalette(TexturePalette**);
extern AgcHeader* seedShelfHeader;
extern DestructorEntry lbl_2_bss_25C;
extern Agc seedShelfGraphics;
extern TexturePalette* seedShelfTextures;
extern AgcHeader* toolShelfHeader;
extern TexturePalette* toolShelfTextures;
extern DestructorEntry lbl_2_bss_288;
#ifndef AWL_HOST
extern Agc toolShelfGraphics;
#endif
extern AgcHeader* feedBoxHeader;
extern DestructorEntry lbl_2_bss_2AC;
extern Agc feedBoxGraphics;
extern TexturePalette* feedBoxTextures;
extern AgcHeader* feedBoxIconHeader;
extern DestructorEntry lbl_2_bss_2D4;
extern Agc lbl_2_bss_2E0;
extern TexturePalette* feedBoxIconTextures;
extern AgcHeader* alarmHeader;
extern DestructorEntry lbl_2_bss_2FC;
extern Agc alarmGraphics;
extern TexturePalette* lbl_2_bss_31C;
extern AgcHeader* calendarHeader;
extern TexturePalette* calendarTextures;
extern s32 lbl_2_bss_348;
extern FileManager* gFilesAlias;
extern void* gMessageBank;

void LoadSeedShelfGraphics() {
    if (!seedShelfHeader) {
        seedShelfHeader = LoadManagedFile(gFilesAlias, "seedshelf2.agc");
        LoadDisplayTexturePalette(&seedShelfTextures, "seedshelf2.tpl");
        SetAgcResources(&seedShelfGraphics, seedShelfHeader, seedShelfTextures);
        OnMenuGraphicsLoaded();
    }
}

#ifdef AWL_HOST
u8 GetSeedShelfResult(SeedShelf* menu, ShelfResult* result) {
    if (result) *result = menu->result;
    return menu->finished;
}

void UpdateSeedShelfLabelAnimation(SeedShelf* shelf) {
    UpdateConsoleItemAnimation(&shelf->label);
}
#else
u8 GetSeedShelfResult(void* menu, Transition* result) {
    if (result != NULL) {
        Field<s32>(result, 0) = Field<s32>(menu, 0x21E4);
        Field<s32>(result, 4) = Field<s32>(menu, 0x21E8);
        Field<s32>(result, 8) = Field<s32>(menu, 0x21EC);
        Field<s32>(result, 0xC) = Field<s32>(menu, 0x21F0);
        Field<s32>(result, 0x10) = Field<s32>(menu, 0x21F4);
        Field<s32>(result, 0x14) = Field<s32>(menu, 0x21F8);
    }
    return Field<u8>(menu, 0x21FC);
}

void UpdateSeedShelfLabelAnimation(u8* shelf) {
    UpdateConsoleItemAnimation(shelf + 0x12E8);
}
#endif

void InitializeSeedShelfAgc() {
    RegisterConsoleModuleDestructor(ConstructAgcResource(&seedShelfGraphics), &DestroyConsoleAgc, &lbl_2_bss_25C);
}

void LoadToolShelfGraphics() {
    if (!toolShelfHeader) {
        toolShelfHeader = LoadManagedFile(gFilesAlias, "toolshelf.agc");
        LoadDisplayTexturePalette(&toolShelfTextures, "toolshelf.tpl");
        SetAgcResources(&toolShelfGraphics, toolShelfHeader, toolShelfTextures);
        OnMenuGraphicsLoaded();
    }
}

#ifdef AWL_HOST
u8 GetToolShelfResult(ToolShelf* menu, ShelfResult* result) {
    if (result) *result = menu->result;
    return menu->closed;
}

void UpdateToolShelfArrows(ToolShelf* shelf) {
    UpdateMenuArrowAnimation(&shelf->left);
    UpdateMenuArrowAnimation(&shelf->right);
}

void ShowToolShelfCaption(ToolShelf* shelf, s32 item) {
    NamedLabel& label = shelf->cursor;
    if (item) {
        SetClippedLabelItem(&label, item);
    } else {
        TemporaryMenuText text(GetMessageText(gMessageBank, 0x41, 0x40));
        SetMenuCaptionName(&label, &text);
        ApplyMenuCaptionName(&label);
    }
    label.enabled = true;
    ShowClippedLabel(&label);
}
#else
u8 GetToolShelfResult(void* menu, Transition* result) {
    if (result != NULL) {
        Field<s32>(result, 0) = Field<s32>(menu, 0x1918);
        Field<s32>(result, 4) = Field<s32>(menu, 0x191C);
        Field<s32>(result, 8) = Field<s32>(menu, 0x1920);
        Field<s32>(result, 0xC) = Field<s32>(menu, 0x1924);
        Field<s32>(result, 0x10) = Field<s32>(menu, 0x1928);
        Field<s32>(result, 0x14) = Field<s32>(menu, 0x192C);
    }
    return Field<u8>(menu, 0x1930);
}

void UpdateToolShelfArrows(u8* shelf) {
    UpdateMenuArrowAnimation(shelf + 0x10D4);
    UpdateMenuArrowAnimation(shelf + 0x1264);
}

void ShowToolShelfCaption(u8* shelf, s32 item) {
    if (item) {
        SetClippedLabelItem(shelf + 0xE50, item);
    } else {
        MessageBuffer text;
        ConstructTemporaryTextBufferFromMessage(&text, GetMessageText(gMessageBank, 0x41, 0x40));
        SetMenuCaptionName(shelf + 0xE50, &text);
        ApplyMenuCaptionName(shelf + 0xE50);
        DestroyTemporaryTextBuffer(&text, -1);
    }
    Field<s8>(shelf, 0x10A5) = 1;
    ShowClippedLabel(shelf + 0xE50);
}
#endif

void InitializeToolShelfAgc() {
    RegisterConsoleModuleDestructor(ConstructAgcResource(&toolShelfGraphics), &DestroyConsoleAgc, &lbl_2_bss_288);
}

#ifdef AWL_HOST
void SelectStall(BarnMenu* menu, BarnButton*) {
    OpenStallSelectionDialog(menu);
}
#else
StallMenuSlot* ConstructStallMenuSlot(StallMenuSlot* slot) {
    ConstructConsoleItem(slot->icon, NULL, 0, 0, 0, NULL);
    ConstructConsoleItem(slot->marker, NULL, 0, 0, 0, NULL);
    Field<s8>(slot, 0x2A8) = 0;
    Field<s8>(slot, 0x2A9) = 0;
    return slot;
}

void SelectStall(void* menu) {
    OpenStallSelectionDialog(menu);
}

StallMenuSlot* DestroyStallMenuSlot(StallMenuSlot* slot, s16 deleteFlag) {
    if (slot) {
        DestroyConsoleItem(slot->marker, -1);
        DestroyConsoleItem(slot->icon, -1);
        if (deleteFlag > 0) {
            __dl__FPv(slot);
        }
    }
    return slot;
}

#endif
void LoadStallMenuGraphics() {
    if (!feedBoxHeader) {
        feedBoxHeader = LoadManagedFile(gFilesAlias, "feedbox2.agc");
        LoadDisplayTexturePalette(&feedBoxTextures, "feedbox2.tpl");
        SetAgcResources(&feedBoxGraphics, feedBoxHeader, feedBoxTextures);
        feedBoxIconHeader = LoadManagedFile(gFilesAlias, "commonicon_ro.agc");
        LoadDisplayTexturePalette(&feedBoxIconTextures, "commonicon_ro.tpl");
        SetAgcResources(&lbl_2_bss_2E0, feedBoxIconHeader, feedBoxIconTextures);
        OnMenuGraphicsLoaded();
    }
}

#ifdef AWL_HOST
u8 GetStallMenuResult(BarnMenu* menu, Transition* result) {
    if (result) {
        result->scene = menu->action;
        result->mode = menu->next;
        result->status = menu->field1B94;
        result->first = menu->timer;
        result->second = menu->field1B9C;
        result->third = menu->field1BA0;
    }
    return menu->finished;
}

void UpdateStallMenuCursor(BarnMenu* menu) {
    UpdateConsoleItemAnimation(&menu->cursor);
}
#else
u8 GetStallMenuResult(void* menu, Transition* result) {
    if (result != NULL) {
        Field<s32>(result, 0) = Field<s32>(menu, 0x1B8C);
        Field<s32>(result, 4) = Field<s32>(menu, 0x1B90);
        Field<s32>(result, 8) = Field<s32>(menu, 0x1B94);
        Field<s32>(result, 0xC) = Field<s32>(menu, 0x1B98);
        Field<s32>(result, 0x10) = Field<s32>(menu, 0x1B9C);
        Field<s32>(result, 0x14) = Field<s32>(menu, 0x1BA0);
    }
    return Field<u8>(menu, 0x1BA4);
}

void UpdateStallMenuCursor(u8* menu) {
    UpdateConsoleItemAnimation(menu + 0x378);
}
#endif

void InitializeStallMenuGraphics() {
    RegisterConsoleModuleDestructor(ConstructAgcResource(&feedBoxGraphics), &DestroyConsoleAgc, &lbl_2_bss_2AC);
    RegisterConsoleModuleDestructor(ConstructAgcResource(&lbl_2_bss_2E0), &DestroyConsoleAgc, &lbl_2_bss_2D4);
}

void LoadAlarmMenuGraphics() {
    if (!alarmHeader) {
        alarmHeader = LoadManagedFile(gFilesAlias, "alarm.agc");
        LoadDisplayTexturePalette(&lbl_2_bss_31C, "alarm.tpl");
        SetAgcResources(&alarmGraphics, alarmHeader, lbl_2_bss_31C);
        OnMenuGraphicsLoaded();
    }
}

void ReleaseAlarmMenuGraphics() {
    if (alarmHeader) {
        CloseDisplayTexturePalette(&lbl_2_bss_31C);
        ReleaseManagedFile(gFilesAlias, alarmHeader);
        lbl_2_bss_31C = NULL;
        alarmHeader = NULL;
    }
    ReleaseAlternateMenuGraphics();
}

#ifndef AWL_HOST
u8 GetAlarmMenuResult(void* menu, Transition* result) {
    if (result) {
        *result = Field<Transition>(menu, 0xC40);
    }
    return Field<u8>(menu, 0xC58);
}

void RefreshAlarmToggle(u8* menu) {
    u8 enabled = menu[0xC3C];
    if (enabled) {
        menu[0x360] = 1;
        menu[0x4EC] = 1;
        menu[0x570] = 0;
    } else {
        menu[0x360] = 0;
        menu[0x4EC] = 0;
        menu[0x570] = 1;
    }
}
#endif

void InitializeAlarmMenuAgc() {
    RegisterConsoleModuleDestructor(ConstructAgcResource(&alarmGraphics), &DestroyConsoleAgc, &lbl_2_bss_2FC);
}

void ReleaseCalendarGraphics() {
    if (calendarTextures) {
        CloseDisplayTexturePalette(&calendarTextures);
        calendarTextures = NULL;
    }
    if (calendarHeader) {
        ReleaseManagedFile(gFilesAlias, calendarHeader);
        calendarHeader = NULL;
    }
    lbl_2_bss_348 = 0;
    ReleaseAlternateMenuGraphics();
}

#ifdef AWL_HOST
u8 GetCalendarResult(CalendarScreen* menu, CalendarResult* result) {
    if (result) *result = menu->result;
    return menu->closed;
}
#else
u8 GetCalendarResult(void* menu, Transition* result) {
    if (result) {
        *result = Field<Transition>(menu, 0x2EB8);
    }
    return Field<u8>(menu, 0x2EB4);
}
#endif
}

typedef void (*ModuleInitializer)();
__declspec(section ".ctors") extern ModuleInitializer const init_fn_2_29840 = InitializeSeedShelfAgc;
__declspec(section ".ctors") extern ModuleInitializer const init_fn_2_2BDC4 = InitializeToolShelfAgc;
__declspec(section ".ctors") extern ModuleInitializer const init_fn_2_2D4A8 = InitializeStallMenuGraphics;
__declspec(section ".ctors") extern ModuleInitializer const init_fn_2_2F02C = InitializeAlarmMenuAgc;
