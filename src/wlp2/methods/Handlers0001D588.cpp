#include "game/Field.h"
#include "game/Virtual.h"

struct GameTime;
struct ScreenEffectTask;
#ifdef AWL_HOST
#include "game/ScreenEffect.h"
#include "wlp2/states/RoomStates8040E9F8.h"
typedef RoomStates8040E9F8 RoomCharacter;
#include "wlp2/RoomTelevision.h"
typedef RoomTelevision ChannelSelection;
#else
struct RoomCharacter;
struct ChannelDialog : VirtualSlots<0, 0xC> {
    virtual void Queue(s32 report, s32, s32) = 0;
};

struct ChannelSelection {
    u8 data[0x4C];
    ChannelDialog* dialog;
};
#endif

extern "C" {
void SelectRoomTelevisionChannel(ChannelSelection*, s32);
void ChooseRoomCharacterIdleState(RoomCharacter*);
u8 IsGameTimeAtOrBefore(const GameTime*, const GameTime*);
#ifdef AWL_HOST
extern const GXColor televisionFadeOutStart, televisionFadeOutEnd;
#else
void StartScreenFadeBetweenColors(ScreenEffectTask*, const u32*, const u32*, bool, bool, f32);
extern u32 lbl_3_rodata_19E0;
extern u32 lbl_3_rodata_19E4;
#endif
bool IsScreenFading(const ScreenEffectTask*);
extern ScreenEffectTask* gScreenEffectsAlias;
extern GameTime* gClockAlias;

s32 UpdateRoomTelevisionFadeIn(ChannelSelection* self) {
    if (!IsScreenFading(gScreenEffectsAlias)) {
#ifdef AWL_HOST
        self->state = 2;
#else
        Field<s32>(self, 0x26C) = 2;
#endif
        return 1;
    }
    return 0;
}

void StartRoomTelevisionFadeOut(ChannelSelection* self) {
#ifdef AWL_HOST
    gScreenEffects->fade.Start(televisionFadeOutStart, televisionFadeOutEnd, 0.25f, true, false);
    self->state = 5;
#else
    u32 start, target;
    target = lbl_3_rodata_19E4;
    start = lbl_3_rodata_19E0;
    StartScreenFadeBetweenColors(gScreenEffectsAlias, &start, &target, true, false, 0.25f);
    Field<s32>(self, 0x26C) = 5;
#endif
}

s32 UpdateRoomTelevisionFadeOut(ChannelSelection* self) {
    if (!IsScreenFading(gScreenEffectsAlias)) {
        SelectRoomTelevisionChannel(self, 5);
#ifdef AWL_HOST
        self->state = 6;
#else
        Field<s32>(self, 0x26C) = 6;
#endif
        return 1;
    }
    return 0;
}

void QueueTelevisionChannelReport(ChannelSelection* self, s32* nextChannel) {
    switch (*nextChannel) {
    case 5:
        break;
    case 0:
        self->dialog->Queue(0, 0, 0);
        break;
    case 3:
        self->dialog->Queue(1, 0, 0);
        break;
    case 1:
        self->dialog->Queue(2, 0, 0);
        break;
    case 2:
        self->dialog->Queue(3, 0, 0);
        break;
    }
    *nextChannel = 5;
}

static inline s32 CheckIdleDeadline(RoomCharacter* self) {
#ifdef AWL_HOST
    if (IsGameTimeAtOrBefore(&self->deadline, gClockAlias)) {
#else
    if (IsGameTimeAtOrBefore(&Field<GameTime>(self, 0x160), gClockAlias)) {
#endif
        ChooseRoomCharacterIdleState(self);
    }
    return 0;
}

s32 CheckRoomCharacterDefaultIdleDeadline(RoomCharacter* self) {
    return CheckIdleDeadline(self);
}

s32 CheckRoomCharacterIdleMotion8Deadline(RoomCharacter* self) {
    return CheckIdleDeadline(self);
}

s32 CheckRoomCharacterIdleMotion12Deadline(RoomCharacter* self) {
    return CheckIdleDeadline(self);
}

s32 CheckRoomCharacterIdleMotion15Deadline(RoomCharacter* self) {
    return CheckIdleDeadline(self);
}
}
