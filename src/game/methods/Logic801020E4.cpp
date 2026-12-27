#include "game/Field.h"
#include "game/Frame.h"
#include "game/Message.h"

struct SpeakerEntry {
    s8 key;
    s8 value;
};

#ifdef AWL_HOST
#include "game/DialoguePrompt.h"
#include "game/MessagePlayer.h"
typedef ConversationWindow DialogueWindow;
#else
typedef void (*MessageCallback)(u32);
typedef u8 DialogueWindow;
#endif

extern "C" {
void CopyMessageTokens(u8*, const u8*, s32);
const u8* GetDialogueSpeakerName(s32);
void FormatAndStartDialogueMessage(DialogueWindow*, u32, u32, s32, MessageCallback, u8);
extern const SpeakerEntry lbl_80251A38[44];
extern const SpeakerEntry lbl_80251A90[37];
extern const u32 defaultDialogueTextColor;
extern const u32 defaultDialogueShadowColor;
extern const u32 lbl_8034BBBC;
extern const u32 lbl_8034BBC0;
}

static inline s32 SpeakerForBank(s32 bank) {
    for (s32 i = 0; i < 44; ++i) {
        if (bank == lbl_80251A38[i].key) {
            return lbl_80251A38[i].value;
        }
    }
    return 0;
}

static inline s32 ActorForSpeaker(s32 speaker) {
    for (s32 i = 0; i < 37; ++i) {
        if (speaker == lbl_80251A90[i].key) {
            return lbl_80251A90[i].value;
        }
    }
    return -1;
}

#ifdef AWL_HOST
extern "C" {
void BeginClosingAgcWindow(MenuFrame*);
void UpdateChoiceMenu(ChoiceMenu*);
void ResetMessageRevealTimer(MessagePlayer*);
void ResetChoiceMenu(ChoiceMenu*);
extern u32 padCopyStatus[];

bool TryOpenDialogueWindow(void* window, s32 mode, s32 group, u32 index, s32 speaker,
                           s32 y, u8 flags, MessageCallback callback) {
    ConversationWindow* self = static_cast<ConversationWindow*>(window);
    DialogContents& dialog = self->dialog;
    if (dialog.status != DialogContents::Idle) {
        return false;
    }
    dialog.status = DialogContents::Opening;
    dialog.speakerName[0] = 0;
    dialog.speaker = -1;
    if (mode == 0) {
        dialog.panel = &dialog.standard;
        if (speaker == -1) {
            speaker = SpeakerForBank(group);
        }
        if (speaker != 0) {
            dialog.speaker = ActorForSpeaker(speaker);
            CopyMessageTokens(dialog.speakerName, GetDialogueSpeakerName(dialog.speaker), 0);
        }
        dialog.color = defaultDialogueTextColor;
        dialog.shadow = defaultDialogueShadowColor;
    } else {
        dialog.panel = &dialog.alternate;
        speaker = -1;
        dialog.color = lbl_8034BBBC;
        dialog.shadow = lbl_8034BBC0;
    }
    dialog.y = y;
    dialog.panel->x = -280.0f;
    dialog.panel->y = dialog.y;
    FormatAndStartDialogueMessage(self, group, index, speaker, callback, flags);
    return true;
}

void CloseDialogueWindow(ConversationWindow* self) {
    DialogContents& dialog = self->dialog;
    if (dialog.status != DialogContents::Idle && dialog.status != DialogContents::Closing) {
        dialog.status = DialogContents::Closing;
        BeginClosingAgcWindow(dialog.panel);
    }
}

bool UpdateMessageReveal(MessagePlayer* self) {
    if (!self->locked) {
        self->fast = (padCopyStatus[3] >> 8) & 1;
    }
    u32 now = GetFrameTime();
    if (self->nextTick < now) {
        self->nextTick = now + self->interval;
        self->deferred = false;
        const u8* cursor = self->cursor;
        while (cursor) {
            cursor = self->Step(cursor);
        }
    }
    return false;
}

bool UpdateMessageChoice(MessagePlayer* self) {
    UpdateChoiceMenu(&self->menu);
    if (self->menu.IsIdle()) {
        AdvanceMessagePage(self);
    }
    return false;
}

void ResetMessagePlayback(MessagePlayer* self) {
    self->start = self->cursor = NULL;
    self->visible = self->pageLength = 0;
    self->deferred = false;
    self->interval = 26;
    DialogContents& dialog = self->window->dialog;
    self->fast = self->locked = dialog.panel != &dialog.standard;
    self->scroll = 0.0f;
    self->callback = NULL;
    ResetMessageRevealTimer(self);
    ResetChoiceMenu(&self->menu);
}
}
#else
extern "C" bool TryOpenDialogueWindow(u8* self, s32 mode, s32 group, u32 index, s32 speaker, s32 y, u8 flags,
                            MessageCallback callback) {
    if (Field<s32>(self, 0x48) == 0) {
        Field<s32>(self, 0x48) = 1;
        self[0x384] = 0;
        Field<s32>(self, 0x60) = -1;
        if (mode == 0) {
            Field<u8*>(self, 0x5C) = self + 0x314;
            if (speaker == -1) {
                speaker = SpeakerForBank(group);
            }
            if (speaker != 0) {
                Field<s32>(self, 0x60) = ActorForSpeaker(speaker);
                CopyMessageTokens(self + 0x384, GetDialogueSpeakerName(Field<s32>(self, 0x60)), 0);
            }
            Field<u32>(self, 0x4C) = defaultDialogueTextColor;
            Field<u32>(self, 0x50) = defaultDialogueShadowColor;
        } else {
            Field<u8*>(self, 0x5C) = self + 0x34C;
            speaker = -1;
            Field<u32>(self, 0x4C) = lbl_8034BBBC;
            Field<u32>(self, 0x50) = lbl_8034BBC0;
        }
        Field<f32>(self, 0x54) = y;
        f32 position = Field<f32>(self, 0x54);
        u8* window = Field<u8*>(self, 0x5C);
        Field<f32>(window, 4) = -280.0f;
        Field<f32>(window, 8) = position;
        FormatAndStartDialogueMessage(self, group, index, speaker, callback, flags);
        return true;
    }
    return false;
}

