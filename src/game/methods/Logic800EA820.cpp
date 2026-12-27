#include "game/Agc.inl"
#include "game/Item.h"
#include "game/Memory.h"
#include "game/MenuIcon.h"
#include "game/VectorMath.h"

inline void MenuIconModel::SetRotation(f32 x, f32 y, f32 z) {
    Vec angles = {0.0f, 0.0f, 0.0f};
    angles.x = x;
    angles.y = y;
    angles.z = z;
    CopyVector(&rotation, &angles);
}

inline void MenuIcon::ClearIcon() {
    if (group != NULL) {
        delete group;
        group = NULL;
    }
    if (animation != NULL) {
        delete animation;
        animation = NULL;
    }
    resource = NULL;
    hasIcon = 0;
    animated = 0;
}

inline void MenuIcon::ClearModel() {
    if (model != NULL) {
        delete model;
        model = NULL;
    }
}

inline void MenuIcon::SetSize(s32 mode) {
    if (selected) {
        mode = 1;
    }
    switch (mode) {
    case 0:
        enlarged = 0;
        ScaleTo(1.0f);
        break;
    case 1:
        ScaleTo(1.5f);
        break;
    case 2:
        enlarged = 1;
        ScaleTo(2.0f);
        break;
    case 3:
        ScaleTo(4.6666665f);
        break;
    }
}

struct ItemRef {
    ItemRef() : info(itemTable) {}

    const ItemInfo* info;
};

#ifndef AWL_HOST
struct ActorEntry {
    s32 id, variant;
    u8 data[0x18];
    virtual s32 Get() = 0;
};
#endif

extern "C" {
#ifdef AWL_HOST
void PlayPreviewActorMotion(MenuIconModel*, s32, f32);
#else
extern u8* gSaveGame;
#endif
extern void* gMessageBank;
void ClearMenuIcon(MenuIcon*);
void ClearModelPreview(MenuIconModel*);
void SetItemSymbolModel(ItemRef*, GplInstance**);
#ifndef AWL_HOST
void PlayActorStateMotionAtSpeed(void*, s32, s32, s32, s32, f32);
ActorEntry* FindAnimalRecord(void*, s32);
void PlayBirdStateMotionAtSpeed(void*, s32, s32, s32, s32, f32);
void PlayLivestockStateMotionAtSpeed(void*, s32, s32, s32, f32);
#endif
const u8* GetMessageText(void*, u32, u32);
void FinishAgcResourceDraw(Agc*);
s32 DrawModelPreview(MenuIconModel*, u32);
s32 DrawOutlinedText(MenuRenderer*, const u8*, u32, u32, u32);
}

MenuIcon::~MenuIcon() {
    ClearMenuIcon(this);
}

extern "C" void ReleaseMenuIconGraphics(MenuIcon* self) {
    self->ClearIcon();
}

extern "C" void ReleaseMenuIconModel(MenuIcon* self) {
    self->ClearModel();
}

extern "C" void SetMenuIconGraphics(MenuIcon* self, Agc* data, u16 root, u16 index, u8 animated) {
    self->ClearIcon();
    self->ClearModel();
    self->resource = data;
    self->group = new ("ConsoleCommon.cpp", 0x1032) AgcGroup(self->resource);
    self->animation = new ("ConsoleCommon.cpp", 0x1033) AgcAnimation(self->resource);
    self->group->Select(root, index);
    self->animation->Select(root);
    self->group->SetPosition(self->position.x, self->position.y);
    self->animation->SetPosition(self->position.x, self->position.y);
    self->group->position.z = self->depth - 4.0f;
    self->animation->position.z = self->depth - 4.0f;
    self->hasIcon = 1;
    self->animated = animated;
}

