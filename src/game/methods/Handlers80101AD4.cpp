#include "game/MessagePlayer.h"
#include "game/Task.h"

struct WaterShader {
    virtual ~WaterShader();
    virtual void Begin();
    virtual void End();
};

struct WaterLayer {
    virtual ~WaterLayer();
    virtual void Update();
    virtual void Begin();
    virtual void End();
    virtual void Apply();
    virtual void Reset();
    WaterShader* shader;
};

struct DialogTask : TaskLinks {
    DialogContents dialog;
};

struct MenuTextBlock;
struct PagedMenu;

struct MenuLines {
    virtual ~MenuLines();
    u32 offset, count, blocks;
    MenuTextBlock* first;
};

struct MenuState {
    enum { Idle = 0 };

    virtual ~MenuState();
    virtual bool Open(s32, const u32*, s32, u8, s32, f32, f32);
    virtual void Update();
    virtual void Draw();
    virtual bool IsIdle() const;

    PagedMenu* menu;
};

struct PagedMenu {
    virtual ~PagedMenu();
    u32 selected;
    u8 cancel;
    MenuLines lines;
    MenuPanel panel;
    // Only the base of the current in-place state is needed for dispatch.
    MenuState state;
};

extern "C" {
bool UpdateMessagePlayback(MessagePlayer*);
PagedMenu* SetPagedItemMenuBounds(PagedMenu*, f32, f32);
void ChangePagedItemMenuState(PagedMenu*, s32);
void ClearItemMenuLines(MenuLines*);
void RegisterDrawTask(DrawQueue&, DrawTask*, u32);
void BeginClosingAgcWindow(WindowBase*);
const u8* GetNextMessageToken(const Message*, const u8*);
extern TaskManager* gTasksAlias;

void EndShaderEffect(WaterLayer* self) {
    self->shader->End();
    self->Reset();
}

void BeginShaderEffect(WaterLayer* self) {
    self->shader->Begin();
    self->Apply();
}

bool IsPagedItemMenuIdle(PagedMenu* self) {
    return self->state.IsIdle();
}

bool TryOpenPagedItemMenu(PagedMenu* self, s32 count, const u32* items, s32 selected, u8 cancel,
                          s32 style, f32 x, f32 y) {
    return self->state.Open(count, items, selected, cancel, style, x, y);
}

void ResetPagedItemMenu(PagedMenu* self) {
    self->selected = 0;
    self->cancel = 1;
    ClearItemMenuLines(&self->lines);
    SetPagedItemMenuBounds(self, -300.0f, -200.0f);
    ChangePagedItemMenuState(self, MenuState::Idle);
}

void UpdatePagedItemMenu(PagedMenu* self) {
    self->state.Update();
}

void DrawPagedItemMenu(PagedMenu* self) {
    self->state.Draw();
}

void UpdateDialogueWindowPlayback(DialogTask* self) {
    RegisterDrawTask(*gTasksAlias, self, 0xCFFF);
    if (UpdateMessagePlayback(&self->dialog.playback)) {
        self->dialog.status = DialogContents::Closing;
        BeginClosingAgcWindow(self->dialog.panel);
    }
}

bool RevealMessageSpace(MessagePlayer* self, const u8* token) {
    return self->OnWide(token);
}

bool HandleMessagePageBreak(MessagePlayer* self, const u8* token) {
    if (!self->Unhandled(token)) {
        self->cursor = GetNextMessageToken(self, token);
        AdvanceMessagePage(self);
    }
    return true;
}

bool PlayMessageSoundEffect(MessagePlayer* self, const u8* token) {
    if (!self->Unhandled(token)) {
        SoundManager* sound = gSoundManager;
        PlaySoundEffect(sound, GetMessageTokenArgument(self, token, 0), NULL);
        return false;
    }
    return true;
}

bool CheckMessageToken51Pause(MessagePlayer* self, const u8* token) {
    return self->Unhandled(token);
}

bool FinishChoiceLayout(Message* self, const u8* token) {
    self->On01(token);
    return true;
}

bool MeasureChoiceToken02(Message* self, const u8* token) {
    return self->OnWide(token);
}
}
