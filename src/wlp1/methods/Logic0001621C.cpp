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

static inline void UpdateEnteredLetters(NameEntry* self, s32 count) {
    for (s32 i = 0; i < count; ++i) {
        SetConsoleItemSpinZ(&self->letters[i], false, 0);
        SetConsoleItemAlphaOffset(&self->letters[i], 0);
    }
}

void AppendNameEntryCharacter(NameEntry* self) {
    if (self->input.length < self->limit) {
        u16 code = self->keys[self->index].code;
        if (code >> 15) {
#ifdef AWL_HOST
            self->input.end[0] = code >> 8;
            self->input.end[1] = code & 0xFF;
#else
            Field<u16>(self->input.end, 0) = code;
#endif
            self->input.end += 2;
            self->input.widths[self->input.length] += 2;
        } else {
            *self->input.end = code;
            ++self->input.end;
            ++self->input.widths[self->input.length];
        }
        ++self->input.length;
    }
    s32 count = self->input.length;
    if (self->limit < count) {
        count = self->limit;
    }
    UpdateEnteredLetters(self, count);
    for (; count < self->limit; ++count) {
        SetConsoleItemSpinZ(&self->letters[count], false, 0);
        SetConsoleItemAlphaOffset(&self->letters[count], -192);
    }
    if (self->input.length < self->limit) {
        SetConsoleItemAlphaOffset(&self->letters[self->input.length], -64);
        SetConsoleItemSpinZ(&self->letters[self->input.length], true, 120);
    }
    if (self->input.length >= self->limit) {
        SelectAcceptButton(self);
        UpdateLabels(self);
    } else {
        PlaySoundEffect(self->audio, 3, 0);
    }
}
}
