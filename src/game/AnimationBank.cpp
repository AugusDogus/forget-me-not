#include "game/Animation.h"
#include "game/DisplayCache.h"
#include "dolphin/arc.h"

static u32 EntryCount(void* archive);
static AnimationBank* Child(void* archive, u32 index);

void LoadAnimation(AnimationBank** out, const char* path) {
    *out = static_cast<AnimationBank*>(LoadDisplayFile(path));
    (*out)->Unpack();
}

void CloseAnimation(AnimationBank** out) {
    if (*out) {
        ReleaseDisplayFile(*out);
        *out = 0;
    }
}

AnimationBank* AnimationBank::Unpack() {
    AnimationClip* clip = reinterpret_cast<AnimationClip*>(this);
    if (version == 0x55AA382D) {
        u32 count = EntryCount(this);
        --count;
        for (u32 i = 0; i < count; ++i) {
            Child(this, i)->Unpack();
        }
        return reinterpret_cast<AnimationBank*>(clip);
    }
    // Clips may already have been fixed up through another cache reference.
    if (clip->version == 0xFFFFFFFF) {
        return this;
    }
    clip->version = 0xFFFFFFFF;
    for (u32 i = 0; i < clip->count; ++i) {
        clip->sections[i].data = reinterpret_cast<u8*>(
            reinterpret_cast<unsigned long>(clip->sections[i].data) +
            reinterpret_cast<unsigned long>(this));
    }
    return this;
}

static u32 EntryCount(void* archive) {
    ARCHandle handle;
    ARCInitHandle(archive, &handle);
    return handle.entryNum;
}

static AnimationBank* Child(void* archive, u32 index) {
    ARCHandle handle;
    ARCFileInfo file;
    ARCInitHandle(archive, &handle);
    ARCFastOpen(&handle, index + 1, &file);
    AnimationBank* child = static_cast<AnimationBank*>(ARCGetStartAddrInMem(&file));
    ARCClose(&file);
    return child;
}

AnimationClip* AnimationBank::Clip(u32, u16 index) {
    if (version == 0x55AA382D) {
        return reinterpret_cast<AnimationClip*>(Child(this, index));
    }
    return reinterpret_cast<AnimationClip*>(this);
}

AnimationSection* AnimationClip::Find(u16 node) {
    for (u32 i = 0; i < count; ++i) {
        if (node == sections[i].node) {
            return &sections[i];
        }
    }
    return 0;
}
