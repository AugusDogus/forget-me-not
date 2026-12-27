#include "dolphin/mtx.h"
#include "game/GameTime.h"
#include "game/ResidentGifts.h"
#include "game/ResidentMotion.h"
#include "game/ResidentTargetActions.h"
#include "game/ResidentTraits.h"

struct MotionRuleView {
    virtual ~MotionRuleView();
    const ResidentMotion::Rule* record;
    const ResidentMotion::Schedule* schedule;
};

struct MotionCommand {
    virtual ~MotionCommand();
    const void* record;
    const ResidentMotion::Schedule* schedule;
    s32 type;
    u32 count;
    u32 readerStorage[2];
};

struct MotionReader {
    virtual ~MotionReader();
    const MotionCommand* command;
};

struct MotionTarget {
    enum Type { None, Position, Actor };
    virtual ~MotionTarget();
    Type type;
    bool reverse;
    union {
        Vec position;
        s32 actor;
    };
};

struct MotionActionGroup {
    virtual ~MotionActionGroup();
    const ResidentMotion::ActionGroup* entry;
    const ResidentMotion::Schedule* schedule;

    bool Empty() const { return !entry || !schedule; }
};

struct MotionWeights;

struct TargetActions {
    virtual ~TargetActions();
    const ResidentTargetActions::Actions* records;
};

struct TargetActionRule {
    virtual ~TargetActionRule();
    const ResidentTargetActions::Rule* record;
};

struct TargetActionGroup;
struct TargetActionSet;

