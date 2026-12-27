#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Random.h"
#include "wlp2/states/RoomStates803F907C.h"

namespace RoomDialogue {
typedef RoomStates803F907C Controller;

struct Gauge {
    s32 value;
    s32 maximum;
    s32 minimum;

    void Add(const s32& amount) {
        if (amount < 0) {
            if (minimum - amount <= value) {
                value += amount;
            } else {
                value = minimum;
            }
        } else if (amount <= maximum - value) {
            value += amount;
        } else {
            value = maximum;
        }
    }
};

struct Stats {
    Gauge progress;
    Gauge first;
    Gauge second;
    Gauge third;
    s32 cooldown;
    bool flag;
};

struct Choice {
    s32 phase;
    s32 entry;
    s32 message;
    s16 count;
    s16 score;
    s16 total;
    bool seen;
    bool ended;
};

extern "C" {
extern void* gDialogTask;
extern u8* gSaveGame;
extern s32 lbl_3_data_4280;
extern s32 lbl_3_data_4284;
extern s32 lbl_3_data_4288;
extern s32 lbl_3_data_428C;
extern s32 lbl_3_data_4290;
extern s32 lbl_3_data_4294;
extern s32 lbl_3_data_4298;
extern s32 lbl_3_data_429C;
extern s32 lbl_3_data_42A0;
extern s32 lbl_3_data_42A4;
s32 EnterHybridDialogueClosing(Controller*, Choice*);
s32 RollHybridGreetingEntry(Controller*);
s32 RollHybridReplyEntry(Controller*);
s32 ShowHybridDialogueMessage(Controller*, Choice*);
bool AdvanceHybridDialogue(Controller*, Choice*);
bool AddHybridDialogueScore(Controller*, Choice*, s32);
bool ResolveHybridDialogueChoice(Controller*, Choice*, s32);
bool SetHybridDialogueMessage(Controller*, Choice*, s32);
bool SetHybridDialogueEntry(Controller*, Choice*, s32);
bool BeginHybridCrossing(Controller*, Choice*);
bool BeginHybridCropInspection(Controller*, Choice*);
s32 ChooseRoomDialogueVariantIndex(s32);
s32 GetRoomDialogueResponseAction(s32);
s16 GetRoomDialogueResponseValue(s32);
bool IsRoomDialogueEnd(s32);
}

static inline s32 Roll(s32 low, const s32& high) {
    return low + NextRandom() % (high - low + 1);
}

static inline void Enter(Controller* self, s32 state) {
    self->state = state;
    (self->*roomStates803F907CTable[self->state].enter)();
}

static inline void Select(Controller* self, Choice* choice) {
    s32 points = Field<Stats>(gSaveGame, 0x14BC4).second.value / 10000;
    choice->phase = 4;
    for (s32 i = 0; i < 5; ++i) {
        if (!choice->seen && points >= Roll(lbl_3_data_4280, lbl_3_data_4284)) {
            Stats& stats = Field<Stats>(gSaveGame, 0x14BC4);
            choice->phase = 5;
            choice->entry = 20;
            if (stats.flag) {
                choice->message = 0x24;
            } else {
                choice->message = 0x25;
            }
            choice->seen = true;
            return;
        }
        if (points >= Roll(lbl_3_data_4288, lbl_3_data_428C)) {
            choice->phase = 6;
            choice->entry = 9;
            choice->message = ChooseRoomDialogueVariantIndex(choice->entry);
            return;
        }
        if (points >= Roll(lbl_3_data_4290, lbl_3_data_4294)) {
            choice->phase = 7;
            choice->entry = 1;
            choice->message = ChooseRoomDialogueVariantIndex(choice->entry);
            return;
        }
        if (points >= Roll(lbl_3_data_4298, lbl_3_data_429C)) {
            choice->phase = 8;
            choice->entry = RollHybridReplyEntry(self);
            choice->message = ChooseRoomDialogueVariantIndex(choice->entry);
            return;
        }
    }
    choice->phase = 6;
    choice->entry = 9;
    choice->message = ChooseRoomDialogueVariantIndex(choice->entry);
}

extern "C" void StartHybridDialogueRound(Controller* self, Choice* choice) {
    Stats& stats = Field<Stats>(gSaveGame, 0x14BC4);
    bool empty = true;
    if (Field<s32>(gSaveGame, 0x11CC4) != 0 || Field<s32>(gSaveGame, 0x11CC8) != 0) {
        empty = false;
    }

    if (stats.progress.value < 30) {
        choice->phase = 1;
        choice->entry = RollHybridGreetingEntry(self);
        choice->message = ChooseRoomDialogueVariantIndex(choice->entry);
    } else if (!empty) {
        Enter(self, 7);
    } else {
        s32 low = lbl_3_data_42A0;
        if (stats.third.value <= Roll(low, lbl_3_data_42A4)) {
            choice->phase = 2;
            choice->entry = 43;
            choice->message = 0x4D;
        } else {
            Select(self, choice);
        }
    }
    ShowHybridDialogueMessage(self, choice);
}

extern "C" void ContinueHybridDialogueRound(Controller* self, Choice* choice) {
    s32 entry = choice->entry;
    if (AdvanceHybridDialogue(self, choice)) {
        if (entry == 6) {
            choice->ended = true;
            EnterHybridDialogueClosing(self, choice);
            return;
        }
        Select(self, choice);
    }
    ShowHybridDialogueMessage(self, choice);
}

extern "C" void PrepareHybridClosingMessage(Controller*, Choice* choice) {
    Stats& stats = Field<Stats>(gSaveGame, 0x14BC4);
    if (choice->ended) {
        s32 amount = -20000;
        stats.second.Add(amount);
        choice->entry = 4;
        choice->message = ChooseRoomDialogueVariantIndex(choice->entry);
    } else {
        choice->entry = 3;
        choice->message = ChooseRoomDialogueVariantIndex(choice->entry);
    }
    choice->phase = 10;
}

extern "C" s32 SelectHybridOpeningEntry() {
    Stats& stats = Field<Stats>(gSaveGame, 0x14BC4);
    if (stats.cooldown > 0) {
        return 7;
    }

    s32 hour = gClock->Hour();
    s32 period;
    if (hour >= 5 && hour < 12) {
        period = 0;
    } else if (hour >= 12 && hour < 19) {
        period = 1;
    } else {
        period = 2;
    }

    s32 entry;
    if (stats.second.value >= 800000) {
        switch (period) {
        case 0:
        default:
            entry = 5;
            break;
        case 1:
            entry = 44;
            break;
        case 2:
            entry = 8;
            break;
        }
    } else if (stats.second.value >= 300000) {
        switch (period) {
        case 0:
        default:
            entry = 45;
            break;
        case 1:
            entry = 37;
            break;
        case 2:
            entry = 46;
            break;
        }
    } else {
        switch (period) {
        case 0:
        default:
            entry = 24;
            break;
        case 1:
            entry = 10;
            break;
        case 2:
            entry = 25;
            break;
        }
    }
    stats.cooldown = 60;
    return entry;
}

extern "C" bool AdvanceHybridDialogue(Controller* self, Choice* choice) {
    s32 index = Field<s32>(gDialogTask, 0x1C0);
    if (IsRoomDialogueEnd(choice->message)) {
        return true;
    }

    switch (GetRoomDialogueResponseAction(choice->message)) {
    case 0:
        return AddHybridDialogueScore(self, choice, GetRoomDialogueResponseValue(choice->message));
    case 1:
        return ResolveHybridDialogueChoice(self, choice, index);
    case 2:
        return SetHybridDialogueMessage(self, choice, GetRoomDialogueResponseValue(choice->message));
    case 3:
        return SetHybridDialogueEntry(self, choice, GetRoomDialogueResponseValue(choice->message));
    case 4:
        return BeginHybridCrossing(self, choice);
    case 5:
        return BeginHybridCropInspection(self, choice);
    default:
        choice->entry = 0x31;
        choice->message = 0x5E;
        return true;
    }
}
} // namespace RoomDialogue
