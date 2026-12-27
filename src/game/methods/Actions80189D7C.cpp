#include "dolphin/mtx.h"
#include "game/Dvd.h"
#include "game/HighQualityReverb.h"
#include "game/IdMapController.h"
#include "game/List.h"

struct VolumeFade {
    s64 started;
    u16 duration;
    u8 target;
    u8 initial;
};

struct SoundEffect {
    s32 mode;
    HighQualityReverb reverb;
};

struct SoundStudio {
    SoundEffect buses[2];
    VolumeFade effects;
    VolumeFade music;
};

struct STMControlMono : ListNode<STMControlMono>, DvdCallback {
    u32 stream;
    u32* output;
    s32 state;
    DvdFile file;
    bool secondHalf;
    bool externalBuffer;
    u8* buffer;
};

struct StreamList : ListNode<StreamList>, IntrusiveList<STMControlMono> {};

struct SoundListener {
    u8 listener[0x90];
    const Vec* position;
    const Vec* direction;
    const Vec* heading;
    const Vec* up;
    bool active;
};

extern "C" {
void __dla__FPv(void*);
void StartVolumeFade(VolumeFade*, u8, u16);
void RegisterSoundListener(SoundListener*, f32, f32);
bool sndAuxCallbackPrepareReverbHI(HighQualityReverb*);
void sndMasterVolume(u8, u16, u8, u8);
bool sndRemoveListener(SoundListener*);
void sndVolume(u8, u16, u8);

void SetEffectsMasterVolume(SoundStudio* self, u8 volume, u16 duration) {
    sndMasterVolume(volume, duration, 0, 1);
    StartVolumeFade(&self->effects, volume, duration);
}

void SetMusicMasterVolume(SoundStudio* self, u8 volume, u16 duration) {
    sndMasterVolume(volume, duration, 1, 0);
    StartVolumeFade(&self->music, volume, duration);
}

void SetSoundGroupVolume(SoundStudio*, u8 group, u8 volume, u16 duration) {
    sndVolume(volume, duration, group);
}

void PrepareHighQualityReverb(SoundEffect* self, f32 time, f32 preDelay, f32 damping,
                              f32 coloration, f32 crosstalk, f32 mix) {
    self->mode = 1;
    self->reverb.disabled = false;
    self->reverb.time = time;
    self->reverb.preDelay = preDelay;
    self->reverb.damping = damping;
    self->reverb.coloration = coloration;
    self->reverb.crosstalk = crosstalk;
    self->reverb.mix = mix;
#ifdef AWL_HOST
    if (!sndAuxCallbackPrepareReverbHI(&self->reverb)) {
        self->mode = 4;
        self->reverb.disabled = true;
    }
#else
    sndAuxCallbackPrepareReverbHI(&self->reverb);
#endif
}

s32 GetFirstStreamId(const StreamList* self) {
    STMControlMono* first = self->head.next->value;
    if (first) {
        return first->stream;
    }
    return -1;
}

void ReleaseMonoStreamBuffer(STMControlMono* self) {
    if (!self->externalBuffer) {
        __dla__FPv(self->buffer);
    } else {
        self->externalBuffer = false;
    }
    self->buffer = NULL;
}

void ConfigureSoundListener(SoundListener* self, f32 frontSurround, f32 backSurround) {
    RegisterSoundListener(self, frontSurround, backSurround);
}

SoundListener* BindSoundListenerVectors(SoundListener* self, const Vec* position,
                                       const Vec* direction, const Vec* heading, const Vec* up) {
    self->position = position;
    self->direction = direction;
    self->heading = heading;
    self->up = up;
    return self;
}

void RemoveSoundListener(SoundListener* self) {
    sndRemoveListener(self);
    self->active = false;
}
}

#ifdef AWL_HOST
#include "game/RouteSearch.h"
typedef PathScoreList PathScores;
#else
struct RouteQueue {
    void* vtable;
    u32 first;
    u32 count;
    u32 blocks;
    void* head;
};

struct RouteSearch {
    void* vtable;
    const IdMapController* map;
    void* evaluator;
    u32 start;
    u32 goal;
    s32 result;
    s32 phase;
    u32 current;
    u32 last;
    RouteQueue path;
    RouteQueue queues[3];
    RouteQueue visited;
};

struct PathScore {
    f32 distance;
    u32 index;
};

struct PathScores {
    void* vtable;
    u32 count;
    PathScore items[8];
};
#endif

extern "C" {
void ResetRouteSearch(RouteSearch*);
#ifndef AWL_HOST
void ClearRouteSearchQueues(RouteSearch*);
void ClearPathNodeOffsetBlocks(RouteQueue*);
void ClearPathRecordBlocks(RouteQueue*);
#endif
void SortPathScoreRange(PathScores*, u32, u32, bool);

void SetRouteSearchMap(RouteSearch* self, const IdMapController* map) {
    self->map = map;
    ResetRouteSearch(self);
}

void ResetRouteSearch(RouteSearch* self) {
    self->evaluator = NULL;
    self->start = self->map->resource->nodeCount * sizeof(PathNode);
    self->goal = self->map->resource->nodeCount * sizeof(PathNode);
    ClearRouteSearchQueues(self);
}

void FailRouteSearch(RouteSearch* self) {
#ifdef AWL_HOST
    self->path.Clear();
    self->ClearBranches();
#else
    ClearPathNodeOffsetBlocks(&self->path);
    ClearPathRecordBlocks(&self->queues[0]);
    ClearPathRecordBlocks(&self->queues[1]);
    ClearPathRecordBlocks(&self->queues[2]);
    ClearPathNodeOffsetBlocks(&self->visited);
#endif
    self->result = 2;
}

void SortPathScores(PathScores* self, bool ascending) {
    u32 count = self->count;
    if (count > 1) {
        SortPathScoreRange(self, 0, count - 1, ascending);
    }
}

RouteQueue* RemoveLastPathEntries(RouteQueue* self, u32 count) {
    if (self->count > count) {
        self->count -= count;
    } else {
        self->count = 0;
    }
    if (self->count == 0) {
#ifdef AWL_HOST
        self->offset = 0;
#else
        self->first = 0;
#endif
    }
    return self;
}
}
