#include "game/Field.h"
#include "game/Task.h"

#ifdef AWL_HOST
#include "game/SaveGame.h"
#include "game/SoundPlayback.h"
#include "wlp1/ShopMenu.h"

typedef ShopButton InventoryAction;
typedef ShopMenu InventoryInput;
#else
struct InventoryAction {
    u8 id;
    void* widget;
    u8 up, down, left, right;
    void (*confirm)(void*);
    void (*cancel)(void*);
    void (*buttonX)(void*);
    void (*buttonY)(void*);
    void (*buttonZ)(void*);
    void (*previousPage)(void*);
    void (*nextPage)(void*);
    void (*category)(void*, s32);
    u8 data[12];
};

struct InventoryInput {
    u8 prefix[0x50];
    InventoryAction entries[43];
    InventoryAction* table;
    u32 count;
    InventoryAction* current;
};
#endif

extern "C" {
extern u8 padCopyStatus[];
#ifdef AWL_HOST
void RefreshRegisterCursorDetails(ShopMenu*);
#else
extern void* gSoundManager;
s32 PlaySoundEffect(void*, s32, s32);
void SelectRegisterButton(void*, s32);
void RefreshRegisterCursorDetails(void*);
#endif

void HandleShopMenuControls(InventoryInput* self, u32 held, u32 pressed) {
    u8 left = padCopyStatus[0x1C];
    u8 right = padCopyStatus[0x1D];
#ifdef AWL_HOST
    if (pressed & (0x1000 | 0x200)) {
        PlaySoundEffect(self->audio, (pressed & 0x1000) ? 3 : 2, NULL);
        self->CloseTo(32);
        return;
    }
    if (pressed & 0x10) {
        self->current->buttonZ(self);
        PlaySoundEffect(gSoundManager, 5, NULL);
        self->CloseTo(6);
        PlaySoundEffect(self->audio, 3, NULL);
        return;
    }
#else
    if (pressed & 0x1000) {
        PlaySoundEffect(Field<void*>(self, 0x7980), 3, 0);
        Field<s32>(self, 0x79B4) = 32;
        Field<s32>(self, 0x79BC) = 0;
        Field<s32>(self, 0x7984) = 4;
        return;
    }
    if (pressed & 0x200) {
        PlaySoundEffect(Field<void*>(self, 0x7980), 2, 0);
        Field<s32>(self, 0x79B4) = 32;
        Field<s32>(self, 0x79BC) = 0;
        Field<s32>(self, 0x7984) = 4;
        return;
    }
    if (pressed & 0x10) {
        self->current->buttonZ(self);
        PlaySoundEffect(gSoundManager, 5, 0);
        Field<s32>(self, 0x79B4) = 6;
        Field<s32>(self, 0x79BC) = 0;
        Field<s32>(self, 0x7984) = 4;
        PlaySoundEffect(Field<void*>(self, 0x7980), 3, 0);
        return;
    }
#endif
    if (pressed & 0x100) {
        self->current->confirm(self);
        return;
    }
    if (pressed & 0x400) {
        self->current->buttonX(self);
        return;
    }
    if (pressed & 0x800) {
        self->current->buttonY(self);
        return;
    }
    if ((pressed & 0x01000000) || ((held & 0x01000000) && left >= 0x91)) {
        self->current->previousPage(self);
        return;
    }
    if ((pressed & 0x02000000) || ((held & 0x02000000) && right >= 0x91)) {
        self->current->nextPage(self);
        return;
    }
    if (held & 0x400000) {
        self->current->category(self, 2);
        return;
    }
    if (held & 0x800000) {
        self->current->category(self, 3);
        return;
    }

    InventoryAction* entry = self->current;
    u32 id;
    do {
        if ((held & 0x10000) || (held & 8)) {
            id = entry->up;
        } else if ((held & 0x20000) || (held & 4)) {
            id = entry->down;
        } else if ((held & 0x40000) || (held & 1)) {
            id = entry->left;
        } else if ((held & 0x80000) || (held & 2)) {
            id = entry->right;
        } else {
            return;
        }
        if (id == 44) {
#ifdef AWL_HOST
            entry = &self->entries[self->category + 37];
        } else if (id >= ShopMenu::ButtonCount) {
            return;
#else
            entry = &self->entries[Field<s32>(self, 0x7994) + 37];
#endif
        } else {
            entry = &self->entries[id];
        }
    } while (entry->widget == NULL);

    if (id != 45) {
        SelectRegisterButton(self, id);
        RefreshRegisterCursorDetails(self);
#ifdef AWL_HOST
        PlaySoundEffect(self->audio, 1, NULL);
#else
        PlaySoundEffect(Field<void*>(self, 0x7980), 1, 0);
#endif
    }
}
}

