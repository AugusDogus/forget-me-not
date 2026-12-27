#include "game/Directions.h"
#include "game/ConsoleElement.h"
#include "game/VectorMath.h"
#include "game/Screen.h"
#include "game/ScreenProjection.h"
#include "game/TextureBlocks.h"

#ifdef AWL_HOST
#include "game/Agc.inl"
#include "game/SlotDisplay.h"
typedef SlotDisplay::Screen CommandSlots;
#else
struct AgcFrameData {
    u32 quadCount, quads;
    s16 x, y;
};

struct Agc {
    AgcFrameData* Frame(u32, u32, u32);
};

extern "C" const Vec unitScaleVector;

struct AgcNode {
    virtual ~AgcNode() {}

    virtual void Draw() = 0;
    Agc* resource;
    Vec position, rotation, scale;
    s16 alphaOffset[4];

    AgcNode(Agc* data) : resource(data), position(origin), scale(unitScaleVector) {
        Vec zero = {0.0f, 0.0f, 0.0f};
        CopyVector(&rotation, &zero);
        ResetAlpha();
    }

    void ResetAlpha();
};

template <class T> struct AgcElement : AgcNode {
    T* entry;

    explicit AgcElement(Agc* data) : AgcNode(data), entry(NULL) {}

    virtual ~AgcElement() {}
};

struct AgcFrame : AgcElement<AgcFrameData> {
    explicit AgcFrame(Agc* data) : AgcElement<AgcFrameData>(data) {}

    virtual ~AgcFrame() {}

    virtual void Draw();
};

struct ConsoleItem : ConsoleElement {
    ConsoleItem(Agc*, u16, u16, u8, AgcFrame*);
    virtual ~ConsoleItem();
    void SetPosition(const Point*);
    void GetPosition(Point*);
    void SetDepth(f32);
    bool Register(TaskManager*);
    u8 data08[0x12C];
    u8 frame;
    bool active, restore, repeat;
    u8 draw[0x1C];
};
#endif

extern "C" {
void ConfigureConsoleItem(ConsoleItem*, Agc*, u16, u16, u8, AgcFrame*);
void SetConsoleItemScale(ConsoleItem*, const Vec*);
#ifdef AWL_HOST
ConsoleItem* ConfigureConsoleItemFade(ConsoleItem*, bool, s32, f32, f32, bool);
#else
void ConfigureConsoleItemFade(ConsoleItem*, bool, s32, f32, f32, bool);
#endif
void ConfigureConsoleItemScaling(ConsoleItem*, bool, s32, f32, f32, bool);
void UpdateConsoleItemAnimation(ConsoleItem*);
}

#ifndef AWL_HOST
struct ClockLabel : ConsoleElement {
    void SetPosition(const Point*);
    void GetPosition(Point*);
    void SetDepth(f32);
    bool Register(TaskManager*);

    u8 data08[0x208];
};

struct CommandSlots {
    u8 task[0x4C];
    s32 slots[4];
    s32 selection;
    s32 previous[4];
    s32 lastSelection;
    ConsoleItem buttons[4];
    ConsoleItem icons[4];
    ConsoleItem selectionButton;
    ConsoleItem selectionIcon;
    ConsoleItem border;
    ConsoleItem selectionBorder;
    ClockLabel clock;
    bool showSelection;
    Agc* resource;
};
#endif

extern "C" {
void QueueMenuBlending(TaskManager*);
void QueueMenuDepthTests(TaskManager*);
void QueueMenuAgcPass(TaskManager*);

void AdvanceCommandSlotAnimations(CommandSlots* self) {
    s32 i;
    for (i = 0; i < 4; ++i) {
        if (self->slots[i]) {
            UpdateConsoleItemAnimation(&self->icons[i]);
        }
    }
    if (self->showSelection && self->selection) {
        UpdateConsoleItemAnimation(&self->selectionIcon);
    }
    for (i = 0; i < 4; ++i) {
        UpdateConsoleItemAnimation(&self->buttons[i]);
    }
    if (self->showSelection) {
        UpdateConsoleItemAnimation(&self->selectionButton);
    }
}

#ifdef AWL_HOST
void AwlPositionGuideActions(CommandSlots*);
#endif

void DrawCommandSlots(CommandSlots* self) {
    s32 i;
    TaskManager* tasks = TaskManager::Instance();
#ifdef AWL_HOST
    AwlPositionGuideActions(self);
#endif
    QueueMenuBlending(tasks);
    QueueMenuDepthTests(tasks);
    QueueMenuAgcPass(tasks);
    self->clock.Register(tasks);
    for (i = 0; i < 4; ++i) {
        if (self->slots[i]) {
            self->icons[i].Register(tasks);
        }
    }
    if (self->showSelection && self->selection) {
        self->selectionIcon.Register(tasks);
    }
    for (i = 0; i < 4; ++i) {
        self->buttons[i].Register(tasks);
    }
    if (self->showSelection) {
        self->selectionButton.Register(tasks);
    }
    if (self->showSelection) {
        self->selectionBorder.Register(tasks);
    }
    self->border.Register(tasks);
}
}

