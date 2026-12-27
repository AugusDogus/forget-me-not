#include "game/ActorTarget.h"
#include "game/Agc.inl"
#include "game/Camera.h"
#include "game/Field.h"
#include "game/FileManager.h"
#include "game/Frame.h"
#include "game/Gpl.h"
#include "game/List.inl"
#include "game/Memory.h"
#include "game/Task.h"

#ifdef AWL_HOST
#include "game/FieldActor.h"
#include "game/ObjectPool.h"
#include "game/Scene.h"
#include "sdk/boot.h"
#else
struct TargetId {
    s32 kind;
    s32 index;
};

struct EventTarget {
    virtual ~EventTarget() {}

    virtual s32 Category();
};

struct ActorId : EventTarget, ActorIdentity {
    ActorId() { group = type = id = -1; }

    virtual ~ActorId() {}

    virtual void GetTarget(TargetId*);
};

template <s32 N> struct ActorLink : ListNode<ActorLink<N> >, virtual ActorId {
    s32 SetLocation(s32 room, Vec* position);
};

struct PositionedActor : ActorLink<0>, ActorLink<1>, ActorLink<2> {
    ActorTransform transform;

    PositionedActor(s32 id, s32 type, s32 group);
    virtual ~PositionedActor();
};
#endif

static const u32 iconCapacity = 10;

struct IconStack {
    u32* entries;
    u32 count;

    IconStack() : entries(NULL), count(0) {}
    ~IconStack();
    void Init(u32* storage = NULL);
    void Release();
    u32 Pop();
    void Push(u32 id);
};

#ifdef AWL_HOST
typedef ObjectPool IconPool;
#else
struct IconPool {
    IconPool();
    virtual ~IconPool();
    void Init(u8** slots, u32 capacity, u32 stride, u8* storage);
    void Release();
    void* Allocate(const char* file, s32 line);
    bool Free(void* memory);

    u8** slots;
    u32 capacity, stride;
    u8* storage;
    bool ownsSlots, ownsStorage;
    u16 head, tail;
    u8 field16[0x20 - 0x16];
};
#endif

static IconStack iconIds;
static IconPool iconPool;

struct IconBase : PositionedActor, ListNode<IconBase> {
    explicit IconBase(s32 id) : PositionedActor(id, 8, 0) {}

    virtual ~IconBase();
};

struct IconList : ListNode<IconBase> {
    virtual ~IconList() {}
};

struct IconManager;
IconManager* gIconManager;

#ifndef AWL_HOST
extern "C" {
extern void* gSceneController;
void RegisterScheduledTask(TaskManager*, TaskLinks*, u32);
}
#endif

struct IconManager : PositionedActor, Singleton<IconManager, &gIconManager> {
    IconList icons;
    AgcHeader* header;
    TexturePalette* textures;
    Agc resource;

    IconManager();
    virtual ~IconManager();
#ifdef AWL_HOST
    virtual s32 Receive(ItemMessage*);
#else
    virtual s32 Category();
#endif

    void Load();
    void Release();
    void Create(s32 kind, const Vec* point, bool sound, f32 height, f32 duration);
    void Create(s32 kind, s32 room, const Vec* point, bool sound, f32 height, f32 duration);
};

static const f32 iconScale = 1.0f / 64.0f;

struct IconSprite {
    s32 mode;
    Vec position;
    Vec rotation;
    Vec scale;
    f32 left, right, top, bottom;
    u8 red, green, blue, alpha;
    GXTexObj texture;
    f32 u0, u1, v0, v1;

    IconSprite();
    ~IconSprite();
    void Draw(const Mtx view);
    IconSprite* SetBounds(f32, f32, f32, f32);

    void SetWhite() {
        red = 255;
        green = 255;
        blue = 255;
        alpha = 255;
    }

    void SetPosition(const Vec& point) {
        position.x = point.x;
        position.y = point.y;
        position.z = point.z;
    }

    void SetCoords(f32 left, f32 top, f32 right, f32 bottom) {
        u0 = left;
        u1 = right;
        v0 = top;
        v1 = bottom;
    }
};

