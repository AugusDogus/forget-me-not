#ifndef GAME_RESIDENT_RECORD_H
#define GAME_RESIDENT_RECORD_H

#include "game/GameTime.h"
#include "game/SaveRecord.h"
#include "game/RecordBits.h"

template <u32 N> struct ResidentBits : RecordBits {
    ResidentBits() : RecordBits(N, storage) {
        Clear();
    }

    virtual ~ResidentBits() {}

    u8 storage[N];
};

struct ResidentRecord : SaveRecord {
    ResidentRecord();
    virtual ~ResidentRecord();
    virtual void Transfer(void*);

    s16 id;
    s8 taskType;
    u8 mood;
    u32 energy;
    u8 introduced, greeted, statTopic, savedValue;
    u8 talkCount, dailyTalkCount, field12, field13;
    s16 previousItem, receivedItem;
    u32 elapsed, duration, minimum;
    u8 dailySchedule, scheduleStep, actionSequence, actionStep;
    s16 location, previousLocation;
    s16 visited[3];
    GameTime itemExpiry, sleepTransition, departure, scheduleStart;
    ResidentBits<154> flags;
    ResidentBits<1> options;

    void AssignProfile(s32 actor);
    u32 ProfileAt(s32 index) const;
    void ResetTimes();
    void Reset(u32);
    bool HasLocation(s32) const;

    u32 GetSavedProfileValue() const;
    u32 ProfileValue1() const;
    u32 ProfileValue30() const;
    u32 ProfileValue25() const;
    u32 ProfileValue22() const;
    u32 ProfileValue19() const;
    u32 ProfileValue26() const;
    u32 ProfileValue2() const;
    u32 ProfileValue3() const;
    u32 ProfileValue4() const;
    u32 ProfileValue5() const;
    u32 ProfileValue6() const;
    u32 ProfileValue7() const;
    u32 ProfileValue8() const;
    u32 ProfileValue9() const;
    u32 ProfileValue10() const;
    u32 ProfileValue11() const;
    u32 ProfileValue12() const;
    u32 ProfileValue13() const;
    u32 ProfileValue14() const;
    u32 ProfileValue15() const;
    u32 ProfileValue16() const;
    u32 ProfileValue17() const;
    u32 ProfileValue18() const;
    u32 ProfileValue20() const;
    u32 ProfileValue21() const;
    u32 ProfileValue23() const;
    u32 ProfileValue24() const;
    u32 ProfileValue27() const;
    u32 ProfileValue28() const;
    u32 ProfileValue29() const;
    u32 ProfileValue31() const;
    u32 ProfileValue32() const;
    u32 ProfileValue33() const;
    u32 ProfileValue34() const;
    u32 ProfileValue35() const;
    u32 ProfileValue36() const;
    u32 ProfileValue37() const;
    u32 ProfileValue38() const;
    u32 ProfileValue39() const;
    u32 ProfileValue40() const;
    u32 ProfileValue41() const;
    u32 ProfileValue42() const;
    u32 ProfileValue43() const;
    u32 ProfileValue44() const;
    u32 ProfileValue45() const;
    u32 ProfileValue46() const;
    u32 ProfileValue47() const;
    u32 ProfileValue48() const;
    u32 ProfileValue49() const;
    u32 ProfileValue50() const;
    u32 ProfileValue51() const;
    u32 ProfileValue52() const;
    u32 ProfileValue53() const;
    u32 ProfileValue54() const;
    u32 ProfileValue55() const;
    u32 ProfileValue56() const;
    u32 ProfileValue57() const;
    u32 ActorProfileValue() const;
    u32 GetSecondResidentTraitScore() const;
    u32 ConditionalProfileValue() const;
    u32 ActorDefaultA() const;
    u32 ActorDefaultB() const;
    u32 ProfileBonus60() const;
    u32 ProfileBonus50() const;
    u32 FirstChapterValue12() const;
    u32 FirstChapterValue13() const;
    u32 ProfileExcept2() const;
    u32 ProfileExcept3() const;
    u32 ProfileExcept4() const;
    u32 RecordValue49() const;
    u32 RecordValue50() const;
    u32 RecordValue51() const;
    u32 RecordValue52() const;
    u32 RecordValue53() const;
    u32 RecordValue54() const;
    u32 RecordValue55() const;
    u32 RecordValue56() const;
    u32 RecordValue57() const;
    u32 RecordValue58() const;
    u32 RecordValue59() const;
    u32 RecordValue60() const;
    u32 RecordValue61() const;
    u32 RecordValue62() const;
    u32 RecordValue63() const;
    u32 RecordValue64() const;
};

extern "C" {
s32 SetSavedResidentTaskType(ResidentRecord*, s32);
u32 SetResidentEnergy(ResidentRecord*, u32);
u8 SetResidentMood(ResidentRecord*, s32);
ResidentRecord* IncrementResidentTalkCount(ResidentRecord*);
s16 SetResidentReceivedItem(ResidentRecord*, s16);
void ResetDailyResidentRecord(ResidentRecord*);
}

#endif
