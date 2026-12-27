#include "game/Field.h"
#include "game/Virtual.h"

#ifdef AWL_HOST
#include "wlp2/RoomTelevision.h"

struct MenuPad {
    u32 held, previous, pressed, repeat;
};
#else
struct RoomMenu : VirtualSlots<0, 0x14> {
    virtual void Update() = 0;
    virtual void HandleInput(u32, u32) = 0;
};
#endif

extern "C" {
#ifdef AWL_HOST
void HandleTelevisionChannelInput(RoomTelevision*, u32, u32);
extern MenuPad padCopyStatus;

s32 UpdateRoomTelevisionMenu(RoomTelevision* self) {
    u32 repeat = padCopyStatus.repeat;
    u32 buttons = padCopyStatus.pressed;
    self->Dispatch();
    self->HandleInput(repeat, buttons);
#else
void HandleTelevisionChannelInput(void*, u32, u32);
extern u8 padCopyStatus[];

s32 UpdateRoomTelevisionMenu(void* self) {
    u32 repeat = Field<u32>(padCopyStatus, 0xC);
    u32 buttons = Field<u32>(padCopyStatus, 8);
    Field<RoomMenu*>(self, 0x4C)->Update();
    Field<RoomMenu*>(self, 0x4C)->HandleInput(repeat, buttons);
#endif

    HandleTelevisionChannelInput(self, repeat, buttons);
    return 0;
}
}
