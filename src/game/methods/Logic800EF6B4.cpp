#include "game/ConsoleItem.h"
#include "game/GameTime.h"
#include "game/Light.h"
#include "game/Memory.h"
#include "dolphin/gx/GXStruct.h"

#ifdef AWL_HOST
#include "game/IconGauge.h"
#else
struct GaugeBox {
    GaugeBox(s32, s32, s32, u32, u8, f32, f32, f32, f32, f32);

    virtual ~GaugeBox() {}

    f32 x, y, width, height, depth;
    s32 color;
    s32 mode;
    u8 field20[0x18];

    void Set(f32 x, f32 y, f32 width, f32 height, f32 depth) {
        this->x = x;
        this->y = y;
        this->width = width;
        this->height = height;
        this->depth = depth;
    }

    void Refresh();
};

template <class T> struct GaugeDraw : DrawTask {
    GaugeDraw(T* target) : target(target) {}

    virtual s32 Draw(u32);
    T* target;
};

struct IconGauge : ConsoleElement {
    IconGauge();
    virtual ~IconGauge();
    virtual void SetPosition(const Point*);
    virtual void GetPosition(Point*);
    virtual void SetDepth(f32);
    virtual bool Register(TaskManager*);
    virtual DrawTask* FramePass();

    Point position;
    f32 depth;
    f32 width;
    ConsoleItem icons[20];
    GaugeBox box;
    s32 count, value, limit;
    GaugeDraw<IconGauge> draw;
};
#endif

extern "C" {
extern Point lbl_8034CE70;
extern Agc* activeMenu;
}

IconGauge::IconGauge()
    : position(lbl_8034CE70), depth(0.0f), width(320.0f),
      box(-1, 0, 3, 256, 51, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f), count(0), value(0), limit(45),
      draw(this) {
    box.Set(position.x, position.y, width, 16.0f, depth);
    box.mode = 2;
    box.Refresh();
}

IconGauge::~IconGauge() {}

void IconGauge::SetPosition(const Point* point) {
    Vec angle = {0.0f, 0.0f, 1.5707964f};
    position.x = point->x;
    position.y = point->y;
    Point child;
    child.y = 16.0f + point->y;
    for (s32 i = 0; i < 20; ++i) {
        child.x = 8.0f + point->x + i * 16;
        icons[i].SetPosition(&child);
        icons[i].rotation = angle;
    }
    box.Set(position.x, position.y, width, 16.0f, depth);
}

void IconGauge::SetDepth(f32 z) {
    depth = z;
    for (s32 i = 0; i < 20; ++i)
        icons[i].SetDepth(z - 16.0f);
    box.Set(position.x, position.y, width, 16.0f, z);
}

extern "C" void RefreshIconGauge(IconGauge* self) {
    s32 i;
    s32 count = self->count;
    for (i = 0; i < count; ++i) {
        MenuIconKey& key = menuIconKeys[10];
        self->icons[i].Select(activeMenu, key.root, key.group, key.animated);
    }
    self->SetPosition(&self->position);
    self->SetDepth(self->depth);
}

bool IconGauge::Register(TaskManager* tasks) {
    DrawTask* drawTask = FramePass();
    if (!drawTask->owner)
        tasks->DrawQueue::Register(drawTask, 0xC002);
    s32 size = count;
    for (s32 i = 0; i < size; ++i)
        icons[i].Register(tasks);
    return true;
}

struct MenuText {
    MenuText();
    virtual ~MenuText();
    u32 capacity;
    u8* data;
};

struct MenuFormatter {
    MenuFormatter();

    virtual ~MenuFormatter() {}

    const u8* text[8];
    u32 numbers[8];
    u8 data44[0x24];
};