struct ObjectIcon : IconBase, TaskLinks {
    s32 kind;
    const Vec* position;
    f32 height;
    u32 endTime;
    AgcAnimation animation;
    IconSprite background;
    IconSprite icon;

    ObjectIcon(s32 kind, const Vec* position, bool sound, f32 height, f32 duration);
    virtual ~ObjectIcon();
    virtual s32 BeginUpdate(u32);
    virtual s32 EndUpdate(u32);
    virtual s32 Tick(u32);
    virtual s32 Draw(u32);
#ifdef AWL_HOST
    virtual s32 Receive(ItemMessage*);

    static void* operator new(size_t, const char*, s32) throw() {
        return AllocateRingBufferSlot(&iconPool);
    }

    static void operator delete(void* memory) {
        FreeRingBufferSlot(&iconPool, static_cast<u8*>(memory));
    }
#else
    virtual s32 Category();

    static void* operator new(size_t, const char* file, s32 line) {
        return iconPool.Allocate(file, line);
    }

    static void operator delete(void* memory) {
        iconPool.Free(memory);
    }
#endif
};

IconManager::IconManager() : PositionedActor(0x13C, 7, 0), Singleton(this) {
#ifdef AWL_HOST
    InitializeRingBuffer(&iconPool, NULL, iconCapacity, sizeof(ObjectIcon), NULL);
#else
    iconPool.Init(NULL, iconCapacity, sizeof(ObjectIcon), NULL);
#endif
    iconIds.Init();
    for (u32 i = 0; i < iconCapacity; ++i) {
        iconIds.Push(i + 0x7A8);
    }
    Load();
}

IconManager::~IconManager() {
#ifdef AWL_HOST
    ReleaseRingBufferStorage(&iconPool);
#else
    iconPool.Release();
#endif
    iconIds.Release();
    Release();
}

#ifdef AWL_HOST
void AwlCreateIconManager(const char* file, int line) {
    new (file, line) IconManager;
}

void AwlDestroyIconManager() {
    delete gIconManager;
}
#endif

void IconManager::Load() {
    header = static_cast<AgcHeader*>(gFiles->Load("icon.agc"));
    LoadTexturePalette(&textures, "icon.tpl");
    resource.Set(header, textures);
}

void IconManager::Release() {
    CloseTexturePalette(&textures);
    textures = NULL;
    gFiles->Release(header);
    header = NULL;
}

void IconManager::Create(s32 kind, const Vec* point, bool sound, f32 height, f32 duration) {
#ifdef AWL_HOST
    Create(kind, gSceneController->currentMode, point, sound, height, duration);
#else
    Create(kind, Field<s32>(gSceneController, 0x68), point, sound, height, duration);
#endif
}

