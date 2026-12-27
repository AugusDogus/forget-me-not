#include "game/ResidentInteractions.h"
#include "game/Field.h"
#include "game/RoomActors.h"
#include "dolphin/mtx.h"
#include "game/FrameEvents.h"
#include "game/Task.h"
#ifdef AWL_HOST
#include "game/RuntimeState.h"
#endif

struct LocationList {
    LocationList(const LocationList&);

    virtual ~LocationList() {}

    u32 Count() const;
    s32 Get(u32 index) const;
    const void* data;
};

struct LocationInfo {
    explicit LocationInfo(s32 id);

    virtual ~LocationInfo() {}

    s32 Type() const;
    s32 Category() const;
    const void* data;
};

struct LocationScore {
    LocationScore();

    LocationScore(const LocationScore& other) : id(other.id), score(other.score) {}

    LocationScore(s32 id, u32 score) : id(id), score(score) {}

    s16 id;
    u16 score;
};

struct LocationScores {
    LocationScores() : count(0) {
        Clear();
    }

    virtual ~LocationScores() {}

    void Clear();
    void Append(const LocationScore&);
    void Sort(bool descending);

    u32 count;
    LocationScore scores[32];
};

struct LocationCandidates : LocationScores {
    virtual ~LocationCandidates() {}

    bool Collect(const LocationList&, ResidentSave*, u32 hour, bool type4);
};

extern "C" {
#ifndef AWL_HOST
extern void* gRuntimeState;
#endif
bool HasResidentLocation(ResidentSave*, s32);
u32 GetResidentLocationScore(ResidentSave*, s32);
}

bool LocationCandidates::Collect(const LocationList& list, ResidentSave* save, u32 hour,
                                 bool type4) {
#ifndef AWL_HOST
    void* state = gRuntimeState;
#endif
    for (u32 i = 0; i < list.Count(); ++i) {
        s32 id = list.Get(i);
        if (HasResidentLocation(save, id)) {
            continue;
        }
        LocationInfo info(id);
        if (info.Category() != 1 && info.Category() != 3) {
            continue;
        }
        if (type4) {
            if (info.Type() != 4) {
                continue;
            }
        } else if (info.Type() == 4) {
            continue;
        }
        switch (id) {
        case 0x2F:
            if (hour < 14) {
                continue;
            }
            break;
        case 0x2A:
        case 0x2B:
        case 0x2C:
        case 0x2D:
        case 0x3F:
        case 0x40:
        case 0x41:
        case 0x42:
        case 0x43:
        case 0x44:
        case 0x45:
            if (hour < 10 || hour > 20) {
                continue;
            }
            break;
        case 0x98:
#ifdef AWL_HOST
            if (!gRuntimeState->field3F1 && !gRuntimeState->field3F3) {
#else
            if (!Field<u8>(state, 0x3F1) && !Field<u8>(state, 0x3F3)) {
#endif
                continue;
            }
            break;
        }
        if (count < 32) {
            Append(LocationScore(id, GetResidentLocationScore(save, id)));
        }
    }
    return count != 0;
}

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

extern "C" {
void ApplyResidentMotionMode(Resident*, const ResidentMode&, s32);
ResidentMode BuildResidentIndexedMotionMode(const ResidentMode&, s32);
ResidentMode BuildResidentModeWithExpression(const ResidentMode&, s32);
ResidentMode BuildResidentModeWithSpeed(const ResidentMode&, f32);

void PlayResidentIndexedMotion(Resident* self, s32 variant, s32 flags) {
#ifdef AWL_HOST
    ApplyResidentMotionMode(self, BuildResidentIndexedMotionMode(*self, variant), flags);
#else
    ApplyResidentMotionMode(self, BuildResidentIndexedMotionMode(Field<ResidentMode>(self, 0x120), variant), flags);
#endif
}

void PlayResidentIndexedMotionAtSpeed(Resident* self, s32 variant, s32 flags, f32 time) {
#ifdef AWL_HOST
    ApplyResidentMotionMode(self, BuildResidentModeWithSpeed(BuildResidentIndexedMotionMode(*self, variant), time),
#else
    ApplyResidentMotionMode(self, BuildResidentModeWithSpeed(BuildResidentIndexedMotionMode(Field<ResidentMode>(self, 0x120), variant), time),
#endif
                flags);
}

void SetResidentMotionExpression(Resident* self, s32 modeFlags, s32 flags) {
#ifdef AWL_HOST
    ApplyResidentMotionMode(self, BuildResidentModeWithExpression(*self, modeFlags), flags);
#else
    ApplyResidentMotionMode(self, BuildResidentModeWithExpression(Field<ResidentMode>(self, 0x120), modeFlags), flags);
#endif
}
}

struct DisplayTransition {
    s32 state;
    Vec target;
    f32 progress;
};

extern "C" {
void* GetActiveResidentDisplay(Resident*);
void AimActorDisplayAtTarget(void*, const Vec*, f32);
void RelaxActorDisplayGaze(void*, f32);

void* UpdateResidentLookAt(Resident* self, u32 events) {
    void* display = GetActiveResidentDisplay(self);
    if (display) {
#ifdef AWL_HOST
        ResidentGaze& transition = self->gaze;
#else
        DisplayTransition& transition = Field<DisplayTransition>(self, 0x134);
#endif
        switch (transition.state) {
        case 1:
            AimActorDisplayAtTarget(display, &transition.target, transition.progress);
            if (transition.progress >= 1.0f) {
                transition.state = 2;
                transition.progress = 1.0f;
            } else {
                transition.progress += 0.1f;
            }
            break;
        case 3:
            RelaxActorDisplayGaze(display, 1.0f - transition.progress);
            if (transition.progress <= 0.0f) {
                transition.state = 0;
                transition.progress = 0.0f;
            } else {
                transition.progress -= 0.067f;
            }
            break;
        }
        return display;
    }
    return NULL;
}
}

extern "C" {
extern void* gDialogTask;
s32 GetResidentDialogueSlot(u32);
#ifdef AWL_HOST
#include "game/DialoguePrompt.h"
#else
s32 TryOpenDialogueWindow(void*, s32, s32, s32, s32, s32, s32, s32);
#endif

s32 StartResidentPartnerDialogue(Resident* self, bool alternate, s32 index) {
    void* manager;
    s32 slot = GetResidentDialogueSlot(self->id);
    if (slot != 0) {
        const ResidentDialog& dialog = residentDialogs[slot];
        const s32* lines = alternate ? dialog.alternate : dialog.normal;
        manager = gDialogTask;
#ifdef AWL_HOST
        self->flags[1].Set();
#else
        Field<PriorityMask>(self, 0x15C)[1].Set();
#endif
        gClock->running = false;
        return TryOpenDialogueWindow(manager, 0, dialog.group, lines[index], -1, 0x70, 0, 0);
    }
    return 0;
}
}
