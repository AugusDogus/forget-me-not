#include "game/AssetRow.h"
#include "game/Field.h"
#ifdef AWL_HOST
#include "game/Agc.h"
#include "game/FileManager.h"
#include "sdk/modules.h"
#include "wlp1/StatusBook.h"
#endif

struct AgcHeader;
struct AgcFrame;
struct TexturePalette;
struct FileManager;
struct DiaryPage;
struct DestructorEntry;

struct CalendarText {
    u32* table;
    u32 capacity;
    u8* buffer;
};

struct CalendarCell {
    CalendarText text;
    Assets::Sprite marker, holiday, market;
    u32 flags;
};

struct MenuTransition {
    s32 current, next, status;
    s32 arguments[3];
};

#ifndef AWL_HOST
struct AssetsMenu {
    u8 data[0x3B5C];
    s32 state, top, count, tab;
    MenuTransition transition;
    u8 finished;
};
#endif

extern "C" {
void RenderDiaryPage(DiaryPage*);
#ifndef AWL_HOST
void SelectAssetsMenuTab(AssetsMenu*, s32);
#endif
void DestroyConsoleAgc(void*, s32);
void* RegisterConsoleModuleDestructor(void*, void (*)(void*, s32), DestructorEntry*);
void UnblockSystemReset();
void OnMenuGraphicsLoaded();
void ConstructConsoleItem(Assets::Sprite*, Agc*, u16, u16, u8, AgcFrame*);
void ConstructTemporaryTextBuffer(CalendarText*);
Agc* ConstructAgcResource(Agc*);
void SetAgcResources(Agc*, AgcHeader*, TexturePalette*);
void* LoadManagedFile(FileManager*, const char*);
void LoadDisplayTexturePalette(TexturePalette**, const char*);
extern DestructorEntry lbl_2_bss_320;
extern Agc calendarGraphics;
extern AgcHeader* diaryHeader;
extern TexturePalette* diaryTextures;
extern DestructorEntry lbl_2_bss_358;
extern Agc lbl_2_bss_364;
extern TexturePalette* calendarDayTextures;
extern AgcHeader* assetsHeader;
extern TexturePalette* assetsTextures;
extern DestructorEntry lbl_2_bss_388;
extern Agc assetsGraphics;
extern AgcHeader* saveLoadHeader;
extern TexturePalette* saveLoadTextures;
extern Agc saveLoadGraphics;
extern void* gRuntimeState;
extern FileManager* gFilesAlias;

CalendarCell* ConstructCalendarCell(CalendarCell* self) {
    ConstructTemporaryTextBuffer(&self->text);
    ConstructConsoleItem(&self->marker, NULL, 0, 0, 0, NULL);
    ConstructConsoleItem(&self->holiday, NULL, 0, 0, 0, NULL);
    ConstructConsoleItem(&self->market, NULL, 0, 0, 0, NULL);
    Field<s32>(self, 0x408) = 0;
    return self;
}

void InitializeCalendarAgc() {
    RegisterConsoleModuleDestructor(ConstructAgcResource(&calendarGraphics), &DestroyConsoleAgc, &lbl_2_bss_320);
}

void LoadRecordsScreenGraphics() {
    if (!diaryHeader) {
        diaryHeader = static_cast<AgcHeader*>(LoadManagedFile(gFilesAlias, "diary.agc"));
        LoadDisplayTexturePalette(&diaryTextures, "diary.tpl");
        SetAgcResources(&lbl_2_bss_364, diaryHeader, diaryTextures);
        if (!calendarDayTextures) {
            LoadDisplayTexturePalette(&calendarDayTextures, "calender_day.tpl");
        }
    }
}

s32 DrawDiaryPage(DiaryPage* self, u32) {
    RenderDiaryPage(self);
    return 0;
}

u8 GetRecordsScreenResult(DiaryPage* self, MenuTransition* result) {
    if (result) {
        Field<s32>(result, 0) = Field<s32>(self, 0x228);
        Field<s32>(result, 4) = Field<s32>(self, 0x22C);
        Field<s32>(result, 8) = Field<s32>(self, 0x230);
        Field<s32>(result, 0xC) = Field<s32>(self, 0x234);
        Field<s32>(result, 0x10) = Field<s32>(self, 0x238);
        Field<s32>(result, 0x14) = Field<s32>(self, 0x23C);
    }
    return Field<u8>(self, 0x240);
}

void InitializeRecordsScreenAgc() {
    RegisterConsoleModuleDestructor(ConstructAgcResource(&lbl_2_bss_364), &DestroyConsoleAgc, &lbl_2_bss_358);
}

void LoadAssetsMenuGraphics() {
    if (!assetsHeader) {
        assetsHeader = static_cast<AgcHeader*>(LoadManagedFile(gFilesAlias, "assets2.agc"));
        LoadDisplayTexturePalette(&assetsTextures, "assets2.tpl");
        SetAgcResources(&assetsGraphics, assetsHeader, assetsTextures);
        OnMenuGraphicsLoaded();
    }
}

#ifdef AWL_HOST
u8 GetAssetsMenuResult(StatusBook::Menu* self, StatusBook::Result* result) {
    if (result) *result = self->result;
    return self->finished;
}
#else
u8 GetAssetsMenuResult(AssetsMenu* self, MenuTransition* result) {
    if (result) {
        Field<s32>(result, 0) = Field<s32>(self, 0x3B6C);
        Field<s32>(result, 4) = Field<s32>(self, 0x3B70);
        Field<s32>(result, 8) = Field<s32>(self, 0x3B74);
        Field<s32>(result, 0xC) = Field<s32>(self, 0x3B78);
        Field<s32>(result, 0x10) = Field<s32>(self, 0x3B7C);
        Field<s32>(result, 0x14) = Field<s32>(self, 0x3B80);
    }
    return Field<u8>(self, 0x3B84);
}

void ChangeAssetsMenuTab(AssetsMenu* self, s32 delta) {
    s32 tab = self->tab + delta;
    if (tab < 0) {
        tab = 4;
    }
    if (tab >= 5) {
        tab = 0;
    }
    SelectAssetsMenuTab(self, tab);
}
#endif

void InitializeAssetsMenuAgc() {
    RegisterConsoleModuleDestructor(ConstructAgcResource(&assetsGraphics), &DestroyConsoleAgc, &lbl_2_bss_388);
}

void LoadCardMenuGraphics() {
    if (!saveLoadHeader) {
#ifdef AWL_HOST
        saveLoadHeader = static_cast<AgcHeader*>(gFiles->Load("save_load2.agc"));
        saveLoadTextures = static_cast<TexturePalette*>(gFiles->Load("save_load2.tpl"));
        saveLoadGraphics.Set(saveLoadHeader, saveLoadTextures->Unpack());
#else
        saveLoadHeader = static_cast<AgcHeader*>(LoadManagedFile(gFilesAlias, "save_load2.agc"));
        LoadDisplayTexturePalette(&saveLoadTextures, "save_load2.tpl");
        SetAgcResources(&saveLoadGraphics, saveLoadHeader, saveLoadTextures);
#endif
        OnMenuGraphicsLoaded();
    }
}
}

