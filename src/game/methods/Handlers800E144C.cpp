#include "game/Field.h"
#include "game/Virtual.h"
#ifdef AWL_HOST
#include "game/ConsoleItem.h"
#include "game/ModelPreview.h"
#include "game/MenuCounters.h"
#endif

struct MapSoundListener;

extern "C" {
void UpdateMapSoundListener(MapSoundListener*);
void FadeMapSoundVolume(MapSoundListener*, f32, f32);
extern MapSoundListener* gMapSoundListener;

void MuteMapAudioForMenu() {
    FadeMapSoundVolume(gMapSoundListener, 0.0f, 0.0f);
    UpdateMapSoundListener(gMapSoundListener);
}

#ifdef AWL_HOST
ConsoleItem* ConfigureConsoleItemFade(ConsoleItem*, bool, s32, f32, f32, bool);

void SetConsoleItemAlphaOffset(ConsoleItem* self, s16 offset) {
    if (self->flags & 2) {
        ConfigureConsoleItemFade(self, false, 0, -255.0f, 0.0f, false);
    }
    self->alpha = offset;
    if (self->frame) {
        self->animation.SetAlphaOffset(offset);
    } else {
        self->group.SetAlphaOffset(offset);
    }
}
#else
void ConfigureConsoleItemFade(void*, bool, s32, f32, f32, bool);
void SetAgcNodeAlphaOffset(void*, s16);

void SetConsoleItemAlphaOffset(u8* self, s16 offset) {
    if (Field<s32>(self, 0x120) & 2) {
        ConfigureConsoleItemFade(self, false, 0, -255.0f, 0.0f, false);
    }
    Field<f32>(self, 0x128) = offset;
    if (Field<u8>(self, 0x134) != 0) {
        SetAgcNodeAlphaOffset(self + 0x4C, (s16)Field<f32>(self, 0x128));
        return;
    }
    SetAgcNodeAlphaOffset(self + 8, (s16)Field<f32>(self, 0x128));
}
#endif
}

#include "game/ConsoleItem.h"
#include "game/MenuRenderer.h"

#ifndef AWL_HOST
struct PairLabel : ConsoleElement {
    MenuTextLabel first, second;
};
#endif

struct IconElement : ConsoleElement {
    ConsoleItem item;
    Point position;
    f32 depth;
};

#ifndef AWL_HOST
struct MoneyCounter : ConsoleElement {
    ConsoleIcon icon;
    MenuRenderer renderer;
    Point position;
    f32 depth;
    bool visible;
};

struct NumberCounter : ConsoleElement {
    MenuRenderer renderer;
    ConsoleItem* icon;
    Point position;
    f32 depth;
};
#endif

#ifdef AWL_HOST
#include "game/ClockLabel.h"
#else
struct ClockLabel : ConsoleElement {
    MenuTextLabel periodLabel, hourLabel, minuteLabel;
    Point position;
    f32 depth;
};
#endif

#ifndef AWL_HOST
struct ModelPreview;
typedef Method0<0, 0xC, void> PreviewActor;
#endif

