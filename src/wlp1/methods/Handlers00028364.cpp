#include "game/Field.h"
#ifdef AWL_HOST
#include "game/SaveGame.h"
#include "game/ScreenEffect.h"
#include "wlp1/Calendar.h"
#include "wlp1/StallMenu.h"
#include "wlp1/ToolShelf.h"
#endif

enum MenuState {
    StartFadeIn,
    FadingIn,
    BeginInput,
    HandleInput,
    StartFadeOut,
    FadingOut,
    Closed
};

// Each GXColor argument is copied as a single RGBA word.
typedef u32 PackedColor;

struct ToolRack;
struct Rucksack;
struct SeedShelf;
struct ModelPreview;
struct StallMenu;
struct AlarmMenu;
#ifdef AWL_HOST
typedef CalendarScreen CalendarMenu;
#else
struct CalendarMenu;
#endif
struct ScreenFade;
struct SoundManager;

extern "C" {
bool HasRucksackSpace(const Rucksack*);
bool IsToolRackSlotActive(const ToolRack*, s32 slot);
bool IsToolRackSlotRegistered(const ToolRack*, s32 slot);
ModelPreview* ConstructModelPreview(ModelPreview*, f32);
s32 PlaySoundEffect(SoundManager*, s32, s32);
void StartScreenFadeBetweenColors(ScreenFade*, const PackedColor& from, const PackedColor& to,
                                  f32 seconds, bool keep, bool overlay);
bool IsScreenFading(const ScreenFade*);
extern PackedColor lbl_2_rodata_1340;
extern PackedColor lbl_2_rodata_1344;
extern PackedColor lbl_2_rodata_134C;
extern PackedColor lbl_2_rodata_1350;
extern PackedColor lbl_2_rodata_13B0;
extern PackedColor lbl_2_rodata_13B4;
extern PackedColor lbl_2_rodata_13BC;
extern PackedColor lbl_2_rodata_13C0;
extern PackedColor lbl_2_rodata_1410;
extern PackedColor lbl_2_rodata_1414;
extern PackedColor lbl_2_rodata_141C;
extern PackedColor lbl_2_rodata_1420;
extern PackedColor lbl_2_rodata_1498;
extern PackedColor lbl_2_rodata_149C;
extern PackedColor lbl_2_rodata_14A4;
extern PackedColor lbl_2_rodata_14A8;
extern PackedColor lbl_2_rodata_1570;
extern PackedColor lbl_2_rodata_1574;
extern PackedColor lbl_2_rodata_157C;
extern PackedColor lbl_2_rodata_1580;
extern ScreenFade* gScreenEffectsAlias;
#ifdef AWL_HOST
extern const GXColor opaqueBlack, transparentBlack;
#else
extern u8* gSaveGame;
#endif
extern SoundManager* gSoundManager;

void StartSeedShelfFadeIn(SeedShelf* self) {
#ifdef AWL_HOST
    gScreenEffects->fade.Start(opaqueBlack, transparentBlack, 0.25f, false, false);
    self->state = FadingIn;
#else
    PackedColor from, to;
    to = lbl_2_rodata_1344;
    from = lbl_2_rodata_1340;
    StartScreenFadeBetweenColors(gScreenEffectsAlias, from, to, 0.25f, false, false);
    Field<MenuState>(self, 0x21E0) = FadingIn;
#endif
}

bool PollSeedShelfFadeIn(SeedShelf* self) {
    if (!IsScreenFading(gScreenEffectsAlias)) {
#ifdef AWL_HOST
        self->state = BeginInput;
#else
        Field<MenuState>(self, 0x21E0) = BeginInput;
#endif
        return true;
    }
    return false;
}

void StartSeedShelfFadeOut(SeedShelf* self) {
#ifdef AWL_HOST
    gScreenEffects->fade.Start(transparentBlack, opaqueBlack, 0.25f, true, false);
    self->state = FadingOut;
#else
    PackedColor from, to;
    to = lbl_2_rodata_1350;
    from = lbl_2_rodata_134C;
    StartScreenFadeBetweenColors(gScreenEffectsAlias, from, to, 0.25f, true, false);
    Field<MenuState>(self, 0x21E0) = FadingOut;
#endif
}

ModelPreview* ConstructSeedLabel(ModelPreview* label) {
    return ConstructModelPreview(label, 500.0f);
}

}

