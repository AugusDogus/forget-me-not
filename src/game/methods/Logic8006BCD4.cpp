#include "game/Field.h"
#include "game/ResidentAction.h"
#include "game/ActorSpeed.h"
#include "game/Task.h"
#include "game/Room.h"
#include "game/FrameEvents.h"
#include "game/VectorMath.h"
#include "game/RoomActors.h"
#include "game/Directions.h"
#include "game/GameTime.h"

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
#include "game/ResidentRoomChange.h"

extern "C" {
extern const u8 residentClimbMotions[3];
extern Vec lbl_8024F32C;
const Vec* UpdateTurnDirection(void*);
void PlayResidentStateMotionAtSpeed(Resident*, s32, s32, f32);
void PlayResidentIndexedMotion(Resident*, s32, s32);
}

bool ResidentRoomChange::BeginFrame(u32 flags) {
    if (flags & 0x800) {
        ActionEntryData value = emptyResidentActionEvent;
        value.entry.flag = 0;
        value.entry.data = defaultResidentActionData;
        ActionArgs args(value);
        ReplaceResidentAction(16, resident->priorityStorage, resident, &args);
        return true;
    }
    UpdateResidentActionEffects(resident, flags, -1);
    if (state == Waiting && (flags & 0x600)) state = Complete;
    return false;
}

void ResidentRoomChange::StartWalk() {
    state = Walking;
    const f32 speed = ActorSpeed(resident->id).Get();
    SetWaypointPathData(&path, points, 2, speed);
    StartWaypointPath(&path, &resident->position);
    PlayResidentStateMotionAtSpeed(resident, 1, 0, speed);
}

void ResidentRoomChange::StartClimb() {
    const s32 index = resident->id == 22 ? 0 : resident->id == 23 ? 1 : 2;
    PlayResidentIndexedMotion(resident, residentClimbMotions[index], 0);
}

void ResidentRoomChange::StepMovement() {
    if (state == Walking) {
        AdvanceWaypointPath(&path, 1);
        SetResidentPosition(resident, path.position, false);
        SetResidentHeading(resident, *GetWaypointPathHeading(&path));
        if (IsWaypointPathFinished(&path)) state = Closing;
    } else if (state == Ascending || state == Descending) {
        const bool ascending = state == Ascending;
        Vec position = resident->position;
        position.y += ascending ? 0.1f : -0.1f;
        if (ascending ? position.y > points[1].y : position.y < points[1].y) {
            if (type == Entering) position = points[1];
            else position.y = points[1].y;
            if (ascending == (type == Entering)) PlayResidentStateMotion(resident, 0, 0);
            state = Closing;
        }
        SetResidentPosition(resident, position, false);
    }
}

extern "C" bool UpdateResidentRoomExit(ResidentRoomExit* self, u32 flags) {
    if (self->BeginFrame(flags)) return true;
    Resident* actor = self->resident;
    if (self->state != ResidentRoomChange::Waiting) {
        self->StepMovement();
        return false;
    }
    SetResidentHeading(actor, *UpdateTurnDirection(&self->facing));
    if (self->time > *gClock) return false;

    const s32 target = self->action.target;
    Vec* points = self->points;
    if (target == 13 || target == 81) {
        self->state = target == 13 ? ResidentRoomChange::Ascending : ResidentRoomChange::Descending;
        points[0] = target == 13 ? actor->position : lbl_8024F32C;
        points[1] = points[0];
        points[1].y += target == 13 ? 2.3f : -2.0f;
        actor->flags[3].Set();
        SetResidentPosition(actor, points[0], true);
        self->StartClimb();
    } else {
        const MapChangePoint other(MapChangePoint(target).record->link);
        points[0] = actor->position;
        Vec direction = other.record->direction;
        PSVECScale(&direction, &direction, target == 92 ? -1.0f : -2.0f);
        PSVECAdd(&points[0], &direction, &points[1]);
        points[0].y = points[1].y = 1.0f;
        self->StartWalk();
    }
    return false;
}

bool ResidentRoomChange::ProcessDoorEvents(u32 flags) {
    if (state == Opening) {
        if (flags & 0x600) {
            state = Complete;
            return false;
        }
        switch (Send(0x2E)) {
        case 0:
        case 1:
            state = Waiting;
            time = *gClock;
            time.AddSeconds(90);
            if (type == Entering) resident->flags[2].value = 0;
            return true;
        case 4:
            if (type == Entering) SetResidentPosition(resident, points[1], true);
            state = Complete;
            return true;
        }
    } else if (state == Closing) {
        CloseDoor();
        state = Complete;
    }
    return false;
}

extern "C" bool ProcessResidentRoomExitEvents(ResidentRoomExit* self, u32 flags) {
    return self->ProcessDoorEvents(flags);
}

Class_802A95D0::~Class_802A95D0() {
    resident->flags[2].value = 0;
    resident->flags[3].value = 0;
    PlayResidentStateMotion(resident, 0, 0);
}
#else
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
    u8 data18[8];
    s32 state;
    GameTime time;
    u8 path[0x70];
    Vec points[2];
    u8 facing[0x20];
};

