#include "game/Field.h"
#ifdef AWL_HOST
#include "game/RouteSearch.h"
#endif

extern "C" {
#ifndef AWL_HOST
void ApplyMonoStreamMix(void*);

void SetAllStreamChannelVolumes(u8* self, u8 volume) {
    for (u8* node = Field<u8*>(self, 0x18); node != self + 0x28; node = Field<u8*>(node, 4)) {
        void* sound = Field<void*>(node, 0xC);
        Field<u8>(sound, 0x9F) = volume;
        ApplyMonoStreamMix(sound);
    }
}

void EnableStreamLooping(u8* self) {
    u8* end = self + 0x28;
    for (u8* node = Field<u8*>(self, 0x18); node != end; node = Field<u8*>(node, 4)) {
        Field<bool>(Field<void*>(node, 0xC), 0x9C) = true;
    }
}
#endif

#ifdef AWL_HOST
f32 SumRoutePathCosts(RouteQueue* self, u32 start) {
    f32 total = 0.0f;
    for (u32 index = start; index < self->count; ++index) total += self->At(index).cost;
    return total;
}
#else
const void* GetPathEntry(void*, u32);

f32 SumRoutePathCosts(void* self, u32 start) {
    f32 total = 0.0f;
    for (u32 index = start; index < Field<u32>(self, 8); ++index) {
        total += Field<f32>(GetPathEntry(self, index), 4);
    }
    return total;
}
#endif
}
