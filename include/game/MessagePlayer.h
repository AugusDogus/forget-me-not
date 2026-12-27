#ifndef GAME_MESSAGE_PLAYER_H
#define GAME_MESSAGE_PLAYER_H

#include "game/Message.h"
#include "game/RoomActors.h"
#ifdef AWL_HOST
#include "game/ChoiceMenu.h"
#include "game/Task.h"
#endif

struct ActorDisplay;
struct Agc;
struct ConversationWindow;
#ifdef AWL_HOST
struct EventManager;
typedef EventManager EventController;
#else
struct EventController;
#endif
struct SoundManager;

#ifdef AWL_HOST
typedef MenuFrame WindowBase;
typedef MenuLine ChoiceText;
typedef MenuPoint WindowPoint;
typedef MenuMarker DialogMarker;
#else
struct WindowBase {
    virtual ~WindowBase();
    virtual void Draw(Agc* atlas);
    f32 x, y, width, height, depth;
    u32 color, root;
    enum State { Opening, Closing, Open, Closed };
    State state;
    u8 alignment;
    bool visible;
    u32 current, end, start, duration;
};

struct MenuPanel : WindowBase {
    s32 style;
};

struct ChoiceText {
    virtual ~ChoiceText();
    virtual u8* Allocate(u32 size);
    virtual void Release(u8* data);
    u32 capacity;
    u8* data;
};

struct WindowPoint {
    f32 x;
    f32 y;
};

struct DialogMarker {
    virtual void Draw();
    virtual void Move(const WindowPoint& point);

    s32 index;
    f32 depth;
    u8 flag;
    u8 fields0D[0x9C - 0xD]; // AGC group and animation follow the marker flags.
};
#endif

#ifdef AWL_HOST
struct ChoiceWindow : ChoiceMenu {
    enum Mode { Standard, Alternate };
#else
struct ChoiceWindow {
    enum Mode { Standard, Alternate };
    typedef void (ChoiceWindow::*Handler)();

    virtual ~ChoiceWindow();
    s32 result;
    WindowPoint position;
    ChoiceText text;
    MenuPanel* panel;
    u32 color, shadow;
    s32 selected, count;
    u8 cancel;
    Handler* state;
    DialogMarker cursor;
    MenuPanel standard, alternate;
#endif

    WindowPoint Size() const;

    void SetPosition(const WindowPoint& point) {
        position.x = point.x;
        position.y = point.y;
        MenuPanel* current = panel;
        current->x = point.x;
        current->y = point.y;
    }
};

struct MessagePlayer;
typedef void (*MessageCallback)(u32);
typedef bool (MessagePlayer::*MessageState)();

struct MessagePlayer : Message {
    enum State { Reveal, Scroll, WaitForAdvance, Choice, Paused, Finished };

    ConversationWindow* window;
    ChoiceText text;
    const u8* start;
    const u8* cursor;
    u32 visible;
    u32 pageLength;
    u32 nextTick;
    u32 interval; // Milliseconds between reveals.
    u8 holdOpen;
    bool deferred;
    u8 fast;
    u8 locked;
    f32 x;
    f32 y;
    f32 width;
    f32 height;
    f32 scroll;
    DialogMarker marker;
    u32 fieldE8;
    MessageCallback callback;
    ChoiceWindow menu;
    MessageState state;
};

struct MessageFormatter {
#ifdef AWL_HOST
    MessageFormatter() : strings(), numbers(), arguments(), field64(0) {}
    virtual ~MessageFormatter() {}
#else
    virtual ~MessageFormatter();
#endif
    const u8* strings[8];
    s32 numbers[8];
    u32 arguments[8];
    u32 field64;
};

struct DialogContents {
    enum Status { Idle, Opening, WaitingForOpen, Playing, Closing };
    Status status;
    u32 color, shadow;
    f32 y;
    s32 kind;
    WindowBase* panel;
    s32 speaker;
    MessageFormatter formatter;
    MessagePlayer playback;
    WindowBase standard, alternate;
    u8 speakerName[16];
};

// Playback stores the address of the task that owns the dialogue.
struct ConversationWindow {
#ifdef AWL_HOST
    u8 taskLinks[sizeof(TaskLinks)];
#else
    u8 taskLinks[0x48];
#endif
    DialogContents dialog;
};

extern "C" {
extern MessageState messagePlaybackHandlers[];
extern SoundManager* gSoundManager;
extern EventController* gEventManager;

s32 PlaySoundEffect(SoundManager*, u16, u32*);
u32 GetMessageTokenArgument(const Message*, const u8*, s32);
void AdvanceMessagePage(MessagePlayer*);
#ifdef AWL_HOST
bool TryOpenChoiceMenu(ChoiceMenu*, int mode, u32 count, const u8* choices, s32 selected,
                       u8 cancel, const u8** end, f32 x, f32 y);
void PositionChoiceMenuAboveAnchor(ChoiceMenu*, const WindowPoint&);
#else
bool TryOpenChoiceMenu(ChoiceWindow*, int mode, u32 count, const u8* choices, s32 selected,
                       u8 cancel, const u8** end, f32 x, f32 y);
void PositionChoiceMenuAboveAnchor(ChoiceWindow*, const WindowPoint&);
#endif

ActorDisplay* FindDialogueSpeakerActor(EventController*, s32);
bool CanAnimateResidentDialogue(RoomActors*, s32);
s32 GetResidentActionState(RoomActors*, s32);
s32 GetResidentExpression(RoomActors*, s32);
void PlayResidentVisualMotion(ActorDisplay*, s32, s32, s32, s32, s32);
void PlayActorStateMotion(ActorDisplay*, s32, s32, s32, s32);
void SetActorDisplaySpeaking(ActorDisplay*, u8);
}

static inline void UpdateDialogueSpeaker(ConversationWindow* window, bool speaking) {
    if (window->dialog.speaker != -1) {
        ActorDisplay* actor = FindDialogueSpeakerActor(gEventManager, window->dialog.speaker);
        if (RoomActors::Slot(window->dialog.speaker) != 0) {
            RoomActors* actors = roomActors;
            if (CanAnimateResidentDialogue(actors, window->dialog.speaker) && actor) {
                PlayResidentVisualMotion(actor, window->dialog.speaker, speaking ? 5 : 0,
                                         GetResidentExpression(actors, window->dialog.speaker), 0,
                                         GetResidentActionState(actors, window->dialog.speaker));
                SetActorDisplaySpeaking(actor, speaking);
            }
        } else if (actor) {
            PlayActorStateMotion(actor, window->dialog.speaker, speaking ? 5 : 0, 0, 0);
            SetActorDisplaySpeaking(actor, speaking);
        }
    }
}

static inline void SetMessageHandler(MessagePlayer* self, s32 state) {
    self->state = messagePlaybackHandlers[state];
}

static inline void EnterMessageState(MessagePlayer* self, s32 state) {
    if (state == MessagePlayer::Reveal) {
        UpdateDialogueSpeaker(self->window, true);
    } else {
        UpdateDialogueSpeaker(self->window, false);
    }
    SetMessageHandler(self, state);
}

#endif
