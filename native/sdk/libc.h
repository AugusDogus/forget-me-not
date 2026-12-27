#pragma once

#include "dolphin/types.h"

using ArrayCallback = void (*)(void*, s32);

extern "C" {
void* __memcpy(void* dest, const void* src, u32 size);
void AwlGameAssert(const char* path, s32 line, const char* condition);
void __construct_array(void* ptr, ArrayCallback construct, ArrayCallback destroy, s32 size, s32 count);
void __destroy_arr(void* ptr, ArrayCallback destroy, s32 size, s32 count);
void __destroy_new_array(void* ptr, ArrayCallback destroy);
}
