#include "game/ActorTarget.h"
#include "game/FieldActor.h"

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
s32 GetActorArea(s32, const Vec*);
GroupList<ItemGroup14>* GetActorTypeList(GroupTable<ItemGroup14, 14>*, s32);
GroupList<ItemGroup59>* GetActorAreaList(GroupTable<ItemGroup59, 59>*, s32);

s32 SendMessageToActorType(ItemMessage* message, s32 type) {
    GroupList<ItemGroup14>* list = GetActorTypeList(&gItemGroups->byType, type);
    ListNode<ItemGroup14>* link = list->head.next;
    ListNode<ItemGroup14>* end = &list->tail;
    s32 count = 0;
    while (link != end) {
        ListNode<ItemGroup14>* next = link->next;
        link->value->Receive(message);
        link = next;
        ++count;
    }
    s32 status = 4;
    if (count != 0) {
        status = 0;
    }
    return status;
}

s32 SendMessageToActorArea(ItemMessage* message, s32 area) {
    GroupList<ItemGroup59>* list = GetActorAreaList(&gItemGroups->byArea, area);
    ListNode<ItemGroup59>* link = list->head.next;
    ListNode<ItemGroup59>* end = &list->tail;
    s32 count = 0;
    while (link != end) {
        ListNode<ItemGroup59>* next = link->next;
        link->value->Receive(message);
        link = next;
        ++count;
    }
    s32 status = 4;
    if (count != 0) {
        status = 0;
    }
    return status;
}

s32 SendMessageToNearbyActors(ItemMessage* message, s32 room, const Vec* position, f32 radius) {
    s32 area = GetActorArea(room, position);
    GroupList<ItemGroup59>* list = GetActorAreaList(&gItemGroups->byArea, area);
    radius *= radius;
    ListNode<ItemGroup59>* end;
    s32 count;
    ListNode<ItemGroup59>* link;
    link = list->head.next;
    end = &list->tail;
    count = 0;
    while (link != end) {
        ListNode<ItemGroup59>* next = link->next;
        Vec point;
        point.x = link->value->position.x;
        point.y = link->value->position.y;
        point.z = link->value->position.z;
        if (PSVECSquareDistance(position, &point) <= radius) {
            link->value->Receive(message);
        }
        link = next;
        ++count;
    }
    s32 status = 4;
    if (count != 0) {
        status = 0;
    }
    return status;
}
}
