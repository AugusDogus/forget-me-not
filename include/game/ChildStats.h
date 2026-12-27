#ifndef GAME_CHILD_STATS_H
#define GAME_CHILD_STATS_H

#include "game/RecordBits.h"
#include "game/SaveRecord.h"

struct ChildSkill {
    u16 ability;
    u16 interest;
    u32 abilityPoints;
    u32 interestPoints;
    u16 previousAbility;
    ChildSkill();
};

struct ChildFlag : PackedValue {
    ChildFlag(const PackedValue& bit) : PackedValue(bit) {}

    virtual ~ChildFlag() {}

    void Set(bool state = true) {
        value = state ? 1 : 0;
    }
};

struct ChildFlags : RecordBits {
    u8 storage[2];

    ChildFlag operator[](u32 index);

    ChildFlags() : RecordBits(sizeof(storage), storage) {
        Clear();
    }
};

struct ChildStats : SaveRecord {
    enum Skill { Ranching, Farming, Athletics, Music, Art, Scholarship };

    ChildSkill entries[6];
    u8 first;
    u8 second;
    u8 third;
    u8 dailyChildInteractionCount;
    u8 field68;
    ChildFlags flags;

    ChildStats();
    virtual ~ChildStats();
    virtual void Transfer(void*);

    u32 AthleticsAbility() const;
    u32 MusicAbility() const;
    u32 ArtAbility() const;
    u32 RanchingAbility() const;
    u32 FarmingAbility() const;
    u32 ScholarshipAbility() const;
    u32 AthleticsInterest() const;
    u32 MusicInterest() const;
    u32 ArtInterest() const;
    u32 RanchingInterest() const;
    u32 FarmingInterest() const;
    u32 ScholarshipInterest() const;
};

inline ChildStats::~ChildStats() {}

struct SkillLimit {
    u16 ability;
    u16 interest;
};

extern "C" {
extern SkillLimit childSkillLimits[3][6];
s32 GetChildSkillLimitTier();
u32 GetChildSkillAbility(const ChildStats*, s32 index);
u32 GetChildSkillInterest(const ChildStats*, s32 index);
u32 GetChildAbilityPoints(const ChildStats*, s32 index);
u32 GetChildInterestPoints(const ChildStats*, s32 index);
void SetChildSkillAbility(ChildStats*, s32 index, u32 value);
void SetChildSkillInterest(ChildStats*, s32 index, u32 value);
void SetChildAbilityPoints(ChildStats*, s32 index, u32 points);
void SetChildInterestPoints(ChildStats*, s32 index, u32 points);
u32 GetChildAbilityLimit(const ChildStats*, s32 index);
u32 GetChildSkillInterestLimit(const ChildStats*, s32 index);
bool IsChildSkillAbilityHigh(const ChildStats*, s32 index);
bool IsChildSkillInterestHigh(const ChildStats*, s32 index);
u8 SetDailyChildInteractionCount(ChildStats*, u8);
void UpdateDailyChildSkills(ChildStats*);
void UpdateChildSkillsForChapter(ChildStats*, u32 chapter);
}

#endif
