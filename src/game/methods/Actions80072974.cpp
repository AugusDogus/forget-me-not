#include "game/ChildStats.h"
#include "game/ResidentRecord.h"
#include "game/FieldActor.h"
#include "game/ResidentAction.h"
#include "game/RoomActors.h"

extern "C" {
s32 GetResidentTargetKind(const Resident*);
s32 ChooseResidentTargetIndex(Resident*, bool);
u32 ResidentProfileValue(const ResidentRecord*, s32);

static inline void QueryResidentTarget(const ResidentAction* action, TargetId* target, bool special) {
    s32 index = ChooseResidentTargetIndex(action->resident, special);
    target->kind = GetResidentTargetKind(action->resident);
    target->index = index;
}

void QueryEmptyResidentActionTarget(const ResidentAction* action, TargetId* target) {
    QueryResidentTarget(action, target, true);
}

void QueryResidentPartnerDialogueTarget(const ResidentAction* action, TargetId* target) {
    QueryResidentTarget(action, target, false);
}

void QueryResidentRoomPartnerSearchTarget(const ResidentAction* action, TargetId* target) {
    QueryResidentTarget(action, target, false);
}

void QueryResidentRoomEntryTarget(const ResidentAction* action, TargetId* target) {
    QueryResidentTarget(action, target, true);
}

void QueryResidentRoomExitTarget(const ResidentAction* action, TargetId* target) {
    QueryResidentTarget(action, target, true);
}

void QueryResidentWaypointWalkTarget(const ResidentAction* action, TargetId* target) {
    QueryResidentTarget(action, target, false);
}

void QueryResidentRouteSearchTarget(const ResidentAction* action, TargetId* target) {
    QueryResidentTarget(action, target, true);
}

void QueryResidentSequenceExitTarget(const ResidentAction* action, TargetId* target) {
    QueryResidentTarget(action, target, true);
}

void QueryResidentSequenceMotionTarget(const ResidentAction* action, TargetId* target) {
    QueryResidentTarget(action, target, false);
}

void QueryResidentSequenceTurnTarget(const ResidentAction* action, TargetId* target) {
    QueryResidentTarget(action, target, true);
}

void QueryResidentSequenceSelectionTarget(const ResidentAction* action, TargetId* target) {
    QueryResidentTarget(action, target, true);
}

void QueryResidentScriptActionTarget(const ResidentAction* action, TargetId* target) {
    QueryResidentTarget(action, target, true);
}

void QueryResidentSpeechTarget(const ResidentAction* action, TargetId* target) {
    QueryResidentTarget(action, target, false);
}

void QueryResidentFacingTarget(const ResidentAction* action, TargetId* target) {
    QueryResidentTarget(action, target, true);
}

void QueryResidentInteractionCheckTarget(const ResidentAction* action, TargetId* target) {
    QueryResidentTarget(action, target, true);
}

void QueryResidentTemporaryMotionTarget(const ResidentAction* action, TargetId* target) {
    QueryResidentTarget(action, target, true);
}

void QueryResidentPriorityOverrideTarget(const ResidentAction* action, TargetId* target) {
    QueryResidentTarget(action, target, true);
}

void QueryResidentReadyTransitionTarget(const ResidentAction* action, TargetId* target) {
    QueryResidentTarget(action, target, true);
}

void QueryResidentCompletionTransitionTarget(const ResidentAction* action, TargetId* target) {
    QueryResidentTarget(action, target, true);
}

void QueryResidentIdleActionTarget(const ResidentAction* action, TargetId* target) {
    QueryResidentTarget(action, target, false);
}

bool HasResidentActionTimerExpired(const ResidentRecord* save) {
    return save->duration <= save->elapsed;
}

bool HasResidentActionMinimumElapsed(const ResidentRecord* save) {
    return save->minimum <= save->elapsed;
}

u32 ChangeResidentValue(ResidentRecord* save, s32 index, s32 delta) {
    if (index == 0) {
        u8& profile = save->savedValue;
        s32 score = profile + delta;
        if (score < 0) {
            score = 0;
        }
        if (score > 100) {
            score = 100;
        }
        profile = static_cast<u8>(score);
    }
    return ResidentProfileValue(save, index);
}

u32 SetResidentEnergy(ResidentRecord* save, u32 energy) {
    u32& stored = save->energy;
    stored = energy;
    if (stored > 100000) {
        stored = 100000;
    }
    if (stored < 1) {
        stored = 1;
    }
    return stored;
}

u8 SetResidentMood(ResidentRecord* save, s32 mood) {
    u8& stored = save->mood;
    stored = mood;
    if (stored > 100) {
        stored = 100;
    }
    if (stored < 1) {
        stored = 1;
    }
    return stored;
}

ResidentRecord* ResetResidentActionTimer(ResidentRecord* save, u32 duration, u32 minimum) {
    save->elapsed = 0;
    save->duration = duration;
    save->minimum = minimum;
    return save;
}

s16 SetResidentLocation(ResidentRecord* save, s16 location) {
    save->location = location;
    return save->location;
}

s16 SetPreviousResidentLocation(ResidentRecord* save, s16 location) {
    save->previousLocation = location;
    return save->previousLocation;
}

ResidentRecord* IncrementResidentTalkCount(ResidentRecord* save) {
    u8& total = save->talkCount;
    if (total < 200) {
        u8& daily = save->dailyTalkCount;
        if (daily < 5) {
            ++daily;
            ++total;
        }
    }
    return save;
}

s16 SetResidentReceivedItem(ResidentRecord* save, s16 item) {
    save->receivedItem = item;
    return save->receivedItem;
}

u8 SetDailyChildInteractionCount(ChildStats* stats, u8 count) {
    u8& stored = stats->dailyChildInteractionCount;
    stored = count;
    if (stored > 9) {
        stored = 9;
    }
    return stored;
}
}

ChildSkill::ChildSkill()
    : ability(0), interest(0), abilityPoints(0), interestPoints(0), previousAbility(0) {}
