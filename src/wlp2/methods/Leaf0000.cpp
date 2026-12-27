#include "game/Field.h"
#ifdef AWL_HOST
#include "game/RoomObjects.h"
#include "wlp2/states/DigGroundStates.h"
#endif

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

#ifdef AWL_HOST
s32 SetUndugTileModel(DigGroundStates* self) {
    self->object->index = 2;
    return 0;
}

s32 SetDugTileModel(DigGroundStates* self) {
    self->object->index = 1;
    return 0;
}

s32 fn_3_275C() { return 0; }
s32 fn_3_2800() { return 0; }
#else
void SetUndugTileModel(void* self) { Field<u32>(Field<void*>(self, 0x7C), 0x64) = 2; }

void fn_3_275C() {}

void SetDugTileModel(void* self) { Field<u32>(Field<void*>(self, 0x7C), 0x64) = 1; }

void fn_3_2800() {}
#endif

#ifdef AWL_HOST
GplResource* GetRoomObjectGplResource(const RoomObject* self) { return self->resource; }
#else
u32 GetRoomObjectGplResource(const void* self) { return Field<u32>(self, 0x8C); }
#endif

s32 TickRoomObjectManager() { return 0; }

s32 EndRoomObjectManagerUpdate() { return 0; }

void GetHybridPlantInteractionIds(void*, void* out) {
    Field<u32>(out, 0) = 0x11;
    Field<u32>(out, 4) = -1;
}

} // extern "C"
