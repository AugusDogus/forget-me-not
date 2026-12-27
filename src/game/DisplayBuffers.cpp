#include "game/DisplayObject.h"
#include "game/Memory.h"

static char objectName[] = "DOCreate0";
static char bufferFile[] = "File.cpp";

// ModelBuild advances its arena with the returned cursor only when it supplies storage.
// Heap callers take the instance through out and ignore the result. Retail leaves
// r3 from Initialize (1) or SetOverrides (the instance). Host builds return null.
void* PlaceDisplayObject(GplInstance** out, GplResource* resource, u16 index, void* storage) {
    bool own = false;
    if (!storage) {
        own = true;
        storage = DisplayAlloc(DisplayObjectSize(), objectName);
    }
    DisplayArena arena;
    arena.Init(storage);
    *out = static_cast<GplInstance*>(arena.Allocate(sizeof(GplInstance)));
    (*out)->Initialize(resource, index);
    (*out)->textures = 0;
    (*out)->textureCount = 0;
    (*out)->flags = 0;
    if (own) {
        (*out)->flags |= GplInstance::OwnInstance;
    } else {
        return arena.End();
    }
#ifndef __MWERKS__
    return 0;
#endif
}

void* PlaceDisplayObjectWithTextures(GplInstance** out, GplResource* resource, u16 index,
                                     u32 textureCount, void* storage) {
    bool own = false;
    if (!storage) {
        own = true;
        u32 bytes = DisplayObjectSize();
        bytes += textureCount * sizeof(TextureOverride);
        storage = DisplayAlloc(bytes, objectName);
    }
    DisplayArena arena;
    arena.Init(storage);
    *out = static_cast<GplInstance*>(arena.Allocate(sizeof(GplInstance)));
    (*out)->Initialize(resource, index);
    if (textureCount) {
        (*out)->SetOverrides(static_cast<TextureOverride*>(
            arena.Allocate(textureCount * sizeof(TextureOverride))), textureCount);
    } else {
        (*out)->textures = 0;
        (*out)->textureCount = 0;
    }
    (*out)->flags = 0;
    if (own) {
        (*out)->flags |= GplInstance::OwnInstance;
    } else {
        return arena.End();
    }
#ifndef __MWERKS__
    return 0;
#endif
}

void* DisplayArena::End() const {
    return cursor;
}

void* AllocateDisplayScratch(u32 bytes) {
    return Allocate(bytes, bufferFile, 633);
}

void FreeDisplayScratch(void* data) {
    Release(data);
}
