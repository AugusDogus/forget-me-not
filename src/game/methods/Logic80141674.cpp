#include "dolphin/gx.h"
#include "dolphin/gx/GXVert.h"
#include "game/DayTimer.h"
#include "game/Gpl.h"
#include "game/Random.h"
#include "game/Task.h"
#include "game/Texture.h"
#include "game/Wind.h"

#ifdef AWL_HOST
#include "game/WeatherParticles.h"
typedef Particle SnowFlake;
typedef ParticleList::Node SnowNode;
typedef ParticlePool SnowPool;
typedef ObjectDrop SnowRegion;
#else
struct SnowFlake {
    Vec position;
    s32 start;

    enum Phase { FadeIn, FadeOut, Steady } phase : 8;

    u8 direction;
    u8 sway;
};

typedef ListNode<SnowFlake> SnowNode;

struct WeatherParticles {
    WeatherParticles();
    virtual ~WeatherParticles();
    virtual void Configure(const void* settings) = 0;
    virtual void Emit(SnowFlake::Phase phase, f32 offset) = 0;
    virtual void Recycle(SnowNode* node) = 0;

    IntrusiveList<SnowFlake> active;
    u8 data[0x14];
};

struct SnowPool {
    virtual ~SnowPool();
    IntrusiveList<SnowFlake> freeList;
};

struct SnowRegion {
    u8 data[0x58];
    s32 duration;
    Vec min;
    Vec max;
};

struct SnowTask : DrawTask, WeatherParticles {
    SnowTask(SnowRegion* region);
    virtual ~SnowTask();
    virtual s32 Draw(u32 events);
    virtual void Configure(const void* settings);
    virtual void Emit(SnowFlake::Phase phase, f32 offset);
    virtual void Recycle(SnowNode* node);

    Vec field5C;
    SnowRegion* region;
};
#endif

extern "C" {
extern GXTexObj lbl_802FC270;
extern Vec lbl_802FC290;
extern Vec snowSwayDirections[8];
extern f32 lbl_802FC2FC[8];

TexturePalette* snowTexturePalette;
MtxPtr lbl_803493FC;
s32 snowSwayFrame;

extern const f32 snowIntensity[6] = {0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f};
extern u32 lbl_803484B0;
extern u32 lbl_803484B4;
bool WrapWeatherCoordinate(f32*, f32, f32);
bool UpdateSnowflake(SnowTask*, SnowFlake*);
SnowPool* GetDropParticlePool(SnowRegion*);
void DetachWeatherParticleNode(SnowNode*);
void AppendWeatherParticleNode(void*, SnowNode*);
s32 RandomizeDayTimerStart(DayTimer*, s32, f32);
f32 GetDayTimerProgress(DayTimer*, s32, s32);
void OSReport(const char*, ...);
f64 sin(f64);
f64 cos(f64);
}

static inline f32 RandomPosition(f32 min, f32 max, f32 factor) {
    s32 low;
    s32 high = static_cast<s32>(max * factor);
    low = static_cast<s32>(min * factor);
    return static_cast<s32>(low + NextRandom() % (high - low + 1)) / factor;
}

static inline SnowNode* TakeFlake(SnowPool* pool) {
    if (pool->freeList.head.next == &pool->freeList.tail) {
        return NULL;
    }
    SnowNode* node = pool->freeList.tail.prev;
    DetachWeatherParticleNode(node);
    return node;
}

SnowTask::SnowTask(SnowRegion* region) : region(region) {
    LoadTexturePalette(&snowTexturePalette, "snow.tpl");
    snowTexturePalette->InitTexture(&lbl_802FC270, 0);
    snowSwayFrame = 0;
    for (s32 i = 0; i < 8; ++i) {
        f32 angle = 6.2831855f * i / 8.0f;
        snowSwayDirections[i].x = sin(angle);
        snowSwayDirections[i].y = 0.0f;
        snowSwayDirections[i].z = cos(angle);
    }
}

SnowTask::~SnowTask() {
    if (snowTexturePalette) {
        CloseTexturePalette(&snowTexturePalette);
        snowTexturePalette = NULL;
    }
}

