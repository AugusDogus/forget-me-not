#include "game/DisplayObject.h"

struct DisplayOffsets {
    u32 prefix;
    u32 single;
    u32 singleSize;
    u32 multiple;
};

struct DisplayStorage {
    u32 prefix;
    DisplayOffsets* offsets;
    u8* buffer;
};

extern "C" GplInstance* GetFarmWorkDisplayStorage(const DisplayStorage* self, s32 kind, u32 index) {
    if (kind != 1) {
        return reinterpret_cast<GplInstance*>(self->buffer + self->offsets->single +
                                              index * DisplayObjectSize(2));
    }
    return reinterpret_cast<GplInstance*>(self->buffer + self->offsets->multiple +
                                          index * DisplayObjectSize(2));
}
