#ifndef GAME_SKELETON_H
#define GAME_SKELETON_H

#include "dolphin/mtx.h"

// The loader replaces each packed pose with its 3x4 bind matrix.
struct SkeletonBone {
    MtxPtr bind;
    SkeletonBone* previous;
    SkeletonBone* next;
    SkeletonBone* parent;
    SkeletonBone* child;
    u16 section;
    u16 index;
    u8 inherit;
    u8 priority;
    u16 field1A;
};

struct Skeleton {
    u32 version;
    u16 id;
    u16 count;
    u32 reserved;
    SkeletonBone* root;
    char* paletteName;
    u16 skinSection;
    u16 field16;
    u32 userDataSize;
    u16* userData;  // The game reads the default attachment joint here.
#ifdef __MWERKS__
    SkeletonBone bones[1];
#else
    SkeletonBone bones[];
#endif

    u16* Attachments();
};

Skeleton* UnpackSkeleton(void* data);
void LoadSkeleton(Skeleton** out, const char* path);
void CloseSkeleton(Skeleton** out);

#endif
