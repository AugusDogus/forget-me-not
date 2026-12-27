#include "game/ResidentInteractions.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Random.h"
#include "game/ResidentTraits.h"
#include "game/RoomActors.h"

#ifdef AWL_HOST
#include "game/RuntimeState.h"
typedef Resident ScheduledResident;
#else
struct ScheduledResident : Resident {
    GameTime time;
};
#endif

#ifdef AWL_HOST
typedef ResidentPlaybackMode ResidentMode;
#else
struct ResidentMode {
    s32 mode;
    s32 variant;
    f32 time;
    s32 flags;
};
#endif

inline ResidentTraits::~ResidentTraits() {}

struct ResidentAction {
#ifndef AWL_HOST
    ResidentAction(const ResidentAction&);
#endif
    s32 value;
};

extern "C" {
#ifndef AWL_HOST
extern void* gRuntimeState;
#endif
extern u32 lbl_80346C20, lbl_80346C24;
extern u32 lbl_80346C28, lbl_80346C2C;
extern u32 lbl_80346C30, lbl_80346C34;
extern u32 lbl_80346C38, lbl_80346C3C;
extern u32 lbl_80346C40, lbl_80346C44;
bool IsChildPastFirstChapter(Resident*);
#ifdef AWL_HOST
void GetResidentMotionFlags(s32*, Resident*);
#else
ResidentAction GetResidentMotionFlags(Resident*);
#endif
TravelSave* GetResidentSave(Resident*);
#ifdef AWL_HOST
const s32* GetResidentActivity(Resident*);
#else
const s32* GetResidentTask(Resident*);
#endif
u32 ResidentProfileValue(const TravelSave*, s32);
void SetResidentMood(TravelSave*, s32);
s32 GetResidentMotionMoodDelta(const ResidentAction*);
void UpdateChildStatsFromActivity(Resident*);
s32 GetPairedActionChoice(u32);
s32 GetPairedActionProfileIndex(s32);
bool IsResidentMoodHigh(Resident*);
bool IsResidentMoodLow(Resident*);
s32 GetPairedActionFlags(s32);
ResidentMode BuildResidentModeWithExpression(const ResidentMode&, s32);
void SetResidentEnergy(TravelSave*, u32);
s32 GetResidentMotionEnergyDelta(const ResidentAction*);
bool UsesChildMotionTimer(const ResidentAction*);
f32 GetChildMotionTimerScale(TravelSave*);
#ifdef AWL_HOST
void ApplyResidentMotionMode(Resident*, const ResidentMode&, s32);

static inline void ApplyMode(Resident* self, const ResidentMode& command) {
    ApplyResidentMotionMode(self, command, 0);
}
#else
void* GetActiveResidentDisplay(void*);
void* AssignResidentMotionMode(void*, const ResidentMode*);
void PlayResidentVisualMotion(void*, s32, s32, s32, s32, s32);
void PlayBaseResidentStateMotionAtSpeed(void*, s32, s32, s32, s32, f32, s32);
void PlayIndexedActorMotion(void*, s32, s32, s32);
void PlayIndexedActorMotionAtSpeed(void*, s32, s32, s32, f32);
void SetActorDisplayExpression(void*, s32);

static inline void ApplyMode(Resident* self, const ResidentMode& command) {
    AssignResidentMotionMode(&self->mode, &command);
    void* actor = GetActiveResidentDisplay(self);
    if (actor != NULL) {
        switch (command.mode) {
        case 1:
            PlayResidentVisualMotion(actor, self->id, self->variant, Field<s32>(self, 0x12C), 0, self->state);
            break;
        case 2:
            PlayIndexedActorMotion(actor, self->id, Field<s32>(actor, 8), self->variant);
            break;
        case 3:
            PlayBaseResidentStateMotionAtSpeed(actor, self->id, self->variant, Field<s32>(self, 0x12C), 0,
                        Field<f32>(self, 0x128), self->state);
            break;
        case 4:
            PlayIndexedActorMotionAtSpeed(actor, self->id, Field<s32>(actor, 8), self->variant,
                        Field<f32>(self, 0x128));
            break;
        }
        SetActorDisplayExpression(actor, Field<s32>(self, 0x12C));
    }
}
#endif

static inline u32 Roll(const u32& low, const u32& high) {
    return low + NextRandom() % (high - low + 1);
}

static inline s32 DefaultChoice(Resident* self) {
    if (!IsResidentMoodHigh(self)) {
        bool low = IsResidentMoodLow(self);
        s32 choice = 2;
        if (!low) {
            choice = 0;
        }
        return choice;
    }
    return 1;
}

static inline void ApplyEnergyDelta(TravelSave* save, const ResidentAction& action) {
    u32 old = save->energy;
    SetResidentEnergy(save, old + GetResidentMotionEnergyDelta(&action));
}

void UpdateResidentActionEffects(ScheduledResident* self, u32 events, s32 other) {
    bool child = IsChildPastFirstChapter(self);
    bool paired = other != -1;
#ifdef AWL_HOST
    ResidentAction action;
    GetResidentMotionFlags(&action.value, self);
#else
    ResidentAction action(GetResidentMotionFlags(self));
#endif
    TravelSave* save = GetResidentSave(self);
#ifdef AWL_HOST
    if (*GetResidentActivity(self) != 1) {
#else
    if (*GetResidentTask(self) != 1) {
#endif
        if (events & 2) {
            s32 value = save->mood;
            if (paired) {
                s32 base = 1;
                if (value >= 1) {
                    base = value;
                }
                SetResidentMood(save, base + (static_cast<s32>(ResidentProfileValue(save, other)) - 50) / 10);
            } else {
                s32 delta = GetResidentMotionMoodDelta(&action);
                s32 baseline = ResidentTraits(self->id).Baseline();
                SetResidentMood(save, value + delta + (baseline - value) / 10);
            }
        }
        if (events & 4) {
            if (child) {
                UpdateChildStatsFromActivity(self);
            }
            GameClock* clock = gClock;
            if (self->time <= *clock) {
#ifdef AWL_HOST
                s32 index = GetPairedActionChoice(self->ResidentPlaybackMode::flags);
#else
                s32 index = GetPairedActionChoice(Field<u32>(self, 0x12C));
#endif
                s32 choice = 0;
                u32 minutes;
                if (paired) {
                    const u8* weights =
                        pairedActionProfiles[GetPairedActionProfileIndex(self->id)].weights[index];
                    u8 threshold = Roll(lbl_80346C20, lbl_80346C24);
                    u8 total = 0;
                    s32 i;
                    for (i = 0; i < PairedActionProfile::ChoiceCount; ++i) {
                        if (weights[i] != 0) {
                            total += weights[i];
                            if (total >= threshold) {
                                choice = i;
                                break;
                            }
                        }
                    }
                    switch (i) {
                    case 0:
                    case 1:
                    case 2:
                        minutes = Roll(lbl_80346C28, lbl_80346C2C);
                        break;
                    case 3:
                    case 4:
                    case 7:
                        minutes = Roll(lbl_80346C30, lbl_80346C34);
                        break;
                    case 5:
                    case 6:
                    case 8:
                    case 9:
                        minutes = Roll(lbl_80346C38, lbl_80346C3C);
                        break;
                    default:
                        minutes = Roll(lbl_80346C40, lbl_80346C44);
                        break;
                    }
                } else {
                    choice = DefaultChoice(self);
                    minutes = 1;
                }
                self->time.ticks = clock->ticks;
                self->time.AddMinutes(minutes);
#ifdef AWL_HOST
                ApplyMode(self, BuildResidentModeWithExpression(*self, GetPairedActionFlags(choice)));
#else
                ApplyMode(self, BuildResidentModeWithExpression(Field<ResidentMode>(self, 0x120), GetPairedActionFlags(choice)));
#endif
            }
        }
        ApplyEnergyDelta(save, action);
        if (child) {
            RoomActors* actors = roomActors;
#ifdef AWL_HOST
            u32& count = actors->childActionTicks;
#else
            u32& count = Field<u32>(actors, 0x8C);
#endif
            if (UsesChildMotionTimer(&action)) {
                f32 threshold = 450.0f * GetChildMotionTimerScale(save);
                count = count > threshold ? 0 : count + 1;
            } else {
                count = 0;
            }
#ifdef AWL_HOST
            gRuntimeState->field576 = count != 0;
#else
            Field<bool>(gRuntimeState, 0x576) = count != 0;
#endif
        }
    }
}
}
