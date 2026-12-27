#include "dolphin/gx/GXStruct.h"
#include "dolphin/gx/GXPixel.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Message.h"
#include "game/OrbitCamera.h"
#include "game/Task.h"
#ifdef AWL_HOST
#include "game/EventInterpreter.h"
#include "game/MessagePlayer.h"
#endif

extern "C" {
void RegisterDrawTask(DrawQueue&, DrawTask*, u32);
extern TaskManager* gTasksAlias;
}

struct ObjectTreeData;
struct EventManager;
struct EventState;
struct ResourceDirectory;

namespace {
struct WaterTask : Task {
    ObjectTreeData* tree;
};

struct Window {
    virtual ~Window();
    f32 left, top, width, height, depth;
    GXColor color;
    u32 root;
    enum State { Opening, Closing, Open, Closed };
    State state;
    u8 alignment, visible;
    u32 current, end, start, duration;
};

struct MenuPanel : Window {
    s32 style;
};

struct PagedMenu {
    virtual ~PagedMenu();
    u32 selected;
    u8 cancel;
#ifdef AWL_HOST
    struct {
        void* vtable;
        u32 offset, count, blocks;
        void* first;
    } lines;
#else
    u8 lines[0x14];
#endif
    MenuPanel panel;
};

struct PagedState {
    virtual ~PagedState();
    PagedMenu* menu;
};

struct QuantityMenu {
    virtual ~QuantityMenu();
    u8 cancel;
    s32 maximum, minimum, value;
    MenuPanel panel;
    u8 state[0x14C];
};

struct QuantityState {
    s32 kind;
    virtual ~QuantityState();
    QuantityMenu* menu;
};

struct DialogueWindow;

#ifdef AWL_HOST
typedef MessagePlayer Playback;
#else
struct Playback : Message {
    DialogueWindow* window;
    u8 text[0xC];
    const u8* start;
    const u8* cursor;
    u32 visible, pageLength, nextTick, interval;
    u8 flags;
    bool deferred;
};
#endif

struct DialogueWindow : TaskLinks {
#ifdef AWL_HOST
    s32 status __attribute__((aligned(__alignof__(DialogContents))));
#else
    s32 status;
#endif
    u32 color, shadow;
    f32 y;
    s32 kind;
    Window* panel;
    s32 speaker;
#ifdef AWL_HOST
    MessageFormatter formatter;
#else
    u8 formatter[0x68];
#endif
    Playback playback;

    void Queue() {
        RegisterDrawTask(*gTasksAlias, this, 0xCFFF);
    }
};

struct ChoiceLayout : Message {
    u32 columns, column, length, rows;
    const u8* end;
    u32 count;
};
}

extern "C" {
u32 GetGameTimeChapter(const GameTime*);
void AddGameTimeMinutes(GameTime*, u32);
void DrawMapWaterTree(WaterTask*, ObjectTreeData*, bool);
void ClearMessagePlaybackBuffer(Playback*);
void ChangePagedItemMenuState(PagedMenu*, s32);
void ChangeQuantityMenuState(s32, void*, QuantityMenu*);
void ClearEventActors(void*);
bool LoadChapterEventArchives(EventManager*, u32);
void ResetEventCameraTask(void*);
void SetEraseTargetCheck(void*, u32);
void SetEraseTargetActor(void*, s32);
u32 GetFrameClockMilliseconds();
void RegisterUpdateTask(UpdateQueue&, UpdateTask*, u32);
void BeginOpeningAgcWindow(Window*);
void UpdateAgcWindowTransition(Window*);
void DrawAgcWindowIfVisible(Window*);
void ActivateScriptTask(void*);
void StopScriptTask(void*);
void SetScriptDrawPriority(void*, u32);
u32 GetMessageTokenLength(const Message*, const u8*);
const u8* GetNextMessageToken(const Message*, const u8*);
u32 GetMessageTokenArgument(const Message*, const u8*, s32);
void ClearPackedArray(void*);
void PopSoundArchiveGroup(void*);
void* GetResourceFileAddress(ResourceDirectory*, s32);
extern void* gEraseManager;
#ifndef AWL_HOST
extern EventManager* gEventManager;
extern void* gSoundManager;
#endif
extern GameClock* gClockAlias;
extern s32 pendingEventMinutes;

s32 QueueMapWaterUpdate(WaterTask* water, u32) {
    RegisterUpdateTask(*gTasksAlias, water, 0x1000);
    return 0;
}

s32 DrawMapWater(WaterTask* water, u32) {
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_CLEAR);
    DrawMapWaterTree(water, water->tree, false);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
    DrawMapWaterTree(water, water->tree, true);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    return 0;
}

void BeginDialogueWindowOpening(DialogueWindow* window) {
    window->Queue();
    BeginOpeningAgcWindow(window->panel);
    window->status = 2;
}

void DrawInitialDialoguePanel(DialogueWindow* window) {
    DrawAgcWindowIfVisible(window->panel);
}

void UpdateDialogueWindowOpening(DialogueWindow* window) {
    window->Queue();
    UpdateAgcWindowTransition(window->panel);
    if (window->panel->state == Window::Open) {
        window->status = 3;
    }
}

void DrawOpeningDialoguePanel(DialogueWindow* window) {
    DrawAgcWindowIfVisible(window->panel);
}

void UpdateDialogueWindowClosing(DialogueWindow* window) {
    window->Queue();
    UpdateAgcWindowTransition(window->panel);
    if (window->panel->state == Window::Closed) {
        window->status = 0;
        ClearMessagePlaybackBuffer(&window->playback);
        window->speaker = -1;
    }
}

