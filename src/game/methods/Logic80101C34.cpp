#include "game/Agc.h"
#include "game/DialogText.h"
#include "game/Message.h"
#include "game/TaskCallbacks.inl"
#include "game/states/States801048C4.h"
#ifdef AWL_HOST
#include "game/Memory.h"
#include "game/MessagePlayer.h"
#include "sdk/boot.h"
#endif

struct DialogTask;

#ifdef AWL_HOST
typedef MenuMarker ChoiceMarker;
typedef ChoiceMenu ChoiceDialog;
#else
struct ChoiceText {
    virtual ~ChoiceText();
    u32 capacity;
    u8* data;
};

struct WindowPoint;

struct ChoiceMarker {
    virtual void Draw();
    virtual void SetPosition(const WindowPoint& point);
    virtual void GetPosition(WindowPoint& point);
    virtual void SetDepth(f32 depth);
    virtual void SetScale(f32 scale);
    virtual void SetScale(f32 x, f32 y);
    virtual void SetFlag(u8 flag);
    virtual void Select(s32 index);
    virtual void GetOffset(WindowPoint& point);
    virtual u8 RootIndex();
    virtual u8 GroupIndex();

    s32 index;
    f32 depth;
    u8 flag;
    AgcGroup group;
    AgcAnimation animation;
};

struct WindowBase {
    virtual ~WindowBase() {}

    virtual void Draw(Agc* atlas);
    u8 fields[0x34];
};

struct WindowVariant : WindowBase {
    virtual ~WindowVariant() {}

    s32 style;
};

struct StandardPanel : WindowVariant {
    virtual ~StandardPanel() {}
};

struct AlternatePanel : WindowVariant {
    virtual ~AlternatePanel() {}
};

struct ChoiceDialog {
    virtual ~ChoiceDialog() {}

    u8 fields04[0xC];
    ChoiceText text;
    u8 fields1C[0x1C];
    ChoiceMarker marker;
    StandardPanel standard;
    AlternatePanel alternate;
};
#endif

struct DialogPanel : WindowBase {
    virtual ~DialogPanel();
};

struct StandardMessagePanel : WindowBase {
#ifdef AWL_HOST
    StandardMessagePanel() : WindowBase(-1, 0, 3, 0, 0, -280.0f, 0.0f, 560.0f, 96.0f, 0.5f) {}
#else
    StandardMessagePanel();
#endif

    virtual ~StandardMessagePanel() {}

    void Draw(Agc*) {}
};

struct AlternateMessagePanel : WindowBase {
#ifdef AWL_HOST
    AlternateMessagePanel() : WindowBase(-1, 0, 3, 0, 0, -280.0f, 0.0f, 560.0f, 96.0f, 0.5f) {}
#else
    AlternateMessagePanel();
#endif

    virtual ~AlternateMessagePanel() {}
};

#ifndef AWL_HOST
struct MessageFormatter {
    MessageFormatter();

    virtual ~MessageFormatter() {}

    u8 fields[0x64];
};
#endif

struct MessagePlayback : Message {
    MessagePlayback(DialogTask* window);
    virtual ~MessagePlayback();
    bool Unhandled(const u8* token);
    bool On00(const u8* token);
    bool On02(const u8* token);
    bool On30(const u8* token);
    bool On31(const u8* token);
    bool On34(const u8* token);
    bool On33(const u8* token);
    bool On32(const u8* token);
    bool On35(const u8* token);
    bool On36(const u8* token);
    bool On39(const u8* token);
    bool On41(const u8* token);
    bool On40(const u8* token);
    bool On50(const u8* token);
    bool On51(const u8* token);
    bool On52(const u8* token);
    bool On53(const u8* token);
    bool On54(const u8* token);
    bool OnWide(const u8* token);

    DialogTask* window;
    ChoiceText text;
    const u8* start;
    const u8* cursor;
    u32 visible;
    u32 pageLength;
    u32 nextTick;
    u32 interval;
    u8 flags[4];
    f32 x, y, width, height, scroll;
    ChoiceMarker marker;
    u32 fieldE8;
    void (*callback)(u32);
    ChoiceDialog menu;
#ifdef AWL_HOST
    MessageState state;
#else
    bool (MessagePlayback::*state)();
#endif
};

