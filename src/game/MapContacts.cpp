#include "game/MapContacts.h"
#include "game/List.inl"
#include "game/VectorMath.h"

MapContacts* gMapContacts;
IntrusiveList<MapContact> mapContacts;

MapContacts::~MapContacts() {}

void MapContacts::Clear() {
    mapContacts.ClearLinks();
}

static inline MapContact* FindContact(const Vec* point, s32 room) {
    ListNode<MapContact>* node = mapContacts.head.next;
    ListNode<MapContact>* end = &mapContacts.tail;
    for (; node != end; node = node->next) {
        MapContact* contact = node->value;
        if (contact->position.x == point->x && contact->position.z == point->z && contact->room == room) {
            return contact;
        }
    }
    return 0;
}

bool MapContacts::Check(MapContact* entry, s32 room, const Vec* from, s32 id, const ContactTarget* target) {
    entry->Detach();
    f32 x = target->position.x - from->x;
    f32 z = target->position.z - from->z;
    if (SquareRoot(x * x + z * z) >= 3.0f) {
        return false;
    }
    if (FindContact(&target->position, room)) {
        return true;
    }
    if (target->otherRoom && FindContact(&target->otherPosition, target->otherRoom)) {
        return true;
    }
    CopyVector(&entry->position, &target->position);
    entry->room = room;
    entry->id = id;
    mapContacts.Append(entry);
    return true;
}

template struct ListNode<MapContact>;
template struct IntrusiveList<MapContact>;
