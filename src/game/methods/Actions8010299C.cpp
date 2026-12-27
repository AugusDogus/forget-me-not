#include "dolphin/gx/GXStruct.h"
#include "game/EventCommands.h"
#include "game/EventFlags.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Message.h"
#include "game/OrbitCamera.h"
#include "game/ResourceArchive.h"
#include "game/Task.h"
#ifdef AWL_HOST
#include "game/RuntimeState.h"
#endif

struct DialogTask;
struct TextBuffer {
    void* vtable;
    u32 capacity;
    u8* data;
};

struct MessagePlayback : Message {
    DialogTask* window;
    TextBuffer text;
};

#ifndef AWL_HOST
struct EventManager : Task {
    u8 fields4C[0x14];
    u8 script[0x4480];
    u32 chapter;
    ResourceArchive common;
    ResourceArchive events;
    u8* buffer;
    u8* conditions;
    ResourceArchive dialogue;
};

#endif
struct QuantityMenu;

struct QuantityState {
    s32 kind;
    virtual ~QuantityState();
    QuantityMenu* menu;
};

struct MenuFrame {
    virtual ~MenuFrame();
    f32 x, y, width, height, depth;
    GXColor color;
    u32 root;
    s32 state;
    u8 fields24[0x38 - 0x24];
};

struct StandardMenuPanel : MenuFrame {
    s32 style;
};

struct QuantityMenu {
    virtual ~QuantityMenu();
    u8 cancel;
    s32 maximum, minimum, value;
    StandardMenuPanel panel;
    u8 state[0x14C];
};

extern "C" {
void ClearTextBuffer(TextBuffer*);
void ChangeQuantityMenuState(s32, void*, QuantityMenu*);
bool TryStartEventById(EventManager*, s32, s32, s32);
void BeginOpeningAgcWindow(MenuFrame*);
void UpdateAgcWindowTransition(MenuFrame*);
void CloseResourceArchive(ResourceArchive*);
#ifndef AWL_HOST
extern void* gRuntimeState;
#endif

void ClearMessagePlaybackBuffer(MessagePlayback* playback) {
    ClearTextBuffer(&playback->text);
}

bool OpenIdleQuantityMenu(QuantityState* self, s32 value, s32 maximum, s32 minimum, s8 cancel,
                          f32 x, f32 y) {
    self->menu->maximum = maximum;
    self->menu->minimum = minimum;
    self->menu->value = value;
    self->menu->cancel = cancel;
    QuantityMenu* menu = self->menu;
    menu->panel.x = x;
    menu->panel.y = y;
    menu->panel.width = 40.0f;
    menu->panel.height = 50.0f;
    menu->panel.depth = 0.5f;
    BeginOpeningAgcWindow(&self->menu->panel);
    menu = self->menu;
    ChangeQuantityMenuState(1, menu->state, menu);
    return true;
}

void UpdateQuantityMenuClosing(QuantityState* self) {
    UpdateAgcWindowTransition(&self->menu->panel);
    QuantityMenu* menu = self->menu;
    if (menu->panel.state == 3) {
        ChangeQuantityMenuState(0, menu->state, menu);
    }
}

void UpdateOrbitCamera(OrbitCamera& camera) {
    switch (camera.flags) {
    case 0:
        if (!camera.changed) {
            RecomputeCameraOrbit(camera);
            return;
        }
        camera.changed = false;
        return;
    case 1:
        RecomputeOrbitCameraEye(&camera);
        return;
    }
}

void UnloadChapterEventArchives(EventManager* manager) {
    CloseResourceArchive(&manager->events);
    delete[] manager->buffer;
    manager->buffer = NULL;
    delete[] manager->conditions;
    manager->conditions = NULL;
    CloseResourceArchive(&manager->dialogue);
    manager->chapter = -1;
}

bool TryStartEventIfAllowed(EventManager* manager, s32 id, s32 first, s32 second) {
#ifdef AWL_HOST
    if (gRuntimeState->field3F0) {
#else
    if (Field<u8>(gRuntimeState, 0x3F0)) {
#endif
        return false;
    }
    return TryStartEventById(manager, id, first, second);
}

#ifdef AWL_HOST
s32 ExecuteEventSceneCommand(EventInterpreter* event, s32 command) {
    return DispatchEventCommand(event, command, NULL);
#else
void ExecuteEventSceneCommand(EventState* event, s32 command) {
    DispatchEventCommand(event, command, NULL);
#endif
}

static inline void AdvanceEventFlags(EventFlags* flags) {
    const GameTime* clock = gClock;
    IncrementEventCounterRange(flags, -1, 30, true);
    IncrementEventCounterRange(flags, 31, 62, false);
    ClearActiveEventFlagRange(flags, -1, 158);
    if (clock->Day() == 0) {
        ClearActiveEventFlagRange(flags, 159, 190);
        if (clock->Season() == 0) {
            ClearActiveEventFlagRange(flags, 191, 222);
        }
    }
}

void AdvanceDiaryEventFlags(EventFlags* flags) {
    AdvanceEventFlags(flags);
}

void AdvanceChapterEventFlags(EventFlags* flags) {
    AdvanceEventFlags(flags);
}
}