#include "wlp1/CardMenu.h"

extern "C" {
void InitializeCardChannelLayout(CardMenuScreen*, CardChannelWidget*, s32);
#ifdef AWL_HOST
void UpdateConsoleItemAnimation(ConsoleItem*);
void CenterConsoleLabel(MenuTextLabel*);
#else
void UpdateConsoleItemAnimation(IconPicture*);
void CenterConsoleLabel(IconLabel*);
#endif

bool GetCardMenuResult(CardMenuScreen* self, ConsoleMovie::Transition* result) {
    if (result) {
        *result = self->transition;
    }
    return self->finished;
}

void UpdateCardMenuCursor(CardMenuScreen* self) {
    UpdateConsoleItemAnimation(&self->cursor);
}

s32 BeginCardMenuSelection(CardMenuScreen* self) {
    SetMenuLabelText(&self->title, GetMessageText(gMessageBank, 0x41, 0x11D));
    CenterConsoleLabel(&self->title);
    InitializeCardChannelLayout(self, &self->channels[0], 0);
    InitializeCardChannelLayout(self, &self->channels[1], 1);
    self->selected = false;
    return CardMenuScreen::ProbeChannels;
}

s32 ShowCardMenuChannels(CardMenuScreen* self) {
    UnblockSystemReset();
#ifdef AWL_HOST
    SelectCardChannel(self, AwlCardChannel());
#else
    SelectCardChannel(self, Field<s32>(gRuntimeState, 0x394));
#endif
    self->selected = false;
    return CardMenuScreen::SelectChannel;
}

void RecordCardMenuMountResult(CardMenuScreen* self, s32, s32 result) {
    if (result != CardErrors::Busy) {
        self->mounted = true;
        self->mountResult = result;
    }
}
}

typedef void (*ModuleInitializer)();
__declspec(section ".ctors") extern ModuleInitializer const init_fn_2_30D00 = InitializeCalendarAgc;
__declspec(section ".ctors") extern ModuleInitializer const init_fn_2_31A54 = InitializeRecordsScreenAgc;
__declspec(section ".ctors") extern ModuleInitializer const init_fn_2_35A3C = InitializeAssetsMenuAgc;

MenuAnchor::MenuAnchor() {}

void MenuAnchor::GetPosition(MenuPoint& point) {
    point.x = x;
    point.y = y;
}

void MenuAnchor::SetPosition(MenuPoint& point) {
    x = point.x;
    y = point.y;
}

namespace Assets {
Row::Row() : label(1), visible(7) {}

Row::~Row() {}
} // namespace Assets
