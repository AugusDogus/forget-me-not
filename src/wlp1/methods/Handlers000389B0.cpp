#include "game/SaveDataManager.h"
#include "game/Scene.h"
#include "game/ScreenEffect.h"
#include "wlp1/CardMenu.h"

#ifdef AWL_HOST
#include "wlp1/SystemScreens.h"
typedef TitleScreen::Screen TitleMenuScreen;
typedef ConsoleLogo::Screen LogoScreen;
#else
struct TitleScreen : Task {
    IconPicture logo;
    IconPicture subtitle;
    IconPicture cursor;
    IconLabel first;
    IconLabel second;
    MenuAnchor options[2];
    SoundManager* sound;
    void* scene;
    void* overlay;
    s32 state;
    s32 option;
    s32 idleFrames;
    bool finished;
    s32 field5BC;
    s32 action;
    s32 field5C4;
    s32 selection;
};
typedef TitleScreen TitleMenuScreen;

struct LogoScreen : Task {
    IconPicture sprite;
    SoundManager* sound;
    s32 state;
};
#endif

extern "C" {
void BeforeLogoUpdate();
void BeginLogoFadeIn(LogoScreen*);
s32 AwaitLogoFadeIn(LogoScreen*);
void StartLogoDisplayTimer(LogoScreen*);
s32 UpdateLogoDisplayTimer(LogoScreen*);
void BeginLogoFadeOut(LogoScreen*);
s32 AdvanceLogoSequence(LogoScreen*);
void FinishLogoSequence(LogoScreen*);
s32 QueueLogoSprite(LogoScreen*);
s32 UpdateSaveFileSlot(SaveDataManager*, s32 slot);
bool IsSaveSlotOccupied(SaveDataManager*, s32 slot);
void BlockSystemReset();
void UnblockSystemReset();
void PopMenuSoundGroups();
void RefreshIconGauge(IconGauge*);
s32 PlaySoundEffect(SoundManager*, u16 effect, u32* output);
void RequestSceneChange(SceneController*, s32 scene, bool);
bool IsScreenFading(const ScreenFade*);
s32 GetAsciiKeyFlag(u8 key);
extern ScreenEffectTask* gScreenEffectsAlias;
extern SoundManager* gSoundManager;
extern SceneController* gSceneController;

s32 CheckCardMenuLoadSlot(CardMenuScreen* self) {
    UnblockSystemReset();
    if (IsSaveSlotOccupied(self->file, self->slot)) {
        return CardMenuScreen::LoadSlot;
    }
    self->Show(0xC);
    return CardMenuScreen::WaitEmptySlot;
}

s32 PromptCardMenuSlotOverwrite(CardMenuScreen* self) {
    UnblockSystemReset();
    if (IsSaveSlotOccupied(self->file, self->slot)) {
        self->Show(0x28);
        return CardMenuScreen::WaitOverwrite;
    }
    return CardMenuScreen::PrepareSlotWrite;
}

s32 PrepareCardMenuSlotWrite(CardMenuScreen* self) {
    BlockSystemReset();
    if (GetAsciiKeyFlag(0x5B)) {
        UpdateSaveFileSlot(self->file, self->slot);
        self->Close();
        self->Show(5, self->slot + 1);
        return CardMenuScreen::WaitDialog;
    }
    self->Show(0x16);
    BeginCardTransferProgress(self, self->channel, self->file->size / 0x2000 * 0x2000 + 0x8000);
    UpdateSaveFileSlot(self->file, self->slot);
    return CardMenuScreen::AdvanceSlotWrite;
}

s32 UpdateCardMenuDialog(CardMenuScreen* self, u32 pressed, u32 repeat) {
    UnblockSystemReset();
    if (self->selected) {
        PollCardMenuChanges(self, static_cast<u16>(1 << self->channel));
    } else {
        PollCardMenuChanges(self, 3);
    }
    self->HandleInput(repeat, pressed);
    return self->state;
}

void QueueCardTransferGauge(CardMenuScreen* self, TaskManager* tasks) {
    if (self->active) {
        RefreshIconGauge(&self->gauge);
        self->gauge.Register(tasks);
        self->active = false;
    }
}

u8 HandleCardChannelSelection(CardMenuScreen* self, u32 repeat, u32 pressed) {
    if ((repeat & 0x40000) || (repeat & 1)) {
        PlaySoundEffect(gSoundManager, 1, 0);
        SelectCardChannel(self, 0);
    } else if ((repeat & 0x80000) || (repeat & 2)) {
        PlaySoundEffect(gSoundManager, 1, 0);
        SelectCardChannel(self, 1);
    }
    if ((pressed & 0x100) || (repeat & 0x100)) {
        PlaySoundEffect(gSoundManager, 3, 0);
        self->channel = self->selection;
        return 1;
    }
    if (pressed & 0x200) {
        PlaySoundEffect(gSoundManager, 2, 0);
        self->Close();
        switch (self->mode) {
        case CardMenuScreen::Load:
            self->Queue(0x26, 0, 0);
            break;
        case CardMenuScreen::Save:
            self->Queue(0x27, 0, 0);
            break;
        }
        self->state = CardMenuScreen::WaitDialog;
    }
    return 0;
}

s32 HandleCardMenuFileAttributeError(CardMenuScreen* self, s32 result) {
    s32 state = self->state;
    bool unmount = true;
    switch (result) {
    case CardErrors::Busy:
    case CardErrors::NoCard:
    case CardErrors::NoFile:
    case CardErrors::NoPermission:
    case CardErrors::Fatal:
        self->Close();
        self->Show(0x2A);
        CloseMemoryCardFile(self->cards, self->channel);
        state = CardMenuScreen::WaitDialog;
        unmount = false;
        break;
    }
    if (unmount) {
        MemoryCards::UnmountMemoryCard(self->cards, self->channel);
    }
    return state;
}

s32 AwaitTitleScreenFadeIn(TitleMenuScreen* self) {
    if (!IsScreenFading(&gScreenEffectsAlias->fade)) {
        self->state = 2;
        return 1;
    }
    return 0;
}

s32 FinishTitleScreenFadeOut(TitleMenuScreen* self) {
    if (!IsScreenFading(&gScreenEffectsAlias->fade)) {
        self->finished = true;
        self->state = 6;
#ifdef AWL_HOST
        switch (self->next.arg0) {
#else
        switch (self->selection) {
#endif
        case 2:
            break;
        case 0:
            RequestSceneChange(gSceneController, 0x2B, false);
            PopMenuSoundGroups();
            break;
        case 1:
            RequestSceneChange(gSceneController, 0x2C, false);
            PopMenuSoundGroups();
            break;
        case 3:
            RequestSceneChange(gSceneController, 0x2E, false);
            break;
        }
        return 1;
    }
    return 0;
}

s32 UpdateLogoScreen(LogoScreen* self) {
    bool draw = true;
    BeforeLogoUpdate();
    switch (self->state) {
    case 0:
        BeginLogoFadeIn(self);
        draw = false;
        /* fallthrough */
    case 1:
        AwaitLogoFadeIn(self);
        break;
    case 2:
        StartLogoDisplayTimer(self);
        /* fallthrough */
    case 3:
        UpdateLogoDisplayTimer(self);
        break;
    case 4:
        BeginLogoFadeOut(self);
        /* fallthrough */
    case 5:
        if (static_cast<u8>(AdvanceLogoSequence(self))) {
            draw = false;
        }
        break;
    case 6:
        FinishLogoSequence(self);
        draw = false;
        break;
    default:
        draw = false;
        break;
    }
    if (draw) {
        QueueLogoSprite(self);
    }
    return 0;
}

s32 AwaitLogoFadeIn(LogoScreen* self) {
    if (!IsScreenFading(&gScreenEffectsAlias->fade)) {
        self->state = 2;
        return 1;
    }
    return 0;
}
}
