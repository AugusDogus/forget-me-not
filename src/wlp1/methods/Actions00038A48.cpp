#include "game/ConsoleDream.h"
#include "game/ConsoleItem.h"
#include "game/Field.h"
#include "game/FileManager.h"
#include "game/FrameSelection.h"
#include "game/GameTime.h"
#include "game/MemoryCards.h"
#include "game/MenuAnchor.h"
#include "game/RoomActors.h"
#include "game/SaveDataManager.h"

struct SoundManager;
struct DialogTask;
struct DestructorEntry;

struct MenuCaption {
    u8 data[0x98];
};

#ifdef AWL_HOST
#include "wlp1/CardConsole.h"
namespace CardConsole {
typedef CardChannelWidget Channel;
}
#else
namespace CardConsole {
struct Dialog {
    u8 field00[0xC];
    s32 state;
};

struct Channel {
    ConsoleItem icon;
    ConsoleItem highlight;
    MenuAnchor anchor;
    MenuCaption name;
    bool present;
};

struct Slot {
    ConsoleItem panel;
    MenuCaption player;
    MenuCaption chapter;
    MenuCaption farm;
    MenuCaption year;
    MenuCaption season;
    MenuCaption day;
    MenuCaption time;
};

struct Menu : Task {
    Dialog* dialog;
    u8 views[0x3160 - 0x50];
    MemoryCards::Manager* cards;
    SaveDataManager* file;
    SoundManager* sound;
    s32 phase;
    s32 mode;
    s32 state;
    s32 selection;
    s32 channel;
    s32 slot;
    u16 changes;
    u16 changedChannels;
    ConsoleMovie::Transition next;
    bool finished;
    s32 transferred;
    s32 total;
};
} // namespace CardConsole
#endif

#ifdef AWL_HOST
#include "wlp1/SystemScreens.h"
#else
namespace TitleScreen {
struct Screen : Task {
    ConsoleItem logo;
    ConsoleItem subtitle;
    ConsoleItem cursor;
    MenuCaption first;
    MenuCaption second;
    MenuAnchor options[2];
    SoundManager* sound;
    void* scene;
    void* overlay;
    s32 state;
    s32 option;
    s32 idleFrames;
    bool finished;
    ConsoleMovie::Transition next;
};
} // namespace TitleScreen

namespace ConsoleLogo {
struct Screen : Task {
    ConsoleItem sprite;
    SoundManager* sound;
    s32 state;
    s32 logo;
    s64 started;
    bool finished;
    ConsoleMovie::Transition next;
};
} // namespace ConsoleLogo
#endif

#ifdef AWL_HOST
#include "game/SaveGame.h"
#else
namespace ConsoleDream {
struct SaveData {
    u8 field00[0x11C9C];
    GameTime wake;
};
} // namespace ConsoleDream
#endif

