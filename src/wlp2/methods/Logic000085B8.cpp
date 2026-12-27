#include "game/Field.h"
#ifdef AWL_HOST
#include "wlp2/HybridDialogue.h"
#endif
#include "game/FrameEvents.h"
#include "game/Random.h"
#include "wlp2/states/RoomStates803F907C.h"

namespace RoomDialogue {
typedef RoomStates803F907C Controller;

#ifndef AWL_HOST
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

#endif
extern "C" {
#ifndef AWL_HOST
extern void* gDialogTask;
extern u8* gSaveGame;
#endif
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
#ifdef AWL_HOST
s32 EnterHybridDialogueClosing(Controller*);
#else
s32 EnterHybridDialogueClosing(Controller*, Choice*);
#endif
s32 RollHybridGreetingEntry(Controller*);
s32 RollHybridReplyEntry(Controller*);
s32 ShowHybridDialogueMessage(Controller*, Choice*);
bool AdvanceHybridDialogue(Controller*, Choice*);
#ifdef AWL_HOST
s32 AddHybridDialogueScore(Controller*, Choice*, s32);
s32 ResolveHybridDialogueChoice(Controller*, Choice*, s32);
s32 SetHybridDialogueMessage(Controller*, Choice*, s32);
s32 SetHybridDialogueEntry(Controller*, Choice*, s32);
s32 BeginHybridCrossing(Controller*, Choice*);
s32 BeginHybridCropInspection(Controller*, Choice*);
#else
bool AddHybridDialogueScore(Controller*, Choice*, s32);
bool ResolveHybridDialogueChoice(Controller*, Choice*, s32);
bool SetHybridDialogueMessage(Controller*, Choice*, s32);
bool SetHybridDialogueEntry(Controller*, Choice*, s32);
bool BeginHybridCrossing(Controller*, Choice*);
bool BeginHybridCropInspection(Controller*, Choice*);
#endif
s32 ChooseRoomDialogueVariantIndex(s32);
#ifdef AWL_HOST
s16 GetRoomDialogueResponseAction(s32);
#else
s32 GetRoomDialogueResponseAction(s32);
#endif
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
#ifdef AWL_HOST
    s32 points = CurrentStats().third.value / 10000;
#else
    s32 points = Field<Stats>(gSaveGame, 0x14BC4).second.value / 10000;
#endif
    choice->phase = 4;
    for (s32 i = 0; i < 5; ++i) {
        if (!choice->seen && points >= Roll(lbl_3_data_4280, lbl_3_data_4284)) {
#ifdef AWL_HOST
            Stats& stats = CurrentStats();
#else
            Stats& stats = Field<Stats>(gSaveGame, 0x14BC4);
#endif
            choice->phase = 5;
            choice->entry = 20;
#ifdef AWL_HOST
            if (stats.active) {
#else
            if (stats.flag) {
#endif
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
#ifdef AWL_HOST
    Stats& stats = CurrentStats();
#else
    Stats& stats = Field<Stats>(gSaveGame, 0x14BC4);
#endif
    bool empty = true;
#ifdef AWL_HOST
    if (gSaveGame->player.item != 0 || gSaveGame->player.carried != 0) {
#else
    if (Field<s32>(gSaveGame, 0x11CC4) != 0 || Field<s32>(gSaveGame, 0x11CC8) != 0) {
#endif
        empty = false;
    }

#ifdef AWL_HOST
    if (stats.first.value < 30) {
#else
    if (stats.progress.value < 30) {
#endif
        choice->phase = 1;
        choice->entry = RollHybridGreetingEntry(self);
        choice->message = ChooseRoomDialogueVariantIndex(choice->entry);
    } else if (!empty) {
        Enter(self, 7);
    } else {
        s32 low = lbl_3_data_42A0;
#ifdef AWL_HOST
        if (stats.fourth.value <= Roll(low, lbl_3_data_42A4)) {
#else
        if (stats.third.value <= Roll(low, lbl_3_data_42A4)) {
#endif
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
#ifdef AWL_HOST
            EnterHybridDialogueClosing(self);
#else
            EnterHybridDialogueClosing(self, choice);
#endif
            return;
        }
        Select(self, choice);
    }
    ShowHybridDialogueMessage(self, choice);
}

extern "C" void PrepareHybridClosingMessage(Controller*, Choice* choice) {
#ifdef AWL_HOST
    Stats& stats = CurrentStats();
#else
    Stats& stats = Field<Stats>(gSaveGame, 0x14BC4);
#endif
    if (choice->ended) {
        s32 amount = -20000;
#ifdef AWL_HOST
        stats.third.Add(amount);
#else
        stats.second.Add(amount);
#endif
        choice->entry = 4;
        choice->message = ChooseRoomDialogueVariantIndex(choice->entry);
    } else {
        choice->entry = 3;
        choice->message = ChooseRoomDialogueVariantIndex(choice->entry);
    }
    choice->phase = 10;
}

extern "C" s32 SelectHybridOpeningEntry() {
#ifdef AWL_HOST
    Stats& stats = CurrentStats();
#else
    Stats& stats = Field<Stats>(gSaveGame, 0x14BC4);
#endif
#ifdef AWL_HOST
    if (stats.timer > 0) {
#else
    if (stats.cooldown > 0) {
#endif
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
#ifdef AWL_HOST
    if (stats.third.value >= 800000) {
#else
    if (stats.second.value >= 800000) {
#endif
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
#ifdef AWL_HOST
    } else if (stats.third.value >= 300000) {
#else
    } else if (stats.second.value >= 300000) {
#endif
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
#ifdef AWL_HOST
    stats.timer = 60;
#else
    stats.cooldown = 60;
#endif
    return entry;
}

extern "C" bool AdvanceHybridDialogue(Controller* self, Choice* choice) {
#ifdef AWL_HOST
    s32 index = DialogueAnswer();
#else
    s32 index = Field<s32>(gDialogTask, 0x1C0);
#endif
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
