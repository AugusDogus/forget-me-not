#include "game/MenuAnchor.h"
#ifdef AWL_HOST
#include "game/MapMenu.h"
#include "game/RucksackWindow.h"
#include "game/ScreenEffect.h"
#include "game/SoundPlayback.h"
typedef RucksackMenu RucksackMenuView;
typedef RucksackMenu RucksackTaskView;
typedef RucksackMenu RucksackWindow;
typedef ModelPreview RucksackPreview;
typedef PairLabel PageLabel;
#else
#include "game/RucksackMenu.h"
#endif

struct Label : MenuWidget {
    virtual ~Label();
    virtual void Render();
    virtual void Draw();
};

struct ScreenFade;

#ifndef AWL_HOST
struct RucksackWindow : RucksackMenuView {
    RucksackPanel left, right;
    RucksackTab tabs[7];
    TabSet categories;
};

struct MapMenu {
    u8 field00[0xD1C];
    MenuPhase state;
    bool finished;
};
#endif

extern "C" {
s32 GetStaminaWarningIconPercent(PlayerStatus*);
bool HasPlayerBeenAwakeFor16Hours(PlayerStatus*);
void SetMenuPageCount(PageLabel*, s32);
void SetMenuPageNumber(PageLabel*, s32);
void PlayPreviewCharacterMotion(RucksackPreview*, s32, f32);
void PlayLowStaminaPreviewEffect(RucksackPreview*);
void PlaySleepyPreviewEffect(RucksackPreview*);
#ifndef AWL_HOST
s32 PlaySoundEffect(SoundManager*, s32, s32);
#endif
#ifndef AWL_HOST
void StartScreenFadeBetweenColors(ScreenFade*, const u32*, const u32*, f32, bool, bool);
#endif
bool IsScreenFading(const ScreenFade*);
extern ScreenFade* gScreenEffectsAlias;
#ifdef AWL_HOST
extern const GXColor rucksackOpenBlack, rucksackFadeEnd;
extern const GXColor rucksackFadeStart, rucksackCloseBlack;
extern const GXColor mapMenuOpenBlack, mapMenuFadeEnd;
extern const GXColor mapMenuFadeStart, mapMenuCloseBlack;
#else
extern u32 lbl_8034ADD0;
extern u32 lbl_8034ADD8;
extern u32 lbl_8034AE50;
extern u32 lbl_8034AE58;
extern u32 lbl_8034CE78;
extern u32 lbl_8034CE7C;
extern u32 lbl_8034CE98;
extern u32 lbl_8034CE9C;
#endif

void RenderMenuLabel(Label* self) {
    self->Draw();
}

static inline RucksackTaskView* Menu(void* self) {
    return static_cast<RucksackTaskView*>(self);
}

void SelectRucksackTab(void* self, RucksackButton*) {
    Menu(self)->SelectTab();
}

void ScrollRucksackTabs(void* self, s32 direction, RucksackButton*) {
    Menu(self)->ScrollTabs(direction);
}

void SelectRucksackItem(void* self, RucksackButton*) {
    Menu(self)->SelectItem();
}

void SelectHeldItem(void* self, RucksackButton*) {
    Menu(self)->SelectHeldItem();
}

void CancelRucksackSelection(void* self, RucksackButton*) {
    Menu(self)->CancelSelection();
}

void PreviousRucksackPage(void* self, RucksackButton*) {
    Menu(self)->PreviousPage();
}

void NextRucksackPage(void* self, RucksackButton*) {
    Menu(self)->NextPage();
}

void FocusRucksackItem(void* self, void* icon, bool selected) {
    Menu(self)->Focus(icon, selected);
}

void ShowRucksackHelp(void* self, RucksackButton*) {
    Menu(self)->ShowHelp();
}

static inline MenuPhase& Phase(RucksackMenuView* menu) {
    return menu->phase;
}

s32 BeginRucksackMenuUpdate(RucksackMenuView* self, u32) {
    bool draw = true;
    self->UpdateWidgets();
    switch (Phase(self)) {
    case StartFadeIn:
        self->FadeIn();
        draw = false;
        /* fallthrough */
    case FadingIn:
        self->WaitFadeIn();
        break;
    case StartInput:
        self->BeginSelection();
        /* fallthrough */
    case Input:
        self->UpdateSelectionInput();
        break;
    case StartFadeOut:
        self->FadeOut();
        /* fallthrough */
    case FadingOut:
        if (self->Finish()) {
            draw = false;
        }
        break;
    case Closing:
#ifdef AWL_HOST
        self->closing = true;
#else
        self->SetClosing();
#endif
        draw = false;
        break;
    default:
        draw = false;
        break;
    }
    if (draw) {
        self->DrawWidgets();
    }
    self->UpdatePageNumber();
    return 0;
}

static inline void PlayWarning(RucksackMenuView* menu, void (*effect)(RucksackPreview*), s32 motion) {
    effect(&menu->model);
    f32 speed = 0.5f;
    PlayPreviewCharacterMotion(&menu->model, motion, speed);
}

u8 TryPlayRucksackFatigueWarning(RucksackMenuView* self) {
    if (HasPlayerBeenAwakeFor16Hours(self->player)) {
        PlayWarning(self, PlaySleepyPreviewEffect, 0x13);
        return 1;
    }
    u32 percent = GetStaminaWarningIconPercent(self->player);
    if (percent <= 10) {
        PlayWarning(self, PlayLowStaminaPreviewEffect, 0x17);
        return 1;
    }
    if (percent <= 20) {
        PlayWarning(self, PlayLowStaminaPreviewEffect, 0x18);
        return 1;
    }
    return 0;
}

void StartRucksackFadeIn(RucksackMenuView* self) {
#ifdef AWL_HOST
    gScreenEffects->fade.Start(rucksackOpenBlack, rucksackFadeEnd, 0.25f, false, false);
#else
    u32 from;
    u32 to = lbl_8034CE78;
    from = lbl_8034ADD0;
    StartScreenFadeBetweenColors(gScreenEffectsAlias, &from, &to, 0.25f, false, false);
#endif
    Phase(self) = FadingIn;
}

s32 WaitForRucksackFadeIn(RucksackMenuView* self) {
    if (!IsScreenFading(gScreenEffectsAlias)) {
        Phase(self) = StartInput;
        return 1;
    }
    return 0;
}

void StartRucksackFadeOut(RucksackMenuView* self) {
#ifdef AWL_HOST
    gScreenEffects->fade.Start(rucksackFadeStart, rucksackCloseBlack, 0.25f, true, false);
#else
    u32 from;
    u32 to = lbl_8034ADD8;
    from = lbl_8034CE7C;
    StartScreenFadeBetweenColors(gScreenEffectsAlias, &from, &to, 0.25f, true, false);
#endif
    Phase(self) = FadingOut;
}

void UpdateRucksackPageNumber(RucksackMenuView* self) {
    SetMenuPageCount(&self->pageLabel, self->Pages());
    SetMenuPageNumber(&self->pageLabel, self->page + 1);
}

void SetRucksackSlotFocus(RucksackTaskView*, MenuWidget* icon, bool selected) {
    if (selected == true) {
        icon->SetMode(2);
    } else {
        icon->SetMode(3);
    }
}

u8 BeginRucksackSelection(RucksackMenuView* self) {
    u8 played = self->TryPlayFatigueWarning();
    if (!played) {
        played = self->PlayStaminaMotion();
    }
    Phase(self) = Input;
    return played;
}

void SelectRucksackWindowTab(RucksackWindow* self) {
    if (self->source == 0) {
        SelectMenuTab(&self->categories, self->selected->id - 25);
        self->group = self->categories.current;
        self->page = 0;
        self->UpdateItems();
        self->UpdatePageArrows();
        self->UpdateFocus();
        self->Select(self->selected->id);
        PlaySoundEffect(self->sound, 5, 0);
    }
}

void SelectRucksackWindowHeldItem(RucksackWindow* self) {
    if (self->source != 0) {
        self->Exchange();
        self->UpdateItems();
        self->source = 0;
        self->UpdateFocus();
        self->UpdateSelection();
    } else {
        self->source = 1;
        self->UpdateFocus();
    }
    PlaySoundEffect(self->sound, 3, 0);
}

void StartMapMenuFadeIn(MapMenu* self) {
#ifdef AWL_HOST
    gScreenEffects->fade.Start(mapMenuOpenBlack, mapMenuFadeEnd, 0.25f, false, false);
#else
    u32 from;
    u32 to = lbl_8034CE98;
    from = lbl_8034AE50;
    StartScreenFadeBetweenColors(gScreenEffectsAlias, &from, &to, 0.25f, false, false);
#endif
    self->state = FadingIn;
}

s32 PollMapMenuFadeIn(MapMenu* self) {
    if (!IsScreenFading(gScreenEffectsAlias)) {
        self->state = StartInput;
        return 1;
    }
    return 0;
}

void StartMapMenuFadeOut(MapMenu* self) {
#ifdef AWL_HOST
    gScreenEffects->fade.Start(mapMenuFadeStart, mapMenuCloseBlack, 0.25f, true, false);
#else
    u32 from;
    u32 to = lbl_8034AE58;
    from = lbl_8034CE9C;
    StartScreenFadeBetweenColors(gScreenEffectsAlias, &from, &to, 0.25f, true, false);
#endif
    self->state = FadingOut;
}

s32 PollMapMenuFadeOut(MapMenu* self) {
    if (!IsScreenFading(gScreenEffectsAlias)) {
        self->finished = true;
        self->state = Closing;
        return 1;
    }
    return 0;
}
}
