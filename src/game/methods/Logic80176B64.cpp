#include "game/MapContacts.h"
#include "game/VectorMath.h"

extern IntrusiveList<MapContact> mapContacts;

// Keep traversal state and its payload separate across the two inlined searches.
struct ContactCursor {
    ListNode<MapContact>* link;
};

struct ContactResult {
    MapContact* value;
};

struct ContactLocation {
    s32 room;
    const Vec* point;
};

static inline MapContact* FindContact(ListNode<MapContact>* first, ListNode<MapContact>* last,
                                      const ContactLocation& location) {
    ContactCursor it = {first};
    ContactResult result;
    for (; it.link != last; it.link = it.link->next) {
        result.value = it.link->value;
        if (result.value->position.x == location.point->x &&
            result.value->position.z == location.point->z && result.value->room == location.room) {
            return result.value;
        }
    }
    return 0;
}

bool MapContacts::Check(MapContact* entry, s32 room, const Vec* from, s32 id,
                        const ContactTarget* target) {
    ContactLocation current;
    entry->Detach();
    f32 x = target->position.x - from->x;
    f32 z = target->position.z - from->z;
    if (SquareRoot(x * x + z * z) >= 3.0f) {
        return false;
    }
    ListNode<MapContact>* first = mapContacts.head.next;
    ListNode<MapContact>* last = &mapContacts.tail;
    current.room = room;
    current.point = &target->position;
    if (FindContact(first, last, current)) {
        return true;
    }
    ContactLocation other;
    other.room = target->otherRoom;
    other.point = &target->otherPosition;
    if (other.room && FindContact(first, last, other)) {
        return true;
    }
    CopyVector(&entry->position, &target->position);
    entry->room = room;
    entry->id = id;
    mapContacts.Append(entry);
    return true;
}
