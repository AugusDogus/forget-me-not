#include "game/Field.h"
#include "game/Virtual.h"

#ifdef AWL_HOST
#include "game/MessagePlayer.h"
#include "game/ScreenEffect.h"
#include "wlp1/OrderScreen.h"

namespace OrderChoices {
extern "C" {
extern const GXColor opaqueBlack, transparentBlack;
extern ConversationWindow* gDialogTask;

void StartOrderMenuFadeIn(OrderMenu* self) {
    gScreenEffects->fade.Start(opaqueBlack, transparentBlack, 0.25f, false, false);
    self->mode = 1;
}

s32 PollOrderMenuFadeIn(OrderMenu* self) {
    if (gScreenEffects->fade.IsFading()) return 0;
    self->mode = 2;
    return 1;
}

void StartOrderMenuFadeOut(OrderMenu* self) {
    gScreenEffects->fade.Start(transparentBlack, opaqueBlack, 0.25f, true, false);
    self->mode = 5;
}

void RequestOrderSummary(OrderMenu* self) {
    self->Queue(0xBF, 0, 0);
}

void ShowOrderButtonHelp(OrderMenu* self) {
    if (self->selected->help) {
        gDialogTask->dialog.kind = 2;
        self->Queue(self->selected->help | 0x20000000, 0, 0);
    }
}

void ShowEmptyOrderChoiceList(OrderMenu* self) {
    self->ShowList(0, NULL);
}
}
} // namespace OrderChoices
#else
struct OrderPrompt : VirtualSlots<0, 0xC> {
    virtual void Show(s32 id, s32 first, s32 second) = 0;
};

struct OrderButton;
struct ScreenFade;

extern "C" {
void SetListMenuEntries(void*, void*, void*, s32);
void SetListMenuOffset(void*, f32, f32);
void OpenListMenu(void*);
void CloseListMenu(void*);
// ScreenFade::Start receives the two packed GXColor arguments by address.
void StartScreenFadeBetweenColors(ScreenFade*, const u32*, const u32*, f32, bool, bool);
bool IsScreenFading(const ScreenFade*);
extern u32 lbl_2_rodata_12F0;
extern u32 lbl_2_rodata_12F4;
extern u32 lbl_2_rodata_12FC;
extern u32 lbl_2_rodata_1300;
extern ScreenFade* gScreenEffectsAlias;
extern void* gDialogTask;

void StartOrderMenuFadeIn(void* self) {
    u32 from, to;
    to = lbl_2_rodata_12F4;
    from = lbl_2_rodata_12F0;
    StartScreenFadeBetweenColors(gScreenEffectsAlias, &from, &to, 0.25f, false, false);
    Field<s32>(self, 0x459C) = 1;
}

s32 PollOrderMenuFadeIn(void* self) {
    if (!IsScreenFading(gScreenEffectsAlias)) {
        Field<s32>(self, 0x459C) = 2;
        return 1;
    }
    return 0;
}

void StartOrderMenuFadeOut(void* self) {
    u32 from, to;
    to = lbl_2_rodata_1300;
    from = lbl_2_rodata_12FC;
    StartScreenFadeBetweenColors(gScreenEffectsAlias, &from, &to, 0.25f, true, false);
    Field<s32>(self, 0x459C) = 5;
}

void RequestOrderSummary(void* self) {
    Field<OrderPrompt*>(self, 0x4C)->Show(0xBF, 0, 0);
}

void ShowOrderButtonHelp(void* self) {
    OrderButton* selected = Field<OrderButton*>(self, 0x218);
    if (Field<u16>(selected, 0x34) != 0) {
        Field<s32>(gDialogTask, 0x58) = 2;
        OrderPrompt* prompt = Field<OrderPrompt*>(self, 0x4C);
        prompt->Show(Field<u16>(Field<OrderButton*>(self, 0x218), 0x34) | 0x20000000, 0, 0);
    }
}

void ShowEmptyOrderChoiceList(u8* self) {
    if (Field<u8>(self, 0x3FD0) == 1) {
        CloseListMenu(self + 0x3CF8);
    }
    SetListMenuEntries(self + 0x3CF8, self + 0x45B0, NULL, 0);
    SetListMenuOffset(self + 0x3CF8, 0.0f, -32.0f);
    OpenListMenu(self + 0x3CF8);
}
}
#endif