extern "C" {
void __dl__FPv(void*);
void UpdateCardTransferProgress(CardConsole::Menu*, s32, s8);
s32 SelectCardSaveSlot(CardConsole::Menu*, s32);
void LoadLogoSprite(ConsoleLogo::Screen*, s32);
s32 GetMemoryCardTransferredBytes(const MemoryCards::Manager*, s32);
s32 LoadSaveSlotData(SaveDataManager*, s32);
s32 ReadSaveFileHeader(SaveDataManager*);
#ifdef AWL_HOST
void DestroyConsoleAgc(void*, s32);
void* RegisterConsoleModuleDestructor(void*, void (*)(void*, s32), DestructorEntry*);
#else
void DestroyConsoleAgc(Agc*, s16);
void RegisterConsoleModuleDestructor(Agc*, void (*)(Agc*, s16), DestructorEntry*);
#endif
void UnblockSystemReset();
u32 GetGameTimeSecond(const GameTime*);
bool RoundGameTimeUpToMinute(GameTime*);
void AddGameTimeSeconds(GameTime*, u32);
ConsoleItem* ConstructConsoleItem(ConsoleItem*, Agc*, u16, u16, u8, AgcFrame*);
void DestroyConsoleItem(ConsoleItem*, s16);
void ConfigureConsoleItem(ConsoleItem*, Agc*, u16, u16, u8, AgcFrame*);
void UpdateConsoleItemAnimation(ConsoleItem*);
MenuCaption* ConstructMenuLabel(MenuCaption*, s32);
void DestroyMenuLabel(MenuCaption*, s16);
bool TryOpenDialogueWindow(DialogTask*, s32, s32, u32, s32, s32, s32, void (*)(u32));
s32 PlaySoundEffect(SoundManager*, s32, s32);
Agc* ConstructAgcResource(Agc*);
void SetAgcResources(Agc*, AgcHeader*, TexturePalette*);
void* LoadManagedFile(FileManager*, const char*);
void LoadDisplayTexturePalette(TexturePalette**, const char*);
s32 GetCardTransferByteCount(s32);
extern DestructorEntry lbl_2_bss_3B4;
extern Agc saveLoadGraphics;
extern AgcHeader* titleHeader;
extern TexturePalette* titleTextures;
extern Agc lbl_2_bss_3EC;
extern DestructorEntry lbl_2_bss_408;
extern Agc lbl_2_bss_414;
extern GameTime wakeTime;
extern const u32 lbl_2_data_3410[];
extern AgcKeys<19> saveLoadFrameKeys;
extern FileManager* gFilesAlias;
extern DialogTask* gDialogTask;
#ifndef AWL_HOST
extern ConsoleDream::SaveData* gSaveGame;
#endif
extern SoundManager* gSoundManager;
extern GameTime* gClockAlias;

s32 LoadCardMenuSaveSlot(CardConsole::Menu* self) {
    UnblockSystemReset();
    ReadSaveFileHeader(self->file);
#ifdef AWL_HOST
    if (!LoadSaveSlotData(self->file, self->slot)) {
        // Use the same damaged-file dialog as VerifyCardMenuFile.
        self->dialog->Close();
        self->dialog->Show(0x2B, 0, 0);
        return 0x2F;
    }
#else
    LoadSaveSlotData(self->file, self->slot);
#endif
    return 0x22;
}

s32 FinishCardMenuSlotLoad(CardConsole::Menu* self) {
    self->state = 0x2E;
    return self->state;
}

s32 AdvanceCardMenuSlotWrite(CardConsole::Menu* self) {
    UpdateCardTransferProgress(self, self->channel, 1);
    self->state = 0x27;
    return self->state;
}

s32 HandleCardMenuShutdown(CardConsole::Menu* self) {
    UnblockSystemReset();
    return self->state;
}

s32 BeginCardTransferProgress(CardConsole::Menu* self, s32 channel, s32 total) {
    s32 transferred = GetMemoryCardTransferredBytes(self->cards, channel);
    self->transferred = transferred;
    self->total = total;
    return transferred;
}

u8 HandleCardFileSelection(CardConsole::Menu* self, u32 repeat, u32 pressed) {
    if ((repeat & 0x10000) || (repeat & 8)) {
        PlaySoundEffect(gSoundManager, 1, 0);
        SelectCardSaveSlot(self, self->selection - 1);
    } else if ((repeat & 0x20000) || (repeat & 4)) {
        PlaySoundEffect(gSoundManager, 1, 0);
        SelectCardSaveSlot(self, self->selection + 1);
    }
    if ((pressed & 0x100) || (repeat & 0x100)) {
        PlaySoundEffect(gSoundManager, 3, 0);
        self->slot = self->selection;
        return 1;
    }
    if (pressed & 0x200) {
        PlaySoundEffect(gSoundManager, 2, 0);
        MemoryCards::UnmountMemoryCard(self->cards, self->channel);
        self->state = 0;
    }
    return 0;
}

void SetCardChannelPresence(CardConsole::Menu*, CardConsole::Channel* channel, bool present) {
    if (present) {
        ConfigureConsoleItem(&channel->icon, &saveLoadGraphics, saveLoadFrameKeys.entries[14].root,
                             saveLoadFrameKeys.entries[14].group, saveLoadFrameKeys.entries[14].frame, NULL);
        channel->present = true;
        return;
    }
    ConfigureConsoleItem(&channel->icon, &saveLoadGraphics, saveLoadFrameKeys.entries[13].root,
                         saveLoadFrameKeys.entries[13].group, saveLoadFrameKeys.entries[13].frame, NULL);
    channel->present = false;
}

void OpenCardMenuDialog(CardConsole::Menu* self, u32 message, s32 mode, s32 state, s32) {
    TryOpenDialogueWindow(gDialogTask, 2, 0x29, message, -1, 0x70, mode, NULL);
    self->dialog->state = state;
}

#ifndef AWL_HOST
CardConsole::Slot* ConstructCardMenuSlot(CardConsole::Slot* self) {
    ConstructConsoleItem(&self->panel, NULL, 0, 0, 0, NULL);
    ConstructMenuLabel(&self->player, 1);
    ConstructMenuLabel(&self->chapter, 1);
    ConstructMenuLabel(&self->farm, 1);
    ConstructMenuLabel(&self->year, 1);
    ConstructMenuLabel(&self->season, 1);
    ConstructMenuLabel(&self->day, 1);
    ConstructMenuLabel(&self->time, 1);
    return self;
}

CardConsole::Channel* DestroyCardMenuChannel(CardConsole::Channel* self, s16 deleting) {
    if (self) {
        DestroyMenuLabel(&self->name, -1);
        // The inlined anchor destructor restores its vtable.
        if (&self->anchor) {
            Field<const u32*>(&self->anchor, 4) = lbl_2_data_3410;
        }
        DestroyConsoleItem(&self->highlight, -1);
        DestroyConsoleItem(&self->icon, -1);
        if (deleting > 0) {
            __dl__FPv(self);
        }
    }
    return self;
}

#endif

void InitializeCardMenuAtlas() {
    RegisterConsoleModuleDestructor(ConstructAgcResource(&saveLoadGraphics), &DestroyConsoleAgc,
                                    &lbl_2_bss_3B4);
}

void LoadTitleScreenAssets() {
    if (!titleHeader) {
#ifdef AWL_HOST
        titleHeader = static_cast<AgcHeader*>(gFiles->Load("title.agc"));
        titleTextures = static_cast<TexturePalette*>(gFiles->Load("title.tpl"));
        titleTextures->Unpack();
        lbl_2_bss_3EC.Set(titleHeader, titleTextures);
#else
        titleHeader = static_cast<AgcHeader*>(LoadManagedFile(gFilesAlias, "title.agc"));
        LoadDisplayTexturePalette(&titleTextures, "title.tpl");
        SetAgcResources(&lbl_2_bss_3EC, titleHeader, titleTextures);
#endif
    }
}

u8 GetTitleScreenTransition(TitleScreen::Screen* self, ConsoleMovie::Transition* next) {
    if (next) {
        *next = self->next;
    }
    return self->finished;
}

void UpdateTitleScreenSprite(TitleScreen::Screen* self) {
    UpdateConsoleItemAnimation(&self->cursor);
}

s32 WrapTitleMenuOption(const TitleScreen::Screen*, s32 option, s32 step) {
    option += step;
    if (option >= 2) {
        option = 0;
    }
    if (option < 0) {
        return 1;
    }
    return option;
}

u8 GetLogoScreenTransition(ConsoleLogo::Screen* self, ConsoleMovie::Transition* next) {
    if (next) {
        *next = self->next;
    }
    return self->finished;
}

void InitializeLogoSequence(ConsoleLogo::Screen* self) {
    LoadLogoSprite(self, self->logo);
    self->state = 0;
}

void InitializeLogoAtlas() {
    RegisterConsoleModuleDestructor(ConstructAgcResource(&lbl_2_bss_414), &DestroyConsoleAgc, &lbl_2_bss_408);
}

s32 GetMemoryCardTransferredBytes(const MemoryCards::Manager*, s32 channel) {
    return GetCardTransferByteCount(channel);
}

void RoundDreamClockUpToMinute(ConsoleDream::Sleep*) {
    RoundGameTimeUpToMinute(gClockAlias);
}

void SetDreamWakeMinute(ConsoleDream::Sleep*) {
#ifdef AWL_HOST
    wakeTime = gSaveGame->player.wakeTime;
#else
    wakeTime = gSaveGame->wake;
#endif
    AddGameTimeSeconds(&wakeTime, -GetGameTimeSecond(&wakeTime));
}
}

typedef void (*ModuleInitializer)();
__declspec(section ".ctors") extern ModuleInitializer const init_fn_2_3C838 = InitializeCardMenuAtlas;
__declspec(section ".ctors") extern ModuleInitializer const init_fn_2_3EBCC = InitializeLogoAtlas;

namespace MemoryCards {
Channel::Channel() {
    result = memorySize = sectorSize = 0;
    freeBytes = freeFiles = 0;
    fileNo = writeOffset = readOffset = 0;
    present = open = false;
}
} // namespace MemoryCards

namespace ConsoleDream {
extern "C" {
void FinishResidentActionsForSceneExit(RoomActors*);
void ReleaseDreamMovie(Scene*);
void UpdateDreamSceneExit(Scene*);
void ReleaseDreamCardMenu(Scene*);
void AwaitDreamCardMenu(Scene*);
}

Scene::~Scene() {
    FinishResidentActionsForSceneExit(roomActors);
    ReleaseDreamCardMenu(this);
    ReleaseDreamMovie(this);
}

s32 Scene::Leave() {
    if (cardMenu) {
        AwaitDreamCardMenu(this);
    }
    if (movie) {
        UpdateDreamSceneExit(this);
    }
    return 0;
}
} // namespace ConsoleDream
