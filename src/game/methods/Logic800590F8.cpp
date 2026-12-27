#include "game/Directions.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/MapContacts.h"
#include "game/MapObject.h"
#include "game/RoomActors.h"
#include "game/Task.h"
#include "game/Virtual.h"

struct EventSource {
    virtual ~EventSource() {}

    virtual s32 Handle(void*);
};

struct ActorEvents : EventSource {
    ActorEvents() : first(-1), second(-1), third(-1) {}

    virtual ~ActorEvents() {}

    virtual void Query(void*);
    s32 first;
    s32 second;
    s32 third;
};

template <int N> struct ActorLink : ListNode<ActorLink<N> >, virtual ActorEvents {
    virtual ~ActorLink();
};

struct ActorBase : ActorLink<0>, ActorLink<1>, ActorLink<2> {
    ActorBase(s32 id, s32 kind, s32 flags);
    virtual ~ActorBase();
    u8 field48[4];
    Vec position;
    Vec heading;
    s32 room;
    f32 cosAngle;
    f32 radiusSquared;
};

struct ActorFlags : BitMask<1> {
    ActorFlags() {
        Clear();
    }

    PriorityBit operator[](u32 index);
};

struct ActorMode {
    ActorMode(s32 variant, s32 flags);
    s32 mode;
    s32 variant;
    f32 time;
    s32 flags;
};

struct ResidentActor;

struct ResidentMapObject : MapObjectBase {
    ResidentMapObject() : pose(NULL) {}

    ~ResidentMapObject() {}

    void Attach();
    void Detach();
    s32 Kind();
    Vec* Position();
    Vec* Heading();
    void Matrices(Mtx world, Mtx inv);

    ResidentActor* pose;
};

struct ResidentActor : ActorBase, Task {
    ResidentActor(s32 actor, s32 arg);
    virtual ~ResidentActor();
    virtual s32 BeginUpdate(u32 events);
    virtual s32 EndUpdate(u32 events);
    virtual s32 Tick(u32 events);
    virtual s32 LateUpdate(u32 events);
    virtual s32 Draw(u32 events);
    virtual s32 Handle(void* event);
    virtual void Query(void* result);

    s32 id;
    ResidentMapObject object;
    MapContact contact;
    ActorMode mode;
    s32 state;
    s32 targetMode;
    Vec target;
    f32 speed;
    s32 field148;
    u32 history;
    s32 location;
    GameTime time;
    ActorFlags flags;
    u8 action[0x360];
};

struct ResidentDisplay : VirtualSlots<0, 0x10> {
    virtual void Update(const Vec&, const Vec&, Vec, Vec, f32) = 0;
};

// This table shares the read-only pool with the display vectors below.
static const s32 residentData[23] = {3, 2, 7, 3, 1, 2, 2, 3, 3, 2, 2, 2,
                                     3, 3, 2, 3, 3, 7, 7, 1, 0, 0, 0};

extern "C" {
extern u8* gEventManager;
extern void* gSceneController;
bool IsActorControlledByEvent(void*, s32);
ResidentDisplay* UpdateResidentLookAt(ResidentActor*, u32);
Vec GetResidentModelPosition(ResidentActor*);
void SetResidentRoomAndPosition(ResidentActor*, s32, const Vec&, bool);
bool CheckActorDisplayVisibility(ResidentDisplay*, const Vec&, Vec, Vec);
s32 GetResidentHeldItem(RoomActors*, s32);
s32 SelectResidentHeldItem(s32, s32, s32);
void ClearMotionChildAttachment(void*);
void ClearResidentHeldItem(RoomActors*, s32);
s32 TryAssignResidentHeldItem(RoomActors*, s32, s32);
void SetActorDisplayHeldItem(ResidentDisplay*, s32);
void ApplyResidentMotionMode(ResidentActor*, ActorMode*, s32);
const s32* GetResidentTask(ResidentActor*);
void SetResidentMotionExpression(ResidentActor*, s32, s32);
}

s32 ResidentActor::LateUpdate(u32 events) {
    RoomActors* actors = roomActors;
    const Vec* activePosition;
    if (!IsActorControlledByEvent(gEventManager + 0x60, id)) {
        ResidentDisplay* display = UpdateResidentLookAt(this, events);
        if (display != NULL) {
            s32 roomId = room;
            const Vec point = flags[4].value ? GetResidentModelPosition(this) : position;
            if (roomId == Field<s32>(gSceneController, 0x68)) {
                if (!actors->AtLocation(id, 0xA5)) {
                    SetResidentRoomAndPosition(this, roomId, point, false);
                    bool visible = !flags[2].value;
                    Field<u8>(display, 0x15D) = visible;
                    activePosition = &position;
                    const Vec minimum = {-1.0f, 0.0f, -1.0f};
                    const Vec maximum = {1.0f, 2.0f, 1.0f};
                    if (CheckActorDisplayVisibility(display, *activePosition, minimum, maximum)) {
                        s32 previous = GetResidentHeldItem(actors, id);
                        bool ignoreVariant = mode.mode == 1 || mode.mode == 3;
                        s32 variant = !ignoreVariant ? mode.variant : -1;
                        s32 next = SelectResidentHeldItem(id, variant, previous);
                        if (previous != next) {
                            ClearMotionChildAttachment(&Field<u8>(display, 0x54));
                            ClearResidentHeldItem(actors, id);
                            if (next != 0) {
                                SetActorDisplayHeldItem(display, TryAssignResidentHeldItem(actors, id, next));
                                ApplyResidentMotionMode(this, &mode, 1);
                            }
                        }
                        if (visible) {
                            if (*GetResidentTask(this) == 1) {
                                SetResidentMotionExpression(this, 0x18, 0);
                            }
                            const Vec offset = {0.0f, 0.0f, 0.0f};
                            const Vec scale = {-1.0f, -1.0f, -1.0f};
                            display->Update(*activePosition, heading, offset, scale, 0.0f);
                            gTasks->DrawQueue::Register(this, 0x2003);
                        }
                        flags[0].Set();
                        return 0;
                    }
                }
            } else if (GetResidentHeldItem(actors, id) != 0) {
                ClearMotionChildAttachment(&Field<u8>(display, 0x54));
                ClearResidentHeldItem(actors, id);
                ApplyResidentMotionMode(this, &mode, 1);
            }
        }
    } else if (GetResidentHeldItem(actors, id) != 0) {
        ClearResidentHeldItem(actors, id);
    }
    flags[0].value = 0;
    return 0;
}
