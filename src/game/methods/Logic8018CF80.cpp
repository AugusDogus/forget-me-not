#include "game/Memory.h"

extern "C" {
extern u8 lbl_803156EC[];
extern u8 lbl_8031571C[];
void* AllocateRingBufferSlot(void*, const char*, s32);
void InsertMonoStreamNodeAfter(void*, void*);
char* FormatSoundStreamPath(const char*, s32);
void AppendMonoStreamChannel(void*, void*);
void AppendAudioStreamGroup(void*, void*);
void sndStreamMixParameterEx(u32, u8, u8, u8, u8, u8);
}

struct StreamInfo {
    u8 header[0x4A];
    u8 pan;
    u8 tail[0x15];
};

struct StreamHeader {
    u8 data[6];
    s16 count;

    u8 reserved[0x38];
    StreamInfo tracks[];
};

struct AudioGroup;

struct StreamLink {
    StreamLink* prev;
    StreamLink* next;
    void* owner;
    void* value;

    StreamLink(void* list) : prev(NULL), next(NULL), owner(list), value(NULL) {}

    virtual ~StreamLink();
};

struct StreamList {
    StreamLink head;
    StreamLink tail;

    StreamList() : head(this), tail(NULL) {
        InsertMonoStreamNodeAfter(&tail, &head);
    }

    virtual ~StreamList();
};

struct GroupLink {
    GroupLink* prev;
    GroupLink* next;
    void* owner;
    void* value;

    GroupLink(void* item) : prev(NULL), next(NULL), owner(NULL), value(item) {}

    virtual ~GroupLink();
};

struct AudioStream {
    u8 prefix[0x18];
    u32 id;
    u32* output;
    s32 state;
    u8 file[0x7B];
    u8 volume;
    u8 pan;
    u8 auxA;
    u8 auxB;
    u32 fieldA4;
    u32 fieldA8;
    u32 fieldAC;
    AudioGroup* group;
    const StreamInfo* info;
    s16 count;
    s16 index;

    void* operator new(size_t, const char* file, s32 line) {
        return AllocateRingBufferSlot(lbl_8031571C, file, line);
    }

    AudioStream(char*, AudioGroup*, const StreamInfo*, s16, s16, u32*);

    void SetPan(u8 value) {
        pan = value;
        u8 level = volume;
        if (state == 7)
            level = 0;
        if (id != -1U) {
            sndStreamMixParameterEx(id, level, pan, 0, auxA, auxB);
        }
    }
};

struct AudioGroup : GroupLink, StreamList {
    const char* name;
    s32 type;

    void* operator new(size_t, const char* file, s32 line) {
        return AllocateRingBufferSlot(lbl_803156EC, file, line);
    }

    AudioGroup(const char* file, const StreamHeader* header, u32* output)
        : GroupLink(this), name(file), type(4) {
        char* path = FormatSoundStreamPath(file, 4);
        for (s16 i = 0; i < header->count; ++i) {
            AudioStream* track = new ("SoundControlManager.cpp", 368)
                AudioStream(path, this, &header->tracks[i], header->count, i, output);
            output = NULL;
            if (track) {
                track->SetPan(header->tracks[i].pan);
                AppendMonoStreamChannel(&static_cast<StreamList&>(*this), track);
            }
        }
    }

    virtual ~AudioGroup();
};

extern "C" AudioGroup* CreateAudioStreamGroup(u8* self, const char* name, const StreamHeader* header,
                                   u32* output) {
    AudioGroup* group = new ("SoundControlManager.cpp", 2141) AudioGroup(name, header, output);
    if (group) {
        AppendAudioStreamGroup(self + 0x58, group);
    }
    return group;
}