extern "C" void SetMenuIconItem(MenuIcon* self, s32 item) {
    self->ClearIcon();
    self->ClearModel();
    if (item != NoItem) {
        self->model = new ("ConsoleCommon.cpp", 0x104D) MenuIconModel(500.0f);
        MenuIconModel* model = self->model;
        ClearModelPreview(model);
        model->id = item;
        model->kind = 0;
        model->variant = 0;
        model->active = 0;
        model->width = 1.0f;
        model->height = 1.0f;
        model->scale = 1.0f;
        ItemRef entry;
        entry.info = &itemTable[item];
        SetItemSymbolModel(&entry, &model->item);
    }
    self->item = item;
    self->actor = -1;
}

extern "C" void SetMenuIconActor(MenuIcon* self, s32 actor) {
    self->ClearIcon();
    self->ClearModel();
    if (actor != -1) {
        self->model = new ("ConsoleCommon.cpp", 0x1060) MenuIconModel(500.0f);
        SetActorModelPreview(self->model, actor);
        self->model->radius = 96.0f;
#ifdef AWL_HOST
        PlayPreviewActorMotion(self->model, 0, 0.5f);
#else
        MenuIconModel* model = self->model;
        switch (model->kind) {
        case 1:
            PlayActorStateMotionAtSpeed(model->actor, model->id, 0, 0, 0, 0.5f);
            break;
        case 2: {
            ActorEntry* entry = FindAnimalRecord(gSaveGame + 0x27E60, model->id);
            if (entry == NULL && model->id >= 0x31 && model->id <= 0x40) {
                break;
            }
            s32 id = entry->id;
            if (id == 0x1D) {
                s32 variant = entry->variant;
                PlayBirdStateMotionAtSpeed(model->animal, variant, 0, entry->Get(), 0, 0.5f);
            } else {
                PlayLivestockStateMotionAtSpeed(model->animal, id, 0, entry->Get(), 0.5f);
            }
            break;
        }
        case 3:
            PlayActorStateMotionAtSpeed(model->animal, model->id, 0, 0, 0, 0.5f);
            break;
        case 4:
            PlayActorStateMotionAtSpeed(model->pet, model->id, 0, 0, 0, 0.5f);
            break;
        }
#endif
    }
    self->item = NoItem;
    self->actor = actor;
}

extern "C" void SetMenuIconQuantity(MenuIcon* self, s32 count) {
    ClearTextBuffer(&self->prefix);
    ClearTextBuffer(&self->countText);
    self->count = count;
    AssignTextBufferMessage(&self->prefix, GetMessageText(gMessageBank, 0x41, 0x34));
    void* catalog = gMessageBank;
    MenuFormatter formatter;
    const u8* text = GetMessageText(catalog, 0x41, 0x35);
    formatter.numbers[0] = count;
    ReserveTextBuffer(&self->countText, MeasureFormattedMessageBytes(&formatter, text));
    FormatMessageIntoBuffer(&formatter, GetTextBufferData(&self->countText), text);
}

extern "C" void SetMenuIconSelected(MenuIcon* self, u8 selected) {
    self->selected = selected;
    self->SetSize(2);
}

extern "C" void SetMenuIconRotation(MenuIcon* self, f32 x, f32 y, f32 z) {
    Vec angles = {0.0f, 0.0f, 0.0f};
    angles.x = x;
    angles.y = y;
    angles.z = z;
    CopyVector(&self->rotation, &angles);
}

void MenuIcon::SetState(s32 action) {
    switch (action) {
    case 2:
        SetSize(2);
        break;
    case 3:
        SetSize(0);
        break;
    case 4:
        SetSize(3);
        break;
    }
}

