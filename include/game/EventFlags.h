#ifndef GAME_EVENT_FLAGS_H
#define GAME_EVENT_FLAGS_H

#include "game/SaveEntry.h"
#include "game/Task.h"

template <u32 bytes> struct EventBits : BitMask<bytes> {
    EventBits() {
        this->Clear();
    }

#ifdef AWL_HOST
    PriorityBit operator[](u32 index) {
        return PriorityBit(PackedArray::operator[](index));
    }
#else
    PriorityBit operator[](u32 index);
#endif

    void Set(u32 index, bool enabled = true) {
        (*this)[index].Assign(enabled);
    }

    bool Test(u32 index) const {
        return static_cast<u8>(this->Get(index) != 0);
    }
};

struct EventFlags : SaveEntry {
    enum { FlagGroupCount = 5, ResetCounterCount = 72, CounterCount = 128, SpouseChoice = 66 };

    EventFlags();
    virtual ~EventFlags();
    virtual void Serialize(void* stream);
    void Clear();

    EventBits<16> story;
    EventBits<128> completed;
    EventBits<64> active;
    s32 counters[CounterCount];
    EventBits<8> greetings;
    EventBits<4> pending;

private:
    typedef PackedArray EventFlags::* FlagMember;
    static const FlagMember groups[FlagGroupCount + 1];
};

extern "C" {
// Both range operations exclude the boundaries.
void ClearActiveEventFlagRange(EventFlags*, s32 beforeFirst, s32 end);
void IncrementEventCounterRange(EventFlags*, s32 beforeFirst, s32 end, bool includeZero);
void ResetScenePairEventFlags(EventFlags*);
void AdvanceDiaryEventFlags(EventFlags*);
void AdvanceChapterEventFlags(EventFlags*);
s32 CountPendingBirdHatches(const EventFlags*);
}

#endif
