#include "dolphin/types.h"
#include "game/Field.h"

template <class T> struct SoundNode {
    SoundNode* prev;
    SoundNode* next;
    void* list;
    T* value;
    virtual ~SoundNode();

    T* Get() {
        return value;
    }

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

struct SoundStream : SoundNode<SoundStream> {
    u8 data14[4];
    u32 id;
    u32* output;
    s32 state;
    u8 file[0x7A];
    u8 pending;
    u8 volume;
    u8 pan;
    u8 auxA;
    u8 auxB;
};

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

static inline void StopGroup(SoundGroup* sound) {
    SoundStream* stream;
    for (SoundNode<SoundStream>* track = sound->streams.First(); track != sound->streams.End();
         track = track->Next()) {
        stream = track->value;
        StopStream(stream);
    }
}

u8 StopAllStreamGroups(SoundManager* self) {
    for (SoundNode<SoundGroup>* node = self->groups.First(); node != self->groups.End();
         node = node->Next()) {
        StopGroup(node->value);
    }
    return 1;
}
}

struct RouteKey {
    u32 key;
    u32 offset;
};

struct Routes {
    void* vtable;
    const u8* data;
};

extern "C" u32 FindRouteKeyOffset(const Routes* self, u32 point) {
    u32 count = Field<u32>(self->data, 12);
    if (count != 0) {
        for (u32 i = 0; i < count; ++i) {
            const RouteKey* key = reinterpret_cast<const RouteKey*>(
                self->data + (i * sizeof(RouteKey) + Field<u32>(self->data, 24)));
            if (key->offset == point) {
                return i * sizeof(RouteKey);
            }
        }
    }
    return count * sizeof(RouteKey);
}
