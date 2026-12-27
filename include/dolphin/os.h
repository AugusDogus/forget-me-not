#ifndef DOLPHIN_OS_H
#define DOLPHIN_OS_H

#ifdef __cplusplus
extern "C" {
#endif

unsigned long OSGetTick(void);
void OSReport(const char* format, ...);
void* OSGetStackPointer(void);
void* OSGetArenaHi(void);
void* OSGetArenaLo(void);
void OSSetArenaHi(void* address);
void OSSetArenaLo(void* address);

#ifdef __cplusplus
}
#endif

#endif
