#include "game/ActorTarget.h"
#include "game/Point2.h"
#include "dolphin/mtx.h"
#include "game/List.h"
#include "game/Directions.h"

extern "C" {
s32 GetActorApproachSide(const Vec* point, const Vec* target, const Vec* heading) {
    if (heading->x == 0.0f && heading->y == 0.0f && heading->z == 0.0f) {
        return 4;
    }
    Vec delta;
    PSVECSubtract(target, point, &delta);
    delta.y = 0.0f;
    if (PSVECMag(&delta) == 0.0f) {
        return 0;
    }
    PSVECNormalize(&delta, &delta);

    Vec forward;
    forward.x = heading->x;
    forward.y = heading->y;
    forward.z = heading->z;
    forward.y = 0.0f;
    if (PSVECMag(&forward) == 0.0f) {
        return 0;
    }
    PSVECNormalize(&forward, &forward);
    f32 dot = PSVECDotProduct(&delta, &forward);
    if (dot <= -0.70710678f) {
        return 0;
    }
    if (dot >= 0.70710678f) {
        return 1;
    }
    Point2 start;
    Point2 end;
    Point2 direction;
    {
        Point2 projected = {point->z, point->x};
        start = projected;
    }
    {
        Point2 projected = {target->z, target->x};
        end = projected;
    }
    {
        Point2 projected = {heading->z, heading->x};
        direction = projected;
    }
    s32 side = ClassifyDirectionSide2D(&start, &end, &direction);
    if (side == 0) {
        return 2;
    }
    s32 result = 0;
    if (side == 1) {
        result = 3;
    }
    return result;
}
}

extern "C" f64 cos(f64);
extern const f32 lbl_80349E88; // 45 degrees in radians
extern const f32 lbl_80349E8C; // 3.0f

struct TargetId {
    s32 kind;
    s32 index;
};

template <class T> struct GroupList : IntrusiveList<T> {};

struct ItemMessage;

struct EventTarget {
    virtual ~EventTarget() {}

    virtual s32 Receive(ItemMessage*);
};

struct ActorId : EventTarget, ActorIdentity {
    ActorId() { group = type = id = -1; }

    virtual ~ActorId() {}

    virtual void GetTarget(TargetId*);
};

struct ItemGroup;

template <> inline void ListNode<ItemGroup>::Detach() {
    ListNode* left = prev;
    ListNode* right = next;
    if (left) {
        left->next = right;
    }
    if (right) {
        right->prev = left;
    }
    prev = NULL;
    next = NULL;
    owner = NULL;
}

struct ItemGroup : ListNode<ItemGroup>, virtual ActorId {
    ItemGroup(s32 value) : ListNode<ItemGroup>(this) {
        id = value;
    }
};

struct ItemGroup14 : ListNode<ItemGroup14>, virtual ActorId {
    ItemGroup14(s32 value) : ListNode<ItemGroup14>(this) {
        type = value;
    }
};

struct ItemGroup59 : ListNode<ItemGroup59>, virtual ActorId {
    GroupList<ItemGroup59>* rooms;
    Vec position;
    Vec direction;
    s32 room;
    f32 cosine;
    f32 rangeSquared;

    ItemGroup59(s32 value, f32 angle, f32 range)
        : ListNode<ItemGroup59>(this), rooms(NULL), position(origin), direction(origin), room(0),
          cosine(cos(angle)), rangeSquared(range * range) {
        group = value;
    }
};

struct LinkedActor : ItemGroup, ItemGroup14, ItemGroup59 {
    LinkedActor(s32 id, s32 type, s32 group);
    virtual ~LinkedActor();
};

LinkedActor::LinkedActor(s32 id, s32 type, s32 group)
    : ItemGroup(id), ItemGroup14(type), ItemGroup59(group, lbl_80349E88, lbl_80349E8C) {}

struct MissingActor : ItemGroup {
    MissingActor() : ItemGroup(-1) {}

    virtual ~MissingActor();
    virtual s32 Receive(ItemMessage*);
};

MissingActor::~MissingActor() {}

static MissingActor missingActor;
