#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/ConsoleItem.h"
#include "game/TextureBlocks.h"
#include "game/Agc.inl"
#include "game/FrameSelection.h"

extern "C" Agc mapMenuAgc;
extern AgcKeys<23> frameKeys_802BBD98;

static inline void CopyPoint(Point& target, const Point& other) {
    target.x = other.x;
    target.y = other.y;
}

static inline bool Contains(const Point& center, const Point& p, f32 radius) {
    f32 left = center.x - radius;
    f32 bottom = center.y + radius;
    f32 right = center.x + radius;
    f32 top = center.y - radius;
    if (p.x >= left && p.x <= right && p.y >= top && p.y <= bottom) {
        return true;
    }
    return false;
}

#ifdef AWL_HOST
#include "game/MapMenu.h"
#include "game/SaveGame.h"
#include "game/SoundPlayback.h"
typedef TemporaryMenuText TemporaryText;

extern "C" void ActivateMapMenuInput(MapMenu* self) { self->state = Input; }
#else
struct MenuText {
    MenuText();
    virtual ~MenuText();
    u32 capacity;
    u8* data;
};

struct TemporaryText : MenuText {
    TemporaryText();
    explicit TemporaryText(u32);
    virtual ~TemporaryText();
};

struct MenuFormatter {
    MenuFormatter();

    virtual ~MenuFormatter() {}

    const u8* text[8];
    u32 numbers[8];
    u8 data44[0x24];
};

struct Label {
    virtual ~Label();
    u8 data04[0x94];
};

struct LabelFrame {
    virtual ~LabelFrame() {}

    virtual void Draw();
    u8 data04[0x34];
};

struct ClippedLabel;

struct LabelDrawTask : DrawTask {
    ClippedLabel* owner;
    virtual s32 Draw(u32);
};

struct ClippedLabel : ConsoleItem {
    ClippedLabel();

    virtual ~ClippedLabel() {}

    virtual void SetPosition(const Point*);
    virtual void SetDepth(f32);
    virtual bool Register(TaskManager*);
    virtual DrawTask* FramePass();
    virtual void Draw();

    MenuText text;
    Label label;
    LabelFrame box;
    Point offset;
    u32 data238, state;
    f32 labelDepth;
    s32 left, right, top, bottom;
    bool hidden, enabled;
    LabelDrawTask task;
};

struct NamedLabel : ClippedLabel {
    NamedLabel();

    virtual ~NamedLabel() {}

    virtual void Draw();
    MenuText name;
    u32 number;
};

struct MenuRequest {
    s32 type;
    s32 message;
    s32 value;
    bool active;
};

struct MenuController {
    MenuController();
    virtual ~MenuController();
    virtual void Request(s32 type, s32 message, s32 value);
    virtual void Close();
    virtual void Update();
    virtual bool HandleInput(u32 repeat, u32 pressed);
    virtual void Show(s32 message, s32, s32, s32 y);
    virtual void OnRequest(const MenuRequest*) = 0;
    virtual void OnClose(const s32*) = 0;
    u8 data04[0x1C];
};

struct MapMarker {
    Point position;
    s32 message;
    s32 name;
};

struct MapMenu : Task, virtual MenuController {
    MapMenu();
    virtual ~MapMenu();
    virtual s32 BeginUpdate(u32);
    virtual s32 Draw(u32);
    virtual void OnRequest(const MenuRequest*);
    virtual void OnClose(const s32*);

    ConsoleItem map;
    NamedLabel cursor;
    ConsoleItem player, partner, resident, child, first, second;
    MapMarker markers[15];
    s32 count;
    s32 selected;
    bool hovering;
    s32 state;
    bool finished;
    s32 duration;
    s32 timer;
    s32 fieldD2C;
    s32 saved;
    s32 fieldD34;
    s32 fieldD38;

    void Finish(s32 sound);
};
#endif

