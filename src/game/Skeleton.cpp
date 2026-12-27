#include "game/Skeleton.h"
#include "game/Animation.h"
#include "game/Debug.h"
#include "game/DisplayCache.h"
#include "dolphin/os.h"

static char hierarchyError[] = "LoadHierarchy: Incompatible version number %d, since\n";
static char hierarchyVersion[] = "                 the library version number is %d.\n";
static char skeletonFile[] = "Skeleton.cpp";
static char skeletonError[] = "";

void LoadSkeleton(Skeleton** out, const char* path) {
    *out = static_cast<Skeleton*>(LoadDisplayFile(path));
    UnpackSkeleton(*out);
}

void CloseSkeleton(Skeleton** out) {
    if (*out) {
        ReleaseDisplayFile(*out);
        *out = 0;
    }
}

u16* Skeleton::Attachments() {
    UnpackSkeleton(this);
    return userData;
}

// Header offsets and pointers within each bone are relative to the file.
template <class T>
static inline void FixOffset(Skeleton* base, T*& field) {
    if (field) {
        field = reinterpret_cast<T*>(reinterpret_cast<unsigned long>(field) +
                                     reinterpret_cast<unsigned long>(base));
    }
}

static inline void FixLink(Skeleton* base, SkeletonBone*& field) {
    if (field) {
        field = reinterpret_cast<SkeletonBone*>(reinterpret_cast<u8*>(base) + reinterpret_cast<unsigned long>(field));
    }
}

Skeleton* UnpackSkeleton(void* data) {
    SkeletonBone* bone;
    Skeleton* header = static_cast<Skeleton*>(data);
    u32 version = header->version;
    if (version == 0xFFFFFFFF) {
        return header;
    }
    if (version != 0x007B7960) {
        OSReport(hierarchyError, version);
        OSReport(hierarchyVersion, 0x007B7960);
        GameDebugReport(skeletonFile, 59, skeletonError);
    }
    header->version = 0xFFFFFFFF;
    if (header->userDataSize) {
        FixOffset(header, header->userData);
    }
    FixOffset(header, header->root);
    FixOffset(header, header->paletteName);
    SkeletonBone* table = header->bones;
    for (u32 i = 0; i < header->count; ++i) {
        bone = &table[i];
        if (bone->bind) {
            bone->bind = reinterpret_cast<MtxPtr>(reinterpret_cast<u8*>(header) +
                                                  reinterpret_cast<unsigned long>(bone->bind));
            // The destination overlaps the input pose. Copy all 52 bytes first.
            AnimationPose pose = *reinterpret_cast<AnimationPose*>(bone->bind);
            PoseMatrix(&pose, bone->bind);
        }
        FixLink(header, bone->previous);
        FixLink(header, bone->next);
        FixLink(header, bone->parent);
        FixLink(header, bone->child);
    }
    return header;
}
