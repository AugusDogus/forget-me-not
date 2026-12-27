#pragma once

#include "dolphin/gx.h"
#include "dolphin/mtx.h"
#include "sdk/libc.h"

// Use the native Dolphin types and allocator signatures with the recovered
// HAL implementation. Its common.h uses long for the console's 32-bit words.
#define COMMON_H
#define SYSDOLPHIN_BASELIB_DEBUG_H
#define SYSDOLPHIN_BASELIB_MEMORY_H
#define HSD_ASSERT(file, line, condition) ((condition) ? (void)0 : AwlGameAssert(file, line, #condition))
extern "C" {
void HSD_Free(void*);
void* HSD_MemAlloc(s32);
#include "sysdolphin/baselib/particle.h"
#include "sysdolphin/baselib/psinterpret.h"
#include "sysdolphin/baselib/pslist.h"
#include "sysdolphin/baselib/list.h"
#include "sysdolphin/baselib/mtx.h"
#include "sysdolphin/baselib/random.h"
}