struct StickState {
    u8 data00[0x18];
    s8 x, y;
};

#ifdef AWL_HOST
static void SelectFrame_800F7120(AgcFrame* frame, u32 id) {
    const AgcKey& key = frameKeys_802BBD98.entries[id];
    frame->entry = mapMenuAgc.Frame(key.root, key.group, key.frame);
}
#else
void SelectFrame_800F7120(AgcFrame*, u32);
#endif

extern "C" {
extern StickState padCopyStatus;
extern Point mapCursorMinimum, mapCursorMaximum;
#ifndef AWL_HOST
extern u8* gSaveGame;
extern void* gSoundManager;
extern void* gMessageBank;
s32 PlaySoundEffect(void*, s32, s32);
#endif
s32 GetHorseId(void*);
void QueueMenuBlending(TaskManager*);
void QueueMenuAgcPass(TaskManager*);
void ResetMenuAudio();
void InitializeMapMenuElements(MapMenu*);
void PositionMapCharacterIcons(MapMenu*);
void MoveMapCursorFromStick(MapMenu*, u32, u32);
void UpdateMapMarkerHover(MapMenu*);
void SnapMapCursorToNearestMarker(MapMenu*);
void CycleMapLocationMarker(MapMenu*, s32);
void UpdateMapCursorLabel(MapMenu*);
void SubtractVectors2D(const Point*, const Point*, Point*);
f32 GetVectorLength2D(const Point*);
const u8* GetMessageText(void*, u32, u32);
u32 MeasureFormattedMessageBytes(MenuFormatter*, const u8*);
u8* FormatMessageIntoBuffer(MenuFormatter*, u8*, const u8*);
#ifdef AWL_HOST
void SetMenuCaptionName(NamedLabel*, const MenuTextBuffer*);
#else
u8* GetTextBufferData(const MenuText*);
TemporaryText* AssignTemporaryTextMessage(TemporaryText*, const u8*);
void SetMenuCaptionName(NamedLabel*, MenuText*);
#endif
void ApplyMenuCaptionName(NamedLabel*);
void ShowClippedLabel(ClippedLabel*);
void HideClippedLabel(ClippedLabel*);
}

MapMenu::MapMenu()
    : map(NULL), player(NULL), partner(NULL), resident(NULL), child(NULL), first(NULL),
      second(NULL) {
    count = 0;
    selected = 0;
    hovering = false;
#ifdef AWL_HOST
    state = StartFadeIn;
    finished = false;
#else
    state = 0;
    finished = false;
    duration = 32;
    timer = 32;
    fieldD2C = 0;
    saved = fieldD34 = fieldD38 = 0;
#endif
    ResetMenuAudio();
    InitializeMapMenuElements(this);
    PositionMapCharacterIcons(this);
    Point position;
    player.GetPosition(&position);
    cursor.SetPosition(&position);
    cursor.SetDepth(60.0f);
    UpdateMapCursorLabel(this);
}

MapMenu::~MapMenu() {}

extern "C" {
void BuildMapLocationMarkers(MapMenu*, AgcFrame*);
void ConfigureConsoleItem(ConsoleItem*, Agc*, u16, u16, u8, AgcFrame*);
void SetConsoleItemMovement(ConsoleItem*, bool, f32);
void SetClippedLabelHorizontalBounds(ClippedLabel*, s32, s32);
void SetClippedLabelVerticalBounds(ClippedLabel*, s32, s32);
}

extern const Point lbl_8034AE2C;

static inline void SetMapFrame(ConsoleItem& item, u32 index) {
    AgcKey& key = frameKeys_802BBD98.entries[index];
    ConfigureConsoleItem(&item, &mapMenuAgc, key.root, key.group, key.frame, NULL);
}