#ifndef AWL_HOST
#include "wlp1/ToolShelf.h"
#endif

extern "C" {
void StartToolShelfFadeIn(ToolShelf* self) {
#ifdef AWL_HOST
    gScreenEffects->fade.Start(opaqueBlack, transparentBlack, 0.25f, false, false);
#else
    PackedColor from, to;
    to = lbl_2_rodata_13B4;
    from = lbl_2_rodata_13B0;
    StartScreenFadeBetweenColors(gScreenEffectsAlias, from, to, 0.25f, false, false);
#endif
    self->state = FadingIn;
}

bool PollToolShelfFadeIn(ToolShelf* self) {
    if (!IsScreenFading(gScreenEffectsAlias)) {
        self->state = BeginInput;
        return true;
    }
    return false;
}

void StartToolShelfFadeOut(ToolShelf* self) {
#ifdef AWL_HOST
    gScreenEffects->fade.Start(transparentBlack, opaqueBlack, 0.25f, true, false);
#else
    PackedColor from, to;
    to = lbl_2_rodata_13C0;
    from = lbl_2_rodata_13BC;
    StartScreenFadeBetweenColors(gScreenEffectsAlias, from, to, 0.25f, true, false);
#endif
    self->state = FadingOut;
}

bool PollToolShelfFadeOut(ToolShelf* self) {
    if (!IsScreenFading(gScreenEffectsAlias)) {
        self->closed = true;
        self->state = Closed;
        return true;
    }
    return false;
}

void SelectTool(ToolShelf* self, ShelfEntry*) {
    s32 slot = self->current->id - 1;
    if (IsToolRackSlotActive(self->rack, slot)) {
#ifdef AWL_HOST
        const PlayerStatus& player = gSaveGame->player;
#else
        const ShelfPlayer& player = Field<ShelfPlayer>(gSaveGame, 0x11CC4);
#endif
        if (player.item == 0 && player.carried == 0) {
            self->Queue(ToolShelfMenu::TakeInHand, 0, 0);
#ifdef AWL_HOST
        } else if (gSaveGame->rucksack.HasSpace()) {
#else
        } else if (HasRucksackSpace(&Field<Rucksack>(gSaveGame, 0x50))) {
#endif
            self->Queue(ToolShelfMenu::TakeInBag, 0, 0);
        } else {
            self->Queue(ToolShelfMenu::NoRoom, 0, 0);
        }
    } else if (IsToolRackSlotRegistered(self->rack, slot)) {
        self->Queue(ToolShelfMenu::ReturnTool, 0, 0);
    } else {
        self->Queue(ToolShelfMenu::Unregistered, 0, 0);
    }
    PlaySoundEffect(gSoundManager, 3, 0);
}

#ifdef AWL_HOST
void StartStallMenuFadeIn(BarnMenu* self) {
    gScreenEffects->fade.Start(opaqueBlack, transparentBlack, 0.25f, false, false);
    self->mode = FadingIn;
}

bool PollStallMenuFadeIn(BarnMenu* self) {
    if (gScreenEffects->fade.IsFading()) return false;
    self->mode = BeginInput;
    return true;
}

void StartStallMenuFadeOut(BarnMenu* self) {
    gScreenEffects->fade.Start(transparentBlack, opaqueBlack, 0.25f, true, false);
    self->mode = FadingOut;
}

bool PollStallMenuFadeOut(BarnMenu* self) {
    if (gScreenEffects->fade.IsFading()) return false;
    self->finished = true;
    self->mode = Closed;
    return true;
}
#else
void StartStallMenuFadeIn(StallMenu* self) {
    PackedColor from, to;
    to = lbl_2_rodata_1414;
    from = lbl_2_rodata_1410;
    StartScreenFadeBetweenColors(gScreenEffectsAlias, from, to, 0.25f, false, false);
    Field<MenuState>(self, 0x1B80) = FadingIn;
}

bool PollStallMenuFadeIn(StallMenu* self) {
    if (!IsScreenFading(gScreenEffectsAlias)) {
        Field<MenuState>(self, 0x1B80) = BeginInput;
        return true;
    }
    return false;
}

void StartStallMenuFadeOut(StallMenu* self) {
    PackedColor from, to;
    to = lbl_2_rodata_1420;
    from = lbl_2_rodata_141C;
    StartScreenFadeBetweenColors(gScreenEffectsAlias, from, to, 0.25f, true, false);
    Field<MenuState>(self, 0x1B80) = FadingOut;
}

bool PollStallMenuFadeOut(StallMenu* self) {
    if (!IsScreenFading(gScreenEffectsAlias)) {
        Field<bool>(self, 0x1BA4) = true;
        Field<MenuState>(self, 0x1B80) = Closed;
        return true;
    }
    return false;
}

#endif

#ifndef AWL_HOST
void StartAlarmMenuFadeIn(AlarmMenu* self) {
    PackedColor from, to;
    to = lbl_2_rodata_149C;
    from = lbl_2_rodata_1498;
    StartScreenFadeBetweenColors(gScreenEffectsAlias, from, to, 0.25f, false, false);
    Field<MenuState>(self, 0xC34) = FadingIn;
}

bool PollAlarmMenuFadeIn(AlarmMenu* self) {
    if (!IsScreenFading(gScreenEffectsAlias)) {
        Field<MenuState>(self, 0xC34) = BeginInput;
        return true;
    }
    return false;
}

void BeginAlarmMenuInput(AlarmMenu* self) {
    Field<ShelfDialog*>(self, 0x4C)->Queue(0xF0, 0, 0);
    Field<MenuState>(self, 0xC34) = HandleInput;
}

void StartAlarmMenuFadeOut(AlarmMenu* self) {
    PackedColor from, to;
    to = lbl_2_rodata_14A8;
    from = lbl_2_rodata_14A4;
    StartScreenFadeBetweenColors(gScreenEffectsAlias, from, to, 0.25f, true, false);
    Field<MenuState>(self, 0xC34) = FadingOut;
}
#endif

void StartCalendarFadeIn(CalendarMenu* self) {
#ifdef AWL_HOST
    gScreenEffects->fade.Start(opaqueBlack, transparentBlack, 0.25f, false, false);
    self->phase = FadingIn;
#else
    PackedColor from, to;
    to = lbl_2_rodata_1574;
    from = lbl_2_rodata_1570;
    StartScreenFadeBetweenColors(gScreenEffectsAlias, from, to, 0.25f, false, false);
    Field<MenuState>(self, 0x2EAC) = FadingIn;
#endif
}

bool PollCalendarFadeIn(CalendarMenu* self) {
    if (!IsScreenFading(gScreenEffectsAlias)) {
#ifdef AWL_HOST
        self->phase = BeginInput;
#else
        Field<MenuState>(self, 0x2EAC) = BeginInput;
#endif
        return true;
    }
    return false;
}

void StartCalendarFadeOut(CalendarMenu* self) {
#ifdef AWL_HOST
    gScreenEffects->fade.Start(transparentBlack, opaqueBlack, 0.25f, true, false);
    self->phase = FadingOut;
#else
    PackedColor from, to;
    to = lbl_2_rodata_1580;
    from = lbl_2_rodata_157C;
    StartScreenFadeBetweenColors(gScreenEffectsAlias, from, to, 0.25f, true, false);
    Field<MenuState>(self, 0x2EAC) = FadingOut;
#endif
}

bool PollCalendarFadeOut(CalendarMenu* self) {
    if (!IsScreenFading(gScreenEffectsAlias)) {
#ifdef AWL_HOST
        self->closed = true;
        self->phase = Closed;
#else
        Field<bool>(self, 0x2EB4) = true;
        Field<MenuState>(self, 0x2EAC) = Closed;
#endif
        return true;
    }
    return false;
}
}
