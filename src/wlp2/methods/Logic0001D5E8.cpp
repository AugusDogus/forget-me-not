#include "game/Field.h"
#include "game/Virtual.h"

struct RoomMenu : VirtualSlots<0, 0x14> {
    virtual void Update() = 0;
    virtual void HandleInput(u32, u32) = 0;
};

extern "C" {
void HandleTelevisionChannelInput(void*, u32, u32);
extern u8 padCopyStatus[];

s32 UpdateRoomTelevisionMenu(void* self) {
    u32 repeat = Field<u32>(padCopyStatus, 0xC);
    u32 buttons = Field<u32>(padCopyStatus, 8);
    Field<RoomMenu*>(self, 0x4C)->Update();
    Field<RoomMenu*>(self, 0x4C)->HandleInput(repeat, buttons);
    HandleTelevisionChannelInput(self, repeat, buttons);
    return 0;
}
}
