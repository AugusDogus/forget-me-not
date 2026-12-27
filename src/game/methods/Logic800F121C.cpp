#include "dolphin/types.h"

struct DialogWindow {
    u8 field00[0x48];
    s32 state;
};

extern "C" {
extern DialogWindow* gDialogTask;
void CloseDialogueWindow(DialogWindow*);
}

struct DialogRequest {
    s32 id;
    s32 message;
    s32 value;
    bool pending;
};

struct DialogState {
    s32 previous;
    s32 current;
    s32 mode;
};

struct MenuDialog {
    MenuDialog();
    virtual ~MenuDialog();
    virtual void Request(s32 id, s32 message, s32 value);
    virtual void Cancel();
    virtual void Start();
    virtual bool Tick(u32 held, u32 pressed);
    virtual void Show(s32, s32, s32, s32);
    virtual void Open(DialogRequest*) = 0;
    virtual void Close(s32*) = 0;

    DialogState state;
    DialogRequest request;
};

MenuDialog::MenuDialog() : state((DialogState){-1, -1, 0}) {
    request.id = request.message = request.value = 0;
    request.pending = false;
}

MenuDialog::~MenuDialog() {}

void MenuDialog::Start() {
    if (request.pending) {
        s32 id = request.id;
        if (id != -1 && state.current == -1) {
            DialogRequest pending;
            pending = request;
            Open(&pending);
            state.previous = -1;
            state.current = request.id;
        }
        request.pending = false;
    }
}

bool MenuDialog::Tick(u32, u32 pressed) {
    if (gDialogTask->state != 0) {
        if (state.mode == 0 && (pressed & 0x200))
            CloseDialogueWindow(gDialogTask);
        return true;
    }
    if (state.current != -1) {
        s32 id = state.current;
        state.current = -1;
        s32 previous = id;
        Close(&previous);
        return true;
    }
    return false;
}
