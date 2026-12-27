#include "sdk/gba.h"

// GBAXfer's type check returns 1 when no GBA is connected. Its completion
// handlers leave the caller's data and status untouched on this path.
namespace {
constexpr s32 disconnected = 1;
}

extern "C" {
void GBAInit() {}
s32 GBAGetStatus(s32, u8*) { return disconnected; }
s32 GBAReset(s32, u8*) { return disconnected; }
s32 GBARead(s32, u8*, u8*) { return disconnected; }
s32 GBAWrite(s32, u8*, u8*) { return disconnected; }
}
