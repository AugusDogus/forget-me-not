#include "dolphin/gx/GXStruct.h"

#ifdef AWL_HOST
#include "game/ScreenFade.h"
#include "wlp1/StatusBook.h"
#else
struct ScreenFade;
#endif

namespace {
struct RecordsScreen {
    enum Phase { FadeIn, Active, FadeOut };
    u8 data[0x244];
    Phase phase;
};

enum { FadingIn = 1, FadeInComplete = 2, FadingOut = 5, FadeOutComplete = 6 };

#ifdef AWL_HOST
typedef StatusBook::Menu AssetsMenu;
#else
struct AssetsMenu {
    u8 data[0x3B5C];
    s32 phase;
    u8 field3B60[0x24];
    bool finished;
};
#endif
} // namespace

extern "C" {
void UnblockSystemReset();
void StartScreenFadeBetweenColors(ScreenFade* fade, const GXColor* from, const GXColor* to,
                                  f32 seconds, bool keep, bool overlay);
bool IsScreenFading(const ScreenFade*);
extern GXColor lbl_2_rodata_15E0;
extern GXColor lbl_2_rodata_15E4;
extern GXColor lbl_2_rodata_15E8;
extern GXColor lbl_2_rodata_15EC;
extern GXColor lbl_2_rodata_1638;
extern GXColor lbl_2_rodata_163C;
extern GXColor lbl_2_rodata_1644;
extern GXColor lbl_2_rodata_1648;
extern GXColor lbl_2_rodata_1694;
extern GXColor lbl_2_rodata_1698;
extern ScreenFade* gScreenEffectsAlias;

// The C alias for ScreenFade::Start takes the addresses of its by-value color copies.
static inline void StartMenuFade(const GXColor& from, const GXColor& to, bool hold) {
    GXColor target = to;
    GXColor start = from;
#ifdef AWL_HOST
    gScreenEffectsAlias->Start(start, target, 0.25f, hold, false);
#else
    StartScreenFadeBetweenColors(gScreenEffectsAlias, &start, &target, 0.25f, hold, false);
#endif
}

void SetRecordsScreenPhase(RecordsScreen* self, s32 phase) {
    switch (phase) {
    case RecordsScreen::FadeIn:
        self->phase = RecordsScreen::FadeIn;
        StartMenuFade(lbl_2_rodata_15E0, lbl_2_rodata_15E4, false);
        return;
    case RecordsScreen::Active:
        self->phase = RecordsScreen::Active;
        return;
    case RecordsScreen::FadeOut:
        self->phase = RecordsScreen::FadeOut;
        StartMenuFade(lbl_2_rodata_15E8, lbl_2_rodata_15EC, true);
        return;
    }
}

void StartAssetsMenuFadeIn(AssetsMenu* self) {
    StartMenuFade(lbl_2_rodata_1638, lbl_2_rodata_163C, false);
    self->phase = FadingIn;
}

s32 PollAssetsMenuFadeIn(AssetsMenu* self) {
    if (!IsScreenFading(gScreenEffectsAlias)) {
        self->phase = FadeInComplete;
        return 1;
    }
    return 0;
}

void StartAssetsMenuFadeOut(AssetsMenu* self) {
    StartMenuFade(lbl_2_rodata_1644, lbl_2_rodata_1648, true);
    self->phase = FadingOut;
}

s32 PollAssetsMenuFadeOut(AssetsMenu* self) {
    if (!IsScreenFading(gScreenEffectsAlias)) {
        self->finished = true;
        self->phase = FadeOutComplete;
        return 1;
    }
    return 0;
}
}

#include "wlp1/CardMenu.h"

extern "C" {
void FinishCardMenu(CardMenuScreen*);
s32 InitializeEmptySaveFile(SaveDataManager*);

void StartCardMenuFadeIn(CardMenuScreen* self) {
    StartMenuFade(lbl_2_rodata_1694, lbl_2_rodata_1698, false);
    self->phase = FadingIn;
}

s32 PollCardMenuFadeIn(CardMenuScreen* self) {
    if (!IsScreenFading(gScreenEffectsAlias)) {
        self->phase = FadeInComplete;
        return 1;
    }
    return 0;
}

s32 PollCardMenuFadeOut(CardMenuScreen* self) {
    if (!IsScreenFading(gScreenEffectsAlias)) {
        FinishCardMenu(self);
        return 1;
    }
    return 0;
}

void HandleCardMenuDetach(CardMenuScreen* self, s32, s32) {
    self->Close();
    self->Show(CardMenuScreen::Detached);
    self->state = CardMenuScreen::WaitDialog;
}

s32 PromptCardMenuFormat(CardMenuScreen* self) {
    UnblockSystemReset();
    self->formatting = false;
    self->Show(CardMenuScreen::Format);
    return CardMenuScreen::WaitFormat;
}

s32 PromptCardMenuFileCreation(CardMenuScreen* self) {
    UnblockSystemReset();
    InitializeEmptySaveFile(self->file);
    self->creating = false;
    self->Show(CardMenuScreen::CreateFile);
    return CardMenuScreen::WaitCreate;
}
}
