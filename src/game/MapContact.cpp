#include "game/MapContacts.h"

MapContact::MapContact() : ListNode<MapContact>(this) {}

MapContact::~MapContact() {}

void MapContact::Remove() {
    Detach();
}

bool MapContact::Check(s32 room, const Vec* from, s32 id, const ContactTarget* target) {
    return gMapContacts->Check(this, room, from, id, target);
}

bool MapContact::Attached() const {
    return owner != 0;
}
