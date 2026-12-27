#include "game/Field.h"
#ifdef AWL_HOST
#include "game/EventInterpreter.h"
#endif

#ifndef AWL_HOST
struct CameraAngles {
    u8 reserved[0x2C];
    f32 pitch;
    f32 yaw;
};
#endif

struct ChoiceMenu;
struct DialogWindow;
struct MenuTextBlock;
struct SoundArchives;
struct DrawQueue;
struct DrawTask;
struct EventState;
struct EventView;
struct PackedArray;

struct MenuFrame {
    void* vtable;
    f32 x, y, width, height, depth;
    s32 color, style, mode;
    u8 alpha, visible;
    u32 timer[4];
};

struct MenuPanel : MenuFrame {
    s32 kind;
};

struct MoneyPanel : MenuPanel {
    u8 text[0x2C];
};

struct PagedMenu {
    void* vtable;
    u32 selected;
    u8 cancel;
    struct {
        void* vtable;
        u32 offset, count, blocks;
        MenuTextBlock* first;
    } lines;
    u8 panel[0x3C];
    u8 state[0x1DC];
};

enum ScriptStatus { ScriptStopped, ScriptRunning, ScriptPaused };
typedef void (ChoiceMenu::*ChoiceHandler)();

extern "C" {
void SetGameFrameCallback(void (*)());
void ResetPagedItemMenu(PagedMenu*);
void DrawMoneyPanel(MoneyPanel*);
void ConstructStandardItemMenuPanel(PagedMenu*);
void ConstructIdleItemMenuState(PagedMenu*);
bool ComputeOrbitAngleStep(f32*, f32, f32, f32);
#ifndef AWL_HOST
void RecomputeOrbitCameraEye(CameraAngles*);
#endif
void ClearEventActors(EventState*);
void ProcessPendingEventMinutes();
s32 ResetEventCameraTask(EventView*);
void SetEraseTargetCheck(void*, u8);
void* SetEraseTargetActor(void*, s32);
void RegisterDrawTask(DrawQueue*, DrawTask*, u32);
MenuFrame* ConstructAgcWindow(MenuFrame*, s32, s32, s32, s32, u8, f32, f32, f32, f32, f32);
void BeginClosingAgcWindow(MenuFrame*);
void ShowMenuFrame(MenuFrame*);
void HideMenuFrame(MenuFrame*);
void UpdateAgcWindowTransition(MenuFrame*);
void StopScriptTask(EventState*);
#ifdef AWL_HOST
s32 BeginScriptTaskUpdate(ScriptTask*);
#else
s32 BeginScriptTaskUpdate(EventState*);
#endif
void ClearPackedArray(PackedArray*);
u16 PopSoundArchiveGroup(SoundArchives*);
extern u8 lbl_802BD530[];
extern u8 lbl_802BD540[];
extern ChoiceHandler choiceMenuStateHandlers[][2];
extern u8 lbl_802BD7F8[];
extern u8 lbl_802BD804[];
extern MoneyPanel eventMoneyPanel;
extern DrawTask lbl_802F3A84;
extern void* gEraseManager;
extern void* gSoundManager;
extern void* gTasksAlias;
extern u32 pendingEventMinutes;

#ifndef AWL_HOST
void CloseDialogueWindow(DialogWindow* self) {
    s32& state = Field<s32>(self, 0x48);
    if (state == 1 || state == 2 || state == 3) {
        state = 4;
        BeginClosingAgcWindow(Field<MenuFrame*>(self, 0x5C));
    }
}
#endif

MenuFrame* ConstructStandardMessagePanel(MenuFrame* self) {
    ConstructAgcWindow(self, -1, 0, 3, 0, 0, -280.0f, 0.0f, 560.0f, 96.0f, 0.5f);
    self->vtable = lbl_802BD530;
    return self;
}

MenuFrame* ConstructAlternateMessagePanel(MenuFrame* self) {
    ConstructAgcWindow(self, -1, 0, 3, 0, 0, -280.0f, 0.0f, 560.0f, 96.0f, 0.5f);
    self->vtable = lbl_802BD540;
    return self;
}

#ifndef AWL_HOST
void UpdateChoiceMenuOpening(ChoiceMenu* self) {
    MenuPanel*& panel = Field<MenuPanel*>(self, 0x1C);
    UpdateAgcWindowTransition(panel);
    if (panel->mode == 2) {
        Field<ChoiceHandler*>(self, 0x34) = choiceMenuStateHandlers[2];
    }
}
#endif

PagedMenu* ConstructPagedItemMenu(PagedMenu* self) {
#ifndef AWL_HOST
    self->vtable = lbl_802BD7F8;
#endif
    self->selected = 0;
    self->cancel = 0;
#ifndef AWL_HOST
    self->lines.vtable = lbl_802BD804;
#endif
    self->lines.offset = 0;
    self->lines.count = 0;
    self->lines.blocks = 0;
    self->lines.first = NULL;
    ConstructStandardItemMenuPanel(self);
    ConstructIdleItemMenuState(self);
    ResetPagedItemMenu(self);
    return self;
}

#ifdef AWL_HOST
bool StepOrbitCameraPitch(OrbitCamera* self, f32 target, f32 step) {
    f32 delta;
    bool done = ComputeOrbitAngleStep(&delta, self->rotation.x, target, step);
    self->rotation.x = done ? target : self->rotation.x + delta;
    RecomputeOrbitCameraEye(self);
    return done;
}
#else
bool StepOrbitCameraPitch(CameraAngles* self, f32 target, f32 step) {
    f32 delta;
    bool done = ComputeOrbitAngleStep(&delta, self->pitch, target, step);
    if (!done) {
        self->pitch += delta;
        RecomputeOrbitCameraEye(self);
    } else {
        self->pitch = target;
        RecomputeOrbitCameraEye(self);
    }
    return done;
}
#endif

#ifdef AWL_HOST
s32 UpdateEventScene(EventInterpreter* self, u32 events) {
#else
s32 UpdateEventScene(EventState* self, u32 events) {
#endif
    if (events & 0x400) {
        return 0;
    }
    s32 result = 0;
#ifdef AWL_HOST
    if (self->status != ScriptStopped) {
        result = BeginScriptTaskUpdate(self);
        if (self->Idle()) self->Reset();
    }
#else
    if (Field<ScriptStatus>(self, 0x52C) != ScriptStopped) {
        result = BeginScriptTaskUpdate(self);
        if (Field<ScriptStatus>(self, 0x52C) == ScriptStopped && Field<s32>(self, 0x620) == -1) {
            StopScriptTask(self);
            ResetEventCameraTask(&Field<EventView>(self, 0x550));
            ClearEventActors(self);
            ClearPackedArray(&Field<PackedArray>(self, 0x658));
            SetEraseTargetCheck(gEraseManager, 1);
            SetEraseTargetActor(gEraseManager, 0);
            if (Field<bool>(self, 0x67C)) {
                Field<bool>(self, 0x67C) = false;
                PopSoundArchiveGroup(Field<SoundArchives*>(gSoundManager, 0x50));
            }
        }
    }
#endif
    if (pendingEventMinutes != 0) {
        SetGameFrameCallback(&ProcessPendingEventMinutes);
    }
#ifdef AWL_HOST
    if (self->drawOverlay) {
        gTasks->DrawQueue::Register(&lbl_802F3A84, 0xD003);
    }
#else
    if (Field<u8>(self, 0x628) == 1) {
        RegisterDrawTask(&Field<DrawQueue>(gTasksAlias, 0x48), &lbl_802F3A84, 0xD003);
    }
#endif
    return result;
}

#ifdef AWL_HOST
void SetEventMoneyPanelVisible(EventInterpreter* self, u8 visible) {
    self->drawOverlay = visible != 0;
    if (self->drawOverlay) {
#else
void SetEventMoneyPanelVisible(EventState* self, u8 visible) {
    Field<u8>(self, 0x628) = visible;
    if (Field<u8>(self, 0x628) == 1) {
#endif
        eventMoneyPanel.x = 20.0f;
        eventMoneyPanel.y = -180.0f;
        ShowMenuFrame(&eventMoneyPanel);
        return;
    }
    HideMenuFrame(&eventMoneyPanel);
}

s32 DrawEventMoneyPanel() {
    DrawMoneyPanel(&eventMoneyPanel);
    return 0;
}
}
