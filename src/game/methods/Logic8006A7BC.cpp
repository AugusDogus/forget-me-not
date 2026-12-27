#include "game/RoomGroup.h"
#include "game/Field.h"
#include "game/MapContacts.h"
#include "game/MapObject.h"
#include "game/VectorMath.h"
#include "game/RoomActors.h"
#ifdef AWL_HOST
#include "game/ResidentRoute.h"
#include "game/Scene.h"
#endif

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

#ifdef AWL_HOST
static inline bool ChangeAction(ResidentWalk* self, u32 flags) {
#else
static inline bool ChangeAction(void* self, u32 flags) {
#endif
    ActionEntryData value = emptyResidentActionEvent;
    value.entry.flag = 1;
    value.entry.data = defaultResidentActionData;
    ActionArgs args(value);
    if (flags & 0x800) {
#ifdef AWL_HOST
        Resident* resident = self->resident;
        ReplaceResidentAction(16, resident->priorityStorage, resident, &args);
#else
        u8* resident = Field<u8*>(self, 8);
        ReplaceResidentAction(16, resident + 0x2B8, resident, &args);
#endif
        return true;
    }
    return false;
}

#ifdef AWL_HOST
extern "C" {
void SetResidentPosition(Resident*, const Vec&, bool);
void SetResidentHeading(Resident*, const Vec&);
void UpdateResidentPlayerLookTarget(ResidentAction*);
void ApplyResidentStoppedMotion(ResidentAction*);
void ApplyResidentMovementMotion(ResidentWalk*);

bool UpdateResidentWaypointWalk(ResidentWalk* self, u32 flags) {
    if (ChangeAction(self, flags)) return true;
    Resident* actor = self->resident;
    WaypointPath* path = &self->path;
    if (actor->room != 1 && actor->room != gSceneController->currentMode) {
        if (actor->waypointCount) {
            SetResidentPosition(actor, actor->waypoints[actor->waypointCount - 1], true);
        }
        self->state = 2;
    }
    UpdateResidentActionEffects(actor, flags, -1);
    UpdateResidentPlayerLookTarget(self);
    if (!HasWaypointData(path) || self->state != 0) return false;

    const Vec from = path->position;
    AdvanceWaypointPath(path, flags & 0x600 ? 12000 : 1);
    const Vec to = path->position;
    ContactTarget target;
    bool contact = false;
    if (TryGetPathContactTarget(path, &target)) {
        contact = self->contact->Check(actor->room, &to, actor->id, &target);
    } else {
        self->contact->Remove();
    }
    Vec result;
    if (contact && !self->contact->Attached()) {
        result = from;
        ApplyResidentStoppedMotion(self);
    } else {
        ApplyResidentMovementMotion(self);
        if (contact) {
            result = to;
        } else {
            actor->object.Move(&result, &from, &to);
            if (actor->object.Contact() & 3) {
                StartWaypointPath(path, &result);
                SnapToWaypointPath(path);
                result = path->position;
            }
        }
    }
    StartWaypointPath(path, &result);
    SetResidentPosition(actor, result, false);
    SetResidentHeading(actor, *GetWaypointPathHeading(path));
    return false;
}
}
#else
struct MoveAction {
    u8 data[8];
    Resident* resident;
    u8 data0C[0x14];
    s32 state;
    u8 path[0x70];
    MapContact* contact;
};

extern "C" {
extern void* gSceneController;
void SetResidentPosition(Resident*, const Vec*, s32);
void SetResidentHeading(Resident*, const Vec*);
void UpdateResidentPlayerLookTarget(MoveAction*);
void ApplyResidentStoppedMotion(MoveAction*);
void ApplyResidentMovementMotion(MoveAction*);
void StartWaypointPath(void*, Vec*);
void AdvanceWaypointPath(void*, s32);
bool HasWaypointData(void*);
const Vec* GetWaypointPathPosition(void*);
const Vec* GetWaypointPathHeading(void*);
bool TryGetPathContactTarget(void*, ContactTarget*);
void SnapToWaypointPath(void*, f32);

s32 UpdateResidentWaypointWalk(MoveAction* self, u32 flags) {
    if (!ChangeAction(self, flags)) {
        Resident* actor = self->resident;
        if (actor->room != 1) {
            RoomId current = static_cast<RoomId>(Field<s32>(gSceneController, 0x68));
            if (actor->room != current) {
                u32 last = Field<u32>(actor, 0x148) - 1;
                SetResidentPosition(actor, &Field<Vec[32]>(actor, 0x358)[last], 1);
                self->state = 2;
            }
        }
        UpdateResidentActionEffects(self->resident, flags, -1);
        UpdateResidentPlayerLookTarget(self);
        if (HasWaypointData(self->path) && self->state == 0) {
            s32 id = self->resident->id;
            Vec from;
            CopyVector(&from, GetWaypointPathPosition(self->path));
            AdvanceWaypointPath(self->path, flags & 0x600 ? 12000 : 1);
            Vec to;
            CopyVector(&to, GetWaypointPathPosition(self->path));
            s32 mode = 2;
            ContactTarget target;
            if (TryGetPathContactTarget(self->path, &target)) {
                if (self->contact->Check(self->resident->room, &to, id, &target)) {
                    if (self->contact->Attached()) {
                        mode = 1;
                    } else {
                        mode = 0;
                    }
                }
            } else {
                self->contact->Remove();
            }
            Vec result;
            switch (mode) {
            case 0:
                CopyVector(&result, &from);
                ApplyResidentStoppedMotion(self);
                break;
            case 1:
                CopyVector(&result, &to);
                ApplyResidentMovementMotion(self);
                break;
            default:
                ApplyResidentMovementMotion(self);
                Field<MapObjectBase>(self->resident, 0xC0).Move(&result, &from, &to);
                if (Field<MapObjectBase>(self->resident, 0xC0).Contact() & 3) {
                    StartWaypointPath(self->path, &result);
                    SnapToWaypointPath(self->path, 0.0f);
                    CopyVector(&result, GetWaypointPathPosition(self->path));
                }
                break;
            }
            StartWaypointPath(self->path, &result);
            SetResidentPosition(self->resident, &result, 0);
            SetResidentHeading(self->resident, GetWaypointPathHeading(self->path));
        }
        return 0;
    }
    return 1;
}
}
#endif