struct MessagePlayer;
typedef bool (MessagePlayer::*MessageState)();

extern "C" {
void ConstructMenuIcon(void*, s32, f32);
void ConstructTextBuffer(void*);
void ConstructChoiceMenu(void*);
void ConstructMessageReader(void*);
extern MessageState messagePlaybackHandlers[];
extern u32 lbl_802BD110[];

u8* ConstructMessagePlayback(u8* self, void* window) {
    ConstructMessageReader(self);
    Field<void*>(self, 0) = lbl_802BD110;
    Field<void*>(self, 0xC) = window;
    ConstructTextBuffer(self + 0x10);
    Field<const u8*>(self, 0x1C) = NULL;
    Field<const u8*>(self, 0x20) = NULL;
    Field<u32>(self, 0x24) = 0;
    Field<u32>(self, 0x28) = 0;
    Field<u32>(self, 0x2C) = 0;
    Field<u32>(self, 0x30) = 26;
    Field<u8>(self, 0x34) = 0;
    Field<u8>(self, 0x35) = 0;
    Field<u8>(self, 0x36) = 0;
    Field<u8>(self, 0x37) = 0;
    Field<f32>(self, 0x38) = -280.0f;
    Field<f32>(self, 0x3C) = 0.0f;
    Field<f32>(self, 0x40) = 560.0f;
    Field<f32>(self, 0x44) = 96.0f;
    Field<f32>(self, 0x48) = 0.0f;
    ConstructMenuIcon(self + 0x4C, 14, 0.4f);
    Field<u32>(self, 0xE8) = 0;
    Field<void*>(self, 0xEC) = NULL;
    ConstructChoiceMenu(self + 0xF0);
    Field<MessageState>(self, 0x23C) = messagePlaybackHandlers[0];
    return self;
}

extern u32 padCopyStatus[];

bool UpdateMessageReveal(Message* self) {
    if (!Field<bool>(self, 0x37)) {
        Field<u8>(self, 0x36) = (padCopyStatus[3] >> 8) & 1;
    }
    u32 now = GetFrameTime();
    if (Field<u32>(self, 0x2C) < now) {
        Field<u32>(self, 0x2C) = now + Field<u32>(self, 0x30);
        const u8* cursor = Field<const u8*>(self, 0x20);
        Field<u8>(self, 0x35) = 0;
        while (cursor) {
            cursor = self->Step(cursor);
        }
    }
    return false;
}

void UpdateChoiceMenu(void*);
void AdvanceMessagePage(void*);
extern u8 choiceMenuStateHandlers[];

bool UpdateMessageChoice(u8* self) {
    UpdateChoiceMenu(self + 0xF0);
    if (Field<void*>(self, 0x124) == choiceMenuStateHandlers) {
        AdvanceMessagePage(self);
    }
    return false;
}
}

struct TextFlags {
    u8 fast;
    u8 locked;

    TextFlags(u8 setting) : fast(setting), locked(setting) {}
};

static inline s32 WindowMode(u8* window) {
    return Field<u8*>(window, 0x5C) != window + 0x314 ? 1 : 0;
}

extern "C" {
void ResetMessageRevealTimer(void*);
void ResetChoiceMenu(void*);

void ResetMessagePlayback(u8* self) {
    Field<const u8*>(self, 0x1C) = NULL;
    Field<const u8*>(self, 0x20) = NULL;
    Field<u32>(self, 0x24) = 0;
    Field<u32>(self, 0x28) = 0;
    Field<u8>(self, 0x35) = 0;
    Field<u32>(self, 0x30) = 26;
    Field<TextFlags>(self, 0x36) =
        WindowMode(Field<u8*>(self, 0xC)) == 1 ? TextFlags(1) : TextFlags(0);
    Field<f32>(self, 0x48) = 0.0f;
    Field<void*>(self, 0xEC) = NULL;
    ResetMessageRevealTimer(self);
    ResetChoiceMenu(self + 0xF0);
}
}
#endif
