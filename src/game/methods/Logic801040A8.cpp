#include "game/MessagePlayer.h"

extern "C" {
extern void* gMessageBank;
const u8* GetMessageText(void*, u32, u32);
}

inline WindowPoint ChoiceWindow::Size() const {
    WindowPoint size = {};
    size.x = panel->width;
    size.y = panel->height;
    return size;
}

static inline void PositionAbove(MessagePlayer* self, const WindowPoint* dims) {
    WindowPoint point = {};
    point.x = self->x + self->width - dims->x;
    point.y = self->y - (16.0f + dims->y);
    self->menu.SetPosition(point);
}

static inline void PositionBelow(MessagePlayer* self, const WindowPoint* dims) {
    WindowPoint point = {};
    point.x = self->x + self->width - dims->x;
    point.y = self->y + (16.0f + self->height);
    self->menu.SetPosition(point);
}

static inline ChoiceWindow::Mode WindowMode(const ConversationWindow* window) {
    return window->dialog.panel != &window->dialog.standard ? ChoiceWindow::Alternate
                                                            : ChoiceWindow::Standard;
}

static inline WindowPoint ChoiceSize(const MessagePlayer* self) {
    return self->menu.Size();
}

static inline void PositionChoices(MessagePlayer* self, int mode) {
    if (mode == ChoiceWindow::Standard) {
        WindowPoint point = {};
        point.y = self->y - 72.0f;
        PositionChoiceMenuAboveAnchor(&self->menu, point);
    } else {
        WindowPoint size = ChoiceSize(self);
        if (self->y < 0.0f) {
            PositionBelow(self, &size);
        } else {
            PositionAbove(self, &size);
        }
    }
}

extern "C" bool OpenBinaryMessageChoice(MessagePlayer* self, const u8* token) {
    if (!self->Unhandled(token)) {
        int mode = WindowMode(self->window) == ChoiceWindow::Alternate ? 1 : 0;
        TryOpenChoiceMenu(&self->menu, mode, 2, GetMessageText(gMessageBank, 0x41, 0x1C),
                    self->Argument(token, 0), 0, NULL, 0.0f, 0.0f);
        PositionChoices(self, mode);
        self->cursor = self->Next(token);
        EnterMessageState(self, MessagePlayer::Choice);
    }
    return true;
}
