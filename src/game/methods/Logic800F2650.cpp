#include "game/Field.h"
#include "game/Virtual.h"
#ifdef AWL_HOST
#include "game/MapMenu.h"
#endif

extern "C" {
s32 GetMenuActorPreviewIndex(s32);
void SetMenuIconItem(void*, s32);
void SetMenuIconActor(void*, s32);
void SetMenuIconRotation(void*, f32, f32, f32);

void RefreshRucksackEquippedPreview(u8* self) {
    s32 type = Field<s32>(Field<u8*>(self, 0x5480), 0x144);
    SetMenuIconItem(self + 0x41D4, type);
    if (type == 0) {
        s32 id = Field<s32>(Field<u8*>(self, 0x5480), 0x148);
        if (id != 0) {
            SetMenuIconActor(self + 0x41D4, GetMenuActorPreviewIndex(id));
            SetMenuIconRotation(self + 0x41D4, 0.0f, 0.0f, 0.0f);
        }
    } else {
        SetMenuIconRotation(self + 0x41D4, -0.5235988f, 0.2617994f, 0.0f);
    }
}

void HandleMapMenuControls(void*, u32, u32);
extern u32 padCopyStatus[];

#ifdef AWL_HOST
s32 DispatchMapMenuInput(MapMenu* self) {
    u32 repeat = padCopyStatus[3];
    u32 pressed = padCopyStatus[2];
    self->Dispatch();
    if (!self->HandleInput(repeat, pressed)) {
#else
s32 DispatchMapMenuInput(void* self) {
    typedef Method0<0, 0x14, void> ReadInput;
    typedef Method2<0, 0x18, u8, u32, u32> HandleInput;

    u32 repeat = padCopyStatus[3];
    u32 pressed = padCopyStatus[2];
    Field<ReadInput*>(self, 0x4C)->Invoke();
    if (!Field<HandleInput*>(self, 0x4C)->Invoke(repeat, pressed)) {
#endif
        HandleMapMenuControls(self, repeat, pressed);
    }
    return 0;
}
}
