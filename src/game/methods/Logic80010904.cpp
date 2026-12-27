#include "game/ActorTarget.h"
#include "game/List.h"
#include "game/Singleton.h"
#include "dolphin/mtx.h"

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

struct ItemGroup : ListNode<ItemGroup>, virtual ActorId {};

struct ItemGroup14 : ListNode<ItemGroup14>, virtual ActorId {};

struct ItemGroup59 : ListNode<ItemGroup59>, virtual ActorId {
    ActorTransform transform;
};

struct LinkedActor : ItemGroup, ItemGroup14, ItemGroup59 {
    LinkedActor(s32 id, s32 type, s32 group);
    virtual ~LinkedActor();
};

struct PositionedActor : LinkedActor {
    PositionedActor(s32 id, s32 type, s32 group);
    virtual ~PositionedActor();
};

struct ItemGroups;
extern ItemGroups* gItemGroups;

struct GroupRoot {
    GroupList<ItemGroup> all;

    virtual ~GroupRoot() {}
};

struct ItemGroups : Singleton<ItemGroups, &gItemGroups> {
    GroupRoot root;
    GroupTable<ItemGroup14, 14> byType;
    GroupTable<ItemGroup59, 59> byArea;
};

extern "C" {
void RegisterPositionedActor(ItemGroups*, PositionedActor*);
void InsertActorAfter(GroupList<ItemGroup>*, ListNode<ItemGroup>*, ItemGroup*);
void AppendActorToTypeList(GroupList<ItemGroup14>*, ItemGroup14*);
void AppendActorToAreaList(GroupList<ItemGroup59>*, ItemGroup59*);
}

PositionedActor::PositionedActor(s32 id, s32 type, s32 group) : LinkedActor(id, type, group) {
    RegisterPositionedActor(gItemGroups, this);
}

extern "C" void RegisterPositionedActor(ItemGroups* groups, PositionedActor* actor) {
    GroupList<ItemGroup>& all = groups->root.all;
    ListNode<ItemGroup>* link = all.head.next;
    ListNode<ItemGroup>* end = &all.tail;
    while (link != end) {
        ItemGroup* item = link->value;
        ListNode<ItemGroup>* next = link->next;
        if (item->id > actor->id) {
            break;
        }
        link = next;
    }
    InsertActorAfter(&all, link->prev, actor);
    ItemGroup14* type = actor;
    AppendActorToTypeList(groups->byType.Group(type->type), type);
    ItemGroup59* area = actor;
    s32 group = area->group;
    area->transform.rooms = groups->byArea.groups;
    AppendActorToAreaList(groups->byArea.Group(group), area);
}

struct NearbyTarget {
    s32 id;
    s32 type;
    TargetId target;
    Vec position;
    Vec direction;
    s32 mode;

    NearbyTarget();
};

extern "C" {
extern const f32 defaultInteractionAngle = 0.785398163f;
extern const f32 defaultInteractionRange = 3.0f;
extern const s32 searchDirections[8] = {0, 1, 2, 3, 4, 5, 6, 7};
f64 cos(f64);
s32 GetAdjacentActorArea(s32 room, s32 direction);
s32 GetActorApproachSide(const Vec*, const Vec*, const Vec*);
f32 FindNearestActorInArea(ItemGroups*, NearbyTarget*, s32, const Vec*, const Vec*, u32, f32, f32, f32);

u8 FindNearestActorTarget(ItemGroups* groups, s32* id, s32* type, TargetId* target, Vec* position,
               Vec* heading, s32* mode, s32 room, u32 mask, const Vec* point, const Vec* direction,
               f32 angle, f32 minimum, f32 maximum) {
    f32 cosine;
    minimum *= minimum;
    maximum *= maximum;
    f32 best = maximum;
    NearbyTarget result;
    if (direction->x != 0.0f || direction->y != 0.0f || direction->z != 0.0f) {
        cosine = cos(angle);
        Vec forward;
        PSVECNormalize(direction, &forward);
        best = FindNearestActorInArea(groups, &result, room, point, &forward, mask, cosine, minimum, best);
        for (u32 i = 0; i < 8; ++i) {
            best = FindNearestActorInArea(groups, &result, GetAdjacentActorArea(room, searchDirections[i]), point,
                               &forward, mask, cosine, minimum, best);
        }
    }
    if (id) {
        *id = result.id;
    }
    if (type) {
        *type = result.type;
    }
    if (target) {
        s32 index = result.target.index;
        target->kind = result.target.kind;
        target->index = index;
    }
    if (position) {
        position->x = result.position.x;
        position->y = result.position.y;
        position->z = result.position.z;
    }
    if (heading) {
        heading->x = result.direction.x;
        heading->y = result.direction.y;
        heading->z = result.direction.z;
    }
    if (mode) {
        *mode = result.mode;
    }
    return best < maximum;
}

f32 FindNearestActorInArea(ItemGroups* groups, NearbyTarget* result, s32 area, const Vec* point,
                const Vec* forward, u32 mask, f32 cosine, f32 minSquared, f32 best) {
    if (area != 0 && area != -1) {
        ListNode<ItemGroup59>* link;
        f32 facing;
        ItemGroup59* selected = NULL;
        GroupList<ItemGroup59>& list = *groups->byArea.Group(area);
        for (link = list.head.next; link != &list.tail; link = link->next) {
            ItemGroup59* item = link->value;
            if (mask && (mask & (1u << item->type))) {
                continue;
            }
            const ActorTransform& transform = item->transform;
            f32 distance = PSVECSquareDistance(point, &transform.position);
            if (distance < best && distance > minSquared && distance != 0.0f &&
                distance < transform.rangeSquared) {
                Vec direction;
                PSVECSubtract(&transform.position, point, &direction);
                PSVECNormalize(&direction, &direction);
                if (cosine <= PSVECDotProduct(forward, &direction)) {
                    Vec reverse;
                    PSVECScale(&direction, &reverse, -1.0f);
                    facing = transform.cosine;
                    if (facing <= PSVECDotProduct(&transform.direction, &reverse)) {
                        selected = item;
                        best = distance;
                    }
                }
            }
        }
        if (selected) {
            result->id = selected->id;
            result->type = selected->type;
            selected->GetTarget(&result->target);
            const Vec* position = &selected->transform.position;
            const Vec* direction = &selected->transform.direction;
            result->position.x = position->x;
            result->position.y = position->y;
            result->position.z = position->z;
            result->direction.x = direction->x;
            result->direction.y = direction->y;
            result->direction.z = direction->z;
            result->mode = GetActorApproachSide(point, position, direction);
        }
    }
    return best;
}
}
