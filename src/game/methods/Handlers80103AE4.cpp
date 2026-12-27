#include "game/MessagePlayer.h"

extern "C" {
void SetActorDisplayExpression(ActorDisplay*, s32);

bool SetMessageRevealInterval(MessagePlayer* self, const u8* token) {
    if (!self->Unhandled(token)) {
        self->interval = GetMessageTokenArgument(self, token, 0);
        return false;
    }
    return true;
}

static inline bool SetRevealFlags(MessagePlayer* self, const u8* token) {
    if (!self->Unhandled(token)) {
        u32 flags = GetMessageTokenArgument(self, token, 0);
        self->fast = flags & 1;
        self->locked = (flags >> 1) & 1;
        return false;
    }
    return true;
}

bool SetMessageRevealFlagsFromToken35(MessagePlayer* self, const u8* token) {
    return SetRevealFlags(self, token);
}

bool SetMessageRevealFlagsFromToken36(MessagePlayer* self, const u8* token) {
    return SetRevealFlags(self, token);
}

bool SetMessageSpeakerExpression(MessagePlayer* self, const u8* token) {
    if (!self->Unhandled(token)) {
        EventController* events = gEventManager;
        ActorDisplay* speaker = FindDialogueSpeakerActor(events, GetMessageTokenArgument(self, token, 0));
        SetActorDisplayExpression(speaker, GetMessageTokenArgument(self, token, 1));
        return false;
    }
    return true;
}
}
