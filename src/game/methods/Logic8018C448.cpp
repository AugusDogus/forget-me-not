#include "dolphin/types.h"
#include "dolphin/mtx.h"

template <class T> struct SoundNode {
    SoundNode* prev;
    SoundNode* next;
    void* list;
    T* value;
    virtual ~SoundNode();

    SoundNode* Next() const {
        return next;
    }
};

template <class T> struct SoundList {
    SoundNode<T> head;
    SoundNode<T> tail;
    virtual ~SoundList();

    SoundNode<T>* First() {
        return head.next;
    }

    SoundNode<T>* End() {
        return &tail;
    }
};

struct SoundVoice : SoundNode<SoundVoice> {
    u16 effect;
    u16 sequence;
    u32 id;
    u32* output;

    void Clear() {
        id = -1;
        *output = -1;
    }
};

#ifdef AWL_HOST
struct SoundStream;
#else
struct SoundStream : SoundNode<SoundStream> {
    u8 data14[4];
    u32 id;
    u8 data1C[4];
    s32 state;
    u8 file[0x7A];
    u8 pending;
    u8 volume;
    u8 pan;
    u8 auxA;
    u8 auxB;
};
#endif

struct SoundGroup : SoundNode<SoundGroup> {
    SoundList<SoundStream> streams;
    const char* name;
};

struct SoundManager {
    SoundList<SoundVoice> effects;
    SoundList<SoundVoice> sequences;
    SoundList<SoundGroup> groups;
};