extern "C" {
extern void* gMessageBank;

s32 menuSoundGroupCount;
MenuText* menuSeasonLabels;
MenuText* menuYearLabels;

const u8* GetMessageText(void*, u32, u32);
u32 MeasureFormattedMessageBytes(MenuFormatter*, const u8*);
u8* FormatMessageIntoBuffer(MenuFormatter*, u8*, const u8*);
u8* GetTextBufferData(const MenuText*);
MenuText* AssignTextBufferMessage(MenuText*, const u8*);
void ReserveTextBuffer(MenuText*, u32);

#ifdef AWL_HOST
void DeleteMenuDateLabels(MenuText* labels) {
    delete[] labels;
}
#endif

void CacheConsoleDateLabels() {
    void* messages = gMessageBank;
    MenuFormatter formatter;
    if (menuSeasonLabels)
        return;

    menuSeasonLabels = new ("ConsoleCommon.cpp", 5970) MenuText[4];
    for (s32 i = 0; i < 4U; ++i)
        AssignTextBufferMessage(&menuSeasonLabels[i], GetMessageText(messages, 0x41, i));

    GameTime date;
    menuYearLabels = new ("ConsoleCommon.cpp", 5980) MenuText[10];
    u32 year;
    const u8* format = GetMessageText(messages, 0x41, 0x2B);
    date.Set(0, 0, 0, 0, 0, 0, 0);
    for (year = 0; year < 10; ++year) {
        formatter.text[0] = GetMessageText(messages, 0x41, date.Chapter() + 4);
        formatter.numbers[0] = date.YearInChapter() + 1;
        ReserveTextBuffer(&menuYearLabels[year], MeasureFormattedMessageBytes(&formatter, format));
        FormatMessageIntoBuffer(&formatter, GetTextBufferData(&menuYearLabels[year]), format);
        date.AddYears(1);
    }
}
}

template <class T> inline void ListNode<T>::Detach() {
    ListNode* left = prev;
    ListNode* right = next;
    if (left)
        left->next = right;
    if (right)
        right->prev = left;
    prev = NULL;
    next = NULL;
    owner = NULL;
}

struct DepthAlways {
    virtual ~DepthAlways() {}
};

struct DepthLEqual {
    virtual ~DepthLEqual() {}
};

struct SetClearColor {
    virtual ~SetClearColor() {}

    GXColor color;
};

struct SetBlending {
    virtual ~SetBlending() {}
};

struct BeginAgc {
    virtual ~BeginAgc() {}
};

struct EndAgc {
    virtual ~EndAgc() {}
};

struct MenuLighting {
    virtual ~MenuLighting() {}
};

template <class T> struct MenuDraw : DrawTask {
    explicit MenuDraw(T* target) : target(target) {}

    virtual ~MenuDraw() {}

    virtual s32 Draw(u32);
    T* target;
};

struct MenuUpdate : UpdateTask {
    explicit MenuUpdate(MenuLighting* target) : target(target) {}

    virtual ~MenuUpdate();

    virtual s32 LateUpdate(u32);
    MenuLighting* target;
};

MenuUpdate::~MenuUpdate() {}

extern "C" {
Light menuLight;
}

static DepthAlways depthAlways;
static DepthLEqual depthLEqual;
static SetClearColor setClearColor;
static SetBlending setBlending;
static BeginAgc beginAgc;
static EndAgc endAgc;
static MenuLighting lighting;

static MenuDraw<DepthAlways> drawAlways(&depthAlways);
static MenuDraw<DepthLEqual> drawLEqual(&depthLEqual);
static MenuDraw<SetClearColor> drawClear(&setClearColor);
static MenuDraw<SetBlending> drawBlended(&setBlending);
static MenuDraw<BeginAgc> prepareAgc(&beginAgc);
static MenuDraw<EndAgc> finishAgc(&endAgc);
static MenuUpdate updateLighting(&lighting);

#ifdef AWL_HOST
// Keep the original static pass objects and let C++ adjust each queue base.
static void QueueMenuPass(TaskManager* tasks, DrawTask& pass, u32 priority) {
    if (!pass.owner) {
        tasks->DrawQueue::Register(&pass, priority);
    }
}

extern "C" {
void QueueMenuClearColor(TaskManager* tasks, u8 red, u8 green, u8 blue, u8 alpha) {
    if (!drawClear.owner) {
        GXColor color = {red, green, blue, alpha};
        setClearColor.color = color;
        tasks->DrawQueue::Register(&drawClear, 0xC002);
    }
}

void QueueMenuBlending(TaskManager* tasks) {
    QueueMenuPass(tasks, drawBlended, 0xC001);
}

void QueueMenuDepthTests(TaskManager* tasks) {
    QueueMenuPass(tasks, drawAlways, 0xC002);
    QueueMenuPass(tasks, drawLEqual, 0xDFFE);
}

void QueueMenuAgcPass(TaskManager* tasks) {
    QueueMenuPass(tasks, prepareAgc, 0xC012);
    QueueMenuPass(tasks, finishAgc, 0xC501);
}

void QueueMenuLightingUpdate(TaskManager* tasks) {
    if (!updateLighting.owner) {
        tasks->UpdateQueue::Register(&updateLighting, 0x1000);
    }
}
}
#endif