extern "C" void InitializeMapMenuElements(MapMenu* self) {
    AgcFrame frame(&mapMenuAgc);
    Point position;
    SetMapFrame(self->map, 0);
    Point corner = lbl_8034AE2C;
    self->map.SetPosition(&corner);
    self->map.SetDepth(400.0f);
    BuildMapLocationMarkers(self, &frame);

    SetMapFrame(self->player, 16);
    self->player.SetDepth(200.0f);
    u32 partnerFrame;
#ifdef AWL_HOST
    switch (gSaveGame->dogId) {
#else
    switch (Field<s32>(gSaveGame, 0x29A60)) {
#endif
    default:
        partnerFrame = 18;
        break;
    case 40:
        partnerFrame = 17;
        break;
    }
    {
        u16 root = frameKeys_802BBD98.entries[partnerFrame].root;
        u16 group = frameKeys_802BBD98.entries[partnerFrame].group;
        u8 selected = frameKeys_802BBD98.entries[partnerFrame].frame;
        ConfigureConsoleItem(&self->partner, &mapMenuAgc, root, group, selected, NULL);
    }
    self->partner.SetDepth(200.0f);
    SetMapFrame(self->resident, 19);
    self->resident.SetDepth(200.0f);
    SetMapFrame(self->child, 20);
    self->child.SetDepth(200.0f);

    SetMapFrame(self->first, 21);
    SelectFrame_800F7120(&frame, 2);
    position.x = frame->x;
    position.y = frame->y;
    self->first.SetPosition(&position);
    self->first.SetDepth(300.0f);
    SetMapFrame(self->second, 22);
    SelectFrame_800F7120(&frame, 12);
    position.x = frame->x;
    position.y = frame->y;
    self->second.SetPosition(&position);
    self->second.SetDepth(300.0f);

    SetConsoleItemMovement(&self->cursor, true, 0.3f);
    SetClippedLabelHorizontalBounds(&self->cursor, mapCursorMinimum.x, mapCursorMaximum.x);
    SetClippedLabelVerticalBounds(&self->cursor, mapCursorMinimum.y, mapCursorMaximum.y);
}

extern "C" void BuildMapLocationMarkers(MapMenu* self, AgcFrame* frame) {
    GameClock* clock = gClock;
    int count = 0;
    for (int i = 0; i < 15; ++i) {
        if (i == 11 && clock->Chapter() == 0) {
            continue;
        }
        SelectFrame_800F7120(frame, i + 1);
        AgcFrameData* data = frame->entry;
        f32 x = data->x;
        f32 y = data->y;
        self->markers[count].position.x = x;
        self->markers[count].position.y = y;
        self->markers[count].message = i + 181;
        self->markers[count].name = i + 270;
        ++count;
    }
    self->count = count;
}

inline void MapMenu::Finish(s32 sound) {
    PlaySoundEffect(gSoundManager, sound, 0);
#ifdef AWL_HOST
    transition.destination = 0;
    transition.savedCursor = selected;
    state = StartFadeOut;
#else
    timer = 0;
    saved = selected;
    state = 4;
#endif
}

extern "C" void HandleMapMenuControls(MapMenu* self, u32 repeat, u32 pressed) {
    if (pressed & 0x1000) {
        self->Finish(3);
        return;
    }
    if (pressed & 0x200) {
        self->Finish(2);
        return;
    }
    if (pressed & 0x1000000) {
        if (!self->hovering) {
            SnapMapCursorToNearestMarker(self);
        } else {
            CycleMapLocationMarker(self, -1);
        }
    }
    if (pressed & 0x2000000) {
        if (!self->hovering) {
            SnapMapCursorToNearestMarker(self);
        } else {
            CycleMapLocationMarker(self, 1);
        }
    }
    if ((pressed & 0x100) && self->hovering) {
#ifdef AWL_HOST
        self->Queue(0, self->markers[self->selected].message, 0);
#else
        self->Request(0, self->markers[self->selected].message, 0);
#endif
    }
    MoveMapCursorFromStick(self, repeat, pressed);
    UpdateMapMarkerHover(self);
    UpdateMapCursorLabel(self);
}

static inline void* Residents() {
#ifdef AWL_HOST
    return &gSaveGame->animals;
#else
    return gSaveGame + 0x27E60;
#endif
}

extern "C" void ScheduleMapMenuElements(MapMenu* self) {
    TaskManager* tasks = TaskManager::Instance();
    GameClock* clock = GameClock::Instance();
    void* residents = Residents();
    QueueMenuBlending(tasks);
    QueueMenuAgcPass(tasks);
    self->cursor.Register(tasks);
    self->player.Register(tasks);
#ifdef AWL_HOST
    if (gSaveGame->dogId != -1) {
#else
    if (Field<s32>(gSaveGame, 0x29A60) != -1) {
#endif
        self->partner.Register(tasks);
    }
    if (GetHorseId(residents) != -1) {
        self->resident.Register(tasks);
    }
#ifdef AWL_HOST
    if (gSaveGame->catId != -1) {
#else
    if (Field<s32>(gSaveGame, 0x29A64) != -1) {
#endif
        self->child.Register(tasks);
    }
    if (clock->Chapter() != 0) {
        self->first.Register(tasks);
        self->second.Register(tasks);
    }
    self->map.Register(tasks);
}

static inline void ClampCursor(Point& point) {
    if (point.x < mapCursorMinimum.x) {
        point.x = mapCursorMinimum.x;
    }
    if (point.x > mapCursorMaximum.x) {
        point.x = mapCursorMaximum.x;
    }
    if (point.y < mapCursorMinimum.y) {
        point.y = mapCursorMinimum.y;
    }
    if (point.y > mapCursorMaximum.y) {
        point.y = mapCursorMaximum.y;
    }
}

extern "C" void MoveMapCursorFromStick(MapMenu* self, u32, u32) {
    Point cursor;
    self->cursor.GetTarget(&cursor);
    Point movement;
    movement.x = padCopyStatus.x / 24.0f;
    movement.y = -(padCopyStatus.y / 24.0f);
    if (movement.x < 0.0f) {
        movement.x = -(movement.x * movement.x);
    } else {
        movement.x *= movement.x;
    }
    if (movement.y < 0.0f) {
        movement.y = -(movement.y * movement.y);
    } else {
        movement.y *= movement.y;
    }
    cursor.x += movement.x;
    cursor.y += movement.y;
    ClampCursor(cursor);
    self->cursor.SetPosition(&cursor);
}

extern "C" void UpdateMapMarkerHover(MapMenu* self) {
    Point cursor, candidate, nearest;
    int i, selected;
    bool found = false;
    self->cursor.GetPosition(&cursor);
    for (i = 0; i < self->count; ++i) {
        CopyPoint(candidate, self->markers[i].position);
        if (Contains(candidate, cursor, 24.0f)) {
            if (found) {
                Point a, b;
                SubtractVectors2D(&candidate, &cursor, &a);
                SubtractVectors2D(&nearest, &cursor, &b);
                f32 candidateDistance = GetVectorLength2D(&a);
                f32 nearestDistance = GetVectorLength2D(&b);
                if (candidateDistance >= nearestDistance) {
                    continue;
                }
            } else {
                found = true;
            }
            CopyPoint(nearest, candidate);
            selected = i;
        }
    }
    if (found) {
        self->selected = selected;
        self->hovering = true;
    } else {
        self->hovering = false;
    }
}

extern "C" void SnapMapCursorToNearestMarker(MapMenu* self) {
    Point cursor, candidate, nearest;
    self->cursor.GetTarget(&cursor);
    CopyPoint(nearest, self->markers[0].position);
    for (int i = 1; i < self->count; ++i) {
        CopyPoint(candidate, self->markers[i].position);
        Point a, b;
        SubtractVectors2D(&candidate, &cursor, &a);
        SubtractVectors2D(&nearest, &cursor, &b);
        f32 candidateDistance = GetVectorLength2D(&a);
        f32 nearestDistance = GetVectorLength2D(&b);
        if (candidateDistance < nearestDistance) {
            CopyPoint(nearest, candidate);
        }
    }
    ClampCursor(nearest);
    self->cursor.SetPosition(&nearest);
}

extern "C" void CycleMapLocationMarker(MapMenu* self, s32 delta) {
    s32 index = self->selected + delta;
    if (index < 0) {
        index = self->count - 1;
    }
    if (index >= self->count) {
        index = 0;
    }
    self->selected = index;
    Point cursor;
    CopyPoint(cursor, self->markers[self->selected].position);
    ClampCursor(cursor);
    self->cursor.SetPosition(&cursor);
}

extern "C" void UpdateMapCursorLabel(MapMenu* self) {
    if (self->hovering) {
        void* messages = gMessageBank;
        MenuFormatter formatter;
        TemporaryText format, result;
        AssignTemporaryTextMessage(&format, GetMessageText(messages, 0x41, self->markers[self->selected].name));
        {
            TemporaryText buffer(MeasureFormattedMessageBytes(&formatter, GetTextBufferData(&format)));
            AssignTemporaryTextMessage(&result,
                        FormatMessageIntoBuffer(&formatter, GetTextBufferData(&buffer), GetTextBufferData(&format)));
        }
        SetMenuCaptionName(&self->cursor, &result);
        ApplyMenuCaptionName(&self->cursor);
        self->cursor.enabled = true;
        ShowClippedLabel(&self->cursor);
    } else {
        self->cursor.enabled = false;
        HideClippedLabel(&self->cursor);
    }
}

#ifdef AWL_HOST
void MapMenu::OnStart(const MenuRequest& event) {
    const MenuRequest* request = &event;
#else
void MapMenu::OnRequest(const MenuRequest* request) {
#endif
    TemporaryText text;
    Point position;
    cursor.GetPosition(&position);
    s32 y = position.y > 0.0f ? -208 : 112;
    switch (request->type) {
    case 0:
#ifdef AWL_HOST
        Open(request->message, 0, 0, y);
#else
        Show(request->message, 0, 0, y);
#endif
        break;
    }
}

// Indoor room anchors used by GetMapMarkerWorldPosition, immediately before the map camera vectors.
static const Vec indoorMapMarkerPositions[24] = {
    {167.9264f, 12.5056f, 116.2601f}, {173.7918f, 12.9938f, 135.7147f},
    {178.3211f, 12.9926f, 130.2728f}, {183.8363f, 12.5989f, 116.6547f},
    {164.0367f, 12.5f, 132.6661f},    {163.6447f, 12.5f, 136.8111f},
    {172.1196f, 13.0068f, 130.6257f}, {163.8871f, 12.5f, 145.0963f},
    {101.267f, 6.0f, 48.4439f},       {76.2134f, 1.2755f, 62.8978f},
    {112.1105f, 6.7969f, 88.5413f},   {97.9584f, 4.0623f, 146.1571f},
    {139.6754f, 9.49f, 87.9616f},     {139.5474f, 7.9999f, 129.99f},
    {123.4285f, 6.5086f, 218.0297f},  {231.1843f, 25.9903f, 47.2436f},
    {155.1078f, 11.0f, 64.8836f},     {155.4671f, 11.0f, 74.0552f},
    {156.3867f, 11.0f, 82.9858f},     {284.3093f, 20.5f, 210.6291f},
    {272.6597f, 20.5f, 217.862f},     {278.9815f, 21.0f, 113.2059f},
    {157.8037f, 11.0f, 217.9595f},    {158.6063f, 11.0f, 227.1665f},
};

extern "C" {
// AGC registration, resource and projection data share the same BSS pool.
Agc mapMenuAgc;
Mtx mapView;
f32 mapProjection[7];
f32 mapViewport[6];
Vec mapOffset;

void C_MTXPerspective(f32 projection[4][4], f32 fov, f32 aspect, f32 nearZ, f32 farZ);
void GXGetViewportv(f32* viewport);
void GXProject(f32 x, f32 y, f32 z, const Mtx view, const f32* projection, const f32* viewport,
               f32* sx, f32* sy, f32* sz);
void GetMapMarkerWorldPosition(Vec*, s32);
void SetUpMapMarkerProjection(MapMenu*);
}

static inline void ProjectMarker(Vec& position) {
    Vec projected;
    GXProject(position.x, position.y, position.z, mapView, mapProjection, mapViewport, &projected.x,
              &projected.y, &projected.z);
    position.x = projected.x;
    position.y = projected.y;
    position.z = projected.z;
    position.x += mapOffset.x;
    position.y += mapOffset.y;
}

extern "C" void PositionMapCharacterIcons(MapMenu* self) {
    Vec position;
    void* residents = Residents();
    SetUpMapMarkerProjection(self);
    GetMapMarkerWorldPosition(&position, 0);
    ProjectMarker(position);
    Point player = {0.0f, 0.0f};
    player.x = position.x;
    player.y = position.y;
    self->player.SetPosition(&player);
#ifdef AWL_HOST
    s32 partner = gSaveGame->dogId;
#else
    s32 partner = Field<s32>(gSaveGame, 0x29A60);
#endif
    if (partner != -1) {
        GetMapMarkerWorldPosition(&position, partner);
        ProjectMarker(position);
        Point point = {0.0f, 0.0f};
        point.x = position.x;
        point.y = position.y;
        self->partner.SetPosition(&point);
    }
    s32 resident = GetHorseId(residents);
    if (resident != -1) {
        GetMapMarkerWorldPosition(&position, resident);
        ProjectMarker(position);
        Point point = {0.0f, 0.0f};
        point.x = position.x;
        point.y = position.y;
        self->resident.SetPosition(&point);
    }
#ifdef AWL_HOST
    s32 child = gSaveGame->catId;
#else
    s32 child = Field<s32>(gSaveGame, 0x29A64);
#endif
    if (child != -1) {
        GetMapMarkerWorldPosition(&position, child);
        ProjectMarker(position);
        Point point = {0.0f, 0.0f};
        point.x = position.x;
        point.y = position.y;
        self->child.SetPosition(&point);
    }
}

extern "C" void SetUpMapMarkerProjection(MapMenu*) {
    Mtx matrix, rotation;
    f32 perspective[4][4];
    Vec eye = {-9.5189f, 193.1701f, 330.2573f};
    Vec up = {0.0f, 1.0f, 0.0f};
    Vec target;
    PSMTXIdentity(matrix);
    PSMTXRotRad(rotation, 'y', -0.76619959f);
    PSMTXConcat(matrix, rotation, matrix);
    PSMTXRotRad(rotation, 'x', -0.59934604f);
    PSMTXConcat(matrix, rotation, matrix);
    Vec center = {170.4309f, 13.2978f, 140.2201f};
    target.x = center.x;
    target.y = center.y;
    target.z = center.z;
    PSMTXMultVec(matrix, &up, &up);
    C_MTXLookAt(mapView, &eye, &up, &target);
    GXGetViewportv(mapViewport);
    C_MTXPerspective(perspective, 43.9f, 4.0f / 3.0f, 1.0f, 1024.0f);
    mapProjection[0] = 0.0f;
    mapProjection[1] = perspective[0][0];
    mapProjection[2] = perspective[0][2];
    mapProjection[3] = perspective[1][1];
    mapProjection[4] = perspective[1][2];
    mapProjection[5] = perspective[2][2];
    mapProjection[6] = perspective[2][3];
    mapOffset.x = -320.0f;
    mapOffset.y = -240.0f;
}
