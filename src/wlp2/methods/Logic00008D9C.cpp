#include "game/Field.h"
#ifdef AWL_HOST
#include "wlp2/HybridDialogue.h"
#endif
#include "game/Random.h"
#include "wlp2/states/RoomStates803F907C.h"

namespace RoomDialogue {
typedef RoomStates803F907C Controller;

enum EntryId { ReplyA = 12, ReplyB = 15, GreetingA = 38, GreetingB = 39 };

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
extern s32 lbl_3_data_42A8;
extern s32 lbl_3_data_42AC;
extern s32 lbl_3_data_42B0;
extern s32 lbl_3_data_42B4;
extern s32 lbl_3_data_42B8;
extern s32 lbl_3_data_42BC;
#ifdef AWL_HOST
u8 IsHybridMessageWindowIdle();
#else
bool IsHybridMessageWindowIdle();
#endif
bool AdvanceHybridDialogue(Controller*, Choice*);
s32 ChooseRoomDialogueVariantIndex(s32);
}

static inline s32 Roll(s32 low, const s32& high) {
    return low + NextRandom() % (high - low + 1);
}

extern "C" s32 RollHybridGreetingEntry(Controller*) {
    return Roll(lbl_3_data_42B0, lbl_3_data_42B4) > 50000 ? GreetingA : GreetingB;
}

extern "C" s32 RollHybridReplyEntry(Controller*) {
    return Roll(lbl_3_data_42B8, lbl_3_data_42BC) > 50000 ? ReplyA : ReplyB;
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

struct Message {
    u8 data[0x10];
    s16 group;
    s16 number;
};

extern "C" {
void StartHybridDialogueRound(Controller*, Choice*);
void ContinueHybridDialogueRound(Controller*, Choice*);
#ifndef AWL_HOST
void AddCropLedgerScore(void*, s32);
#endif
#ifdef AWL_HOST
#include "game/DialoguePrompt.h"
#else
void TryOpenDialogueWindow(void*, s32, s32, s32, s32, s32, s32, s32);
#endif
Message* GetRoomDialogueVariant(s32);
}

static inline void Show(Choice* choice, void* window) {
    s32 message = choice->message;
    if (message != 0x5E) {
        s16 number = GetRoomDialogueVariant(message)->number;
        TryOpenDialogueWindow(window, 0, GetRoomDialogueVariant(choice->message)->group, number, -1, 0x70, 0, 0);
    }
}

static inline void Next(Controller* self, Choice* choice) {
    if (AdvanceHybridDialogue(self, choice)) {
        switch (choice->phase) {
        case 2:
            choice->message = 0x2E;
            break;
        case 5:
            choice->message = 0x2F;
            break;
        default:
            choice->message = 0x30;
            break;
        }
        choice->phase = 3;
        choice->entry = 29;
    }
}

static inline void StartRound(Controller* self, Choice* choice) {
    if (AdvanceHybridDialogue(self, choice)) {
        Select(self, choice);
    }
}

extern "C" bool UpdateHybridDialogue(Controller* self, Choice* choice) {
    if (IsHybridMessageWindowIdle()) {
        switch (choice->phase) {
        case 0:
            StartHybridDialogueRound(self, choice);
            break;
        case 1: {
            bool done = AdvanceHybridDialogue(self, choice);
#ifdef AWL_HOST
            AwardScore(2);
            AwardScore(choice->score * 2);
#else
            AddCropLedgerScore(gSaveGame + 0x14B50, 2);
            AddCropLedgerScore(gSaveGame + 0x14B50, choice->score * 2);
#endif
            choice->score = 0;
            if (done) {
                Enter(self, 9);
            } else {
                Show(choice, gDialogTask);
            }
            break;
        }
        case 2: {
            Next(self, choice);
            Show(choice, gDialogTask);
            break;
        }
        case 3: {
            StartRound(self, choice);
            void* window = gDialogTask;
            Show(choice, window);
            break;
        }
        case 4:
        case 6:
        case 7:
        case 8: {
            ++choice->count;
            bool done = AdvanceHybridDialogue(self, choice);
#ifdef AWL_HOST
            CurrentStats().third.Add(choice->score * 20000);
#else
            u8* save = gSaveGame;
            Field<Stats>(save, 0x14BC4).second.Add(choice->score * 20000);
#endif
            choice->total += choice->score;
            choice->score = 0;
#ifdef AWL_HOST
            AwardScore(2);
#else
            AddCropLedgerScore(gSaveGame + 0x14B50, 2);
#endif
            if (done) {
                bool stop = false;
#ifdef AWL_HOST
                if (choice->count * 10 >= CurrentStats().third.value / 10000) {
#else
                if (choice->count * 10 >=
                    Field<Stats>(gSaveGame, 0x14BC4).second.value / 10000) {
#endif
                    stop = true;
                }
                if (choice->total <= -5) {
                    stop = true;
                }
                s32 low = lbl_3_data_42A8;
                if (Roll(low, lbl_3_data_42AC) <= 50) {
                    stop = true;
                }
                if (stop) {
                    Enter(self, 9);
                    break;
                }
                choice->phase = 9;
                choice->entry = 6;
                choice->message = ChooseRoomDialogueVariantIndex(choice->entry);
            }
            void* window = gDialogTask;
            Show(choice, window);
            break;
        }
        case 5: {
            Next(self, choice);
            void* window = gDialogTask;
            Show(choice, window);
            break;
        }
        case 9:
            ContinueHybridDialogueRound(self, choice);
            break;
        }
        return true;
    }
    return false;
}
} // namespace RoomDialogue
