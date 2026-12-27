#include "game/DialogueProfile.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/PackedArray.h"
#include "game/RoomActors.h"
#ifdef AWL_HOST
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#endif

inline DialogueProfile::~DialogueProfile() {}

extern "C" {
#ifndef AWL_HOST
extern void* gRuntimeState;
extern void* gSaveGame;
#endif

bool CheckResident9Condition12(const RoomActors*);
bool IsOtherResidentRandomRouteActive(RoomActors*);
bool IsResident13RandomRouteActive(RoomActors*);
bool IsResidentScheduledDay(const DialogueProfile* profile, const GameTime* time);
#ifdef AWL_HOST
bool HasResidentSeenTopicLine(ResidentSave*, s32 topic, s32 index);
#else
u8 HasResidentSeenTopicLine(ResidentSave*, s32 topic, s32 index);
#endif
}

#ifdef AWL_HOST
static inline u8 EventFlag(s32 bit) {
    return gSaveGame->eventFlags.active.Test(bit);
}

static inline bool EmptyHands() {
    return gSaveGame->player.item == 0 && gSaveGame->player.carried == 0;
}

static inline u8 ResidentMood(s32 actor) {
    return SavedResident(gSaveGame, actor)->mood;
}
#else
struct DialogueEvents {
    u8 field00[0xC4];
    PackedArray active;

    u8 IsActive(s32 bit) const {
        return active.Get(bit) ? 1 : 0;
    }
};

static inline u8 EventFlag(s32 bit) {
    return Field<DialogueEvents>(gSaveGame, 0x12078).IsActive(bit);
}

#define EmptyHands() (!Field<s32>(gSaveGame, 0x11CC4) && !Field<s32>(gSaveGame, 0x11CC8))
#define ResidentMood(actor) Field<u8>(SavedResident(gSaveGame, actor), 7)
#endif

static inline void CheckTopic(s32 actor, s32 topic, bool& available) {
    if (ResidentProfileValue(SavedResident(gSaveGame, actor), 0) > 75 &&
        !HasResidentSeenTopicLine(SavedResident(gSaveGame, actor), topic, 0) && EmptyHands()) {
        available = true;
    }
}

static inline void CheckEvent(s32 actor, s32 flag, bool& available) {
    if (ResidentProfileValue(SavedResident(gSaveGame, actor), 0) > 75 && !EventFlag(flag) && EmptyHands()) {
        available = true;
    }
}