extern "C" {
u32 GetGameTimeDay(const GameTime*);
MotionTarget* InitEmptyMotionTarget(MotionTarget*);
MotionActionGroup* InitEmptyMotionActionGroup(MotionActionGroup*);
MotionWeights* InitEmptyMotionWeights(MotionWeights*);
MotionWeights* ConstructMotionWeights(MotionWeights*, u32 offset, u32 count,
                                     const ResidentMotion::Schedule*);
bool MatchesGiftPreferenceList(const ResidentProfiles::PreferenceView*, const u16*, s32);
TargetActionRule* InitTargetActionRule(TargetActionRule*, const ResidentTargetActions::Rule*);
TargetActionGroup* InitTargetActionGroup(TargetActionGroup*, const ResidentTargetActions::Group*);
TargetActionSet* InitTargetActionSet(TargetActionSet*, const u8* const*);

bool MotionRuleAllowsChapter(const MotionRuleView* self, u32 chapter) {
    return (self->record->chapterMask & (1u << chapter)) != 0;
}

bool MotionRuleHasFlag(const MotionRuleView* self, u32 bit) {
    return (self->record->flags & (1u << bit)) != 0;
}

bool IsMotionCommandEmpty(const MotionCommand* self) {
    return !self->record || !self->schedule || self->type == 0 || self->count == 0;
}

void GetDefaultMotionDestination(MotionTarget* out) {
    InitEmptyMotionTarget(out);
}

void GetDefaultMotionWeights(MotionWeights* out) {
    InitEmptyMotionWeights(out);
}

void GetDefaultMotionActionGroup(MotionActionGroup* out) {
    InitEmptyMotionActionGroup(out);
}

u16 ReadMoveCommandMinDuration(const MotionReader* self) {
    return static_cast<const ResidentMotion::Move*>(self->command->record)->minDuration;
}

u16 ReadMoveCommandMaxDuration(const MotionReader* self) {
    return static_cast<const ResidentMotion::Move*>(self->command->record)->maxDuration;
}

u8 ReadMoveCommandInterval(const MotionReader* self) {
    return static_cast<const ResidentMotion::Move*>(self->command->record)->interval;
}

void ReadMoveCommandWeights(MotionWeights* out, MotionReader* self) {
    const MotionCommand* command = self->command;
    const ResidentMotion::Move* move = static_cast<const ResidentMotion::Move*>(command->record);
    ConstructMotionWeights(out, move->weights, command->count, command->schedule);
}

void ReadBranchCommandWeights(MotionWeights* out, MotionReader* self, s32 branch) {
    const MotionCommand* command = self->command;
    const ResidentMotion::Branch* record = static_cast<const ResidentMotion::Branch*>(command->record);
    u16 offset = branch == 1 ? record->alternateWeights : record->weights;
    ConstructMotionWeights(out, offset, command->count, command->schedule);
}

void ReadTargetCommandWeights(MotionWeights* out, MotionReader* self) {
    const MotionCommand* command = self->command;
    const ResidentMotion::Target* target = static_cast<const ResidentMotion::Target*>(command->record);
    ConstructMotionWeights(out, target->weights, command->count, command->schedule);
}

s32 GetMotionTargetLocation(const MotionTarget* self) {
    if (self->type == MotionTarget::Actor) {
        return self->actor;
    }
    return 0;
}

bool IsMotionActionGroupEmpty(const MotionActionGroup* self) {
    return self->Empty();
}

void GetMotionGroupWeights(MotionWeights* out, MotionActionGroup* group) {
    const ResidentMotion::ActionGroup* entry = group->entry;
    if (!group->Empty()) {
        ConstructMotionWeights(out, entry->weights, entry->count, group->schedule);
        return;
    }
    InitEmptyMotionWeights(out);
}

bool IsResidentScheduledDay(const ResidentTraits* self, const GameTime* time) {
    return (self->data->scheduledDays & (u16)(1u << GetGameTimeDay(time))) != 0;
}

bool HasGiftPreferenceTrait(ResidentProfiles::PreferenceView* self, s32 trait) {
    return (self->record->traitMask & (1u << trait)) != 0;
}

bool MatchesFirstGiftPreferenceList(ResidentProfiles::PreferenceView* self, s32 item) {
    return MatchesGiftPreferenceList(self, self->record->lists[0], item);
}

bool MatchesSecondGiftPreferenceList(ResidentProfiles::PreferenceView* self, s32 item) {
    return MatchesGiftPreferenceList(self, self->record->lists[1], item);
}

bool MatchesThirdGiftPreferenceList(ResidentProfiles::PreferenceView* self, s32 item) {
    return MatchesGiftPreferenceList(self, self->record->lists[2], item);
}

bool MatchesFourthGiftPreferenceList(ResidentProfiles::PreferenceView* self, s32 item) {
    return MatchesGiftPreferenceList(self, self->record->lists[3], item);
}

void GetTargetActionRule(TargetActionRule* out, TargetActions* self, u32 index) {
    const ResidentTargetActions::Actions* actions = self->records;
    InitTargetActionRule(out, index < actions->ruleCount ? &actions->rules[index] : NULL);
}

void GetTargetActionGroup(TargetActionGroup* out, TargetActions* self, u32 index) {
    const ResidentTargetActions::Actions* actions = self->records;
    InitTargetActionGroup(out, index < actions->groupCount ? &actions->groups[index] : NULL);
}

void GetTargetActionSet(TargetActionSet* out, TargetActions* self, u32 index) {
    const ResidentTargetActions::Actions* actions = self->records;
    InitTargetActionSet(out, index < actions->setCount ? &actions->sets[index] : NULL);
}

bool TargetActionRuleAllowsChapter(const TargetActionRule* self, u32 chapter) {
    const ResidentTargetActions::Rule* rule = self->record;
    if (rule) {
        return (rule->chapters & (1u << chapter)) != 0;
    }
    return false;
}

u8 GetTargetActionCondition(const TargetActionRule* self) {
    if (self->record) {
        return self->record->condition;
    }
    return 0;
}

u16 GetTargetActionFirstDuration(const TargetActionRule* self) {
    if (self->record) {
        return self->record->firstDuration;
    }
    return 0;
}

u16 GetTargetActionMode(const TargetActionRule* self) {
    if (self->record) {
        return self->record->mode;
    }
    return 0;
}

u16 GetTargetActionSecondDuration(const TargetActionRule* self) {
    if (self->record) {
        return self->record->secondDuration;
    }
    return 0;
}

s16 GetTargetActionGroupIndex(const TargetActionRule* self) {
    if (self->record) {
        return self->record->group;
    }
    return -1;
}
}