static const u8 commandGroups[] = {
    0,  14, 14, 14, 14, 14, 17, 17, 17, 23, 26, 16, 16, 16, 16, 8,  8,  8,  8,  5,  5,
    13, 20, 6,  1,  21, 18, 15, 12, 4,  23, 23, 23, 25, 10, 3,  11, 11, 8,  22, 7,  3,
    3,  3,  8,  8,  33, 29, 9,  28, 11, 2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,
    2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,
    2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  12, 6,  2,  2,  24, 35, 36, 37,
};

extern "C" void UpdateCommandSlotIcon(CommandSlots* self, s32 slot, s32 command) {
    AgcFrame frame(self->resource);
    if (self->previous[slot] != command) {
        s32 group = commandGroups[command];
        if (group != commandGroups[self->previous[slot]]) {
            frame.entry = frame.resource->Frame(0, slot, 0);
            Point position;
            position.x = frame.entry->x;
            position.y = frame.entry->y;
            ConfigureConsoleItem(&self->icons[slot], self->resource, 1, group, 0, &frame);
            self->icons[slot].SetPosition(&position);
            self->icons[slot].SetDepth(0.5f);
            self->icons[slot].restore = true;
            if (slot == 0) {
                self->icons[slot].repeat = true;
            } else {
                self->icons[slot].repeat = false;
            }
            Vec scale = {1.2f, 1.2f, 1.2f};
            SetConsoleItemScale(&self->icons[slot], &scale);
            ConfigureConsoleItemFade(&self->icons[slot], true, 15, 0.0f, -255.0f, true);
            ConfigureConsoleItemScaling(&self->icons[slot], true, 15, 1.2f, 1.7f, true);
        }
        self->previous[slot] = command;
    }
}

extern "C" void UpdateSelectedCommandIcon(CommandSlots* self, s32 command) {
    AgcFrame frame(self->resource);
    if (self->lastSelection != command) {
        s32 group = commandGroups[command];
        if (group != commandGroups[self->lastSelection]) {
            frame.entry = frame.resource->Frame(0, 4, 0);
            Point position;
            position.x = frame.entry->x;
            position.y = frame.entry->y;
            ConfigureConsoleItem(&self->selectionIcon, self->resource, 1, group, 0, &frame);
            self->selectionIcon.SetPosition(&position);
            self->selectionIcon.SetDepth(0.5f);
            self->selectionIcon.restore = true;
            Vec scale = {1.0f, 1.0f, 1.0f};
            SetConsoleItemScale(&self->selectionIcon, &scale);
            ConfigureConsoleItemFade(&self->selectionIcon, true, 15, 0.0f, -255.0f, true);
            ConfigureConsoleItemScaling(&self->selectionIcon, true, 15, 1.0f, 1.5f, true);
        }
        self->lastSelection = command;
    }
}

extern "C" void InitializeScreenProjection(ScreenProjection* screen);

ScreenProjection::ScreenProjection() : Singleton<ScreenProjection, &gScreenProjection>(this) {
    InitializeScreenProjection(this);
}

ScreenProjection::~ScreenProjection() {}

extern "C" void InitializeScreenProjection(ScreenProjection* screen) {
    GXRenderModeObj* mode = gScreen->mode;
    u16 width = mode->fbWidth;
    u16 height = mode->efbHeight;
    s32 y = (480 - height) / 2;
    s32 top = y - 240;
    s32 bottom = 240 - y;
    screen->top = top;
    screen->bottom = bottom;
    s32 x = (640 - width) / 2;
    s32 left = x - 320;
    s32 right = 320 - x;
    screen->left = left;
    screen->right = right;
    PSMTXIdentity(screen->view);
}
