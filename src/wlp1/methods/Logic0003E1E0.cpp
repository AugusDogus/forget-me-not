#include "game/FileManager.h"
#include "game/FrameSelection.h"
#include "game/Memory.h"
#include "game/ScreenEffect.h"
#ifdef AWL_HOST
#include "wlp1/SystemScreens.h"
#endif

// The GameCube stores the bus clock frequency in low memory.
#ifdef AWL_HOST
static const volatile u32* const busClock = &__OSBusClock;
#else
static const volatile u32* const busClock = reinterpret_cast<const volatile u32*>(0x800000F8);
#endif

#ifdef AWL_HOST
extern SoundManager* gSoundManager;
#else
extern void* gSoundManager;
#endif
extern void* gFileUpdater;
extern AgcHeader* logoHeader;
extern TexturePalette* logoTextures;
extern Agc lbl_2_bss_414;
extern AgcKeys<3> lbl_2_data_40C8;
extern s64 lbl_2_data_40D8[3];

namespace ConsoleLogo {
#ifndef AWL_HOST
struct SpriteBase {
    u32 field00;
};

struct Sprite : SpriteBase {
    Sprite(Agc* agc = NULL, u16 root = 0, u16 group = 0, u16 frame = 0, void* parent = NULL);
    ~Sprite();
    virtual void Reserved08();
    virtual void Reserved0C();
    virtual void SetDepth(f32);
    u8 data[0x154 - 8];
};

struct Screen : Task {
    Screen();
    virtual ~Screen();
    virtual s32 BeginUpdate(u32);
    virtual s32 Draw(u32);

    Sprite sprite;
    void* sound;
    s32 state;
    s32 logo;
    s64 started;
    bool flag1B8;
    s32 field1BC;
    s32 action;
    s32 field1C4;
    s32 selection;
    s32 field1CC;
    s32 field1D0;
};
#endif

extern "C" {
void ResetMenuAudio();
void SelectFileUpdate(void*, s32);
void StartFileUpdater(void*);
void FinishFileUpdater(void*);
void InitializeLogoSequence(Screen*);
#ifdef AWL_HOST
s32 UpdateLogoScreen(Screen*);
s32 DrawLogoScreenTask();
#else
void ConfigureConsoleItem(Sprite*, Agc*, u16, u16, u16, void*);
#endif
s64 OSGetTime();
}

Screen::Screen()
#ifdef AWL_HOST
    : sprite(NULL), sound(gSoundManager), state(0), logo(0), started(0), finished(false) {
#else
    : sound(gSoundManager), state(0), logo(0), flag1B8(false), field1BC(0x20), action(0x20),
      field1C4(0) {
    selection = field1CC = field1D0 = 0;
#endif
    ResetMenuAudio();
    SelectFileUpdate(gFileUpdater, 0);
    StartFileUpdater(gFileUpdater);
    InitializeLogoSequence(this);
}

Screen::~Screen() {
    FinishFileUpdater(gFileUpdater);
}

#ifdef AWL_HOST
s32 Screen::BeginUpdate(u32) { return UpdateLogoScreen(this); }
s32 Screen::Draw(u32) { return DrawLogoScreenTask(); }
#endif

extern "C" {
void LoadLogoScreenAssets() {
    if (!logoHeader) {
        FileManager* files = FileManager::Instance();
#ifdef AWL_HOST
        logoHeader = static_cast<AgcHeader*>(files->Load("logo.agc"));
        logoTextures = static_cast<TexturePalette*>(files->Load("logo.tpl"));
#else
        logoHeader =
            static_cast<AgcHeader*>(Allocate(files->Size("logo.agc"), "ConsoleLogo.cpp", 110));
        files->Read("logo.agc", logoHeader);
        logoTextures =
            static_cast<TexturePalette*>(Allocate(files->Size("logo.tpl"), "ConsoleLogo.cpp", 114));
        files->Read("logo.tpl", logoTextures);
#endif
        logoTextures->Unpack();
        lbl_2_bss_414.Set(logoHeader, logoTextures);
    }
}

void LoadLogoSprite(Screen* screen, s32 index) {
    ConfigureConsoleItem(&screen->sprite, &lbl_2_bss_414, lbl_2_data_40C8.entries[index].root,
                lbl_2_data_40C8.entries[index].group, lbl_2_data_40C8.entries[index].frame, NULL);
    screen->sprite.SetDepth(16.0f);
}

s32 UpdateLogoDisplayTimer(Screen* screen) {
    s64 elapsed = (OSGetTime() - screen->started) / ((*busClock / 4) / 1000);
    if (elapsed >= lbl_2_data_40D8[screen->logo]) {
        screen->state = 4;
    }
    return 0;
}

s32 AdvanceLogoSequence(Screen* screen) {
    if (!gScreenEffects->fade.IsFading()) {
        ++screen->logo;
        if (screen->logo < 3) {
            LoadLogoSprite(screen, screen->logo);
            screen->state = 0;
        } else {
            screen->state = 6;
        }
    }
    return 0;
}
}
} // namespace ConsoleLogo