extern "C" {
s32 strcmp(const char*, const char*);
u8 sndFXKeyOff(u32);
void sndSeqStop(u32);

SoundVoice* FindNextSoundEffectVoice(SoundManager* self, u16 effect, SoundVoice* after) {
    SoundNode<SoundVoice>* node = after == NULL ? self->effects.First() : after->Next();
    for (; node != self->effects.End(); node = node->Next()) {
        SoundVoice* voice = node->value;
        if (effect == voice->effect) {
            return voice;
        }
    }
    return NULL;
}

SoundVoice* FindEffectVoiceById(SoundManager* self, u32 id) {
    for (SoundNode<SoundVoice>* node = self->effects.First(); node != self->effects.End();
         node = node->Next()) {
        SoundVoice* voice = node->value;
        if (id == voice->id) {
            return voice;
        }
    }
    return NULL;
}

SoundVoice* FindNextSongSequence(SoundManager* self, u16 sequence, SoundVoice* after) {
    SoundNode<SoundVoice>* node;
    if (after == NULL) {
        node = self->sequences.First();
    } else {
        node = after->Next();
    }
    for (; node != self->sequences.End(); node = node->Next()) {
        SoundVoice* voice = node->value;
        if (sequence == voice->sequence) {
            return voice;
        }
    }
    return NULL;
}

SoundVoice* FindSequenceVoiceById(SoundManager* self, u32 id) {
    for (SoundNode<SoundVoice>* node = self->sequences.First(); node != self->sequences.End();
         node = node->Next()) {
        SoundVoice* voice = node->value;
        if (id == voice->id) {
            return voice;
        }
    }
    return NULL;
}

SoundGroup* FindNextStreamGroupByName(SoundManager* self, const char* name, SoundGroup* after) {
    if (name == NULL) {
        return NULL;
    }
    SoundNode<SoundGroup>* node;
    if (after == NULL) {
        node = self->groups.First();
    } else {
        node = after->Next();
    }
    for (; node != self->groups.End(); node = node->Next()) {
        SoundGroup* group = node->value;
        if (strcmp(name, group->name) == 0) {
            return group;
        }
    }
    return NULL;
}

#ifdef AWL_HOST
s32 GetFirstStreamId(const SoundGroup*);
#endif

SoundGroup* FindStreamGroupById(SoundManager* self, u32 id) {
    for (SoundNode<SoundGroup>* node = self->groups.First(); node != self->groups.End();
         node = node->Next()) {
        SoundGroup* group = node->value;
#ifdef AWL_HOST
        if (id == static_cast<u32>(GetFirstStreamId(group))) {
#else
        SoundStream* stream = group->streams.First()->value;
        if (id == (stream ? stream->id : -1U)) {
#endif
            return group;
        }
    }
    return NULL;
}

static inline u8 StopVoice(SoundVoice* voice) {
    if (voice->id == -1U) {
        return 1;
    }
    u8 success = sndFXKeyOff(voice->id);
    if (success) {
        voice->Clear();
    }
    return success;
}

static inline void StopSequence(SoundVoice* voice) {
    sndSeqStop(voice->id);
    voice->Clear();
}

u8 StopAllSoundEffects(SoundManager* self) {
    SoundNode<SoundVoice>* node = self->effects.First();
    u8 stopped = 1;
    for (; node != self->effects.End(); node = node->Next()) {
        if (!StopVoice(node->value)) {
            stopped = 0;
        }
    }
    return stopped;
}

u8 StopAllSongSequences(SoundManager* self) {
    for (SoundNode<SoundVoice>* node = self->sequences.First(); node != self->sequences.End();
         node = node->Next()) {
        StopSequence(node->value);
    }
    return 1;
}

#ifndef AWL_HOST
s32 OSDisableInterrupts();
s32 OSRestoreInterrupts(s32);
u8 IsBusy__7DvdFileFv(void*);
void sndStreamMixParameterEx(u32, u8, u8, u8, u8, u8);
void sndStreamDeactivate(u32);

static inline void StopStream(SoundStream* stream) {
    s32 enabled = OSDisableInterrupts();
    stream->volume = 0;
    u8 volume = stream->volume;
    if (stream->state == 7) {
        volume = 0;
    }
    if (stream->id != -1U) {
        sndStreamMixParameterEx(stream->id, volume, stream->pan, 0, stream->auxA, stream->auxB);
    }
    if (!IsBusy__7DvdFileFv(stream->file)) {
        stream->state = stream->pending ? -1 : 0;
        sndStreamDeactivate(stream->id);
    } else {
        stream->state = 7;
    }
    OSRestoreInterrupts(enabled);
}

void AbortMonoStream(SoundStream* stream) {
    StopStream(stream);
    stream->pending = 1;
}
#endif
}

#ifdef AWL_HOST
#include "game/RouteSearch.h"

extern "C" {
f32 EvaluateRoutePointCost(RouteSearch*, u32);
void SortPathScores(PathScoreList*, bool);
void AppendPathScore(PathScoreList*, const PathLinkScore*);
}

PathRecord BuildRouteSearchEntry(RouteSearch* self, const RouteStep& link) {
    PathScoreList scores;
    const Vec goal = self->map->NodeAt(self->goal)->Position();
    const PathNode* node = self->map->NodeAt(link.point);
    for (u32 i = 0; i < node->count; ++i) {
        const RouteStep& next = self->Link(node->links, i);
        const Vec position = self->map->NodeAt(next.point)->Position();
        PathLinkScore score = {PSVECSquareDistance(&goal, &position), i};
        AppendPathScore(&scores, &score);
    }
    SortPathScores(&scores, true);
    PathRecord entry;
    entry.point = link.point;
    entry.cost = link.cost + EvaluateRoutePointCost(self, entry.point);
    for (u32 i = 0; i < scores.count; ++i) {
        entry.links[i].bits = 0x20 | (scores.items[i].index & 31);
    }
    return entry;
}
#else
struct PathLink {
    u32 node;
    f32 cost;
};

struct PathNode {
    f32 x;
    f32 z;
    u32 id;
    u32 linkCount;
    u32 linkOffset;

    Vec position() const {
        Vec pos = {0.0f, 0.0f, 0.0f};
        pos.x = x;
        pos.z = z;
        return pos;
    }
};

struct PathData {
    u8 header[0x10];
    u32 nodes;
    u32 links;

    const PathNode* node(u32 offset) const {
        return reinterpret_cast<const PathNode*>(reinterpret_cast<const u8*>(this) +
                                                 (offset + nodes));
    }

    const PathLink* link(u32 offset, u32 index) const {
        return reinterpret_cast<const PathLink*>(reinterpret_cast<const u8*>(this) +
                                                 (links + (offset + index * sizeof(PathLink))));
    }
};

struct PathMap {
    void* vtable;
    const PathData* data;
};

struct PathSearch {
    void* vtable;
    PathMap* map;
    void* evaluator;
    u32 start;
    u32 goal;
};

struct PathLinkScore {
    f32 distance;
    u32 index;
};

struct PathScoreList {
    PathScoreList() : count(0) {}

    virtual ~PathScoreList() {}

    u32 count;
    PathLinkScore items[8];
};

struct SearchEntry {
    u32 node;
    f32 cost;
    u8 links[8];
};

extern "C" {
void __construct_array(void*, void (*)(void*, s32), void (*)(void*, s32), s32, s32);
void ConstructRouteLink(void*, s32);
SearchEntry* CopyPathEntry(SearchEntry*, const SearchEntry*);
f32 EvaluateRoutePointCost(PathSearch*, u32);
void ClearPathScores(PathScoreList*);
void SortPathScores(PathScoreList*, bool);
void AppendPathScore(PathScoreList*, const PathLinkScore*);

void BuildRouteSearchEntry(SearchEntry* result, PathSearch* self, const PathLink* link) {
    PathScoreList scores;
    ClearPathScores(&scores);
    const PathData* data = self->map->data;
    const Vec goal = data->node(self->goal)->position();
    const PathNode* node = data->node(link->node);
    for (u32 i = 0; i < node->linkCount; ++i) {
        const PathLink* next = self->map->data->link(node->linkOffset, i);
        const Vec position = self->map->data->node(next->node)->position();
        PathLinkScore score = {0.0f, 0};
        score.distance = PSVECSquareDistance(&goal, &position);
        score.index = static_cast<u8>(i);
        AppendPathScore(&scores, &score);
    }
    SortPathScores(&scores, true);

    SearchEntry entry;
    entry.node = 0;
    entry.cost = 0.0f;
    __construct_array(entry.links, &ConstructRouteLink, NULL, 1, 8);
    entry.node = link->node;
    entry.cost = link->cost + EvaluateRoutePointCost(self, entry.node);
    for (u32 i = 0; i < scores.count; ++i) {
        u8& bits = entry.links[i];
        bits |= 0x20;
        bits |= scores.items[i].index & 31;
    }
    CopyPathEntry(result, &entry);
}
}
#endif
