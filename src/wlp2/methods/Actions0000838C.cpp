#include "dolphin/mtx.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Item.h"
#include "game/Motion.h"
#include "game/RoomDialogue.h"
#include "game/State.h"
#ifdef AWL_HOST
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#include "wlp2/HybridPlant.h"
#endif

struct DialogWindow;
struct EventManager;
struct Text;
struct CropLedger;

struct RoomMaskList {
    void* vtable;
    s32 count;
    u16 masks[4];
};

namespace Hybrid {
#ifndef AWL_HOST
struct Character;

struct Motion {
    Vec offset, step;
    s32 duration, remaining;
    s16 mode, cycles;
    bool returning;
};

struct Turn {
    Vec target;
    f32 angle;
    bool done;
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

struct Message {
    virtual ~Message();
    u32 length;
    u8* data;
};

struct Result {
    Message text;
    s32 first, second;
    s32 item;
    s32 type;
    s32 crossingResult;
    s16 parentCount;
    bool belowThreshold;
    bool discovered;
};

struct Plant {
    u8 object[0xBC];
    Character* character;
    s32 motionState;
    Vec location, direction;
    s32 state;
    s32 step;
    s32 fieldE4;
    Motion motion;
    Turn turn;
    Choice choice;
    Result result;
};
#endif

extern "C" {
s32 EnterHybridPlantState(Plant*, s32);
void StartRandomHybridPlantMotion(Plant*, Motion*);
s32 UpdateHybridPlantMotion(Plant*, Motion*);
bool UpdateHybridPlantTurn(Plant*, Turn*);
s32 SelectHybridOpeningEntry();
void ClassifyHybridCropResult(Plant*, Result*);
s32 CrossHybridItems(s32* result, s32 first, s32 second, s32 points);
void SortHybridMaskRange(RoomMaskList*, u32 first, u32 last, bool descending);
const MotionStep* SelectHiActorMotion(void*, s32 action, s32 state);
void PlayActorMotionSequence(Character*, const MotionStep*);
void RecordCropSpecies(CropLedger*, s32 item);
const u8* GetMessageText(Text*, u8 group, u32 number);
u8* GetTextBufferData(const Message*);
Message* AssignTextBufferMessage(Message*, const u8*);
bool TryOpenDialogueWindow(DialogWindow*, s32, s32, u32, s32, s32, u8, void (*)(u32));
#ifdef AWL_HOST
void SetDialogueString(DialogWindow*, s32, const u8*);
#else
void* SetDialogueString(DialogWindow*, s32, const u8*);
#endif
bool TryStartEventById(EventManager*, s32, s32, s32);
const RoomDialogue::Variant* GetRoomDialogueVariant(s32);
const RoomDialogue::Variant* ChooseRoomDialogueVariant(s32);
s32 FindRoomDialogueEntry(s32);
s32 ChooseRoomDialogueVariantIndex(s32);
#ifndef AWL_HOST
extern void* gRuntimeState;
#endif
extern EventManager* gEventManager;
extern DialogWindow* gDialogTask;
#ifndef AWL_HOST
extern u8* gSaveGame;
#endif
extern Text* gMessageBank;
extern GameClock* gClockAlias;

bool IsHybridPlantMotionComplete(const Plant* plant) {
    return plant->motion.cycles <= 0;
}

s32 InitializeHybridDialogue(Plant*, Choice* choice) {
    choice->phase = 0;
    choice->entry = SelectHybridOpeningEntry();
    s32 message = ChooseRoomDialogueVariantIndex(choice->entry);
    choice->message = message;
    return message;
}

s32 ShowHybridDialogueMessage(Plant*, Choice* choice) {
    s32 number;
    s32 message = choice->message;
    DialogWindow* window = gDialogTask;
    if (message != 0x5E) {
        number = GetRoomDialogueVariant(message)->number;
        TryOpenDialogueWindow(window, 0, GetRoomDialogueVariant(choice->message)->group,
                              number, -1, 0x70, 0, NULL);
    }
    return 1;
}

s32 ShowHybridCropMessage(Plant*, Result* result) {
    DialogWindow* window = gDialogTask;
    SetDialogueString(window, 0, GetTextBufferData(&result->text));
    TryOpenDialogueWindow(window, 0, 0x24, 0x68, -1, 0x70, 0, NULL);
    return 1;
}

s32 AddHybridDialogueScore(Plant*, Choice* choice, s32 amount) {
    choice->score += amount;
    return 1;
}

s32 SetHybridDialogueMessage(Plant*, Choice* choice, s32 message) {
    choice->entry = FindRoomDialogueEntry(message);
    choice->message = message;
    return 0;
}

s32 SetHybridDialogueEntry(Plant*, Choice* choice, s32 entry) {
    choice->entry = entry;
    choice->message = ChooseRoomDialogueVariantIndex(choice->entry);
    return 0;
}

void PrepareHybridCrossingFailureMessage(Plant*, Result* result, s32 step) {
    Text* messages = gMessageBank;
    if (step > 0) {
        const RoomDialogue::Variant* line = ChooseRoomDialogueVariant(0x1A);
        AssignTextBufferMessage(&result->text, GetMessageText(messages, line->group, line->number));
        return;
    }
    s32 entry;
    switch (result->crossingResult) {
    case 3:
        entry = 0x17;
        break;
    case 4:
        entry = 0;
        break;
    default:
        entry = 0x29;
        break;
    }
    const RoomDialogue::Variant* line = ChooseRoomDialogueVariant(entry);
    AssignTextBufferMessage(&result->text, GetMessageText(messages, line->group, line->number));
}

void MarkHybridInspectionBelowThreshold(Plant*, Result* result) {
#ifdef AWL_HOST
    result->belowThreshold = gSaveGame->cropLedger.fourth.value < 10;
#else
    if (Field<s32>(gSaveGame, 0x14BE8) < 10) {
        result->belowThreshold = true;
        return;
    }
    result->belowThreshold = false;
#endif
}

s32 HandleHybridPlantTurnRequest(Plant* plant, const StateEvent* event) {
    if (event->kind == 0x1C) {
        EnterHybridPlantState(plant, 5);
        return 0;
    }
    return 3;
}

static inline void PlayMotion(Plant* plant, s32 action, s32 state) {
    PlayActorMotionSequence(plant->character, SelectHiActorMotion(&plant->motionState, action, state));
}

void EnterHybridPlantIdle(Plant* plant) {
    plant->step = 0;
    PlayMotion(plant, 0, 0);
}

void StartHybridPlantSway(Plant* plant) {
    StartRandomHybridPlantMotion(plant, &plant->motion);
}

s32 AdvanceHybridPlantSway(Plant* plant) {
    UpdateHybridPlantMotion(plant, &plant->motion);
    return 0;
}

void PlayAlternateHybridIdle(Plant* plant) {
    PlayMotion(plant, 2, 0);
}

s32 TurnHybridPlantTowardPlayer(Plant* plant) {
    UpdateHybridPlantTurn(plant, &plant->turn);
    return 0;
}

void ShowHybridHeldItemPrompt(Plant* plant) {
    gClockAlias->running = false;
#ifdef AWL_HOST
    if (gSaveGame->player.item != NoItem) {
#else
    if (Field<s32>(gSaveGame, 0x11CC4) != NoItem) {
#endif
        TryOpenDialogueWindow(gDialogTask, 0, 0x24, 0x6A, -1, 0x70, 0, NULL);
        plant->step = 1;
    } else {
        TryOpenDialogueWindow(gDialogTask, 0, 0x24, 0x6B, -1, 0x70, 0, NULL);
        plant->step = 0;
    }
    PlayMotion(plant, 1, 0);
}

void ShowHybridHeldItemClosing(Plant* plant) {
    gClockAlias->running = false;
    plant->step = 0;
    TryOpenDialogueWindow(gDialogTask, 0, 0x24, 0x6C, -1, 0x70, 0, NULL);
    PlayMotion(plant, 1, 0);
}

void ResolveHybridCrossing(Plant* plant) {
    gClockAlias->running = false;
#ifdef AWL_HOST
    CropLedger* ledger = &gSaveGame->cropLedger;
    plant->result.crossingResult =
        CrossHybridItems(&plant->result.item, plant->result.first, plant->result.second, ledger->second.value);
    gRuntimeState->field44 = plant->result.item;
#else
    CropLedger* ledger = &Field<CropLedger>(gSaveGame, 0x14B50);
    plant->result.crossingResult =
        CrossHybridItems(&plant->result.item, plant->result.first, plant->result.second,
                         Field<s32>(gSaveGame, 0x14BD0));
    Field<s32>(gRuntimeState, 0x44) = plant->result.item;
#endif
    ClassifyHybridCropResult(plant, &plant->result);
    RecordCropSpecies(ledger, plant->result.item);
}

s32 BeginHybridParentEvents(Plant* plant) {
    EnterHybridPlantState(plant, 0xC);
    return 0;
}

bool StartSecondHybridParentEvent(Plant* plant) {
    gClockAlias->running = false;
    ++plant->result.parentCount;
    PlayMotion(plant, 5, 1);
    return TryStartEventById(gEventManager, 0x18D, 1, 0);
}

bool StartHybridCrossingResultEvent(Plant* plant) {
    gClockAlias->running = false;
    PlayMotion(plant, 5, 1);
    PlayMotion(plant, 5, 2);
    return TryStartEventById(gEventManager, 0x18F, plant->result.type, 0);
}

void ShowHybridRucksackFullMessage(Plant* plant) {
    gClockAlias->running = false;
    plant->step = 0;
    TryOpenDialogueWindow(gDialogTask, 0, 0x24, 0x69, -1, 0x70, 0, NULL);
    PlayMotion(plant, 1, 0);
}

bool MatchesHybridSpecies20(u16 firstMask, u16 secondMask) {
    return (firstMask | secondMask) == 0x1540;
}

bool MatchesHybridSpecies54(u16 firstMask, u16 secondMask) {
    return (firstMask | secondMask) == 0xAA0;
}

bool MatchesHybridSpecies26(u16 firstMask, u16 secondMask) {
    return (firstMask | secondMask) == 0x9C0;
}

bool MatchesHybridSpecies77(u16 firstMask, u16 secondMask) {
    return (firstMask | secondMask) == 0x1E;
}

bool MatchesHybridSpecies80(u16 firstMask, u16 secondMask) {
    return (firstMask | secondMask) == 0x1B;
}

bool MatchesHybridSpecies81(u16 firstMask, u16 secondMask) {
    return (firstMask | secondMask) == 0xF;
}

bool MatchesHybridSpecies82(u16 firstMask, u16 secondMask) {
    return (firstMask | secondMask) == 0x17;
}

bool MatchesHybridSpecies84(u16 firstMask, u16 secondMask) {
    return (firstMask | secondMask) == 0x1D;
}

void SortHybridMasks(RoomMaskList* list, bool descending) {
    u32 count = list->count;
    if (count > 1) {
        SortHybridMaskRange(list, 0, count - 1, descending);
    }
}
}
} // namespace Hybrid