extern "C" bool MatchesResidentDialogueCondition(s32 actor, u8 condition) {
    bool available = false;
    DialogueProfile profile(actor);
    GameTime* time = gClock;
    switch (condition) {
    case 0:
        available = true;
        break;
    case 1:
        available = CheckResident9Condition12(roomActors);
        break;
    case 2:
        available = IsOtherResidentRandomRouteActive(roomActors);
        break;
    case 3:
        if (roomActors->AtLocation(31, 44)) {
            available = true;
        }
        break;
    case 4:
        available = IsResident13RandomRouteActive(roomActors);
        break;
    case 5:
        available = !CheckResident9Condition12(roomActors);
        break;
    case 6:
        if (roomActors->AtLocation(31, 65)) {
            available = true;
        }
        break;
    case 7:
        if (roomActors->AtLocation(9, 67)) {
            available = true;
        }
        break;
    case 8:
        if (roomActors->AtLocation(16, 66)) {
            available = true;
        }
        break;
    case 9:
        available = roomActors->InState8(actor);
        break;
    case 10:
        available = roomActors->Check13_13();
        break;
    case 11:
        available = roomActors->Actor14State();
        break;
    case 12:
        available = roomActors->Check14_14();
        break;
    case 13:
        available = IsResidentScheduledDay(&profile, time);
        break;
    case 14:
        available = !IsResidentScheduledDay(&profile, time);
        break;
    case 15:
        if (ResidentMood(actor) > 70) {
            available = true;
        }
        break;
    case 16:
#ifdef AWL_HOST
        if (gRuntimeState->field3F3) {
#else
        if (Field<u8>(gRuntimeState, 0x3F3)) {
#endif
            available = true;
        }
        break;
    case 17:
        available = roomActors->Check17_13();
        break;
    case 18:
        available = roomActors->Check17_14();
        break;
    case 19:
        if (EmptyHands()) {
            available = !roomActors->Check17_14();
        }
        break;
    case 20:
        if (roomActors->AtLocation(13, 44)) {
            available = true;
        }
        break;
    case 21:
        if (roomActors->AtLocation(36, 44)) {
            available = true;
        }
        break;
    case 22:
        if (roomActors->AtLocation(29, 44)) {
            available = true;
        }
        break;
    case 23:
        if (!roomActors->AtLocation(28, 160)) {
            available = true;
        }
        break;
    case 24:
        if (!roomActors->AtLocation(28, 164)) {
            available = true;
        }
        break;
    case 25:
        available = roomActors->Check20_12();
        break;
    case 26:
        available = roomActors->Check21_11();
        break;
    case 27:
        if (!roomActors->AtLocation(22, 47) && !roomActors->AtLocation(22, 75)) {
            available = true;
        }
        break;
    case 28:
#ifdef AWL_HOST
        if (roomActors->Check5_11() && gSaveGame->eventFlags.counters[65] < 2000 &&
#else
        if (roomActors->Check5_11() && Field<s32>(gSaveGame, 0x12298) < 2000 &&
#endif
            EmptyHands() && !EventFlag(44)) {
            available = true;
        }
        break;
    case 29:
        if (roomActors->AtLocation(29, 70)) {
            available = true;
        }
        break;
    case 30:
        if (ResidentMood(actor) > 60) {
            available = true;
        }
        break;
    case 31:
        available = roomActors->Check26_15();
        break;
    case 32:
        if (!roomActors->AtLocation(10, 45)) {
            available = true;
        }
        break;
    case 33:
#ifdef AWL_HOST
        if (gSaveGame->spouse != 3) {
#else
        if (Field<s32>(gSaveGame, 0x27E54) != 3) {
#endif
            available = true;
        }
        break;
    case 34:
        if (roomActors->AtLocation(14, 47) || roomActors->AtLocation(14, 75)) {
            available = true;
        }
        break;
    case 35:
        available = roomActors->Check6_16();
        break;
    case 36:
        if (!roomActors->AtLocation(28, 53)) {
            available = true;
        }
        break;
    case 37:
        if (!roomActors->AtLocation(19, 164)) {
            available = true;
        }
        break;
    case 38:
        if (roomActors->AtLocation(6, 53)) {
            available = true;
        }
        break;
    case 39:
        available = roomActors->Check30_17();
        break;
    case 40:
        if (roomActors->AtLocation(36, 47) || roomActors->AtLocation(36, 75)) {
            available = true;
        }
        break;
    case 41:
        available = roomActors->CheckSpouse();
        break;
    case 42:
        if (EmptyHands()) {
            available = roomActors->Check22_11();
        }
        break;
    case 43:
        if (EmptyHands()) {
            available = roomActors->Check23_11();
        }
        break;
    case 44:
        available = roomActors->Blocked(actor);
        break;
    case 45:
        CheckTopic(actor, 144, available);
        break;
    case 46:
        CheckTopic(actor, 145, available);
        break;
    case 47:
        CheckTopic(actor, 146, available);
        break;
    case 48:
        CheckTopic(actor, 147, available);
        break;
    case 49:
        CheckTopic(actor, 148, available);
        break;
    case 50:
        CheckTopic(actor, 149, available);
        break;
    case 51:
        CheckTopic(actor, 150, available);
        break;
    case 52:
        if (EmptyHands()) {
            available = true;
        }
        break;
    case 53:
#ifdef AWL_HOST
        if (gSaveGame->report.active) {
#else
        if (Field<u8>(gSaveGame, 0x14D35)) {
#endif
            available = true;
        }
        break;
    case 54:
        available = roomActors->Check13_19();
        break;
    case 55:
        CheckEvent(actor, 317, available);
        break;
    case 56:
        CheckEvent(actor, 318, available);
        break;
    case 57:
        CheckEvent(actor, 319, available);
        break;
    case 58:
        CheckEvent(actor, 320, available);
        break;
    case 59:
        CheckEvent(actor, 321, available);
        break;
    case 60:
        CheckEvent(actor, 322, available);
        break;
    default:
        available = false;
        break;
    }
    return available;
}

#ifndef AWL_HOST
#undef EmptyHands
#undef ResidentMood
#endif