void IconManager::Create(s32 kind, s32 room, const Vec* point, bool sound, f32 height,
                         f32 duration) {
#ifdef AWL_HOST
    if (kind != 12 && room == gSceneController->currentMode) {
        ObjectIcon* task = new ("ObjectIcon.cpp", 96) ObjectIcon(kind, point, sound, height, duration);
        if (task) {
            gTasks->Scheduler::Schedule(task, 0xD000);
        }
#else
    if (kind != 12 && room == Field<s32>(gSceneController, 0x68)) {
        TaskLinks* task =
            new ("ObjectIcon.cpp", 96) ObjectIcon(kind, point, sound, height, duration);
        RegisterScheduledTask(gTasks, task, 0xD000);
#endif
    }
}

static const u16 iconSounds[] = {
    0xEE, 0xEE, 0xF1, 0xEF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xEF, 0xF0, 0, 0, 0,
};

struct SoundSystem;
extern "C" {
extern SoundSystem* gSoundManager;
s32 PlayPositionalSoundEffect(SoundSystem*, u16, const Vec*, s32, s32, u32*, f32);
}

ObjectIcon::ObjectIcon(s32 type, const Vec* point, bool sound, f32 offset, f32 duration)
    : IconBase(iconIds.Pop()), kind(type), position(point), height(offset),
      endTime(GetFrameTime() + static_cast<u32>(1000.0f * duration)), animation(NULL) {
    Agc* data = &IconManager::Instance()->resource;
    GXTexObj texture;
    AgcQuadData* quad = data->Quad(0, 0, 0, 0);
    AgcFrameData* frame = data->Frame(0, 0, 0);
    f32 left = frame->x + quad->left;
    f32 top = frame->y + quad->top;
    f32 right = frame->x + quad->right;
    f32 bottom = frame->y + quad->bottom;

    background.mode = 5;
    background.SetPosition(*position);
    background.SetBounds(iconScale * left, iconScale * right, iconScale * -top,
                         iconScale * -bottom);
    InitAgcTexture(&texture, data, 0, 0, 0, 0);
    background.texture = texture;
    background.SetCoords(quad->u0, quad->v0, quad->u1, quad->v1);
    background.SetWhite();

    animation.resource = data;
    animation.Select(kind + 1);
    quad = animation.CurrentGroup().GetFrame(0).GetQuad(0).entry;
    frame = animation.CurrentGroup().GetFrame(0).entry;
    left = frame->x + quad->left;
    top = frame->y + quad->top;
    right = frame->x + quad->right;
    bottom = frame->y + quad->bottom;

    data->Quad(kind + 1, animation.groupIndex, 0, 0);
    icon.mode = 5;
    icon.SetPosition(*position);
    icon.SetBounds(iconScale * left, iconScale * right, iconScale * -top, iconScale * -bottom);
    InitAgcTexture(&texture, data, kind + 1, animation.groupIndex, 0, 0);
    icon.texture = texture;
    icon.SetCoords(quad->u0, quad->v0, quad->u1, quad->v1);
    icon.SetWhite();

    if (sound) {
        PlayPositionalSoundEffect(gSoundManager, iconSounds[kind], position, 127, 0, 0, 50.0f);
    }
}

inline TaskLinks::~TaskLinks() {}

ObjectIcon::~ObjectIcon() {
    iconIds.Push(id);
}

IconBase::~IconBase() {}

s32 ObjectIcon::BeginUpdate(u32) {
    if (endTime < GetFrameTime()) {
        delete this;
        return 0;
    }
    animation.Update();
    Vec point = *position;
    point.y += height;
    background.SetPosition(point);

    AgcQuadData* quad = animation.CurrentGroup().GetFrame(0).GetQuad(0).entry;
    AgcFrameData* frame = animation.CurrentGroup().GetFrame(0).entry;
    s32 x = frame->x;
    s32 y = frame->y;
    f32 left = x + quad->left;
    f32 top = y + quad->top;
    f32 right = x + quad->right;
    f32 bottom = y + quad->bottom;

    icon.SetPosition(point);
    icon.SetBounds(iconScale * left, iconScale * right, iconScale * -top, iconScale * -bottom);
    icon.SetCoords(quad->u0, quad->v0, quad->u1, quad->v1);
    gTasks->DrawQueue::Register(this, 0x2001);
    return 0;
}

s32 ObjectIcon::Tick(u32) {
    return 0;
}

s32 ObjectIcon::Draw(u32) {
    background.Draw(gCamera->View());
    icon.Draw(gCamera->View());
    return 0;
}

#ifdef AWL_HOST
s32 ObjectIcon::Receive(ItemMessage*) {
#else
s32 ObjectIcon::Category() {
#endif
    return 3;
}

s32 ObjectIcon::EndUpdate(u32) {
    return 0;
}

#ifdef AWL_HOST
s32 IconManager::Receive(ItemMessage*) {
#else
s32 IconManager::Category() {
#endif
    return 3;
}

void IconStack::Init(u32* storage) {
    if (!storage) {
        entries = new ("Stack.h", 39) u32[iconCapacity];
    } else {
        entries = storage;
    }
    count = 0;
}

void IconStack::Release() {
    delete[] entries;
    entries = NULL;
}

u32 IconStack::Pop() {
    --count;
    return entries[count];
}

void IconStack::Push(u32 id) {
    entries[count] = id;
    ++count;
}

IconStack::~IconStack() {
    Release();
}