extern "C" {
#ifdef AWL_HOST
void SnowTask::Update() {
    SnowTask* self = this;
#else
void UpdateSnowflakes(SnowTask* self) {
#endif
    Vec direction;
    GetWindDirectionVector(&Wind::Manager::Instance()->direction, &direction);
    PSVECScale(&direction, &lbl_802FC290, GetInterpolatedWindSpeed(&Wind::Manager::Instance()->speed));
    SnowNode* tail = &self->active.tail;
    SnowNode* node = self->active.head.next;
    while (node != tail) {
        if (UpdateSnowflake(self, node->value)) {
            SnowNode* expired = node;
            node = node->next;
#ifdef AWL_HOST
            self->Release(expired);
#else
            self->Recycle(expired);
#endif
        } else {
            node = node->next;
        }
    }
    if (self->active.head.next != tail) {
        gTasks->DrawQueue::Register(self, 0x8003);
    }
}

bool UpdateSnowflake(SnowTask* self, SnowFlake* flake) {
    SnowRegion* snow;
    bool expired = false;
    flake->position.y -= 0.05f;
    flake->position.x += 0.01f * lbl_802FC290.x;
    flake->position.z += 0.01f * lbl_802FC290.z;
    SnowRegion* bounds = self->region;
    WrapWeatherCoordinate(&flake->position.x, bounds->min.x, bounds->max.x);
    WrapWeatherCoordinate(&flake->position.z, bounds->min.z, bounds->max.z);
    bool wrapped = WrapWeatherCoordinate(&flake->position.y, bounds->min.y - 0.05f, bounds->max.y);
    snow = self->region;
    if (wrapped) {
        flake->position.x = RandomPosition(bounds->min.x, bounds->max.x, 1000.0f);
        flake->position.z = RandomPosition(bounds->min.z, bounds->max.z, 1000.0f);
        switch (static_cast<u8>(flake->phase)) {
        case SnowFlake::Steady:
            break;
        case SnowFlake::FadeIn:
#ifdef AWL_HOST
            if (GetDayTimerProgress(gDayTimer, flake->start, snow->settings.duration) >= 1.0f) {
#else
            if (GetDayTimerProgress(gDayTimer, flake->start, snow->duration) >= 1.0f) {
#endif
                flake->phase = SnowFlake::Steady;
            }
            break;
        case SnowFlake::FadeOut:
#ifdef AWL_HOST
            if (GetDayTimerProgress(gDayTimer, flake->start, snow->settings.duration) >= 1.0f) {
#else
            if (GetDayTimerProgress(gDayTimer, flake->start, snow->duration) >= 1.0f) {
#endif
                expired = true;
            }
            break;
        }
    }
    return expired;
}

void DrawSnowflake(SnowTask*, SnowFlake* flake) {
    switch (static_cast<u8>(flake->phase)) {
    case SnowFlake::FadeIn:
        return;
    default:
        break;
    }
    Vec position, displacement, view;
    PSVECScale(&snowSwayDirections[flake->direction], &displacement, lbl_802FC2FC[flake->sway]);
    PSVECAdd(&flake->position, &displacement, &position);
    PSMTXMultVec(lbl_803493FC, &position, &view);
    if (view.z > -1.0f) {
        return;
    }
    u32 size = (u32)(300.0f / -view.z);
    if (size > 255) {
        size = 255;
    }
    GXSetPointSize((u8)size, GX_TO_ONE);
    GXBegin(GX_POINTS, GX_VTXFMT0, 1);
    GXWGFifo.f32 = position.x;
    GXWGFifo.f32 = position.y;
    GXWGFifo.f32 = position.z;
}

u32 GetSnowflakeCount(SnowTask*, s32 level) {
    return (u32)(1000.0f * snowIntensity[level]);
}
}

#ifdef AWL_HOST
void SnowTask::Create(u8 phase, f32 offset) {
#else
void SnowTask::Emit(SnowFlake::Phase phase, f32 offset) {
#endif
    SnowNode* node = TakeFlake(GetDropParticlePool(region));
    if (!node) {
        OSReport("failed to allocate snow node.\n");
        return;
    }
    AppendWeatherParticleNode(&active, node);
    SnowRegion* snow = region;
    SnowFlake* flake = node->value;
    flake->position.x = RandomPosition(snow->min.x, snow->max.x, 1000.0f);
    flake->position.y = RandomPosition(snow->min.y, snow->max.y, 1000.0f);
    flake->position.z = RandomPosition(snow->min.z, snow->max.z, 1000.0f);
    flake->direction = NextRandom() % (lbl_803484B0 + 1);
    flake->sway = NextRandom() % (lbl_803484B4 + 1);
#ifdef AWL_HOST
    flake->start = RandomizeDayTimerStart(gDayTimer, region->settings.duration, offset);
#else
    flake->start = RandomizeDayTimerStart(gDayTimer, region->duration, offset);
#endif
    flake->phase = phase;
}

#ifdef AWL_HOST
void SnowTask::Release(SnowNode* node) {
#else
void SnowTask::Recycle(SnowNode* node) {
#endif
    SnowPool* pool = GetDropParticlePool(region);
    DetachWeatherParticleNode(node);
    AppendWeatherParticleNode(&pool->freeList, node);
}
