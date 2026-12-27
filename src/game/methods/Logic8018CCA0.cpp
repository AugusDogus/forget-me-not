#include "game/Memory.h"
#include "game/Field.h"
#include "game/List.h"
#ifdef AWL_HOST
#include "game/RouteSearch.h"
#endif

extern "C" {
extern u8 lbl_8031568C[];
extern u8 lbl_803156BC[];
void* AllocateRingBufferSlot(void*, const char*, s32);
void FreeRingBufferSlot(void*, void*);
void AppendSoundEffectVoice(void*, void*);
void AppendSequenceVoice(void*, void*);
void DetachEffectVoiceNode(void*);
void DetachSequenceVoiceNode(void*);
}

struct EffectLink {
    EffectLink* prev;
    EffectLink* next;
    void* owner;
    void* value;

    EffectLink(void* item) : prev(NULL), next(NULL), owner(NULL), value(item) {}

    virtual ~EffectLink() {
        DetachEffectVoiceNode(this);
    }
};

struct EffectVoice : EffectLink {
    u16 effect;
    u32 id;
    u32* output;

#ifdef AWL_HOST
    void* operator new(size_t, const char* file, s32 line) throw() {
#else
    void* operator new(size_t, const char* file, s32 line) {
#endif
        return AllocateRingBufferSlot(lbl_8031568C, file, line);
    }

    void operator delete(void* ptr) {
        FreeRingBufferSlot(lbl_8031568C, ptr);
    }

    EffectVoice(u16 effect, u32* out) : EffectLink(this), effect(effect), id(-1), output(out) {
        if (!output) {
            output = &id;
        }
    }

    virtual ~EffectVoice() {
        id = -1;
        *output = -1;
    }
};

struct EmitterVoice : EffectVoice {
    EmitterVoice(u16 effect, u32* out) : EffectVoice(effect, out) {}

    virtual ~EmitterVoice();
};

EmitterVoice::~EmitterVoice() {}

struct SequenceLink {
    SequenceLink* prev;
    SequenceLink* next;
    void* owner;
    void* value;

    SequenceLink(void* item) : prev(NULL), next(NULL), owner(NULL), value(item) {}

    virtual ~SequenceLink() {
        DetachSequenceVoiceNode(this);
    }
};

struct SequenceInfo {
    u16 sequence;
    u16 group;
#ifdef AWL_HOST
    u32 bytes;
#endif
    void* data;
};

struct SequenceVoice : SequenceLink {
    u16 group;
    u16 sequence;
    u32 id;
    u32* output;
    void* data;
    u32 flags;
    u32 start;
    u32 end;
    u16 speed;
    u16 time;
    u8 active;
    u8 pad35;
    u8 field36;
#ifdef AWL_HOST
    void* field38;
#else
    u32 field38;
#endif
    u8 field3C;
#ifdef AWL_HOST
    u8* field40;
#else
    u32 field40;
#endif

#ifdef AWL_HOST
    void* operator new(size_t, const char* file, s32 line) throw() {
#else
    void* operator new(size_t, const char* file, s32 line) {
#endif
        return AllocateRingBufferSlot(lbl_803156BC, file, line);
    }

    void operator delete(void* ptr) {
        FreeRingBufferSlot(lbl_803156BC, ptr);
    }

    SequenceVoice(SequenceInfo* info, u32* out)
        : SequenceLink(this), group(info->group), sequence(info->sequence), id(-1), output(out),
          data(info->data) {
        if (!output) {
            output = &id;
        }
        flags = 0;
        start = -1;
        end = -1;
        speed = 0x100;
        time = 0;
        active = 0;
        flags &= ~8;
        field36 = 0;
        field38 = 0;
        field3C = 0;
        field40 = 0;
    }

    virtual ~SequenceVoice();
};

SequenceVoice::~SequenceVoice() {
    id = -1;
    *output = -1;
}

extern "C" {
#ifdef AWL_HOST
extern const u32 AwlEffectVoiceSize = sizeof(EffectVoice);
extern const u32 AwlSequenceVoiceSize = sizeof(SequenceVoice);
#endif

EffectVoice* CreateSoundEffectVoice(void* self, u16 effect, u32* out) {
    EffectVoice* voice = new ("SoundControlManager.cpp", 1933) EffectVoice(effect, out);
    if (voice) {
        AppendSoundEffectVoice(self, voice);
    }
    return voice;
}

SequenceVoice* CreateSequenceVoice(u8* self, SequenceInfo* info, u32* out) {
    SequenceVoice* voice = new ("SoundControlManager.cpp", 2024) SequenceVoice(info, out);
    if (voice) {
        AppendSequenceVoice(self + sizeof(IntrusiveList<void>), voice);
    }
    return voice;
}

EmitterVoice* CreateEmitterVoice(void* self, u16 effect, u32* out) {
    EmitterVoice* voice = new ("SoundControlManager.cpp", 2237) EmitterVoice(effect, out);
    if (voice) {
        AppendSoundEffectVoice(self, voice);
    }
    return voice;
}

#ifdef AWL_HOST
void CompleteRouteSearch(RouteSearch* self) {
    RouteQueue* path = self->Queue(1);
    self->path.Reset();
    for (u32 i = 0; i < path->count; ++i) {
        self->path.Append(path->At(i).point);
    }
    self->ClearBranches();
    self->result = 1;
}

u32 FindPathNodeOffsetIndex(PathBlocks<u32>* self, const RouteStep& node, u8 reverse) {
    for (u32 i = 0; i < self->count; ++i) {
        u32 index = reverse ? self->count - 1 - i : i;
        if (self->At(index) == node.point) return index;
    }
    return self->count + 1;
}
#else
void ClearPathNodeOffsetBlocks(void*);
void ClearPathRecordBlocks(void*);
const u32* GetPathEntry(void*, u32);
void ClearPathNodeOffsets(void*);
void AppendPathNodeOffset(void*, const u32*);

void CompleteRouteSearch(u8* self) {
    u32 next = (Field<u32>(self, 0x1C) + 1) % 3;
    u8* path = self + 0x38 + next * 0x14;
    ClearPathNodeOffsets(self + 0x24);
    for (u32 i = 0; i < Field<u32>(path, 8); ++i) {
        AppendPathNodeOffset(self + 0x24, GetPathEntry(path, i));
    }
    ClearPathRecordBlocks(self + 0x38);
    ClearPathRecordBlocks(self + 0x4C);
    ClearPathRecordBlocks(self + 0x60);
    ClearPathNodeOffsetBlocks(self + 0x74);
    Field<s32>(self, 0x14) = 1;
}

const u32* GetMutablePathNodeOffset(void*, u32);

u32 FindPathNodeOffsetIndex(void* self, const u32* node, bool reverse) {
    if (Field<u32>(self, 8)) {
        if (reverse) {
            for (u32 i = Field<u32>(self, 8); i != 0; --i) {
                if (*node == *GetMutablePathNodeOffset(self, i - 1)) {
                    return i - 1;
                }
            }
        } else {
            for (u32 i = 0; i < Field<u32>(self, 8); ++i) {
                if (*node == *GetMutablePathNodeOffset(self, i)) {
                    return i;
                }
            }
        }
    }
    return Field<u32>(self, 8) + 1;
}
#endif
}
