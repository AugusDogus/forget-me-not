#ifdef AWL_HOST
#include "game/FacilityStorage.h"
#endif
#include "game/FacilityFlags.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Virtual.h"
#include "wlp0/states/MiniObjectFacility.h"

struct FacilityOptions {
#ifdef AWL_HOST
    void* vtable;
    const char* options[8];
#else
    u32 field00;
    const char* options[4];
#endif
};

extern "C" {
s32 OSGetSoundMode();
const char* GetMessageText(void*, u8, u32);
#ifndef AWL_HOST
s32 GetChildScheduleOptionId(void*, s32, GameClock*);
extern u8* gSaveGame;
#endif
extern void* gMessageBank;

static inline s32 FindOption(s32 index) {
#ifdef AWL_HOST
    return FacilityBoxItem(index);
#else
    Method1<4, 0x24, s32, s32>& items = Field<Method1<4, 0x24, s32, s32> >(gSaveGame, 0x118C8);
    u32 i = 0;
    s32 count = 0;
    for (; i < 4; ++i) {
        if (items.Invoke(facilityItemBoxChoices[i]) && count++ == index) {
            return facilityItemBoxChoices[i];
        }
    }
    return 0;
#endif
}

s32 FillFacilityMenuOptions(MiniObjectFacility*, s32 message, FacilityOptions* result) {
    void* text = gMessageBank;
#ifdef AWL_HOST
    SaveGame* save = gSaveGame;
#else
    u8* save = gSaveGame;
#endif
    switch (message) {
    case 0x99: {
        u16 sound;
        switch (OSGetSoundMode()) {
        case 1:
        default:
            sound = 0x90;
            break;
        case 0:
            sound = 0x91;
            break;
        }
        result->options[0] = GetMessageText(text, 0x41, sound);
        u16 first = 0x92;
#ifdef AWL_HOST
        if (!save->flag29A01) {
#else
        if (save[0x29A01] == 0) {
#endif
            first = 0x93;
        }
        result->options[1] = GetMessageText(text, 0x41, first);
        u16 second = 0x92;
#ifdef AWL_HOST
        if (!save->rumbleEnabled) {
#else
        if (save[0x29A00] == 0) {
#endif
            second = 0x93;
        }
        result->options[2] = GetMessageText(text, 0x41, second);
        break;
    }
    case 0x9B: {
        s32 i;
#ifdef AWL_HOST
        const ScheduleController* settings = &save->schedule;
#else
        u8* settings = save + 0x29A08;
#endif
        GameClock* clock = gClock;
        for (i = 0; i < 3; ++i) {
            s32 option = GetChildScheduleOptionId(settings, i, clock);
            result->options[i] = GetMessageText(text, 0x41, option);
        }
        break;
    }
    case 0xA2:
        for (s32 i = 0;; ++i) {
            s32 item = FindOption(i);
            if (item == 0) {
                break;
            }
            result->options[i] = GetMessageText(text, 0x44, item);
        }
        break;
    }
    return message;
}

FacilityBit GetRoomPieceFlag(PackedArray*, u32);

struct FacilitySave {
    u8 data[0x207C];
    PackedArray flags;
};

extern void* gEventManager;
extern void* gDialogTask;
u8 TryStartEventById(void*, s32, s32, s32);
#ifdef AWL_HOST
#include "game/DialoguePrompt.h"
#else
s32 TryOpenDialogueWindow(void*, s32, s32, s32, s32, s32, s32, s32);
#endif

#ifdef AWL_HOST
s32 ResetFacilityState(MiniObjectFacility*);

static inline s32 ResetFacility(MiniObjectFacility* self) {
    return ResetFacilityState(self);
}
#else
static inline s32 ResetFacility(MiniObjectFacility* self) {
    FacilityActor*& actor = FACILITY_ACTOR(self);
    if (actor != NULL) {
        SetRoomObjectAnimationRate(actor, lbl_1_rodata_1E80, 1);
        GetRoomPieceFlag(&actor->flags, FacilityActor::AdvanceAnimation).Set();
    }
    self->state = facilityInteractionConfigs[FACILITY_KIND(self)].initialState;
    return (self->*miniObjectFacilityTable[self->state].enter)();
}
#endif

s32 OpenMiniFacilityDialogue(MiniObjectFacility* self) {
    s32 message = PrepareFacilityDialogue(self, FACILITY_MESSAGE(self));
    if (message == 0xE0) {
#ifndef AWL_HOST
        FacilitySave* save = &Field<FacilitySave>(gSaveGame, 0x10000);
#endif
        for (s32 flag = 0x25; flag <= 0x2C; ++flag) {
#ifdef AWL_HOST
            bool set = gSaveGame->eventFlags.story.Test(flag);
#else
            u8 set = save->flags.Get(flag) != 0;
#endif
            if (set && TryStartEventById(gEventManager, 0x14B, 0, 0)) {
                return ResetFacility(self);
            }
        }
    }
    return TryOpenDialogueWindow(gDialogTask, 1, 0x33, message, -1, 0x70, 0, 0);
}

s32 FinishMiniFacilityDialogue(MiniObjectFacility* self, StateEvent*) {
    SendFacilityInteractionComplete(self, 1);
    ResetFacility(self);
    return 0;
}
}
