#include "dolphin/types.h"
#ifdef AWL_HOST
#include "game/Memory.h"
#include "game/RingBuffer.h"
#endif

extern "C" {
void __register_global_object(void*, void (*)(void*, s32), void*);
void DestroyObjectPool(void*, s32);
void* ConstructRingBuffer(void*);
void InitializeRingBuffer(void*, void*, s32, s32, s32);
void ReleaseRingBufferStorage(void*);
void InsertEffectVoiceNodeAfter(void*, void*);
void InsertSequenceVoiceNodeAfter(void*, void*);
void InsertStreamGroupNodeAfter(void*, void*);
void DetachStreamGroupNode(void*);
void DetachSequenceVoiceNode(void*);
void DetachEffectVoiceNode(void*);
void ClearStreamGroupLinks(void*);
void ClearSequenceVoiceLinks(void*);
void ClearSoundEffectVoiceLinks(void*);

struct AudioVector {
    f32 x, y, z;
};

extern AudioVector unitZ;
extern AudioVector origin;
extern AudioVector axisUp;
u8 sndAddListenerEx(void*, AudioVector*, AudioVector*, AudioVector*, AudioVector*, f32, f32, f32,
                    f32, u32, u8, void*);
u8 sndRemoveListener(void*);

#ifdef AWL_HOST
static u8 effectRegistration[12], sequenceRegistration[12], groupRegistration[12], streamRegistration[12];
static RingBuffer effectPool[1], sequencePool[1], groupPool[1], streamPool[1];
#else
static u8 effectRegistration[12];
static u8 effectPool[36];
static u8 sequenceRegistration[12];
static u8 sequencePool[36];
static u8 groupRegistration[12];
static u8 groupPool[36];
static u8 streamRegistration[12];
static u8 streamPool[36];
#endif

void InitSoundControlPools() {
    __register_global_object(ConstructRingBuffer(effectPool), &DestroyObjectPool, effectRegistration);
    __register_global_object(ConstructRingBuffer(sequencePool), &DestroyObjectPool, sequenceRegistration);
    __register_global_object(ConstructRingBuffer(groupPool), &DestroyObjectPool, groupRegistration);
    __register_global_object(ConstructRingBuffer(streamPool), &DestroyObjectPool, streamRegistration);
}
}

template <void (*Detach)(void*)> struct ControlLink {
    ControlLink* prev;
    ControlLink* next;
    void* owner;
    void* value;

    ControlLink(void* list) : prev(NULL), next(NULL), owner(list), value(NULL) {}

    virtual ~ControlLink() {
        Detach(this);
    }
};

template <class Link, void (*Attach)(void*, void*), void (*Clear)(void*)> struct ControlList {
    Link head;
    Link tail;

    ControlList() : head(this), tail(NULL) {
        Attach(&tail, &head);
    }

    virtual ~ControlList() {
        Clear(this);
    }
};

struct ControlListener {
    u8 listener[0x90];
    AudioVector* position;
    AudioVector* direction;
    AudioVector* heading;
    AudioVector* up;
    u8 active;

    void Remove() {
        sndRemoveListener(this);
        active = 0;
    }

    void Reset() {
        position = &origin;
        direction = &origin;
        heading = &unitZ;
        up = &axisUp;
        Remove();
        active = 1;
        sndAddListenerEx(this, position, direction, heading, up, 10.0f, 10.0f, 0.0f, 0.0f, 0, 127,
                         NULL);
    }

    ControlListener() : active(0) {
        Reset();
    }

    ~ControlListener() {
        Remove();
    }
};

struct SoundControlManager {
    ControlList<ControlLink<DetachEffectVoiceNode>, InsertEffectVoiceNodeAfter, ClearSoundEffectVoiceLinks> effects;
    ControlList<ControlLink<DetachSequenceVoiceNode>, InsertSequenceVoiceNodeAfter, ClearSequenceVoiceLinks> sequences;
    ControlList<ControlLink<DetachStreamGroupNode>, InsertStreamGroupNodeAfter, ClearStreamGroupLinks> groups;
    ControlListener listener;

    SoundControlManager();
    ~SoundControlManager();
};

#ifdef AWL_HOST
extern "C" {
extern const u32 AwlEffectVoiceSize;
extern const u32 AwlSequenceVoiceSize;
extern const u32 AwlAudioGroupSize;
extern const u32 AwlMonoStreamSize;
}

extern "C" SoundControlManager* AwlCreateSoundControl(const char* source, int line) {
    return new (source, line) SoundControlManager;
}

extern "C" void AwlDestroySoundControl(SoundControlManager* self) {
    delete self;
}

extern "C" ControlListener* GetSoundListener(SoundControlManager* self) {
    return &self->listener;
}
#endif

SoundControlManager::SoundControlManager() {
#ifdef AWL_HOST
    InitializeRingBuffer(effectPool, NULL, 16, AwlEffectVoiceSize, 0);
    InitializeRingBuffer(sequencePool, NULL, 16, AwlSequenceVoiceSize, 0);
    InitializeRingBuffer(groupPool, NULL, 4, AwlAudioGroupSize, 0);
    InitializeRingBuffer(streamPool, NULL, 8, AwlMonoStreamSize, 0);
#else
    InitializeRingBuffer(effectPool, NULL, 16, 0x20, 0);
    InitializeRingBuffer(sequencePool, NULL, 16, 0x44, 0);
    InitializeRingBuffer(groupPool, NULL, 4, 0x48, 0);
    InitializeRingBuffer(streamPool, NULL, 8, 0xBC, 0);
#endif
}

SoundControlManager::~SoundControlManager() {
    ReleaseRingBufferStorage(effectPool);
    ReleaseRingBufferStorage(sequencePool);
    ReleaseRingBufferStorage(groupPool);
    ReleaseRingBufferStorage(streamPool);
}

typedef void (*ModuleInitializer)();
__declspec(section ".ctors") extern ModuleInitializer const init_fn_8018DE08 = InitSoundControlPools;
