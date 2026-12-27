#include "game/FacilityFlags.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Virtual.h"
#include "wlp0/states/MiniObjectFacility.h"

struct FacilityOptions {
    u32 field00;
    const char* options[4];
};

extern "C" {
s32 OSGetSoundMode();
const char* GetMessageText(void*, u8, u32);
s32 GetChildScheduleOptionId(void*, s32, GameClock*);
extern u8* gSaveGame;
extern void* gMessageBank;

static inline s32 FindOption(s32 index) {
    Method1<4, 0x24, s32, s32>& items = Field<Method1<4, 0x24, s32, s32> >(gSaveGame, 0x118C8);
    u32 i = 0;
    s32 count = 0;
    for (; i < 4; ++i) {
        if (items.Invoke(facilityItemBoxChoices[i]) && count++ == index) {
            return facilityItemBoxChoices[i];
        }
    }
    return 0;
}

s32 FillFacilityMenuOptions(MiniObjectFacility*, s32 message, FacilityOptions* result) {
    void* text = gMessageBank;
    u8* save = gSaveGame;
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
        if (save[0x29A01] == 0) {
            first = 0x93;
        }
        result->options[1] = GetMessageText(text, 0x41, first);
        u16 second = 0x92;
        if (save[0x29A00] == 0) {
            second = 0x93;
        }
        result->options[2] = GetMessageText(text, 0x41, second);
        break;
    }
    case 0x9B: {
        s32 i;
        u8* settings = save + 0x29A08;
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
s32 TryOpenDialogueWindow(void*, s32, s32, s32, s32, s32, s32, s32);

static inline s32 ResetFacility(MiniObjectFacility* self) {
    FacilityActor*& actor = Field<FacilityActor*>(self, 0xFC);
    if (actor != NULL) {
        SetRoomObjectAnimationRate(actor, lbl_1_rodata_1E80, 1);
        GetRoomPieceFlag(&actor->flags, FacilityActor::AdvanceAnimation).Set();
    }
    self->state = facilityInteractionConfigs[Field<s32>(self, 0xD0)].initialState;
    return (self->*miniObjectFacilityTable[self->state].enter)();
}

s32 OpenMiniFacilityDialogue(MiniObjectFacility* self) {
    s32 message = PrepareFacilityDialogue(self, Field<s32>(self, 0x104));
    if (message == 0xE0) {
        FacilitySave* save = &Field<FacilitySave>(gSaveGame, 0x10000);
        for (s32 flag = 0x25; flag <= 0x2C; ++flag) {
            u8 set = save->flags.Get(flag) != 0;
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
