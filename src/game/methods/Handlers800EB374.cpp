#include "game/ConsoleItem.h"
#include "game/MenuIcon.h"
#ifdef AWL_HOST
#include "game/ListMenu.h"
#include "game/NumberPicker.h"
#include "game/Spinner.h"
#endif

extern "C" MenuIcon* StartMenuIconScale(MenuIcon*, f32);

extern "C" void SetMenuIconSize(MenuIcon* self, s32 mode) {
    enum Size { Normal, Selected, Enlarged, Preview };
    if (self->selected) {
        mode = Selected;
    }
    switch (mode) {
    case Normal:
        self->enlarged = false;
        StartMenuIconScale(self, 1.0f);
        break;
    case Selected:
        StartMenuIconScale(self, 1.5f);
        break;
    case Enlarged:
        self->enlarged = true;
        StartMenuIconScale(self, 2.0f);
        break;
    case Preview:
        StartMenuIconScale(self, 4.6666665f);
        break;
    }
}

#ifndef AWL_HOST
struct MenuArrow : ConsoleElement {
    void SetPosition(const Point*);
    void GetPosition(Point*);
    void SetDepth(f32);

    ConsoleItem item;
    Point position;
    f32 depth;
    s32 frames, speed;
    bool fadeOut, visible, steady;
    MenuDrawTask<MenuArrow, 0> task;
};

struct NumberPicker : ConsoleElement {
    ConsoleItem icon;
    MenuArrow up, down;
    MenuTextLabel label;
    Point position;
    f32 depth;
    s32 width, current, maximum, minimum, digits;
    u8 enabled;
    bool centered, showIcon;
};

struct Spinner : ConsoleElement {
    Point position;
    f32 depth;
    s32 width;
    MenuTextBuffer* options;
    s32 count, selected;
    Overlay up, down;
    MenuRenderer renderer;
    bool enabled;
};

struct ListMenu : ConsoleElement {
    LabelFrame box;
    ConsoleIcon marker;
    MenuTextLabel label, detail, suffix;
    Point position, offset;
    f32 depth;

    void SetLabelDepths(f32 value) {
        label.SetDepth(value);
        detail.SetDepth(value);
        suffix.SetDepth(value);
    }
};
#endif

extern "C" {
void RegisterDrawTask(DrawQueue&, DrawTask*, u32);
void SelectAgcAnimationRoot(AgcAnimation*, u32);
void SelectAgcGroup(AgcGroup*, u32, u32);

void SetMenuIconPosition(MenuIcon* self, const Point* position) {
    self->position.x = position->x;
    self->position.y = position->y;
    self->background.SetPosition(position);
    self->overlay.SetPosition(position);
}

static inline void QueueDraw(TaskManager* tasks, DrawTask* task, u32 priority) {
    if (task->owner == NULL) {
        RegisterDrawTask(*tasks, task, priority);
    }
}

void SetNumberPickerIcon(NumberPicker* self, Agc* data, u16 root, u16 group, u8 frame) {
    ConsoleItem& icon = self->icon;
    icon.icon = data;
    icon.group.resource = data;
    icon.animation.resource = data;
    SelectAgcGroup(&icon.group, root, group);
    SelectAgcAnimationRoot(&icon.animation, root);
    icon.frame = frame;
    self->showIcon = true;
    self->SetPosition(&self->position);
    self->SetDepth(self->depth);
}

void SetSpinnerDepth(Spinner* self, f32 depth) {
    self->depth = depth;
    self->up.SetDepth(depth);
    self->down.SetDepth(depth);
}

void SetListMenuDepth(ListMenu* self, f32 depth) {
    self->depth = depth;
    self->box.depth = depth;
    self->marker.SetDepth(depth - 2.0f);
    self->SetLabelDepths(depth - 1.0f);
}

void SetListMenuOverlayDepths(ListMenu* self) {
    self->depth = 0.8f;
    self->box.depth = 0.8f;
    self->marker.SetDepth(0.2f);
    self->SetLabelDepths(0.5f);
}

bool RegisterListMenuDrawPasses(ListMenu* self, TaskManager* tasks) {
    QueueDraw(tasks, self->FramePass(), 0xC002);
    QueueDraw(tasks, self->MarkerPass(), 0xC013);
    QueueDraw(tasks, self->TextPass(), 0xC903);
    return true;
}

bool QueueMenuTabDraw(ConsoleElement* self, TaskManager* tasks) {
    QueueDraw(tasks, self->MarkerPass(), 0xC013);
    return true;
}

void SetNumberPickerDepth(NumberPicker* self, f32 depth) {
    self->depth = depth;
    self->label.SetDepth(depth);
    self->up.SetDepth(depth);
    self->down.SetDepth(depth);
    if (self->showIcon) {
        self->icon.SetDepth(depth);
    }
}

bool QueueNumberPickerDraw(NumberPicker* self, TaskManager* tasks) {
    QueueDraw(tasks, self->MarkerPass(), 0xC013);
    QueueDraw(tasks, self->TextPass(), 0xC903);
    return true;
}

s32 DrawNumberPickerCaption(MenuDrawTask<NumberPicker, 1>* task, u32) {
    NumberPicker* picker = task->owner;
    if (picker->enabled == 1) {
        picker->label.Draw();
    }
    return 0;
}

bool RegisterSpinnerDrawPasses(Spinner* self, TaskManager* tasks) {
    QueueDraw(tasks, self->MarkerPass(), 0xC013);
    QueueDraw(tasks, self->TextPass(), 0xC903);
    return true;
}

s32 DrawSpinnerArrows(MenuDrawTask<Spinner, 0>* task, u32) {
    Spinner* spinner = task->owner;
    if (spinner->enabled) {
        if (spinner->selected > 0) {
            spinner->down.Draw();
        }
        if (spinner->selected < spinner->count - 1) {
            spinner->up.Draw();
        }
    }
    return 0;
}
}

#ifdef AWL_HOST
extern "C" s32 DrawNumberPickerMarkerPass(MenuDrawTask<NumberPicker>*);

void ListMenu::SetDepth(f32 value) { SetListMenuDepth(this, value); }
bool ListMenu::Register(TaskManager* tasks) { return RegisterListMenuDrawPasses(this, tasks); }

void NumberPicker::SetDepth(f32 value) { SetNumberPickerDepth(this, value); }
bool NumberPicker::Register(TaskManager* tasks) { return QueueNumberPickerDraw(this, tasks); }

template <> s32 MenuDrawTask<NumberPicker>::Draw(u32) {
    return DrawNumberPickerMarkerPass(this);
}

template <> s32 MenuDrawTask<NumberPicker, 1>::Draw(u32 events) {
    return DrawNumberPickerCaption(this, events);
}
#endif