void DrawClosingDialoguePanel(DialogueWindow* window) {
    DrawAgcWindowIfVisible(window->panel);
}

void ResetMessageRevealTimer(Playback* playback) {
    playback->nextTick = GetFrameClockMilliseconds() - (playback->interval + 1);
}

bool DeferMessagePlaybackToken(Playback* playback, const u8* token) {
    if (playback->deferred) {
        playback->cursor = token;
    }
    return playback->deferred;
}

bool DelayMessageReveal(Playback* playback, const u8* token) {
    playback->nextTick = GetFrameClockMilliseconds() - (playback->interval + 1);
    playback->nextTick += GetMessageTokenArgument(playback, token, 0);
    playback->cursor = GetNextMessageToken(playback, token);
    return true;
}

#ifndef AWL_HOST
void DrawOpeningChoiceMenu(void* menu) {
    DrawAgcWindowIfVisible(Field<Window*>(menu, 0x1C));
}

void DrawClosingChoiceMenu(void* menu) {
    DrawAgcWindowIfVisible(Field<Window*>(menu, 0x1C));
}
#endif

void SetPagedItemMenuBounds(PagedMenu* menu, f32 x, f32 y) {
    menu->panel.left = x;
    menu->panel.top = y;
    menu->panel.width = 430.0f;
    menu->panel.height = 180.0f;
}

void UpdatePagedItemMenuOpening(PagedState* state) {
    Window& panel = state->menu->panel;
    UpdateAgcWindowTransition(&panel);
    if (panel.state == Window::Open) {
        ChangePagedItemMenuState(state->menu, 2);
    }
}

void DrawOpeningPagedItemMenu(PagedState* state) {
    DrawAgcWindowIfVisible(&state->menu->panel);
}

void UpdatePagedItemMenuClosing(PagedState* state) {
    Window& panel = state->menu->panel;
    UpdateAgcWindowTransition(&panel);
    if (panel.state == Window::Closed) {
        ChangePagedItemMenuState(state->menu, 0);
    }
}

void DrawClosingPagedItemMenu(PagedState* state) {
    DrawAgcWindowIfVisible(&state->menu->panel);
}

void UpdateQuantityMenuOpening(QuantityState* state) {
    Window& panel = state->menu->panel;
    UpdateAgcWindowTransition(&panel);
    if (panel.state == Window::Open) {
        QuantityMenu* menu = state->menu;
        ChangeQuantityMenuState(2, menu->state, menu);
    }
}

void DrawOpeningQuantityMenu(QuantityState* state) {
    DrawAgcWindowIfVisible(&state->menu->panel);
}

void DrawClosingQuantityMenu(QuantityState* state) {
    DrawAgcWindowIfVisible(&state->menu->panel);
}

bool CountChoiceTokenBytes(ChoiceLayout* layout, const u8* token) {
    layout->length += GetMessageTokenLength(layout, token);
    return false;
}

bool FinishChoiceLayoutRow(ChoiceLayout* layout, const u8* token) {
    if (layout->column > layout->columns) {
        layout->columns = layout->column;
    }
    ++layout->rows;
    layout->column = 0;
    layout->length += GetMessageTokenLength(layout, token);
    if (layout->rows >= layout->count) {
        layout->end = token;
        return true;
    }
    return false;
}

bool MeasureWideChoiceGlyph(ChoiceLayout* layout, const u8* token) {
    ++layout->column;
    layout->length += GetMessageTokenLength(layout, token);
    return false;
}

void BindOrbitCameraTarget(OrbitCamera* camera, const Vec* target) {
    switch (camera->flags) {
    case 0:
        break;
    case 1:
    default:
        RecomputeOrbitCameraEye(camera);
        break;
    }
    camera->target = target;
    RecomputeCameraOrbit(*camera);
}

void SetOrbitCameraAngles(OrbitCamera* camera, f32 pitch, f32 yaw) {
    camera->rotation.x = pitch;
    camera->rotation.y = yaw;
    RecomputeOrbitCameraEye(camera);
}

void ActivateEventScript(void* script) {
    SetScriptDrawPriority(script, 0x2011);
    ActivateScriptTask(script);
}

#ifdef AWL_HOST
void ResetEventScene(EventInterpreter* script) {
    script->Reset();
}
#else
void ResetEventScene(u8* script) {
    StopScriptTask(script);
    ResetEventCameraTask(script + 0x550);
    ClearEventActors(script);
    ClearPackedArray(script + 0x658);
    SetEraseTargetCheck(gEraseManager, 1);
    SetEraseTargetActor(gEraseManager, 0);
    u8& soundLoaded = Field<u8>(script, 0x67C);
    if (soundLoaded) {
        soundLoaded = 0;
        PopSoundArchiveGroup(Field<void*>(gSoundManager, 0x50));
    }
}
#endif

void AdvanceEventMinutes(EventState*, s32 minutes) {
#ifdef AWL_HOST
    if (gEventManager->state == 2) {
#else
    if (Field<s32>(gEventManager, 0x4574) == 2) {
#endif
        pendingEventMinutes += minutes;
    } else {
        AddGameTimeMinutes(gClockAlias, minutes);
    }
}

const void* GetEventDialogueScript(EventManager* events, s32 asset) {
#ifdef AWL_HOST
    if (asset <= 0 || u32(asset) >= events->dialogue.handle.entryNum) return NULL;
    return events->dialogue.Address(asset);
#else
    return GetResourceFileAddress(&Field<ResourceDirectory>(events, 0x453C), asset);
#endif
}

void LoadCurrentChapterEvents(EventManager* events) {
    LoadChapterEventArchives(events, GetGameTimeChapter(gClockAlias));
}
}