#ifdef AWL_HOST
extern "C" {
void QueueMenuBlending(TaskManager*);
void QueueMenuAgcPass(TaskManager*);
void DrawRegisterOverallPicture(ShopMenu*, TaskManager*);
void DrawRegisterDateLabels(ShopMenu*, TaskManager*);

void QueueShopMenuDraw(ShopMenu* self) {
    TaskManager* tasks = TaskManager::Instance();
    QueueMenuBlending(tasks);
    QueueMenuAgcPass(tasks);
    if (self->picker.enabled != 1 && !self->spinner.enabled) {
        self->cursor.Register(tasks);
    }
    self->picker.Register(tasks);
    self->spinner.Register(tasks);
    for (u32 i = 0; i < 32; ++i) {
        self->icons[i].Register(tasks);
    }
    for (u32 i = 0; i < 3; ++i) {
        self->tabs[i].Register(tasks);
    }
    self->frame.Register(tasks);
    self->money.Register(tasks);
    self->mask.Register(tasks);
    self->price.Register(tasks);
    self->highlight.Register(tasks);
    self->total.Register(tasks);
    if (gSaveGame->eventFlags.completed.Test(0x135)) {
        self->first.Register(tasks);
    }
    self->second.Register(tasks);
    self->third.Register(tasks);
    self->left.Register(tasks);
    self->right.Register(tasks);
    DrawRegisterOverallPicture(self, tasks);
    DrawRegisterDateLabels(self, tasks);
    self->background.Register(tasks);
}
}
#else
struct InventoryDrawable {
    u32 field00;
    virtual void SetPosition(const void*);
    virtual void GetPosition(void*);
    virtual void SetDepth(f32);
    virtual void Update();
    virtual void Draw(TaskManager*);
};

struct InventoryItem : InventoryDrawable {
    u8 data[0x250 - 8];
};

struct InventoryTab : InventoryDrawable {
    u8 data[0x84 - 8];
};

struct InventoryGrid {
    u8 prefix[0x27AC];
    InventoryItem items[32];
    InventoryTab tabs[3];
};

static inline void DrawWidget(u8* widget, TaskManager* tasks) {
    reinterpret_cast<InventoryDrawable*>(widget)->Draw(tasks);
}

extern "C" {
extern u8* gSaveGame;
void QueueMenuBlending(TaskManager*);
void QueueMenuAgcPass(TaskManager*);
void DrawRegisterOverallPicture(void*, TaskManager*);
void DrawRegisterDateLabels(void*, TaskManager*);

void QueueShopMenuDraw(u8* self) {
    TaskManager* tasks = TaskManager::Instance();
    QueueMenuBlending(tasks);
    QueueMenuAgcPass(tasks);
    if (Field<u8>(self, 0x23FC) != 1 && Field<u8>(self, 0x1E8C) != 1) {
        DrawWidget(self + 0x1A50, tasks);
    }
    DrawWidget(self + 0x1EC8, tasks);
    DrawWidget(self + 0x1CD4, tasks);
    InventoryGrid* grid = reinterpret_cast<InventoryGrid*>(self);
    for (u32 i = 0; i < 32; i++) {
        grid->items[i].Draw(tasks);
    }
    for (u32 i = 0; i < 3; i++) {
        grid->tabs[i].Draw(tasks);
    }
    DrawWidget(self + 0x1264, tasks);
    DrawWidget(self + 0x1660, tasks);
    DrawWidget(self + 0x13B8, tasks);
    DrawWidget(self + 0x17B0, tasks);
    DrawWidget(self + 0x150C, tasks);
    DrawWidget(self + 0x1900, tasks);
    if (Field<PackedArray>(gSaveGame, 0x120A4).Get(0x135)) {
        DrawWidget(self + 0xB48, tasks);
    }
    DrawWidget(self + 0xC9C, tasks);
    DrawWidget(self + 0xDF0, tasks);
    DrawWidget(self + 0xF44, tasks);
    DrawWidget(self + 0x10D4, tasks);
    DrawRegisterOverallPicture(self, tasks);
    DrawRegisterDateLabels(self, tasks);
    DrawWidget(self + 0x9F4, tasks);
}
}
#endif
