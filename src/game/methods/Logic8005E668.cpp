#include "game/ActorModel.h"
#include "game/Directions.h"
#include "game/Field.h"
#include "game/RoomActors.h"
#include "game/SavedPositions.h"
#include "game/Task.h"
#include "game/VectorMath.h"
#include "dolphin/types.h"
#ifdef AWL_HOST
#include "game/ResidentSlot.h"
#endif

extern "C" {
extern void* gResidentManager;
f32 GetCharacterEyeHeight(s32);
void* FindSelectedResidentModel(void*, s32, s32);
void RelaxActorDisplayGaze(void*, f32);

bool SetResidentPresetRouteActive(Resident*, u32 index, bool enabled) {
#ifdef AWL_HOST
    BitMask<1>& flags = roomActors->groups;
#else
    PriorityMask& flags = Field<PriorityMask>(roomActors, 0xC4);
#endif
    flags[index].value = enabled ? 1 : 0;
    return flags[index].value != 0;
}

void StartResidentLookAt(Resident* self, s32 id) {
    if (id != -1) {
#ifdef AWL_HOST
        Vec& target = self->gaze.target;
#else
        Vec& target = Field<Vec>(self, 0x138);
#endif
        CopyVector(&target, &gSaveGame->positions[id]);
        target.y += GetCharacterEyeHeight(id);
#ifdef AWL_HOST
        self->gaze.state = 1;
#else
        Field<s32>(self, 0x134) = 1;
#endif
    }
}

#ifdef AWL_HOST
ResidentSlot* GetActiveResidentDisplay(Resident*);

static inline ResidentSlot* ActiveDisplay(Resident* self) {
    return GetActiveResidentDisplay(self);
}
#else
static inline void* ActiveDisplay(Resident* self) {
    void* display = FindSelectedResidentModel(gResidentManager, self->id, 1);
    u8 active = 0;
    if (display) {
        active = Field<u8>(display, 0xC);
    }
    return active ? display : NULL;
}
#endif

void ResetResidentLookAt(Resident* self) {
#ifdef AWL_HOST
    self->gaze = ResidentGaze();
#else
    Field<s32>(self, 0x134) = 0;
    Field<f32>(self, 0x144) = 0.0f;
    CopyVector(&Field<Vec>(self, 0x138), &origin);
#endif
    void* display = ActiveDisplay(self);
    if (display) {
        RelaxActorDisplayGaze(display, 1.0f);
    }
}

Vec GetResidentModelPosition(Resident* self) {
    void* display = ActiveDisplay(self);
    if (display) {
#ifdef AWL_HOST
        ActorModel* model = static_cast<ResidentSlot*>(display)->resources.model;
#else
        ActorModel* model = Field<ActorModel*>(display, 0x14);
#endif
        if (model) {
            Mtx matrix;
            model->WorldMatrix(matrix);
            Vec point = {0.0f, 0.0f, 0.0f};
            point.x = matrix[0][3];
            point.y = matrix[1][3];
            point.z = matrix[2][3];
            return point;
        }
    }
    return origin;
}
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
void* __memcpy(void*, const void*, u32);
s32 SelectResidentPlaybackMode(s32, bool, bool, bool);

static inline ResidentMode CopyMode(const ResidentMode& mode) {
    return mode;
}

ResidentMode CopyResidentMotionMode(const ResidentMode* self) {
    return CopyMode(*self);
}

void ConstructResidentMotionModeCopy(ResidentMode* self, const ResidentMode& data) {
    __memcpy(self, &data, sizeof(ResidentMode));
}

ResidentMode MakeResidentStateMotion(s32 variant, s32 flags) {
    ResidentMode result = {1, 0, 0.0f, 0};
    result.variant = variant;
    result.flags = flags;
    return CopyMode(result);
}

ResidentMode MakeIndexedResidentMotion(s32 variant, s32 flags) {
    ResidentMode result = {2, 0, 0.0f, 0};
    result.variant = variant;
    result.flags = flags;
    return CopyMode(result);
}

// Timed counterparts of modes 1 and 2. Both defaults survive in read-only data.
extern const ResidentMode timedModeDefaults[2] = {
    {3, 0, 0.0f, 0},
    {4, 0, 0.0f, 0},
};

ResidentMode BuildResidentStateMotionMode(const ResidentMode& current, s32 variant) {
    ResidentMode result = {0, 0, 0.0f, 0};
    result.mode = SelectResidentPlaybackMode(current.mode, true, false, false);
    result.variant = variant;
    result.time = current.time;
    result.flags = current.flags;
    return CopyMode(result);
}

ResidentMode BuildResidentIndexedMotionMode(const ResidentMode& current, s32 variant) {
    ResidentMode result = {0, 0, 0.0f, 0};
    result.mode = SelectResidentPlaybackMode(current.mode, false, true, false);
    result.variant = variant;
    result.time = current.time;
    result.flags = current.flags;
    return CopyMode(result);
}

ResidentMode BuildResidentModeWithSpeed(const ResidentMode& current, f32 time) {
    ResidentMode result = {0, 0, 0.0f, 0};
    result.mode = SelectResidentPlaybackMode(current.mode, false, false, true);
    result.variant = current.variant;
    result.time = time;
    result.flags = current.flags;
    return CopyMode(result);
}

ResidentMode BuildResidentModeWithExpression(const ResidentMode& current, s32 flags) {
    ResidentMode result = {0, 0, 0.0f, 0};
    result.mode = current.mode;
    result.variant = current.variant;
    result.time = current.time;
    result.flags = flags;
    return CopyMode(result);
}

s32 SelectResidentPlaybackMode(s32 mode, bool first, bool second, bool timed) {
    switch (mode) {
    case 1:
    case 3:
        if (second) {
            mode = 2;
            if (timed) {
                mode = 4;
            }
        } else {
            mode = 1;
            if (timed) {
                mode = 3;
            }
        }
        break;
    case 2:
    case 4:
        if (first) {
            mode = 1;
            if (timed) {
                mode = 3;
            }
        } else {
            mode = 2;
            if (timed) {
                mode = 4;
            }
        }
        break;
    }
    return mode;
}
}