extern "C" {
void RegisterDrawTask(DrawQueue&, DrawTask*, u32);

s32 DrawQueuedMenuLabel(MenuDrawTask<MenuTextLabel>* self, u32) {
    self->owner->Draw();
    return 0;
}

void SetClippedLabelItem(ClippedLabel* self, s32 item) {
    self->item = item;
    self->hidden = true;
    self->FormatText();
}

void SetMenuPageLabelDepth(PairLabel* self, f32 depth) {
    self->first.SetDepth(depth);
    self->second.SetDepth(depth);
}

void PositionMenuPageLabels(PairLabel* self, const Point* second, const Point* first) {
    self->first.SetPosition(first);
    self->second.SetPosition(second);
}

bool QueueMenuPageLabels(PairLabel* self, TaskManager* tasks) {
    self->first.Register(tasks);
    self->second.Register(tasks);
    return true;
}

void SetClockLabelDepth(ClockLabel* self, f32 depth) {
    self->depth = depth;
    self->periodLabel.SetDepth(depth);
    self->hourLabel.SetDepth(depth);
    self->minuteLabel.SetDepth(depth);
}

s32 DrawClockLabels(MenuDrawTask<ClockLabel>* self, u32) {
    ClockLabel* clock = self->owner;
    clock->periodLabel.Render();
    clock->hourLabel.Render();
    clock->minuteLabel.Render();
    return 0;
}

s32 DrawMoneyCounterIcon(MenuDrawTask<MoneyCounter>* self, u32) {
    MoneyCounter* counter = self->owner;
    if (counter->visible) {
        counter->icon.Draw();
    }
    return 0;
}

void SetMoneyCounterDepth(MoneyCounter* self, f32 depth) {
    self->depth = depth;
    self->icon.SetDepth(depth);
    self->renderer.SetDepth(depth - 1.0f);
}

void SetNumberCounterDepth(NumberCounter* self, f32 depth) {
    self->depth = depth;
    self->renderer.SetDepth(depth - 1.0f);
    ConsoleElement* icon = self->icon;
    if (icon) {
        icon->SetDepth(depth);
    }
}

void SetIconElementDepth(IconElement* self, f32 depth) {
    self->depth = depth;
    self->item.SetDepth(depth);
}

static inline void QueuePass(TaskManager* tasks, DrawTask* task, u32 priority) {
    if (!task->owner) {
        RegisterDrawTask(*tasks, task, priority);
    }
}

static inline u32 MarkerPriority(ConsoleItem* item) {
    if (item->alpha < 0.0f || (item->flags & 2)) {
        return 0xC603;
    }
    return 0xC013;
}

bool QueueConsoleItemDraw(ConsoleItem* self, TaskManager* tasks) {
    u32 priority = MarkerPriority(self);
    QueuePass(tasks, self->MarkerPass(), priority);
    return true;
}

bool QueueMenuLabelDraw(MenuTextLabel* self, TaskManager* tasks) {
    QueuePass(tasks, self->TextPass(), 0xC903);
    return true;
}

#ifdef AWL_HOST
DrawTask* GetClippedLabelFramePass(ClippedLabel* self) {
    return &self->task;
}
#endif

bool QueueClippedLabelDraw(ClippedLabel* self, TaskManager* tasks) {
    QueuePass(tasks, self->FramePass(), 0xC503);
    u32 priority = MarkerPriority(self);
    QueuePass(tasks, self->MarkerPass(), priority);
    if (self->enabled && self->box.state == LabelFrame::Open) {
        self->label.Register(tasks);
    }
    return true;
}

bool QueueMenuTooltipDraw(ClippedLabel* self, TaskManager* tasks) {
    QueuePass(tasks, self->FramePass(), 0xC503);
    if (self->enabled && self->box.state == LabelFrame::Open) {
        self->label.Register(tasks);
    }
    return true;
}

bool QueueMenuSeasonLabelDraw(ConsoleElement* self, TaskManager* tasks) {
    QueuePass(tasks, self->TextPass(), 0xC903);
    return true;
}

bool QueueMenuDayLabelDraw(ConsoleElement* self, TaskManager* tasks) {
    QueuePass(tasks, self->TextPass(), 0xC903);
    return true;
}

bool QueueIconElementDraw(IconElement* self, TaskManager* tasks) {
    QueuePass(tasks, self->MarkerPass(), 0xC013);
    return true;
}

bool QueueMoneyCounterDraw(MoneyCounter* self, TaskManager* tasks) {
    QueuePass(tasks, self->MarkerPass(), 0xC013);
    QueuePass(tasks, self->TextPass(), 0xC903);
    return true;
}

bool QueueNumberCounterDraw(NumberCounter* self, TaskManager* tasks) {
    QueuePass(tasks, self->MarkerPass(), 0xC013);
    QueuePass(tasks, self->TextPass(), 0xC903);
    return true;
}

bool QueueClockLabelDraw(ClockLabel* self, TaskManager* tasks) {
    QueuePass(tasks, self->TextPass(), 0xC903);
    return true;
}

void UpdateModelPreviewActors(ModelPreview* self) {
#ifdef AWL_HOST
    if (self->actor) self->actor->Advance();
    if (self->animal) self->animal->Advance();
    if (self->pet) self->pet->Advance();
#else
    PreviewActor* actor = Field<PreviewActor*>(self, 0x9C);
    if (actor) {
        actor->Invoke();
    }
    PreviewActor* animal = Field<PreviewActor*>(self, 0xA0);
    if (animal) {
        animal->Invoke();
    }
    PreviewActor* pet = Field<PreviewActor*>(self, 0xA4);
    if (pet) {
        pet->Invoke();
    }
#endif
}
}
