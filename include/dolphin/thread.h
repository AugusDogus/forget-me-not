#ifndef DOLPHIN_THREAD_H
#define DOLPHIN_THREAD_H

#include "dolphin/types.h"

struct OSThread {
    u32 state[0x318 / sizeof(u32)];
};

struct OSContext;
struct OSAlarm;
typedef void (*OSAlarmHandler)(OSAlarm*, OSContext*);
typedef void* (*OSThreadEntry)(void*);
typedef s64 OSTime;

struct OSAlarm {
    OSAlarmHandler handler;
    u32 tag;
    OSTime fire;
    OSAlarm* prev;
    OSAlarm* next;
    OSTime period;
    OSTime start;
};

extern "C" {
BOOL OSCreateThread(OSThread* thread, OSThreadEntry entry, void* arg, void* stack,
                    u32 stackSize, s32 priority, u16 attributes);
s32 OSResumeThread(OSThread* thread);
s32 OSSuspendThread(OSThread* thread);
OSThread* OSGetCurrentThread();
BOOL OSDisableInterrupts();
BOOL OSRestoreInterrupts(BOOL enabled);
void OSCreateAlarm(OSAlarm* alarm);
void OSSetAlarm(OSAlarm* alarm, OSTime ticks, OSAlarmHandler handler);
}

#endif