extern "C" {
extern const u8 residentClimbMotions[3];
extern Vec lbl_8024F32C;
void SetResidentPosition(Resident*, const Vec*, s32);
void SetResidentHeading(Resident*, const Vec*);
const Vec* UpdateTurnDirection(void*);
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

static inline void CopyStart(Vec* dest, Vec source) {
    CopyVector(dest, &source);
}

static inline void EnableHeight(Resident* resident) {
    Field<PriorityMask>(resident, 0x15C)[3].Set();
}

static inline void StartClimb(ChangeActionState* self) {
    EnableHeight(self->resident);
    SetResidentPosition(self->resident, self->points, 1);
    Resident* actor = self->resident;
    s32 index = actor->id != 22 ? (actor->id != 23 ? 2 : 1) : 0;
    PlayResidentIndexedMotion(actor, residentClimbMotions[index], 0);
}

extern "C" s32 UpdateResidentRoomExit(ChangeActionState* self, u32 flags) {
    if (!ChangeAction(self, flags)) {
        UpdateResidentActionEffects(self->resident, flags, -1);
        switch (self->state) {
        case 1:
            if (flags & 0x600) {
                self->state = 4;
                break;
            }
            SetResidentHeading(self->resident, UpdateTurnDirection(self->facing));
            if (self->time <= *gClock) {
                s32 target = self->target;
                switch (target) {
                case 13:
                    self->state = 5;
                    CopyVector(&self->points[0], &Field<Vec>(self->resident, 0x4C));
                    CopyVector(&self->points[1], &self->points[0]);
                    self->points[1].y += 2.3f;
                    StartClimb(self);
                    break;
                case 81: {
                    self->state = 6;
                    CopyStart(&self->points[0], lbl_8024F32C);
                    CopyVector(&self->points[1], &self->points[0]);
                    self->points[1].y -= 2.0f;
                    StartClimb(self);
                    break;
                }
                default: {
                    self->state = 2;
                    CopyVector(&self->points[0], &Field<Vec>(self->resident, 0x4C));
                    const MapChangePoint& point = MapChangePoint(target);
                    MapChangePoint other(point.record->link);
                    f32 distance = target == 92 ? -1.0f : -2.0f;
                    Vec start = self->points[0];
                    Vec direction = other.record->direction;
                    PSVECScale(&direction, &direction, distance);
                    PSVECAdd(&start, &direction, &self->points[1]);
                    self->points[0].y = self->points[1].y = 1.0f;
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
                position.y = self->points[1].y;
                self->state = 3;
            }
            SetResidentPosition(self->resident, &position, 0);
            break;
        }
        case 6: {
            Vec position = Field<Vec>(self->resident, 0x4C);
            position.y -= 0.1f;
            if (position.y < self->points[1].y) {
                position.y = self->points[1].y;
                self->state = 3;
                PlayResidentStateMotion(self->resident, 0, 0);
            }
            SetResidentPosition(self->resident, &position, 0);
            break;
        }
        }
        return 0;
    }
    return 1;
}

struct ChangeEvent {
    s32 sender;
    s32 type;
    s32 command;
    s32 state;
    s32 actor;
    s32 target;
    s32 index;
    s32 object;
    Vec position;
    f32 angle;

    ChangeEvent(s32 source, s32 kind, s32 id)
        : sender(source), type(kind), command(0), state(0), actor(id), target(-1), index(-1),
          object(0), position(origin), angle(0.0f) {}

    virtual ~ChangeEvent() {}
};

extern "C" {
s32 SendActorMessage(const ChangeEvent&);
s32 ResolveEventActorId(s32 id);
}

extern "C" s32 ProcessResidentRoomExitEvents(void* self, u32 flags) {
    s32 object = MapChangePoint(Field<s32>(self, 0x14)).ObjectId();
    s32 sender = ResolveEventActorId(Field<Resident*>(self, 8)->id);
    s32& state = Field<s32>(self, 0x20);
    switch (state) {
    case 0:
        if (flags & 0x600) {
            state = 4;
            break;
        }
        switch (SendActorMessage(ChangeEvent(sender, 0x2E, object))) {
        case 0:
        case 1: {
            state = 1;
            GameTime& time = Field<GameTime>(self, 0x24);
            time = *gClock;
            time.AddSeconds(90);
            return 1;
        }
        case 4:
            state = 4;
            return 1;
        case 2:
        case 3:
            return 0;
        }
        break;
    case 3:
        SendActorMessage(ChangeEvent(sender, 0x2F, object));
        SendActorMessage(ChangeEvent(sender, 0x1B, object));
        state = 4;
        break;
    }
    return 0;
}

struct Class_802C11A8 {
    virtual ~Class_802C11A8();
    u8 data[0x84];
};

extern "C" void PlayResidentStateMotion(Resident*, s32, s32);

struct Class_802A95D0 : ResidentAction {
    virtual ~Class_802A95D0();
    bool Handle(u32 flags);
    bool Change(u32 flags);
    bool Interrupt(u32 flags);
    void Update();
    void Query(void* result);
    u8 data0C[0x14];
    GameTime time;
    Class_802C11A8 state;
};

Class_802A95D0::~Class_802A95D0() {
    Field<PriorityMask>(resident, 0x15C)[2].value = 0;
    Field<PriorityMask>(resident, 0x15C)[3].value = 0;
    PlayResidentStateMotion(resident, 0, 0);
}
#endif
