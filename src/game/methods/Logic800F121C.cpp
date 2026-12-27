#include "dolphin/types.h"

#ifdef AWL_HOST
#include "game/MessagePlayer.h"
typedef ConversationWindow DialogWindow;
#else
struct DialogWindow {
    u8 field00[0x48];
    s32 state;
};
#endif

extern "C" {
extern DialogWindow* gDialogTask;
void CloseDialogueWindow(DialogWindow*);
}

#ifdef AWL_HOST
#include "game/ConsoleMenu.h"

MenuDialog::MenuDialog() : previous(-1), current(-1), mode(0), request() {}
#else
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
#endif

MenuDialog::~MenuDialog() {}

#ifdef AWL_HOST
void MenuDialog::Start() {
    if (!request.pending) return;
    if (request.type != -1 && current == -1) {
        const MenuRequest pending = request;
        OnStart(pending);
        previous = -1;
        current = request.type;
    }
    request.pending = false;
}
#else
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
#endif

bool MenuDialog::Tick(u32, u32 pressed) {
#ifdef AWL_HOST
    MenuDialog& state = *this;
    if (gDialogTask->dialog.status != DialogContents::Idle) {
#else
    if (gDialogTask->state != 0) {
#endif
        if (state.mode == 0 && (pressed & 0x200))
            CloseDialogueWindow(gDialogTask);
        return true;
    }
    if (state.current != -1) {
        s32 id = state.current;
        state.current = -1;
        s32 previous = id;
#ifdef AWL_HOST
        OnFinish(previous);
#else
        Close(&previous);
#endif
        return true;
    }
    return false;
}

#ifdef AWL_HOST
extern "C" {
void QueueMenuDialog(MenuDialog*, s32, s32, s32);
void CancelMenuDialog(MenuDialog*);
void ShowMenuDialog(MenuDialog*, s32, u8, s32, s32);
}

void MenuDialog::Queue(s32 type, s32 message, s32 value) { QueueMenuDialog(this, type, message, value); }
void MenuDialog::Close() { CancelMenuDialog(this); }
void MenuDialog::Dispatch() { MenuDialog::Start(); }
bool MenuDialog::HandleInput(u32 repeat, u32 pressed) { return MenuDialog::Tick(repeat, pressed); }
void MenuDialog::Open(s32 id, s32 flags, s32 mode, s32 y) { ShowMenuDialog(this, id, flags, mode, y); }
#endif
