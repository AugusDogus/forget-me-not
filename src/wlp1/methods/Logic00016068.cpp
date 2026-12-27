#include "game/Field.h"
#include "wlp1/NameEntry.h"
#ifdef AWL_HOST
#include "game/SoundPlayback.h"
#endif

extern "C" {
void SelectMenuTab(NameTabGroup*, s32);

static inline void SelectAcceptButton(NameEntry* self) {
    RucksackButton* previous = self->selected;
    self->selected = &self->buttons[NameEntry::AcceptButton];
    Point position;
    static_cast<ConsoleElement*>(self->selected->icon)->GetPosition(&position);
    self->cursor.SetPosition(&position);
    if (self->selected != previous) {
        if (previous) {
            previous->focus(self, previous->icon, false);
        }
        if (self->selected) {
            self->selected->focus(self, self->selected->icon, true);
        }
    }
}

static inline void RememberPage(NameEntry* self) {
    self->previousPage = self->page;
    self->page = self->tabs.index;
}

static inline void LoadLabels(NameEntry* self) {
    self->keys = nameKeys;
    for (s32 col = 0; col < NameEntry::LabelsPerRow; ++col) {
        for (s32 row = 0; row < NameEntry::Rows; ++row) {
            s32 index = row + col * NameEntry::Rows;
            AssignTextBufferMessage(&self->labels[index],
                                    GetMessageText(gMessageBank, 0x41, index + 0x7D));
        }
    }
}

static inline void UpdateLabels(NameEntry* self) {
    u32 page = self->selected->id - 1;
    SelectMenuTab(&self->tabs, page);
    RememberPage(self);
    if (page != 0) {
        LoadLabels(self);
        PlaySoundEffect(self->audio, 5, 0);
    } else {
        PlaySoundEffect(self->audio, 3, 0);
    }
}

static inline void RefreshLetters(NameEntry* self) {
    s32 count;
    NameSprite* letter;
    s32 i;
    count = self->input.length;
    if (self->limit < count) {
        count = self->limit;
    }
    for (i = 0; i < count; ++i) {
        letter = &self->letters[i];
        SetConsoleItemSpinZ(letter, false, 0);
        SetConsoleItemAlphaOffset(letter, 0);
    }
    for (; count < self->limit; ++count) {
        SetConsoleItemSpinZ(&self->letters[count], false, 0);
        SetConsoleItemAlphaOffset(&self->letters[count], -192);
    }
    if (self->input.length < self->limit) {
        SetConsoleItemAlphaOffset(&self->letters[self->input.length], -64);
        SetConsoleItemSpinZ(&self->letters[self->input.length], true, 120);
    }
}

void HandleNameEntryScroll(NameEntry* self, s32 action) {
    if (action == 2 || action == 8) {
        SelectMenuTab(&self->tabs, self->tabs.index);
        SelectAcceptButton(self);
    } else if (action == 3 || action == 9) {
        SelectMenuTab(&self->tabs, self->tabs.index);
        SelectAcceptButton(self);
    } else {
        return;
    }
    RememberPage(self);
    PlaySoundEffect(self->audio, 5, 0);
}

void DeleteNameEntryCharacter(NameEntry* self) {
    if (self->input.length > 0) {
#ifdef AWL_HOST
        const s32 index = --self->input.length;
        const s8 width = self->input.widths[index];
        self->input.widths[index] = 0;
        for (s8 i = 0; i < width; ++i) *--self->input.end = 0;
#else
        if (self->input.length < self->limit) {
            Field<u16>(self->input.end, 0) = 0;
        }
        --self->input.length;
        s8 width = self->input.widths[self->input.length];
        if (width < 2) {
            self->input.end -= width;
            *self->input.end = 0;
            self->input.widths[self->input.length] = 0;
        } else {
            self->input.end -= width;
            Field<u16>(self->input.end, 0) = 0;
            self->input.widths[self->input.length] = 0;
        }
#endif
    }
    RefreshLetters(self);
    PlaySoundEffect(self->audio, 2, 0);
}

void RequestNameEntryConfirmation(NameEntry* self) {
    UpdateLabels(self);
    if (self->input.length < self->limit) {
        SetConsoleItemAlphaOffset(&self->letters[self->input.length], -192);
        SetConsoleItemSpinZ(&self->letters[self->input.length], false, 0);
    }
    if (self->input.length == 0) {
        self->Queue(2, 0, 0);
    } else {
        self->Queue(1, 0, 0);
    }
}
}
