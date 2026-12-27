#include "game/Field.h"

extern "C" {

s32 LeaveRoomScene() { return 0; }

void BeginRoomStateFrame() {}

s32 LeaveRoomState() { return 0; }

void EndRoomStateFrame() {}

void GetDefaultRoomInteractionIds(void*, void* out) {
    Field<u32>(out, 0) = -1;
    Field<u32>(out, 4) = -1;
}

s32 IgnoreRoomObjectInteraction() { return 0; }

s32 EndRoomTaskUpdate() { return 0; }

s32 TickRoomTask() { return 0; }

s32 DrawRoomTask() { return 0; }

s32 LateUpdateRoomTask() { return 0; }

void SetUndugTileModel(void* self) { Field<u32>(Field<void*>(self, 0x7C), 0x64) = 2; }

void fn_3_275C() {}

void SetDugTileModel(void* self) { Field<u32>(Field<void*>(self, 0x7C), 0x64) = 1; }

void fn_3_2800() {}

u32 GetRoomObjectGplResource(const void* self) { return Field<u32>(self, 0x8C); }

s32 TickRoomObjectManager() { return 0; }

s32 EndRoomObjectManagerUpdate() { return 0; }

void GetHybridPlantInteractionIds(void*, void* out) {
    Field<u32>(out, 0) = 0x11;
    Field<u32>(out, 4) = -1;
}

} // extern "C"