#ifdef AWL_HOST
MessagePlayback::MessagePlayback(DialogTask* owner)
    : window(owner), start(NULL), cursor(NULL), visible(0), pageLength(0), nextTick(0), interval(26),
      flags(), x(-280.0f), y(0.0f), width(560.0f), height(96.0f), scroll(0.0f), marker(14, 0.4f),
      fieldE8(0), callback(NULL), state(messagePlaybackHandlers[0]) {}
#endif

extern "C" {
extern DialogTask* gDialogTask;
extern const u32 defaultDialogueTextColor;
extern const u32 defaultDialogueShadowColor;
void RegisterScheduledTask(TaskManager*, TaskLinks*, u32);
}

struct DialogTask : TaskLinks, Singleton<DialogTask, &gDialogTask> {
    DialogTask();
    virtual ~DialogTask();
    s32 BeginUpdate(u32 events);
    s32 Draw(u32 events);

#ifdef AWL_HOST
    // The other dialogue methods view this tail as an aligned DialogContents.
    s32 status __attribute__((aligned(__alignof__(DialogContents))));
#else
    s32 status;
#endif
    u32 color, shadow;
    f32 y;
    s32 kind;
    WindowBase* panel;
    s32 speaker;
    MessageFormatter formatter;
    MessagePlayback playback;
    StandardMessagePanel standard;
    AlternateMessagePanel alternate;
    u8 speakerName[16];
};

DialogTask::DialogTask()
    : Singleton<DialogTask, &gDialogTask>(this), status(0), color(defaultDialogueTextColor),
      shadow(defaultDialogueShadowColor), y(0.0f), kind(0), panel(NULL), speaker(-1), playback(this) {
    RegisterScheduledTask(gTasks, this, 0xD112);
}

#ifdef AWL_HOST
extern "C" void AwlCreateDialogTask(const char* source, int line) {
    new (source, line) DialogTask;
}
#endif

inline Message::~Message() {}

MessagePlayback::~MessagePlayback() {}

inline TaskLinks::~TaskLinks() {}

DialogTask::~DialogTask() {}

DialogPanel::~DialogPanel() {}

inline void AgcAnimation::Draw() {
    CurrentGroup().Draw();
}

extern "C" {
void DrawMessagePlayback(MessagePlayback*, u32, u32);
void DrawAgcWindowIfVisible(WindowBase*);

void DrawActiveDialogueWindow(DialogTask* self) {
    DrawAgcWindowIfVisible(self->panel);
    {
        DialogText renderer(0, self->playback.x, self->y - 32.0f, 0.4f, 0.0f,
                            self->color, self->shadow);
        DrawOutlinedText(&renderer, self->speakerName, 0, 0, 0);
    }
    DrawMessagePlayback(&self->playback, self->color, self->shadow);
}
}

typedef States801048C4 Owner;

StateEntry<States801048C4, 2, s32 (States801048C4::*)(), s32 (States801048C4::*)()> states801048C4Table0[] = {
    {&Owner::fn_801023D4, {&Owner::fn_801023D8}},
    {&Owner::BeginDialogueWindowOpening, {&Owner::DrawInitialDialoguePanel}},
    {&Owner::UpdateDialogueWindowOpening, {&Owner::DrawOpeningDialoguePanel}},
    {&Owner::UpdateDialogueWindowPlayback, {&Owner::DrawActiveDialogueWindow}},
    {&Owner::UpdateDialogueWindowClosing, {&Owner::DrawClosingDialoguePanel}},
};

s32 (Commands801048C4::*states801048C4Table1[])() = {
    &Commands801048C4::UpdateMessageReveal,
    &Commands801048C4::UpdateMessageLineScroll,
    &Commands801048C4::WaitForMessageAdvance,
    &Commands801048C4::UpdateMessageChoice,
    &Commands801048C4::HoldPausedMessagePlayback,
    &Commands801048C4::CanCloseFinishedDialogue,
};
