#include "game/Field.h"
#include "game/Virtual.h"

#ifdef AWL_HOST
#include "game/SoundPlayback.h"
#include "wlp1/OrderScreen.h"

namespace OrderChoices {
typedef OrderMenu SaleMenu;
typedef OrderButton SaleButton;

extern "C" {
extern u8 padCopyStatus[];
void SetMenuCaptionName(NamedLabel*, const MenuTextBuffer*);
}

static void CloseSaleMenu(OrderMenu* self) {
    self->next.scene = 6;
    self->next.mode = 32;
    self->next.timer = 0;
    self->mode = 4;
}
#else
struct SaleMenu;

struct SalePoint {
    f32 x, y;
};

struct SaleWidget : VirtualSlots<4, 8> {
    virtual void SetPosition(const SalePoint& position);
    virtual void GetPosition(SalePoint& position) const;
};

struct SaleButton {
    typedef void (*Action)(SaleMenu*, SaleButton*);
    u8 id;
    SaleWidget* widget;
    u8 up, down, left, right;
    Action confirm;
    Action cancel;
    Action buttonX;
    Action buttonY;
    Action buttonZ;
    Action previousPage;
    Action nextPage;
    void (*scroll)(SaleMenu*, s32, SaleButton*);
    void (*focus)(SaleMenu*, SaleWidget*, bool);
    u8 messageType;
    u16 message;
    u16 field34;
};

struct SaleMenu {
    u8 prefix[0x50];
    SaleButton buttons[8];
    SaleButton* table;
    s32 count;
    SaleButton* selected;
    u8 data[0x3924 - 0x21C];
    SaleWidget cursor;
    u8 state[0x47B0 - 0x392C];
};

struct SaleText {
    SaleText();
    explicit SaleText(const u8* message);
    ~SaleText();
    u32 data[3];
};

extern "C" {
extern u8 padCopyStatus[];
extern u8* gSoundManager;
extern void* gMessageBank;
void SelectOrderMenuButton(SaleMenu*, u32);
void RefreshOrderMenuCaption(SaleMenu*);
void ShowClippedLabel(void*);
void HideClippedLabel(void*);
void SetMenuCaptionName(void*, const SaleText*);
void ApplyMenuCaptionName(void*);
const u8* GetMessageText(void*, u32, u32);
s32 PlaySoundEffect(u8*, s32, s32);
}

static inline void CloseSaleMenu(SaleMenu* self) {
    Field<s32>(self, 0x4794) = 6;
    Field<s32>(self, 0x4798) = 32;
    Field<s32>(self, 0x47A0) = 0;
    Field<s32>(self, 0x459C) = 4;
}
#endif

extern "C" void HandleOrderMenuNavigation(SaleMenu* self, u32 repeat, u32 pressed) {
    u8 left = padCopyStatus[0x1C];
    u8 right = padCopyStatus[0x1D];
    // Cancel is tested again in the shared button handling below.
    u32 cancel;
    if (pressed & 0x1000) {
        PlaySoundEffect(gSoundManager, 3, 0);
        CloseSaleMenu(self);
    } else if ((cancel = pressed & 0x200) != 0) {
        PlaySoundEffect(gSoundManager, 2, 0);
        CloseSaleMenu(self);
    } else if (pressed & 0x10) {
        PlaySoundEffect(gSoundManager, 5, 0);
        self->selected->buttonZ(self, self->selected);
#ifdef AWL_HOST
        self->next.mode = 5;
        self->next.timer = 0;
        self->mode = 4;
#else
        Field<s32>(self, 0x4798) = 5;
        Field<s32>(self, 0x47A0) = 0;
        Field<s32>(self, 0x459C) = 4;
#endif
        PlaySoundEffect(gSoundManager, 3, 0);
    } else if (pressed & 0x100) {
        PlaySoundEffect(gSoundManager, 3, 0);
        self->selected->confirm(self, self->selected);
    } else if (cancel) {
        PlaySoundEffect(gSoundManager, 2, 0);
        self->selected->cancel(self, self->selected);
    } else if (pressed & 0x400) {
        self->selected->buttonX(self, self->selected);
    } else if (pressed & 0x800) {
        self->selected->buttonY(self, self->selected);
    } else if ((pressed & 0x1000000) || ((repeat & 0x1000000) && left >= 0x91)) {
        self->selected->previousPage(self, self->selected);
    } else if ((pressed & 0x2000000) || ((repeat & 0x2000000) && right >= 0x91)) {
        self->selected->nextPage(self, self->selected);
    } else if (repeat & 0x400000) {
        self->selected->scroll(self, 2, self->selected);
    } else if (repeat & 0x800000) {
        self->selected->scroll(self, 3, self->selected);
    } else {
        SaleButton* button = self->selected;
        u32 index;
        do {
            if ((repeat & 0x10000) || (repeat & 8)) {
                index = button->up;
            } else if ((repeat & 0x20000) || (repeat & 4)) {
                index = button->down;
            } else if ((repeat & 0x40000) || (repeat & 1)) {
                index = button->left;
            } else if ((repeat & 0x80000) || (repeat & 2)) {
                index = button->right;
            } else {
                return;
            }
#ifdef AWL_HOST
            if (index >= self->entryCount) {
                return;
            }
            button = &self->buttons[index];
        } while (button->icon == NULL);
#else
            button = &self->buttons[index];
        } while (button->widget == NULL);
#endif
        if (index != 9) {
            SelectOrderMenuButton(self, index);
            RefreshOrderMenuCaption(self);
            PlaySoundEffect(gSoundManager, 1, 0);
        }
    }
}

#ifdef AWL_HOST
extern "C" void RefreshOrderMenuCaption(OrderMenu* self) {
    if (self->selected->type == 1 && self->selected->label != 0) {
        TemporaryMenuText message(GetMessageText(gMessageBank, 0x41, self->selected->label));
        SetMenuCaptionName(&self->cursor, &message);
        ApplyMenuCaptionName(&self->cursor);
        self->cursor.enabled = true;
        ShowClippedLabel(&self->cursor);
    } else {
        self->cursor.enabled = false;
        HideClippedLabel(&self->cursor);
    }
}
} // namespace OrderChoices
#else
static inline void HideSaleText(SaleMenu* self) {
    Field<u8>(self, 0x3B79) = 0;
    HideClippedLabel(&self->cursor);
}

extern "C" void RefreshOrderMenuCaption(SaleMenu* self) {
    void* messages = gMessageBank;
    SaleText text;
    switch (self->selected->messageType) {
    case 1:
        if (self->selected->message) {
            SaleText message(GetMessageText(messages, 0x41, self->selected->message));
            SetMenuCaptionName(&self->cursor, &message);
            ApplyMenuCaptionName(&self->cursor);
            Field<u8>(self, 0x3B79) = 1;
            ShowClippedLabel(&self->cursor);
        } else {
            HideSaleText(self);
        }
        break;
    case 0:
    default:
        HideSaleText(self);
        break;
    }
}
#endif
