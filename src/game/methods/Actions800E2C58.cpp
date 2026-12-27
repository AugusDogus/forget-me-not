#include "game/ConsoleItem.h"
#include "game/MenuRenderer.h"

extern "C" {
void UpdateConsoleItemPosition(ConsoleItem*);
void UpdateConsoleItemFade(ConsoleItem*);
void UpdateConsoleItemScale(ConsoleItem*);
void UpdateConsoleItemSpinZ(ConsoleItem*);
void UpdateConsoleItemSpinY(ConsoleItem*);
void DrawConsoleItem(ConsoleItem*);
s32 CountMessageGlyphs(const u8*);
void CloseAgcWindowImmediately(LabelFrame*);
void DrawAgcWindowIfVisible(LabelFrame*);

void UpdateConsoleItemAnimation(ConsoleItem* self) {
    if (self->flags & 1) {
        UpdateConsoleItemPosition(self);
    }
    if (self->flags & 2) {
        UpdateConsoleItemFade(self);
    }
    if (self->flags & 4) {
        UpdateConsoleItemScale(self);
    }
    if (self->flags & 8) {
        UpdateConsoleItemSpinZ(self);
    }
    if (self->flags & 0x10) {
        UpdateConsoleItemSpinY(self);
    }
}

s32 DrawQueuedConsoleItem(ItemDrawTask* self, u32) {
    DrawConsoleItem(self->owner);
    return 0;
}

void SetMenuLabelDepth(MenuTextLabel* self, f32 depth) {
    self->depth = depth;
    self->renderer.SetDepth(self->depth);
}

void SetMenuLabelText(MenuTextLabel* self, const u8* message) {
    self->SetText(message);
}

void CopyMenuLabelText(MenuTextLabel* self, const MenuTextBuffer* text) {
    if (text) {
        CopyTextBuffer(&self->text, text);
    }
}

s32 GetClippedLabelWidth(ClippedLabel* self) {
    return CountMessageGlyphs(GetConstTextBufferData(&self->text)) * 16;
}

void HideClippedLabel(ClippedLabel* self) {
    CloseAgcWindowImmediately(&self->box);
}

s32 DrawClippedLabelWindow(MenuDrawTask<ClippedLabel>* self, u32) {
    ClippedLabel* label = self->owner;
    if (label->enabled) {
        DrawAgcWindowIfVisible(&label->box);
    }
    return 0;
}

void SetMenuCaptionName(NamedLabel* self, const MenuTextBuffer* name) {
    if (name) {
        CopyTextBuffer(&self->name, name);
    }
}
}
