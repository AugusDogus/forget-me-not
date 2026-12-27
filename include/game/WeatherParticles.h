#ifndef GAME_WEATHER_PARTICLES_H
#define GAME_WEATHER_PARTICLES_H

#include "dolphin/mtx.h"
#include "game/Memory.h"
#include "game/Task.h"
#ifdef AWL_HOST
// The rain and snow constructors need DrawTask's inline virtual callbacks.
#include "game/TaskCallbacks.inl"
#endif

struct WeatherSettings {
    u32 start, end;
    f32 offset;
    s32 duration;
};

struct Particle {
    Vec position;
    s32 start;
    enum Phase { FadeIn, FadeOut, Steady };
#ifdef AWL_HOST
    // Clouds, rain and snow use the same particle pool representation.
    u8 phase;
    union { u8 variant, direction; };
    union { u8 texture, sway; };
    u8 opacity;
#else
    u8 phase, variant, texture, opacity;
#endif
};

#ifdef AWL_HOST
// Declare the specializations before ParticlePool's inline methods use them.
template <> void ListNode<Particle>::Detach();
template <> void IntrusiveList<Particle>::ClearLinks();
#endif

struct ParticleNode : ListNode<Particle> {
    ParticleNode();
    virtual ~ParticleNode();
    Particle particle;
};

struct ParticlePool {
    ParticlePool() : nodes(NULL) {}
    virtual ~ParticlePool();

    void Allocate(u32 size) {
        count = size;
        nodes = new ("ObjectDrop.h", 51) ParticleNode[count];
        freeList.ClearLinks();
        for (u32 i = 0; i < count; ++i) {
            freeList.Append(&nodes[i]);
        }
    }

    ListNode<Particle>* Take() {
        ListNode<Particle>* node;
        IntrusiveList<Particle>& list = freeList;
        if (list.head.next == &list.tail) {
            node = NULL;
        } else {
            node = list.tail.prev;
            node->Detach();
        }
        return node;
    }

    void Clear() {
        freeList.ClearLinks();
        if (nodes != NULL) {
            delete[] nodes;
            nodes = NULL;
        }
    }

    IntrusiveList<Particle> freeList;
    ParticleNode* nodes;
    u32 count;
};

extern ParticlePool cloudPool;
extern ParticlePool dropPool;

struct ParticleList {
    typedef ListNode<Particle> Node;
    ParticleList();
    void FinishTransition();
    void SetCounts(u32 start, u32 end, f32 offset, s32 duration);
    virtual ~ParticleList();
    virtual void Configure(const WeatherSettings*) = 0;
    virtual void Create(u8 phase, f32 offset) = 0;
    virtual void Release(Node*) = 0;

    IntrusiveList<Particle> active;
};

struct CloudTask : Task, ParticleList {
    CloudTask();
    virtual ~CloudTask();
    virtual s32 BeginUpdate(u32);
    virtual s32 Draw(u32);
    virtual void Configure(const WeatherSettings*);
    virtual void Create(u8 phase, f32 offset);
    virtual void Release(Node*);

    WeatherSettings settings;
    bool refresh;
    Vec wind;
    Mtx rotation;
};

struct ObjectDrop;

struct RainTask : DrawTask, ParticleList {
    explicit RainTask(ObjectDrop*);
    void Update();
    virtual ~RainTask();
    virtual s32 Draw(u32);
    virtual void Configure(const WeatherSettings*);
    virtual void Create(u8 phase, f32 offset);
    virtual void Release(Node*);

    WeatherSettings settings;
    bool enabled;
    ObjectDrop* parent;
};

#ifdef AWL_HOST
// Give the allocation site and snow methods the same secondary base and
// virtual signatures. ParticleList calls Create and Release through this base.
struct SnowTask : DrawTask, ParticleList {
    explicit SnowTask(ObjectDrop*);
    virtual ~SnowTask();
    virtual s32 Draw(u32);
    virtual void Configure(const WeatherSettings*);
    virtual void Create(u8 phase, f32 offset);
    virtual void Release(Node*);
    void Update();

    WeatherSettings settings;
    bool enabled;
    Vec direction;
    ObjectDrop* region;
};
typedef SnowTask SnowDrawer;
#else
struct SnowDrawer;
#endif

struct ObjectDrop : Task {
    ObjectDrop();
    virtual ~ObjectDrop();
    virtual s32 BeginUpdate(u32);
    virtual s32 LateUpdate(u32);
    virtual s32 Draw(u32);

    WeatherSettings settings;
    Vec min, max;
    bool refresh;
    RainTask* rain;
    SnowDrawer* snow;
};

#endif
