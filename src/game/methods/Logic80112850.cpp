#ifdef AWL_HOST
#include "game/EventCommands.h"
#include "sdk/boot.h"
#include "game/EventFlags.h"
#include "game/RoomObjects.h"
#endif
#include "game/Field.h"
#include "game/Task.h"
#include "dolphin/types.h"

#ifdef AWL_HOST
extern "C" {
void MarkEventCompleted(EventFlags* flags, u32 index) { flags->completed.Set(index); }
void SetGreetingAndLinkFlag(EventFlags* flags, u32 index) { flags->greetings.Set(index); }
void ClearGreetingAndLinkFlag(EventFlags* flags, u32 index) { flags->greetings.Set(index, false); }
void SetActiveEventFlag(EventFlags* flags, u32 index) { flags->active.Set(index); }
void ClearActiveEventFlag(EventFlags* flags, u32 index) { flags->active.Set(index, false); }
void SetEventRoomObjectFlag(RoomPiece* object, u32 index, u8 enabled) {
    object->flags.PackedArray::operator[](index).value = enabled != 0;
}
}
#else
// The subscript returns a non-const temporary. Its destructor commits the new bit.
static inline void WriteBit(const PriorityBit& flag, u8 value) {
    const_cast<PriorityBit&>(flag).value = value ? 1 : 0;
}

extern "C" void MarkEventCompleted(void* self, u32 index) {
    Field<PriorityMask>(self, 0x2C)[index].Set();
}

extern "C" void SetGreetingAndLinkFlag(void* self, u32 index) {
    Field<PriorityMask>(self, 0x31C)[index].Set();
}

extern "C" void ClearGreetingAndLinkFlag(void* self, u32 index) {
    WriteBit(Field<PriorityMask>(self, 0x31C)[index], 0);
}

extern "C" void SetActiveEventFlag(void* self, u32 index) {
    Field<PriorityMask>(self, 0xC4)[index].Set();
}

extern "C" void ClearActiveEventFlag(void* self, u32 index) {
    WriteBit(Field<PriorityMask>(self, 0xC4)[index], 0);
}

extern "C" void SetEventRoomObjectFlag(void* self, u32 index, u8 enabled) {
    WriteBit(Field<PriorityMask>(self, 0xD8)[index], enabled);
}
#endif

static inline void PushFixed(void* self, u32 value) {
#ifdef AWL_HOST
    ScriptState* vm = static_cast<ScriptState*>(self);
    vm->Push(static_cast<s32>(value << vm->shift));
#else
    u32 fixed = value << Field<u32>(self, 0x1B4);
    u8& depth = Field<u8>(self, 0x1B0);
    if (depth < 100) {
        Field<u32[]>(self, 0x20)[++depth] = fixed;
    }
#endif
}

extern "C" {
void PushAnimalSex(void* self, s32 value) {
    PushFixed(self, value);
}

void PushAnimalType(void* self, s32 value) {
    PushFixed(self, value);
}

void PushAffectionPoints(void* self, u8 value) {
    PushFixed(self, value);
}

void PushActorRoom(void* self, s32 value) {
    PushFixed(self, value);
}

void PushActorId(void* self, s32 value) {
    PushFixed(self, value);
}

void PushEventItemId(void* self, s32 value) {
    PushFixed(self, value);
}

void PushEventBool(void* self, u8 value) {
    PushFixed(self, value);
}

void PushEventAmount(void* self, s32 value) {
    PushFixed(self, value);
}

void PushEventTriggerType(void* self, s32 value) {
    PushFixed(self, value);
}

void PushEventUnsigned(void* self, s32 value) {
    PushFixed(self, value);
}

void PushEventInt(void* self, s32 value) {
    PushFixed(self, value);
}

#ifdef AWL_HOST
f32 GetEventFloatArgument(const EventArgs* args, u32 index) {
    return args->values[index].number;
}

s32 GetEventIntArgument(const EventArgs* args, u32 index) {
    return args->values[index].integer;
}
#else
f32 GetEventFloatArgument(const f32* values, u32 index) {
    return values[index];
}

s32 GetEventIntArgument(const s32* values, u32 index) {
    return values[index];
}
#endif

double sin(double);
double cos(double);
double atan2(double, double);

f32 EventSin(f32 angle) {
    return sin(angle);
}

f32 EventCos(f32 angle) {
    return cos(angle);
}

f32 EventAtan2(f32 y, f32 x) {
    return atan2(y, x);
}

f64 CObjFabs(f64 value) {
    return __fabs(value);
}
}

extern "C" s64 OSGetTime();
#ifndef AWL_HOST
extern u32 __OSBusClock : 0x800000F8;
#endif

static inline s64 NowMilliseconds() {
    return OSGetTime() / ((__OSBusClock / 4) / 1000);
}

extern "C" bool IsEventMasterVolumeFading(const void* self) {
#ifdef AWL_HOST
    const void* state = AwlGetSoundStudio(const_cast<void*>(self));
#else
    const void* state = Field<void*>(self, 0x4C);
#endif
    bool active = true;
    if (NowMilliseconds() - Field<s64>(state, 0x3C8) > Field<u16>(state, 0x3D0) &&
        NowMilliseconds() - Field<s64>(state, 0x3D8) > Field<u16>(state, 0x3E0)) {
        active = false;
    }
    return active;
}

#ifdef AWL_HOST
#include "game/MessagePlayer.h"

extern "C" s32 GetEventMessageAnswer(const ConversationWindow* self) {
    return self->dialog.playback.menu.result;
}

extern "C" bool IsEventMessageFinished(const ConversationWindow* self) {
    return self->dialog.status == DialogContents::Idle;
}

extern "C" void ResumeEventMessage(ConversationWindow* self) {
    MessagePlayer& playback = self->dialog.playback;
    if (playback.state == messagePlaybackHandlers[MessagePlayer::Paused]) {
        EnterMessageState(&playback, MessagePlayer::Reveal);
    }
}
#else
struct MessagePlayer;
typedef bool (MessagePlayer::*MessageHandler)();
extern MessageHandler messagePlaybackHandlers[6];

extern "C" void SetMessagePlaybackState(void* player, s32 state);

extern "C" void ResumeEventMessage(u8* self) {
    if (Field<MessageHandler>(self, 0x308) == messagePlaybackHandlers[4]) {
        SetMessagePlaybackState(self + 0xCC, 0);
    }
}
#endif
