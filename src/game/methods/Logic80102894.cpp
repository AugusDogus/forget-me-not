#include "game/MessagePlayer.h"

extern "C" {
extern const u32 lbl_80251ADC[];
extern u32 padCopyStatus[];

bool FinishMessagePlayback(MessagePlayer* self, const u8*) {
    self->cursor = NULL;
    UpdateDialogueSpeaker(self->window, false);
    SetMessageHandler(self, MessagePlayer::Finished);
    return true;
}

bool BeginMessageAdvanceWait(MessagePlayer* self, const u8* token) {
    self->cursor = self->Next(token);
    UpdateDialogueSpeaker(self->window, false);
    SetMessageHandler(self, MessagePlayer::WaitForAdvance);
    return true;
}

bool PauseMessagePlayback(MessagePlayer* self, const u8* token) {
    self->cursor = self->Next(token);
    UpdateDialogueSpeaker(self->window, false);
    SetMessageHandler(self, MessagePlayer::Paused);
    return true;
}

bool StartMessageSpeakerAnimation(MessagePlayer* self, const u8* token) {
    if (!self->Unhandled(token)) {
        UpdateDialogueSpeaker(self->window, true);
        return false;
    }
    return true;
}

bool StopMessageSpeakerAnimation(MessagePlayer* self, const u8* token) {
    if (!self->Unhandled(token)) {
        UpdateDialogueSpeaker(self->window, false);
        return false;
    }
    return true;
}

void SetMessagePlaybackState(MessagePlayer* self, s32 state) {
    EnterMessageState(self, state);
}

bool WaitForMessageAdvance(MessagePlayer* self) {
    u32 mask = lbl_80251ADC[self->window->dialog.kind];
    if (mask & padCopyStatus[2]) {
        PlaySoundEffect(gSoundManager, 3, NULL);
        UpdateDialogueSpeaker(self->window, true);
        SetMessageHandler(self, MessagePlayer::Reveal);
    }
    return false;
}
}

extern "C" {
void ResetMessageRevealTimer(MessagePlayer*);
void ResetMessagePlayback(MessagePlayer*);
void ClearTextBuffer(ChoiceText*);
ChoiceText* AssignTextBufferMessage(ChoiceText*, const u8*);
const u8* GetTextBufferData(const ChoiceText*);
}

inline Message::~Message() {}

struct LineVisitor : Message {
    LineVisitor() : length(0), next(NULL), width(21) {}

    virtual ~LineVisitor() {}
    bool On00(const u8* token);
    bool On01(const u8* token);
    bool On02(const u8* token);
    bool OnWide(const u8* token);

    u32 length;
    const u8* next;
    u32 width;

    void Scan(const u8* token) {
        while (token) {
            token = Step(token);
        }
    }
};

struct PageVisitor : Message {
    PageVisitor() : next(NULL), found(false) {}

    virtual ~PageVisitor() {}
    bool Unhandled(const u8* token);
    bool On01(const u8* token);

    const u8* next;
    bool found;
};

static inline u32 MeasurePage(const u8* text) {
    u32 length = 0;
    for (u32 i = 0; i < 3; ++i) {
        LineVisitor line;
        line.Scan(text);
        length += line.length;
        text = line.next;
    }
    return length;
}

extern "C" void StartMessagePlayback(MessagePlayer* self, const u8* message, MessageCallback callback,
                                     u8 holdOpen, f32 position) {
    ResetMessagePlayback(self);
    ClearTextBuffer(&self->text);
    AssignTextBufferMessage(&self->text, message);
    self->y = position;
    self->holdOpen = holdOpen;
    self->callback = callback;
    self->start = GetTextBufferData(&self->text);
    self->cursor = self->start;
    self->pageLength = MeasurePage(self->start);
    SetMessagePlaybackState(self, MessagePlayer::Reveal);
}

extern "C" bool UpdateMessageLineScroll(MessagePlayer* self) {
    if (self->scroll < 32.0f) {
        self->scroll += 2.1f;
    } else {
        {
            const u8* start = self->start;
            LineVisitor line;
            while (start) {
                start = line.Step(start);
            }
            self->start = line.next;
            self->visible -= line.length;
            self->pageLength = MeasurePage(self->start);
        }
        ResetMessageRevealTimer(self);
        self->scroll = 0.0f;
        EnterMessageState(self, MessagePlayer::Reveal);
    }
    return false;
}

static inline const u8* FindPage(const u8*& token) {
    PageVisitor page;
    while (token) {
        token = page.Step(token);
    }
    return page.next;
}

extern "C" {
void AdvanceMessagePage(MessagePlayer* self) {
    const u8* cursor = self->cursor;
    if (cursor) {
        self->start = FindPage(cursor);
        self->visible = 0;
        self->pageLength = MeasurePage(self->start);
        ResetMessageRevealTimer(self);
    }
    EnterMessageState(self, MessagePlayer::Reveal);
}
}

inline WindowPoint ChoiceWindow::Size() const {
    WindowPoint size = {};
    size.x = panel->width;
    size.y = panel->height;
    return size;
}

static inline void PositionAbove(MessagePlayer* self, const WindowPoint* dims) {
    WindowPoint point = {};
    point.x = self->x + self->width - dims->x;
    point.y = self->y - (16.0f + dims->y);
    self->menu.SetPosition(point);
}

static inline void PositionBelow(MessagePlayer* self, const WindowPoint* dims) {
    WindowPoint point = {};
    point.x = self->x + self->width - dims->x;
    point.y = self->y + (16.0f + self->height);
    self->menu.SetPosition(point);
}

static inline ChoiceWindow::Mode WindowMode(const ConversationWindow* window) {
    return window->dialog.panel != &window->dialog.standard ? ChoiceWindow::Alternate
                                                            : ChoiceWindow::Standard;
}

static inline WindowPoint ChoiceSize(const MessagePlayer* self) {
    return self->menu.Size();
}

static inline void PositionChoices(MessagePlayer* self, int mode) {
    if (mode == ChoiceWindow::Standard) {
        WindowPoint point = {};
        point.y = self->y - 72.0f;
        PositionChoiceMenuAboveAnchor(&self->menu, point);
    } else {
        WindowPoint size = ChoiceSize(self);
        if (self->y < 0.0f) {
            PositionBelow(self, &size);
        } else {
            PositionAbove(self, &size);
        }
    }
}

extern "C" bool OpenInlineMessageChoices(MessagePlayer* self, const u8* token) {
    if (!self->Unhandled(token)) {
        int mode = WindowMode(self->window) == ChoiceWindow::Alternate ? 1 : 0;
        const u8* choices = token + self->Length(token);
        u32 count = self->Argument(token, 0);
        TryOpenChoiceMenu(&self->menu, mode, count, choices, self->Argument(token, 1), 0, &self->cursor,
                    0.0f, 0.0f);
        PositionChoices(self, mode);
        EnterMessageState(self, MessagePlayer::Choice);
    }
    return true;
}

bool PageVisitor::Unhandled(const u8* token) {
    next = token;
    return true;
}

bool PageVisitor::On01(const u8* token) {
    if (found) {
        next = token;
        return true;
    }
    found = true;
    return false;
}

bool LineVisitor::On00(const u8* token) {
    next = token;
    return true;
}

bool LineVisitor::On01(const u8* token) {
    next = Next(token);
    return true;
}

bool LineVisitor::On02(const u8* token) {
    return OnWide(token);
}

bool LineVisitor::OnWide(const u8*) {
    if (length < width) {
        ++length;
        return false;
    }
    return true;
}
