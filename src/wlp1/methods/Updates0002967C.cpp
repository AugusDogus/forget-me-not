#include "wlp1/ToolShelf.h"
#include "game/Field.h"
#include "game/SeedMaker.h"

struct MenuPad {
    u32 held, previous, pressed, repeat;
};

extern "C" {
void SetMenuItemSelection(void*, s32, s32);
extern MenuPad padCopyStatus;
extern void* gRuntimeState;
extern void* gDialogTask;

void HandleSeedShelfChoice(SeedShelf* self, const s32& request) {
    switch (request) {
    case 3:
        switch (Field<s32>(gDialogTask, 0x1C0)) {
        case 1:
            break;
        case 0:
            Field<s32>(gRuntimeState, 0x28) = self->selected->id;
            self->result.current = 8;
            self->result.next = 9;
            self->state = 4;
            break;
        }
        break;
    case 2:
        switch (Field<s32>(gDialogTask, 0x1C0)) {
        case 1:
            break;
        case 0:
            s32 item, quantity;
            u8 slot = self->selected->id;
            ReadSeedMakerOutput(self->storage, &item, &quantity, slot);
            SetMenuItemSelection(gRuntimeState, item, quantity);
            Field<s32>(gRuntimeState, 0x2C) = slot;
            self->result.current = 8;
            self->result.next = 10;
            self->state = 4;
            break;
        }
        break;
    }
    Field<s32>(gDialogTask, 0x58) = 0;
}

s32 UpdateToolShelfInput(ToolShelf* self) {
    u32 repeat = padCopyStatus.repeat;
    u32 pressed = padCopyStatus.pressed;
    UpdateToolShelfScroll(self);
    SelectToolShelfEntry(self, self->current->id);
    self->Dispatch();
    if (!self->HandleInput(repeat, pressed)) {
        HandleToolShelfNavigation(self, repeat, pressed);
    }
    return 0;
}
}
