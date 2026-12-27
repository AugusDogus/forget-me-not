#include "game/Field.h"
#include "wlp1/NameEntry.h"

#ifdef AWL_HOST
#include "game/MessagePlayer.h"
typedef ConversationWindow DialogWindow;
#else
struct DialogWindow {
    u8 data[0x1C0];
    s32 choice;
};
#endif

extern "C" {
extern u8 padCopyStatus[];
extern DialogWindow* gDialogTask;

void HandleNameEntryControls(NameEntry*, u32, u32);
void LoadNameEntryKeyboardLabels(NameEntry*, s32);
void FocusNameEntryKeyboard(NameEntry*);
void SelectNameEntryButton(NameEntry*, u32);
void HandleNameEntryScroll(NameEntry*, s32);
void RequestNameEntryConfirmation(NameEntry*);
void QueueMenuBlending(TaskManager*);
void QueueMenuAgcPass(TaskManager*);
void RotateModelPreviewY(ModelPreview*, f32);
void SelectMenuTab(NameTabGroup*, s32);
#ifdef AWL_HOST
bool IsDialogueWindowActive();
#else
bool IsDialogueWindowActive(const NameDialog&);
void SetSavedName(Names*, s32, const u8*);
const u8* GetTextBufferData(const NameText*);
#endif
s32 DrawOutlinedText(NameFont*, const u8*, u32, u32, u32);

#ifdef AWL_HOST
void DrawEnteredName(NameEntry* self) {
    DrawOutlinedText(&self->nameFont, self->input.text, 0, 0, 0);
}
#endif

s32 UpdateNameEntryInput(NameEntry* self) {
    u32 repeat = Field<u32>(padCopyStatus, 0xC);
    u32 pressed = Field<u32>(padCopyStatus, 8);
    self->Dispatch();
    if (!self->HandleInput(repeat, pressed)) {
        HandleNameEntryControls(self, repeat, pressed);
    }
    RotateModelPreviewY(&self->model, 0.008726646f);
    return 0;
}

void HandleNameEntryControls(NameEntry* self, u32 repeat, u32 pressed) {
    u8 left = padCopyStatus[0x1C];
    u8 right = padCopyStatus[0x1D];
    if (pressed & 0x100) {
        self->selected->confirm(self, self->selected);
    } else if (pressed & 0x200) {
        self->selected->cancel(self, self->selected);
    } else if (pressed & 0x400) {
        self->selected->buttonX(self, self->selected);
    } else if (pressed & 0x800) {
        self->selected->buttonY(self, self->selected);
    } else if (pressed & 0x10) {
        self->selected->buttonZ(self, self->selected);
    } else if ((pressed & 0x1000000) || ((repeat & 0x1000000) && left >= 0x91)) {
        self->selected->prevPage(self, self->selected);
        HandleNameEntryScroll(self, 8);
    } else if ((pressed & 0x2000000) || ((repeat & 0x2000000) && right >= 0x91)) {
        self->selected->nextPage(self, self->selected);
        HandleNameEntryScroll(self, 9);
    } else if (repeat & 0x100000) {
        self->selected->scroll(self, 2, self->selected);
    } else if (repeat & 0x200000) {
        self->selected->scroll(self, 3, self->selected);
    } else if (pressed & 0x1000) {
        SelectNameEntryButton(self, NameEntry::AcceptButton);
        RequestNameEntryConfirmation(self);
    } else {
        RucksackButton* button = self->selected;
        u32 next;
        if (button->id == NameEntry::KeyboardButton) {
            bool horizontal = false;
            s32 index = self->index;
            next = NameEntry::KeyboardButton;
            do {
                s32 old = index;
                if ((repeat & 0x10000) || (repeat & 8)) {
                    index -= NameEntry::Columns;
                } else if ((repeat & 0x20000) || (repeat & 4)) {
                    index += NameEntry::Columns;
                } else if ((repeat & 0x40000) || (repeat & 1)) {
                    horizontal = true;
                    --index;
                } else if ((repeat & 0x80000) || (repeat & 2)) {
                    horizontal = true;
                    ++index;
                } else {
                    return;
                }
                if (horizontal) {
                    s32 oldRow = old / NameEntry::Columns;
                    s32 newRow = index / NameEntry::Columns;
                    if (oldRow > newRow || index < 0) {
                        index += NameEntry::Columns;
                    }
                    if (oldRow < newRow || index >= NameEntry::KeyCount) {
                        index -= NameEntry::Columns;
                    }
                } else if (index < 0 || index >= NameEntry::KeyCount) {
                    next = 4;
                    index = 0;
                    break;
                }
            } while (self->keys[index].disabled);
            self->index = index;
        } else {
            if ((repeat & 0x10000) || (repeat & 8)) {
                next = button->up;
            } else if ((repeat & 0x20000) || (repeat & 4)) {
                next = button->down;
            } else if ((repeat & 0x40000) || (repeat & 1)) {
                next = button->left;
            } else if ((repeat & 0x80000) || (repeat & 2)) {
                next = button->right;
            } else {
                return;
            }
            if (next == NameEntry::KeyboardButton) {
                FocusNameEntryKeyboard(self);
                if (self->page == 0) {
                    SelectMenuTab(&self->tabs, self->previousPage);
                    LoadNameEntryKeyboardLabels(self, self->previousPage);
                    self->page = self->previousPage;
                    PlaySoundEffect(self->audio, 5, 0);
                }
            }
        }
        if (next != 0) {
            SelectNameEntryButton(self, next);
            PlaySoundEffect(self->audio, 1, 0);
        }
    }
}

void QueueNameEntryDraw(NameEntry* self) {
    TaskManager* scheduler = TaskManager::Instance();
    QueueMenuBlending(scheduler);
    QueueMenuAgcPass(scheduler);
    self->background.Register(scheduler);
#ifdef AWL_HOST
    if (!IsDialogueWindowActive() && self->state <= NameEntry::ReadingInput) {
#else
    if (!IsDialogueWindowActive(*self) && self->state <= NameEntry::ReadingInput) {
#endif
        self->cursor.Register(scheduler);
    }
    for (int i = 0; i < self->limit; ++i) {
        self->letters[i].Register(scheduler);
    }
    for (int i = 0; i < 1; ++i) {
        self->accept[i].Register(scheduler);
    }
    scheduler->DrawQueue::Register(&self->drawText, 0xC903);
    self->model.Register(scheduler);
}

void LoadNameEntryKeyboardLabels(NameEntry* self, s32) {
    self->keys = nameKeys;
    for (int col = 0; col < NameEntry::LabelsPerRow; ++col) {
        for (int row = 0; row < NameEntry::Rows; ++row) {
            int index = row + col * NameEntry::Rows;
            AssignTextBufferMessage(&self->labels[index],
                                    GetMessageText(gMessageBank, 0x41, index + 0x7D));
        }
    }
}

void FocusNameEntryKeyboard(NameEntry* self) {
    s32 index = self->index;
    if (self->keys[self->index].disabled) {
        do {
            --index;
        } while (self->keys[index].disabled);
    }
    self->index = index;
    SelectNameEntryButton(self, NameEntry::KeyboardButton);
}

void DrawNameEntryKeyboard(NameEntry* self) {
    for (int col = 0; col < NameEntry::LabelsPerRow; ++col) {
        for (int row = 0; row < NameEntry::Rows; ++row) {
            int index = row + col * NameEntry::Rows;
            self->keyboardFont.SetPosition(self->keyboard.x + col * 144,
                                           self->keyboard.y + row * 34);
            DrawOutlinedText(&self->keyboardFont, GetTextBufferData(&self->labels[index]), 0, 0, 0);
        }
    }
}

void SelectNameEntryButton(NameEntry* self, u32 next) {
    RucksackButton* previous = self->selected;
    Point point;
    if (next == NameEntry::KeyboardButton) {
        self->selected = &self->buttons[NameEntry::KeyboardButton];
        s32 column = self->index % NameEntry::Columns;
        s32 row = self->index / NameEntry::Columns;
        point.x = 12.0f + (self->keyboard.x + (column + column / NameEntry::KeysPerLabel) * 24);
        point.y = 12.0f + (self->keyboard.y + row * 34);
        self->cursor.SetPosition(&point);
    } else if (next == 4) {
        self->selected = &self->buttons[NameEntry::AcceptButton];
        static_cast<ConsoleElement*>(self->selected->icon)->GetPosition(&point);
        self->cursor.SetPosition(&point);
    } else {
        self->selected = &self->buttons[next];
        static_cast<ConsoleElement*>(self->selected->icon)->GetPosition(&point);
        self->cursor.SetPosition(&point);
    }
    if (self->selected != previous) {
        if (previous) {
            previous->focus(self, previous->icon, false);
        }
        if (self->selected) {
            self->selected->focus(self, self->selected->icon, true);
        }
    }
}

static inline s32 MinLength(s32 a, s32 b) {
    if (b < a) {
        a = b;
    }
    return a;
}

void RefreshNameEntryLetterSlots(NameEntry* self) {
    s32 end = self->input.length;
    end = MinLength(end, self->limit);
    s32 i;
    for (i = 0; i < end; ++i) {
        SetConsoleItemSpinZ(&self->letters[i], false, 0);
        SetConsoleItemAlphaOffset(&self->letters[i], 0);
    }
    for (; end < self->limit; ++end) {
        SetConsoleItemSpinZ(&self->letters[end], false, 0);
        SetConsoleItemAlphaOffset(&self->letters[end], -192);
    }
    if (self->input.length < self->limit) {
        SetConsoleItemAlphaOffset(&self->letters[self->input.length], -64);
        SetConsoleItemSpinZ(&self->letters[self->input.length], true, 120);
    }
}

void StartNameEntryPrompt(NameEntry* self, const MenuRequest& request) {
#ifdef AWL_HOST
    if (request.type == 1 || request.type == 2) {
        self->Open(request.type == 1 ? 0xB0 : 0xB1, 0, 1, 0x70);
    }
#else
    switch (request.type) {
    case 1:
        self->Show(0xB0, 0, 1, 0x70);
        break;
    case 2:
        self->Show(0xB1, 0, 1, 0x70);
        break;
    }
#endif
}

void FinishNameEntryPrompt(NameEntry* self, const s32& event) {
    DialogWindow* dialog = gDialogTask;
    switch (event) {
    case 1:
#ifdef AWL_HOST
        switch (dialog->dialog.playback.menu.result) {
#else
        switch (dialog->choice) {
#endif
        case 0:
            SetSavedName(self->names, self->subject, self->input.text);
            self->result.action = 23;
            self->result.choice = 32;
            self->result.button = self->selected->id;
            self->state = NameEntry::BeginFadeOut;
            break;
        case 1:
            RefreshNameEntryLetterSlots(self);
            break;
        }
        break;
    case 2:
        RefreshNameEntryLetterSlots(self);
        break;
    }
}
}
