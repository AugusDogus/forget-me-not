#include "dolphin/mtx.h"
#include "game/FrameEvents.h"
#include "game/ChildStats.h"
#include "game/ResidentRecord.h"
#include "game/SaveDataManager.h"
#include "game/Virtual.h"

#ifdef AWL_HOST
#include "game/EventCharacter.h"
typedef Cast::Actor EventCharacter;
#else
struct EventCharacter : VirtualSlots<0x10, 0xB4> {
    virtual f32 GetSpeed() = 0;
    virtual void SetMotion(s32) = 0;

    u8 field14[0xD8 - 0x14];
    f32 speed;
    u8 fieldDC[0xF1 - 0xDC];
    u8 fieldF1;
    u8 fieldF2[0x164 - 0xF2];
    Vec points[8];
    u8 count;
    u8 field1C5[0x214 - 0x1C5];
    s32 mode;
};
#endif

extern "C" {
void UnsetGameTime(GameTime*);
void ClearResidentLocationHistory(ResidentRecord*);
void EnterEventActorState(EventCharacter*, s32);

void ResetDailyResidentRecord(ResidentRecord* self) {
    ClearResidentLocationHistory(self);
    self->greeted = 0;
    self->statTopic = 0;
    self->flags.Clear();
    self->dailyTalkCount = 0;
    s16 item = self->receivedItem;
    if (item != 0) {
        self->previousItem = item;
        self->receivedItem = 0;
        self->itemExpiry.ticks = gClock->ticks;
        self->itemExpiry.AddDays(3);
        return;
    }
    if (self->itemExpiry <= *gClock) {
        self->previousItem = 0;
        UnsetGameTime(&self->itemExpiry);
    }
}
}

void ResidentRecord::Transfer(void* out) {
    SaveStream* stream = static_cast<SaveStream*>(out);
    stream->Transfer(&taskType, sizeof(taskType));
    stream->Transfer(&mood, sizeof(mood));
    stream->Transfer(&energy, sizeof(energy));
    stream->Transfer(&introduced, sizeof(introduced));
    stream->Transfer(&greeted, sizeof(greeted));
    stream->Transfer(&statTopic, sizeof(statTopic));
    stream->Transfer(&savedValue, sizeof(savedValue));
    stream->Transfer(&talkCount, sizeof(talkCount));
    stream->Transfer(&dailyTalkCount, sizeof(dailyTalkCount));
    stream->Transfer(&field12, sizeof(field12));
    stream->Transfer(&field13, sizeof(field13));
    stream->Transfer(&previousItem, sizeof(previousItem));
    stream->Transfer(&receivedItem, sizeof(receivedItem));
    stream->Transfer(&elapsed, sizeof(elapsed));
    stream->Transfer(&duration, sizeof(duration));
    stream->Transfer(&minimum, sizeof(minimum));
    stream->Transfer(&dailySchedule, sizeof(dailySchedule));
    stream->Transfer(&scheduleStep, sizeof(scheduleStep));
    stream->Transfer(&location, sizeof(location));
    stream->Transfer(&previousLocation, sizeof(previousLocation));
    stream->Transfer(visited, sizeof(visited));
    stream->TransferInt(reinterpret_cast<s32*>(&itemExpiry.ticks));
    stream->TransferInt(reinterpret_cast<s32*>(&sleepTransition.ticks));
    stream->TransferInt(reinterpret_cast<s32*>(&scheduleStart.ticks));
    stream->TransferInt(reinterpret_cast<s32*>(&departure.ticks));
    stream->TransferBits(&flags);
    stream->TransferBits(&options);
}

extern "C" {
s32 SetSavedResidentTaskType(ResidentRecord* self, s32 taskType) {
    self->taskType = taskType;
    return self->taskType;
}

GameTime* SetResidentSleepTransitionTime(ResidentRecord* self, const GameTime& time) {
    self->sleepTransition.ticks = time.ticks;
    return &self->sleepTransition;
}

GameTime* SetResidentDepartureTime(ResidentRecord* self, const GameTime& time) {
    self->departure.ticks = time.ticks;
    return &self->departure;
}

GameTime* SetResidentScheduleStartTime(ResidentRecord* self, const GameTime& time) {
    self->scheduleStart.ticks = time.ticks;
    return &self->scheduleStart;
}
}

void ChildStats::Transfer(void* out) {
    SaveStream* stream = static_cast<SaveStream*>(out);
#ifdef AWL_HOST
    // Each skill occupies 16 bytes on the card. The last two are padding.
    _Static_assert(sizeof(ChildSkill) == 16 && __builtin_offsetof(ChildSkill, previousAbility) == 12,
                   "Child skill transfer layout");
    for (u32 i = 0; i < 6; ++i) {
        u16 padding = 0;
        stream->Transfer(&entries[i], sizeof(ChildSkill) - sizeof(padding));
        stream->Transfer(&padding, sizeof(padding));
    }
#else
    stream->Transfer(entries, sizeof(entries));
#endif
    stream->Transfer(&first, sizeof(first));
    stream->Transfer(&second, sizeof(second));
    stream->Transfer(&third, sizeof(third));
    stream->Transfer(&dailyChildInteractionCount, sizeof(dailyChildInteractionCount));
    stream->Transfer(&field68, sizeof(field68));
    stream->TransferBits(&flags);
}

extern "C" {
#ifdef AWL_HOST
void StartEventActorPath(Cast::Actor*, f32);

void StartEventActorPathAtScaledSpeed(EventCharacter* self, f32 scale) {
    StartEventActorPath(self, scale * self->Speed());
}
#else
void StartEventActorPathAtScaledSpeed(EventCharacter* self, f32 scale) {
    f32 speed = scale * self->GetSpeed();
    if (self->count && self->mode != 2) {
        self->speed = speed;
        EnterEventActorState(self, 2);
    }
}
#endif

void SetEventActorMotion(EventCharacter* self, s32 motion) {
    self->SetMotion(motion);
}

s32 PlayEventActorAction(EventCharacter* self, s32 action) {
#ifdef AWL_HOST
    self->suppress = false;
    self->Enter(4);
    self->Play(action, 1.0f);
    return 0;
#else
    self->fieldF1 = 0;
    EnterEventActorState(self, 4);
    return reinterpret_cast<Method2<0x10, 0x88, s32, s32, f32>*>(self)->Invoke(action, 1.0f);
#endif
}
}
