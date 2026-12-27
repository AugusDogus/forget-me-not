#include "wlp1/ToolShelf.h"
#include "game/Field.h"
#include "game/SeedMaker.h"
#ifdef AWL_HOST
#include "game/MessagePlayer.h"
#include "game/RuntimeState.h"
#endif

struct MenuPad {
    u32 held, previous, pressed, repeat;
};

extern "C" {
#ifdef AWL_HOST
s32 SetMenuItemSelection(void*, s32, s32);
extern ConversationWindow* gDialogTask;
s32 GetEventMessageAnswer(const ConversationWindow*);
#else
void SetMenuItemSelection(void*, s32, s32);
extern void* gRuntimeState;
extern void* gDialogTask;
#endif
extern MenuPad padCopyStatus;

void HandleSeedShelfChoice(SeedShelf* self, const s32& request) {
    switch (request) {
    case 3:
#ifdef AWL_HOST
        switch (GetEventMessageAnswer(gDialogTask)) {
#else
        switch (Field<s32>(gDialogTask, 0x1C0)) {
#endif
        case 1:
            break;
        case 0:
#ifdef AWL_HOST
            gRuntimeState->field28 = self->selected->id;
#else
            Field<s32>(gRuntimeState, 0x28) = self->selected->id;
#endif
            self->result.current = 8;
            self->result.next = 9;
            self->state = 4;
            break;
        }
        break;
    case 2:
#ifdef AWL_HOST
        switch (GetEventMessageAnswer(gDialogTask)) {
#else
        switch (Field<s32>(gDialogTask, 0x1C0)) {
#endif
        case 1:
            break;
        case 0:
            s32 item, quantity;
            u8 slot = self->selected->id;
            ReadSeedMakerOutput(self->storage, &item, &quantity, slot);
            SetMenuItemSelection(gRuntimeState, item, quantity);
#ifdef AWL_HOST
            gRuntimeState->field2C = slot;
#else
            Field<s32>(gRuntimeState, 0x2C) = slot;
#endif
            self->result.current = 8;
            self->result.next = 10;
            self->state = 4;
            break;
        }
        break;
    }
#ifdef AWL_HOST
    gDialogTask->dialog.kind = 0;
#else
    Field<s32>(gDialogTask, 0x58) = 0;
#endif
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
