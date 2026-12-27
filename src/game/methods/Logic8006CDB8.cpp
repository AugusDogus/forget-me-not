#include "game/Field.h"
#include "game/ActorSpeed.h"
#include "game/FrameEvents.h"
#include "game/VectorMath.h"
#include "game/RoomActors.h"

#ifdef AWL_HOST
#include "game/ResidentRoomChange.h"
extern "C" bool UpdateResidentRoomEntry(ResidentRoomEntry* self, u32 flags) {
    if (self->BeginFrame(flags)) return true;
    if (self->state == ResidentRoomChange::Waiting && self->time <= *gClock) {
        if (self->action.target == 13 || self->action.target == 81) {
            self->StartClimb();
            self->state = self->action.target == 13 ? ResidentRoomChange::Ascending : ResidentRoomChange::Descending;
        } else {
            self->StartWalk();
        }
    } else {
        self->StepMovement();
    }
    return false;
}
#else
struct ActionData {
    s32 kind;
    s32 values[3];
};

struct ActionEntry {
    u8 flag;
    ActionData data;
};

union ActionEntryData {
    ActionEntry entry;
    u32 words[5];
};

struct ActionArgs {
    s32 type;
    ActionEntry entry;

    explicit ActionArgs(const ActionEntryData& data) : type(9) {
        ActionEntryData local = data;
        entry = local.entry;
    }
};

extern "C" {
void* ReplaceResidentAction(s32, void*, void*, void*);
extern const ActionEntryData emptyResidentActionEvent;
extern const ActionData defaultResidentActionData;
void UpdateResidentActionEffects(void*, s32, s32);
}

static inline bool ChangeAction(void* self, u32 flags) {
    ActionEntryData value = emptyResidentActionEvent;
    value.entry.flag = 0;
    value.entry.data = defaultResidentActionData;
    ActionArgs args(value);
    if (flags & 0x800) {
        u8* resident = Field<u8*>(self, 8);
        ReplaceResidentAction(16, resident + 0x2B8, resident, &args);
        return true;
    }
    return false;
}

struct ChangeActionState {
    u8 header[8];
    Resident* resident;
    u8 data0C[8];
    s32 target;
    u8 data18[4];
    s32 state;
    GameTime time;
    u8 path[0x70];
    Vec points[2];
};

extern "C" {
extern const u8 residentClimbMotions[3];
void SetResidentPosition(Resident*, const Vec*, s32);
void SetResidentHeading(Resident*, const Vec*);
void PlayResidentStateMotion(Resident*, s32, s32);
void PlayResidentStateMotionAtSpeed(Resident*, s32, s32, f32);
void PlayResidentIndexedMotion(Resident*, s32, s32);
void SetWaypointPathData(void*, Vec*, u32, f32);
void StartWaypointPath(void*, Vec*);
void AdvanceWaypointPath(void*, s32);
bool IsWaypointPathFinished(void*);
const Vec* GetWaypointPathPosition(void*);
const Vec* GetWaypointPathHeading(void*);
}

static inline void StartClimb(ChangeActionState* self) {
    Resident* actor = self->resident;
    s32 index = actor->id != 22 ? (actor->id != 23 ? 2 : 1) : 0;
    PlayResidentIndexedMotion(actor, residentClimbMotions[index], 0);
}

extern "C" s32 UpdateResidentRoomEntry(ChangeActionState* self, u32 flags) {
    if (!ChangeAction(self, flags)) {
        UpdateResidentActionEffects(self->resident, flags, -1);
        switch (self->state) {
        case 1:
            if (flags & 0x600) {
                self->state = 4;
                break;
            }
            if (self->time <= *gClock) {
                switch (self->target) {
                case 13:
                    StartClimb(self);
                    self->state = 5;
                    break;
                case 81:
                    StartClimb(self);
                    self->state = 6;
                    break;
                default: {
                    self->state = 2;
                    f32 speed = ActorSpeed(self->resident->id).Get();
                    SetWaypointPathData(self->path, self->points, 2, speed);
                    StartWaypointPath(self->path, &Field<Vec>(self->resident, 0x4C));
                    PlayResidentStateMotionAtSpeed(self->resident, 1, 0, speed);
                    break;
                }
                }
            }
            break;
        case 2:
            AdvanceWaypointPath(self->path, 1);
            SetResidentPosition(self->resident, GetWaypointPathPosition(self->path), 0);
            SetResidentHeading(self->resident, GetWaypointPathHeading(self->path));
            if (IsWaypointPathFinished(self->path)) {
                self->state = 3;
            }
            break;
        case 5: {
            Vec position = Field<Vec>(self->resident, 0x4C);
            position.y += 0.1f;
            if (position.y > self->points[1].y) {
                CopyVector(&position, &self->points[1]);
                PlayResidentStateMotion(self->resident, 0, 0);
                self->state = 3;
            }
            SetResidentPosition(self->resident, &position, 0);
            break;
        }
        case 6: {
            Vec position = Field<Vec>(self->resident, 0x4C);
            position.y -= 0.1f;
            if (position.y < self->points[1].y) {
                CopyVector(&position, &self->points[1]);
                self->state = 3;
            }
            SetResidentPosition(self->resident, &position, 0);
            break;
        }
        }
        return 0;
    }
    return 1;
}
#endif
