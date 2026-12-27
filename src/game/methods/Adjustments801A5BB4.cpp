#include "game/Field.h"

extern "C" {
void** AllocateDisplayMemory(s32, const char*);

void AllocateDisplayLight(void** self) {
    void* value;

    *self = AllocateDisplayMemory(0xB0, "LITAlloc");
    Field<f32>(*self, 0x48) = 0.0f;
    Field<f32>(*self, 0x44) = 0.0f;
    Field<f32>(*self, 0x40) = 0.0f;
    Field<f32>(*self, 0x5C) = 0.0f;
    Field<f32>(*self, 0x58) = 0.0f;
    Field<f32>(*self, 0x60) = 1.0f;
    Field<s32>(*self, 0xA8) = 0;
    Field<s32>(*self, 0xAC) = 0;
    value = *self;
    Field<s8>(value, 0x74) = 0;
}
}
