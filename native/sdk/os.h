#pragma once

#include "dolphin/os.h"
#include "dolphin/thread.h"

#include <filesystem>

namespace awl::os {

inline constexpr char soundModeFilename[] = "GYWEE9.sound";
void loadSoundMode(const std::filesystem::path& directory);

// 162 MHz bus, divided by four. NTSC runs at 60000/1001 fields per second.
inline constexpr OSTime ticksPerRetrace = 675675;

// Read the virtual clock without yielding to another game task.
OSTime now();
void poll();
void waitForRetrace();

} // namespace awl::os

extern "C" {
void AWLHostPoll();
OSTime OSGetTime();
BOOL OSEnableInterrupts();
BOOL OSGetResetButtonState();
s32 OSGetSoundMode();
void OSSetSoundMode(s32 mode);
void OSCancelThread(OSThread* thread);
BOOL OSIsThreadTerminated(OSThread* thread);
void OSInitMessageQueue(void* queue, void* messages, s32 count);
BOOL OSSendMessage(void* queue, void* message, s32 flags);
BOOL OSReceiveMessage(void* queue, void** message, s32 flags);
void OSInitStopwatch(void* watch, const char* name);
void OSStartStopwatch(void* watch);
void OSStopStopwatch(void* watch);
OSTime OSCheckStopwatch(void* watch);
void OSResetStopwatch(void* watch);
}