extern "C" s32 DrawMenuIconLayers(MenuIcon* self) {
    f32 depth, vertical, horizontal;
    if (self->enlarged) {
        vertical = self->scale;
        horizontal = 1.25f * vertical;
        depth = self->depth - 16.0f;
    } else {
        vertical = self->scale;
        horizontal = self->scale;
        depth = self->depth;
    }
    if (self->showBackground) {
        self->background.SetScale(horizontal, vertical);
        self->background.SetDepth(depth);
        self->background.Draw();
    }
    if (self->hasIcon && self->group && self->animation) {
        self->group->SetPosition(self->position.x, self->position.y);
        self->animation->SetPosition(self->position.x, self->position.y);
        Vec groupScale = {0.0f, 0.0f, 1.0f};
        groupScale.x = vertical;
        groupScale.y = vertical;
        CopyVector(&self->group->scale, &groupScale);
        Vec animationScale = {0.0f, 0.0f, 1.0f};
        animationScale.x = vertical;
        animationScale.y = vertical;
        CopyVector(&self->animation->scale, &animationScale);
        self->group->position.z = depth - 4.0f;
        self->animation->position.z = depth - 4.0f;
        if (self->animated == 1) {
            self->animation->Update();
        }
        self->resource->ResetTexture();
        if (self->animated == 1) {
            self->animation->Draw();
        } else {
            self->group->Draw();
        }
        FinishAgcResourceDraw(self->resource);
    }
    if (self->showOverlay) {
        self->overlay.SetScale(horizontal, vertical);
        self->overlay.SetDepth(depth - 8.0f);
        self->overlay.Draw();
    }
    return 0;
}

extern "C" s32 DrawMenuIconModel(MenuIcon* self, u32 events) {
    s32 result = 0;
    if (self->hasIcon) {
        return 0;
    }
    if (self->model != NULL) {
        Point position = self->position;
        f32 depth, scale;
        if (self->enlarged) {
            if (self->showBackground) {
                position.x += -16.0f;
            }
            scale = self->scale;
            depth = self->depth - 16.0f;
        } else {
            scale = self->scale;
            depth = self->depth;
        }
        self->model->SetPosition(&position);
        if (self->showOverlay || self->spinning) {
            self->model->SetRotation(self->spin.x, self->spin.y, self->spin.z);
        } else {
            self->model->SetRotation(self->rotation.x, self->rotation.y, self->rotation.z);
        }
        self->model->width = 1.0f;
        self->model->SetDepth(depth - 4.0f);
        self->model->radius = 48.0f * scale;
        result = DrawModelPreview(self->model, events);
    }
    return result;
}

static inline void QueueDraw(TaskManager* tasks, DrawTask* task, u32 priority) {
    if (task->owner == NULL) {
        tasks->DrawQueue::Register(task, priority);
    }
}

bool MenuIcon::Register(TaskManager* tasks) {
    if (timer > 0) {
        scale += step;
        --timer;
    } else {
        scale = target;
    }
    if (showOverlay || spinning) {
        spin.y += 0.034906585f;
        if (57.29578f * spin.y > 360.0f) {
            spin.y -= 6.2831855f;
        }
    }
    QueueDraw(tasks, MarkerPass(), 0xC013);
    if (item != NoItem) {
        QueueDraw(tasks, TextPass(), 0xC903);
    }
    if (item != NoItem || actor != -1) {
        UpdateTask* update = &model->update;
        if (update->owner == NULL) {
            tasks->UpdateQueue::Register(update, 0x1000);
        }
        QueueDraw(tasks, FourthPass(), 0x2001);
        QueueDraw(tasks, &model->draw, 0xCF02);
    }
    return true;
}

template <> s32 MenuDrawTask<MenuIcon, 1>::Draw(u32) {
    MenuIcon* self = owner;
    if (self->enlarged == 1 && self->count > 1) {
        if (self->item == 28 || self->item == 29 || self->item == 30) {
            self->renderer.SetDepth(self->depth - 16.0f - 12.0f - 10.0f);
        } else {
            self->renderer.SetDepth(self->depth - 16.0f - 12.0f);
        }
        self->renderer.SetPosition(self->position.x, 16.0f + self->position.y);
        DrawOutlinedText(&self->renderer, GetTextBufferData(&self->prefix), 0, 0, 0);
        self->renderer.SetPosition(16.0f + self->position.x, 16.0f + self->position.y - 8.0f);
        DrawOutlinedText(&self->renderer, GetTextBufferData(&self->countText), 0, 0, 0);
    }
    return 0;
}
