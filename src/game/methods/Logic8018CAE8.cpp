#include "dolphin/types.h"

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
    u32* output;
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
u32 sndFXCheck(u32);
u8 sndSeqGetValid(u32);

static inline u8 IsEffectActive(SoundVoice* voice) {
    return sndFXCheck(voice->id) != -1U;
}

#ifdef AWL_HOST
bool AwlMonoStreamFinished(const SoundStream*);
#else
static inline s32 CurrentState(const SoundStream* stream) {
    return stream->state;
}
#endif

static inline u8 Finished(SoundGroup* group) {
    u8 done = 0;
    for (SoundNode<SoundStream>* t = group->streams.First(); t != group->streams.End();
         t = t->Next()) {
        done = 1;
#ifdef AWL_HOST
        if (!AwlMonoStreamFinished(t->value)) {
#else
        if (CurrentState(t->value) != 0) {
#endif
            done = 0;
            break;
        }
    }
    return done;
}

static inline void CheckSequences(SoundManager* self) {
    SoundNode<SoundVoice>* seq = self->sequences.First();
    while (seq != self->sequences.End()) {
        SoundVoice* voice = seq->value;
        seq = seq->Next();
        if (!sndSeqGetValid(voice->id)) {
            voice->Clear();
        }
    }
}

void ReapFinishedSounds(SoundManager* self) {
    SoundNode<SoundVoice>* fx = self->effects.First();
    while (fx != self->effects.End()) {
        SoundVoice* voice = fx->value;
        fx = fx->Next();
        if ((u8)IsEffectActive(voice) == 0) {
            voice->Clear();
        }
    }
    CheckSequences(self);
    fx = self->effects.First();
    while (fx != self->effects.End()) {
        SoundVoice* voice = fx->value;
        fx = fx->Next();
        if (voice->id == -1U) {
            delete voice;
        }
    }
    SoundNode<SoundVoice>* seq = self->sequences.First();
    while (seq != self->sequences.End()) {
        SoundVoice* voice = seq->value;
        seq = seq->Next();
        if (voice->id == -1U) {
            delete voice;
        }
    }
    SoundNode<SoundGroup>* end = &self->groups.tail;
    SoundNode<SoundGroup>* node = self->groups.First();
    while (node != end) {
        SoundGroup* group = node->value;
        node = node->Next();
        if (Finished(group)) {
            delete group;
        }
    }
}
}
